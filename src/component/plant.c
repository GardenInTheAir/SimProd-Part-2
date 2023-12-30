#include "plant.h"

#include <stdlib.h>
#include <string.h>

#include "validation.h"

// Error messages
// --------------

/**
 * Repports error about a plant value that is not an array
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 * @param plant_id      The id of the plant checked
 */
void error_array_plant(int error_code, char* key_name, const char* plant_id) {
  if (error_code == 1) {
    fprintf(stderr,
      "\t- Cause of the error : The value for the key \" %s \" of the plant \" %s \"\n\
      \tis not an array\n", key_name,  plant_id);
    exit(1);
  }
}

/**
 * Repports error about a plant value that is not an array of numbers
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 * @param plant_id      The id of the plant checked
 */
void error_array_num_plant(int error_code, char* key_name, const char* plant_id) {
  if (error_code == 1) {
    error_array_plant(error_code, key_name, plant_id);
  } else if (error_code == 2) {
    fprintf(stderr,
      "\t- Cause of the error : One or more of the values for the key \" %s \"\n\
      \tof the plant \" %s \" are not numbers\n", key_name,  plant_id);
    exit(1);
  }
}

/**
 * Repports error about a plant if it has the same size as the one given
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 * @param plant_id      The id of the plant checked
 * @param size          The size to be compared to
 */
void   error_array_has_size_plant(int error_code, char* key_name, const char* plant_id, int size) {
  if (error_code == 1) {
    error_array_plant(error_code, key_name, plant_id);
  } else if (error_code == 2) {
    fprintf(stderr,
      "\t- Cause of the error : The value of the key \" %s \" of the plant \" %s \" does\n\
     \tnot have the same size %d as the key \" Timeline \"\n", key_name, plant_id, size);
    exit(1);
  }
}

/**
 * Repports error about a plant value not being a string
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 */
void error_is_string_plant(int error_code, char* key_name) {
  if (error_code == 1) {
    fprintf(stderr,
      "\t- Cause of the error : One of the values of the key \" %s \" of the attribute \" plants \"\n\
      \tis not a string\n", key_name);
    exit(1);
  }
}

// Initialization
// --------------

void plant_initialize(struct Plant* plant,
                      const char* id,
                      const struct Timeline* timeline,
                      const struct Zone* zone,
                      const mw* min_powers,
                      const mw* max_powers) {
  strncpy(plant->id, id, ID_MAX_LENGTH);
  plant->timeline = timeline;
  plant->zone = zone;
  plant->min_powers = malloc(timeline->num_future_timesteps * sizeof(mw));
  plant->max_powers = malloc(timeline->num_future_timesteps * sizeof(mw));
  memcpy(plant->min_powers, min_powers,
         timeline->num_future_timesteps * sizeof(mw));
  memcpy(plant->max_powers, max_powers,
         timeline->num_future_timesteps * sizeof(mw));
}

void plant_copy(struct Plant* dest, const struct Plant* src) {
  plant_initialize(dest,
                   src->id,
                   src->timeline,
                   src->zone,
                   src->min_powers,
                   src->max_powers);
}

