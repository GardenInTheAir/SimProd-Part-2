#include "zone.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "timeline.h"
#include "validation.h"

// Error messages
// --------------

/**
 * Repports error about a zone value that is not an array
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 * @param plant_id      The id of the zone checked
 */
void error_array_zone(int error_code, char* key_name, const char* zone_id) {
  if (error_code == 1) {
    fprintf(stderr,
      "\t- Cause of the error : The value for the key \" %s \" of the zone \" %s \"\n\
      \tis not an array\n", key_name, zone_id);
    exit(1);
  }
}

/**
 * Repports error about a zone value that is not an array of numbers
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 * @param plant_id      The id of the zone checked
 */
void error_array_num_zone(int error_code, char* key_name, const char* zone_id) {
  if (error_code == 1) {
    error_array_zone(error_code, key_name, zone_id);
  } else if (error_code == 2) {
    fprintf(stderr,
      "\t- Cause of the error : One or more of the values for the key \" %s \" of\n\
      \tthe zone \" %s \" are not numbers\n", key_name, zone_id);
    exit(1);
  }
}

/**
 * Repports error about a zone if it has the same size as the one given
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 * @param plant_id      The id of the zone checked
 * @param size          The size to be compared to
 */
void   error_array_has_size_zone(int error_code, char* key_name, const char* zone_id, int size) {
  if (error_code == 1) {
    error_array_zone(error_code, key_name, zone_id);
  } else if (error_code == 2) {
    fprintf(stderr,
      "\t- Cause of the error : The value of the key \" %s \" of the zone \" %s \" does\n\
      \tnot have the same size %d as the key \" Timeline \"\n", key_name, zone_id, size);
    exit(1);
  }
}

/**
 * Repports error about a zone value not being a string
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 */
void error_is_string_zone(int error_code, char* key_name) {
  if (error_code == 1) {
    fprintf(stderr,
      "\t- Cause of the error : One of the values of the key \" %s \" of the attribute \" zones \"\n\
      \tis not a string\n", key_name);
    exit(1);
  }
}

// Initialization
// --------------

void zone_initialize(struct Zone* zone,
                     const char* id,
                     const struct Timeline* timeline,
                     const mw* expected_demands) {
  strncpy(zone->id, id, ID_MAX_LENGTH);
  zone->timeline = timeline;
  zone->expected_demands = malloc(timeline->num_future_timesteps * sizeof(mw));
  memcpy(zone->expected_demands,
         expected_demands,
         timeline->num_future_timesteps * sizeof(mw));
}

void zone_copy(struct Zone* dest, const struct Zone* src) {
  zone_initialize(dest, src->id, src->timeline, src->expected_demands);
}

char* zone_from_json(struct Zone* zone,
                    const struct Timeline* timeline,
                    json_t* j) {
  int is_object = ensure_json_is_object(j);
  if (is_object == 1) return "not object";
  
  int object_has_size = ensure_json_object_has_size(j, 2);
  if (object_has_size == 1) {
    return "not object";
  } else if (object_has_size == 2) {
    return "object not size";
  }
  
  int contains_key = 0;
  contains_key += ensure_json_object_contains_key(j, JSON_ZONE_ID);
  contains_key += ensure_json_object_contains_key(j, JSON_ZONE_EXPECTED_DEMANDS);
  if (contains_key != 0) return "object missing keys";
  
  const json_t* j_id = json_object_get(j, JSON_ZONE_ID);
  int is_string = ensure_json_is_string(j_id);
  error_is_string_zone(is_string, JSON_ZONE_ID);
  
  const json_t* j_demands = json_object_get(j, JSON_ZONE_EXPECTED_DEMANDS);
  
  int is_array = ensure_json_is_array(j_demands);
  error_array_zone(is_array, JSON_ZONE_EXPECTED_DEMANDS, json_string_value(j_id));
  
  int array_has_size = ensure_json_array_has_size(j_demands, timeline->num_future_timesteps);
  error_array_has_size_zone(array_has_size, JSON_ZONE_EXPECTED_DEMANDS, 
  	json_string_value(j_id), timeline->num_future_timesteps);
  
  
  int is_array_num = ensure_json_is_array_of_numbers(j_demands);
  error_array_num_zone(is_array_num, JSON_ZONE_EXPECTED_DEMANDS, json_string_value(j_id));
    
  const char* id = json_string_value(json_object_get(j, JSON_ZONE_ID));
  mw expected_demands[timeline->num_future_timesteps];
  for (int t = 0; t < timeline->num_future_timesteps; ++t)
    expected_demands[t] = json_number_value(json_array_get(j_demands, t));
  zone_initialize(zone, id, timeline, expected_demands);
  
  return "";
}

// Destruction
// -----------

void zone_free(struct Zone* zone) {
  free(zone->expected_demands);
}

// Accessors
// ---------

bool zone_are_equal(const struct Zone* zone1, const struct Zone* zone2) {
  if (strcmp(zone1->id, zone2->id) != 0)
    return false;
  if (!timeline_are_equal(zone1->timeline, zone2->timeline))
    return false;
  for (int t = 0; t < zone1->timeline->num_future_timesteps; ++t)
    if (zone1->expected_demands[t] != zone2->expected_demands[t])
      return false;
  return true;
}

void zone_print(const struct Zone* zone) {
  printf("A zone with identifier \"%s\"\n", zone->id);
  printf("  Expected demands: ");
  for (int t = 0; t < zone->timeline->num_future_timesteps; ++t) {
    if (t > 0) printf(", ");
    printf("%f", zone->expected_demands[t]);
  }
  printf("\n");
}

// JSON serialization
// ------------------

json_t* zone_to_json(const struct Zone* zone) {
  json_t* jdemands = json_array();
  for (int t = 0; t < zone->timeline->num_future_timesteps; ++t)
    json_array_append_new(jdemands, json_real(zone->expected_demands[t]));
  return json_pack("{s:o,s:s}",
                   JSON_ZONE_EXPECTED_DEMANDS, jdemands,
                   JSON_ZONE_ID, zone->id);
}
