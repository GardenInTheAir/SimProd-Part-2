#include "timeline.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "validation.h"

// Error messages
// --------------

/**
 * Repports error about a timeline value that is not an array of integers
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 */
void error_array_int_timeline(int error_code, char* key_name) {
  if (error_code == 1) {
    fprintf(stderr,
    	"\t- Cause of the error : The value for the key \" %s \" is not an array\n"
    	, key_name );
    exit(1);
  } else if (error_code == 2) {
    fprintf(stderr,
    	"\t- Cause of the error : One or more of the values for the key \" %s \" are not integer\n"
    	, key_name );
    exit(1);
  }
}

// Creation
// --------

void timeline_initialize(struct Timeline* timeline,
                         unsigned int num_future_timesteps,
                         const int* future_durations) {
  timeline->num_future_timesteps = num_future_timesteps;
  timeline->future_durations = malloc(num_future_timesteps * sizeof(int));
  memcpy(timeline->future_durations,
         future_durations,
         num_future_timesteps * sizeof(int));
}

void timeline_copy(struct Timeline* dest, const struct Timeline* src) {
  timeline_initialize(dest, src->num_future_timesteps, src->future_durations);
}

char* timeline_from_json(struct Timeline* timeline,
                        json_t* j) {
  int is_object = ensure_json_is_object(j);
  if (is_object == 1) return "not object";
  
  int object_has_size = ensure_json_object_has_size(j, 1);
  if (object_has_size == 1) {
    return "not object";
  } else if (object_has_size == 2) {
    return "object not size";
  }
  
  int contains_key = 0;
  contains_key += ensure_json_object_contains_key(j, JSON_TIMELINE_FUTURE_DURATIONS);
  if (contains_key != 0) return "object missing keys";
  
  const json_t* j_future_durations =
    json_object_get(j, JSON_TIMELINE_FUTURE_DURATIONS);
  int is_array_int = ensure_json_is_array_of_integers(j_future_durations);
  error_array_int_timeline(is_array_int, JSON_TIMELINE_FUTURE_DURATIONS);
  unsigned int num_future_timesteps = json_array_size(j_future_durations);
  int future_durations[num_future_timesteps];
  for (int t = 0; t < num_future_timesteps; ++t)
    future_durations[t] =
      json_integer_value(json_array_get(j_future_durations, t));
  timeline_initialize(timeline, num_future_timesteps, future_durations);
  
  return "";
}

// Destruction
// -----------

void timeline_free(struct Timeline* timeline) {
  free(timeline->future_durations);
}

// Accessors
// ---------

bool timeline_are_equal(const struct Timeline* timeline1,
                        const struct Timeline* timeline2) {
  if (timeline1->num_future_timesteps != timeline2->num_future_timesteps)
    return false;
  for (int t = 0; t < timeline1->num_future_timesteps; ++t)
    if (timeline1->future_durations[t] != timeline2->future_durations[t])
      return false;
  return true;
}

void timeline_print(const struct Timeline* timeline) {
  printf("A timeline of %d future timesteps with durations ",
         timeline->num_future_timesteps);
  for (int t = 0; t < timeline->num_future_timesteps; ++t) {
    if (t > 0) printf(", ");
    printf("%dmin", timeline->future_durations[t]);
  }
  printf("\n");
}

// JSON serialization
// ------------------

json_t* timeline_to_json(const struct Timeline* timeline) {
  json_t* j = json_array();
  for (int t = 0; t < timeline->num_future_timesteps; ++t)
    json_array_append_new(j, json_integer(timeline->future_durations[t]));
  return json_pack("{s:o}", "future-durations", j);
}