char* plant_from_json(struct Plant* plant,
                     const struct Timeline* timeline,
                     const struct Zone* zone,
                     json_t* j) {
  int is_object = ensure_json_is_object(j);
  if (is_object == 1) return "not object";
  
  int object_has_size = ensure_json_object_has_size(j, 4);
  if (object_has_size == 1) {
    return "not object";
  } else if (object_has_size == 2) {
    return "object not size";
  }
  
  int contains_key = 0;
  contains_key += ensure_json_object_contains_key(j, JSON_PLANT_ID);
  contains_key += ensure_json_object_contains_key(j, JSON_PLANT_ZONE);
  contains_key += ensure_json_object_contains_key(j, JSON_PLANT_MIN_POWERS);
  contains_key += ensure_json_object_contains_key(j, JSON_PLANT_MAX_POWERS);
  if (contains_key != 0) return "object missing keys";
  
  const json_t* j_id = json_object_get(j, JSON_PLANT_ID);
  int is_string = ensure_json_is_string(j_id);
  error_is_string_plant(is_string, JSON_PLANT_ID);
  
  const json_t* j_zone = json_object_get(j, JSON_PLANT_ZONE);
  is_string = ensure_json_is_string(j_zone);
  error_is_string_plant(is_string, JSON_PLANT_ZONE);
  
  
  const char* zone_id = json_string_value(j_zone);
  ensure_zone_identifiers_are_the_same(zone_id, zone->id);
  const json_t* j_min_powers = json_object_get(j, JSON_PLANT_MIN_POWERS);
  int is_array = ensure_json_is_array(j_min_powers);
  error_array_plant(is_array, JSON_PLANT_MIN_POWERS, json_string_value(j_id));
  
  int array_has_size = ensure_json_array_has_size(j_min_powers, timeline->num_future_timesteps);
  error_array_has_size_plant(array_has_size, JSON_PLANT_MIN_POWERS, json_string_value(j_id), timeline->num_future_timesteps);
  
  int is_array_num = ensure_json_is_array_of_numbers(j_min_powers);
  error_array_num_plant(is_array, JSON_PLANT_MIN_POWERS, json_string_value(j_id));
  
  const json_t* j_max_powers = json_object_get(j, JSON_PLANT_MAX_POWERS);
  is_array = ensure_json_is_array(j_max_powers);
  error_array_plant(is_array, JSON_PLANT_MAX_POWERS, json_string_value(j_id));
  
  array_has_size = ensure_json_array_has_size(j_max_powers, timeline->num_future_timesteps);
  error_array_has_size_plant(array_has_size, JSON_PLANT_MAX_POWERS, json_string_value(j_id), timeline->num_future_timesteps);
  
  
  is_array_num = ensure_json_is_array_of_numbers(j_max_powers);
  error_array_num_plant(is_array, JSON_PLANT_MAX_POWERS, json_string_value(j_id));

  const char* id = json_string_value(j_id);
  mw min_powers[timeline->num_future_timesteps];
  mw max_powers[timeline->num_future_timesteps];
  for (int t = 0; t < timeline->num_future_timesteps; ++t) {
    min_powers[t] = json_number_value(json_array_get(j_min_powers, t));
    max_powers[t] = json_number_value(json_array_get(j_max_powers, t));
  }
  plant_initialize(plant, id, timeline, zone, min_powers, max_powers);
  
  return "";
}

// Destruction
// -----------

void plant_free(struct Plant* plant) {
  free(plant->min_powers);
  free(plant->max_powers);
}

// Accessors
// ---------

bool plant_are_equal(const struct Plant* plant1, const struct Plant* plant2) {
  if (strcmp(plant1->id, plant2->id) != 0)
    return false;
  if (!timeline_are_equal(plant1->timeline, plant2->timeline))
    return false;
  if (!zone_are_equal(plant1->zone, plant2->zone))
    return false;
  for (int t = 0; t < plant1->timeline->num_future_timesteps; ++t) {
    if (plant1->min_powers[t] != plant2->min_powers[t])
      return false;
    if (plant1->max_powers[t] != plant2->max_powers[t])
      return false;
  }
  return true;
}

void plant_print(const struct Plant* plant) {
  printf("A plant with identifier \"%s\"\n", plant->id);
  printf("  Zone: %s\n", plant->zone->id);
  printf("  Minimum powers: ");
  for (int t = 0; t < plant->timeline->num_future_timesteps; ++t) {
    if (t > 0) printf(", ");
    printf("%f", plant->min_powers[t]);
  }
  printf("\n");
  printf("  Maximum powers: ");
  for (int t = 0; t < plant->timeline->num_future_timesteps; ++t) {
    if (t > 0) printf(", ");
    printf("%f", plant->max_powers[t]);
  }
  printf("\n");
}

// JSON serialization
// ------------------

json_t* plant_to_json(const struct Plant* plant) {
  json_t* j_min_powers = json_array();
  json_t* j_max_powers = json_array();
  for (int t = 0; t < plant->timeline->num_future_timesteps; ++t) {
    json_array_append_new(j_min_powers, json_real(plant->min_powers[t]));
    json_array_append_new(j_max_powers, json_real(plant->max_powers[t]));
  }
  return json_pack("{s:s,s:o,s:o,s:s}",
                   "id", plant->id,
                   "max-powers", j_max_powers,
                   "min-powers", j_min_powers,
                   "zone", plant->zone->id);
}
