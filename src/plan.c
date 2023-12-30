#include "plan.h"

#include <string.h>

#include "validation.h"

// Error messages
// --------------

/**
 * Repports error about a productions value that is not an array
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 */
void error_array_plan(int error_code, const char* key_name) {
  if (error_code == 1) {
      fprintf(stderr,
      	"\t- Cause of the error : The value for the key \" %s \" of productions is not an array\n"
      	, key_name);
      exit(1);
    }
}

/**
 * Repports error about a value that is not an object
 *
 * @param error_code        The error code
 * @param value_num         The value number determining the value checked
 * @param attribute_name    The name of the attribute checked
 */
void error_is_object_plan(int error_code, int value_num, char* attribute_name) {
  if (error_code == 1) {
    if (value_num == -1) {
      fprintf(stderr, "\t- Cause of the error : The input file does not contain a\n\
        \tJSON object\n");
    } else {
      fprintf(stderr, "\t- Cause of the error : The value of the attribute \" %s \"\n\
        \tis not a JSON object\n", attribute_name);
    }
    exit(1);
  }
}

/**
 * Repports error about a value that is not an object or an object that does not has the required size
 *
 * @param error_code        The error code keyword
 * @param value_num         The value number determining the value checked if it is not an object
 * @param attribute_name    The name of the attribute checked
 */
void error_object_has_size_plan(char* error_code, int value_num, char* attribute_name){
  if (strcmp(error_code, "not object") == 0) {
      error_is_object_plan(1, value_num, attribute_name);
    } else if (strcmp(error_code, "object not size") == 0) {
      fprintf(stderr, "\t- Cause of the error : The object of the attribute \" %s \" does not\n\
        \thave the required size\n", attribute_name);
      exit(1);
    }
}

/**
 * Repports error about a value that is not an object or an object that is missing a key
 *
 * @param error_code        The error code keyword
 * @param value_num         The value number determining the value checked if it is not an object
 * @param attribute_name    The name of the attribute checked
 * @param attribute_keys    The keys of the attribute that one of them is missing
 */
void error_object_contains_key_plan(char* error_code, int value_num, char* attribute_name, char* attribute_keys){
  if (strcmp(error_code, "not object") == 0) {
      error_is_object_plan(1, value_num, attribute_name);
    } else if (strcmp(error_code, "object missing keys") == 0) {
      if (value_num == -1) {
        fprintf(stderr, "\t- Cause of the error : The input file is missing one of the keys\n\
          \t[ %s ] as mentioned in the error message above\n", attribute_keys);
      } else {
        fprintf(stderr, "\t- Cause of the error : The object of the attribute \" %s \" is missing one of the keys\n\
          \t[ %s ] as mentioned in the error message above\n", attribute_name, attribute_keys);
      }
      exit(1);
    }
}

// Help functions
// --------------

/**
 * Converts an integer error code of the function ensure_json_object_contains_key
 * into its corresponding string error code
 *
 * @param object_error    The integer error code
 * @return                The string error code
 */
char* get_object_error_code_contains_key_plan(int object_error){
  if (object_error == 0) return "";
  if (object_error == 1) return "not object";
  if (object_error == 2) return "object missing keys";
};

// Initialization
// --------------

void plan_initialize(struct Plan* plan,
                     const struct Timeline* timeline) {
  timeline_copy(&plan->timeline, timeline);
  plan->productions =
    malloc(timeline->num_future_timesteps * sizeof(struct Treemap));
  for (int t = 0; t < timeline->num_future_timesteps; ++t)
    treemap_initialize(plan->productions + t);
}

void plan_from_json(struct Plan* plan, json_t* j) {
  int is_object = ensure_json_is_object(j);
  error_is_object_plan(is_object, -1, "");
  
  int object_error_contains_key = ensure_json_object_contains_key(j, JSON_PLAN_TIMELINE);
  char* object_error_code = get_object_error_code_contains_key_plan(object_error_contains_key);
  error_object_contains_key_plan(object_error_code, -1, "", "timeline, productions");
  
  json_t* j_timeline = json_object_get(j, JSON_PLAN_TIMELINE);
  is_object = ensure_json_is_object(j_timeline);
  error_is_object_plan(is_object, 0, JSON_PLAN_TIMELINE);
  
  struct Timeline timeline;
  char* object_error = timeline_from_json(&timeline, j_timeline);
  error_object_has_size_plan(object_error, 0, "timeline");
  error_object_contains_key_plan(object_error, 0, "timeline", "future-durations");
  
  plan_initialize(plan, &timeline);
  timeline_free(&timeline);
  json_t* j_productions = json_object_get(j, JSON_PLAN_PRODUCTIONS);
  object_error_contains_key = ensure_json_object_contains_key(j, JSON_PLAN_PRODUCTIONS);
  object_error_code = get_object_error_code_contains_key_plan(object_error_contains_key);
  error_object_contains_key_plan(object_error_code, -1, "", "timeline, productions");
  
  is_object = ensure_json_is_object(j_productions);
  error_is_object_plan(is_object, 0, JSON_PLAN_PRODUCTIONS);
  
  const char* plant_id;
  json_t* j_plant_productions;
  json_object_foreach(j_productions, plant_id, j_plant_productions) {
    int is_array = ensure_json_is_array(j_plant_productions);
    error_array_plan(is_array, plant_id);
    
    for (int t = 0; t < json_array_size(j_plant_productions); ++t)
      plan_set_production(plan, t, plant_id,
                          json_real_value(json_array_get(j_plant_productions, t)));
  }
}

// Destruction
// -----------

void plan_free(struct Plan* plan) {
  for (int t = 0; t < plan->timeline.num_future_timesteps; ++t)
    treemap_delete(plan->productions + t);
  free(plan->productions);
  timeline_free(&plan->timeline);
}

// Modifiers
// ---------

void plan_set_production(struct Plan* plan,
                         int t,
                         const char* id,
                         mw production) {
  treemap_set(plan->productions + t, id, production);
}

// Accessors
// ---------

mw plan_get_production(struct Plan* plan,
                       int t,
                       const char* id) {
  return treemap_get(plan->productions + t, id);
}

bool plan_are_equal(const struct Plan* plan1, const struct Plan* plan2) {
  if (!timeline_are_equal(&plan1->timeline, &plan2->timeline))
    return false;
  for (int t = 0; t < plan1->timeline.num_future_timesteps; ++t)
    if (!treemap_are_equal(plan1->productions + t, plan2->productions + t))
      return false;
  return true;
}

// JSON serialization
// ------------------

json_t* plan_to_json(const struct Plan* plan) {
  json_t* j_productions = json_object();
  if (plan->timeline.num_future_timesteps > 0) {
    struct StringArray sa;
    treemap_compute_keys(plan->productions, &sa);
    for (int p = 0; p < sa.size; ++p) {
      json_t* j_plant_productions = json_array();
      for (int t = 0; t < plan->timeline.num_future_timesteps; ++t) {
        double production = 0.0;
        if (treemap_has_key(plan->productions + t, sa.strings[p]))
          production = treemap_get(plan->productions + t, sa.strings[p]);
        json_array_append_new(j_plant_productions, json_real(production));
      }
      json_object_set(j_productions, sa.strings[p], j_plant_productions);
      json_decref(j_plant_productions);
    }
    string_array_delete(&sa);
  }
  return json_pack("{s:o,s:o}",
                   "productions",
                   j_productions,
                   "timeline",
                   timeline_to_json(&plan->timeline));
}
