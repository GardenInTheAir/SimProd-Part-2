#include "scenario.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "timeline.h"
#include "validation.h"

// Error messages
// --------------

/**
 * Repports error about a value to be added to a scenario that is not an array
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 * @param json_value    The JSON value to be added
 */
void error_array_scenario(int error_code, char* key_name, const char* json_value) {
  if (error_code == 1) {
      fprintf(stderr,
        "\t- Cause of the error : The %s value \" %s \" to be added is not an array\n"
        , key_name, json_value);
      exit(1);
    }
}

/**
 * Repports error about a segmentation fault
 *
 * @param value_num         The value number determining the value checked
 * @param tested_str        The string to be tested
 * @param key_name          The name of the key where the segmentation fault is raised
 * @param attribute_name    The attribute name where the kwy is
 */
void error_segmentation_scenario(int value_num, const char* tested_str, char* key_name, char* attribute_name) {
  if (tested_str == NULL) {
    fprintf(stderr, "Segmentation error :\n");
    if (value_num == 0) {
      fprintf(stderr,
        "\t- Cause of the error : One of the values of the key \" %s \" of the attribute\n\
        \t\" %s \" are not accessible\n", key_name, attribute_name);
    } else {
      fprintf(stderr,
        "\t- Cause of the error : The value of the key \" %s \" of the zone number %d under\n\
        \tthe attribute \" %s \" is not accessible\n", key_name, value_num, attribute_name);
    }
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
void error_is_object_scenario(int error_code, int value_num, char* attribute_name) {
  if (error_code == 1) {
    if (value_num == -1) {
      fprintf(stderr, "\t- Cause of the error : The input file does not contain a JSON object\n");
    } else if (value_num == 0) {
      fprintf(stderr, "\t- Cause of the error : The value of the attribute \" %s \" is not a JSON object\n",
        attribute_name);
    } else {
      fprintf(stderr, "\t- Cause of the error : The value number %d of the attribute \" %s \"\n\
        \tis not a JSON object\n", value_num, attribute_name);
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
void error_object_has_size_scenario(char* error_code, int value_num, char* attribute_name){
    if (strcmp(error_code, "not object") == 0) {
      if (value_num == 0) {
        error_is_object_scenario(1, 0, attribute_name);
      } else {
        error_is_object_scenario(1, value_num, attribute_name);
      }
    } else if (strcmp(error_code, "object not size") == 0) {
      if (value_num == 0) {
        fprintf(stderr, "\t- Cause of the error : The object of the attribute \" %s \" does not have the required size\n",
         attribute_name);
      } else {
        fprintf(stderr, "\t- Cause of the error : The object number %d of the attribute \" %s \" does not have\n\
          \tthe required size\n", value_num, attribute_name);
      }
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
void error_object_contains_key_scenario(char* error_code, int value_num, char* attribute_name, char* attribute_keys){
  if (strcmp(error_code, "not object") == 0) {
      error_is_object_scenario(1, value_num, attribute_name);
    } else if (strcmp(error_code, "object missing keys") == 0) {
      if (value_num == -1) {
        fprintf(stderr, "\t- Cause of the error : The input file is missing one of the keys\n\
          \t[ %s ] as mentioned in the error message above\n", attribute_keys);
      } else if (value_num == 0) {
        fprintf(stderr, "\t- Cause of the error : The object of the attribute \" %s \" is missing one of the keys\n\
          \t[ %s ] as mentioned in the error message above\n", attribute_name, attribute_keys);
      } else {
        fprintf(stderr, "\t- Cause of the error : The object number %d of the attribute \" %s \" is missing one of the keys\n\
          \t[ %s ] as mentioned in the error message above\n", value_num, attribute_name, attribute_keys);
      }
      exit(1);
    }
}

// Helpers
// -------

/**
 * Converts an integer error code of the function ensure_json_object_contains_key
 * into its corresponding string error code
 *
 * @param object_error    The integer error code
 * @return                The string error code
 */
char* get_object_error_code_contains_key_scenario(int object_error){
  if (object_error == 0) return "";
  if (object_error == 1) return "not object";
  if (object_error == 2) return "object missing keys";
};

/**
 * Adds links from a JSON value to a scenario
 *
 * @param scenario  The scenario to which the links are added
 * @param j_links   The JSON value containing the links
 */
void scenario_add_links_from_json(struct Scenario* scenario,
                                  const json_t* j_links) {
  int is_array = ensure_json_is_array(j_links);
  error_array_scenario(is_array, "link", json_string_value(j_links));
  
  int num_links = json_array_size(j_links);
  for (int l = 0; l < num_links; ++l) {
    json_t* j_link = json_array_get(j_links, l);
    int is_object = ensure_json_is_object(j_link);
    error_is_object_scenario(is_object, l+1, "links");
    
    const char* source_z_id = json_string_value(
      json_object_get(j_link, JSON_LINK_SOURCE));
    error_segmentation_scenario(0, source_z_id, JSON_LINK_SOURCE, "links");
    
    const char* target_z_id = json_string_value(
      json_object_get(j_link, JSON_LINK_TARGET));
    error_segmentation_scenario(0, target_z_id, JSON_LINK_TARGET, "links");

    const struct Zone* source_zone = scenario_zone_by_id(scenario, source_z_id);
    const struct Zone* target_zone = scenario_zone_by_id(scenario, target_z_id);
    struct Link link;
    char* object_error = link_from_json(&link, source_zone, target_zone, j_link);
    error_object_has_size_scenario(object_error, l+1, "links");
    error_object_contains_key_scenario(object_error, l+1, "links", "id, source, target");

    scenario_add_link(scenario, &link);
    link_free(&link);
  }
}

/**
 * Adds plants from a JSON value to a scenario
 *
 * @param scenario  The scenario to which the plants are added
 * @param j_plants  The JSON value containing the plants
 */
void scenario_add_plants_from_json(struct Scenario* scenario,
                                   const json_t* j_plants) {
  int is_array = ensure_json_is_array(j_plants);
  error_array_scenario(is_array, "plant", json_string_value(j_plants));
  
  int num_plants = json_array_size(j_plants);
  for (int p = 0; p < num_plants; ++p) {
    json_t* j_plant = json_array_get(j_plants, p);
    int is_object = ensure_json_is_object(j_plant);
    error_is_object_scenario(is_object, p+1, "plants");
    
    const char* z_id = json_string_value(json_object_get(j_plant,
                                                         JSON_PLANT_ZONE));
    error_segmentation_scenario(0, z_id, JSON_PLANT_ZONE, "plants");
    
    const struct Zone* zone = scenario_zone_by_id(scenario, z_id);
    struct Plant plant;
    char* object_error = plant_from_json(&plant, &scenario->timeline, zone, j_plant);
    error_object_has_size_scenario(object_error, p+1, "plants");
    error_object_contains_key_scenario(object_error, p+1, "plants", "id, zone, min-powers, max-powers");

    scenario_add_plant(scenario, &plant);
    plant_free(&plant);
  }
}

/**
 * Adds zones from a JSON value to a scenario
 *
 * @param scenario  The scenario to which the zones are added
 * @param j_zones   The JSON value containing the zones
 */
void scenario_add_zones_from_json(struct Scenario* scenario,
                                  const json_t* j_zones) {
  int is_array = ensure_json_is_array(j_zones);
  error_array_scenario(is_array, "zone", json_string_value(j_zones));
  
  int num_zones = json_array_size(j_zones);
  for (int z = 0; z < num_zones; ++z) {
    json_t* j_zone = json_array_get(j_zones, z);
    int is_object = ensure_json_is_object(j_zone);
    error_is_object_scenario(is_object, z+1, "zones");
    
    struct Zone zone;
    char* object_error = zone_from_json(&zone, &scenario->timeline, j_zone);
    error_object_has_size_scenario(object_error, z+1, "zones");
    error_object_contains_key_scenario(object_error, z+1, "zones", "id, expected-demands");
    
    scenario_add_zone(scenario, &zone);
    zone_free(&zone);
  }
}

// Initialization
// --------------

void scenario_initialize(struct Scenario* scenario,
                         const struct Timeline* timeline) {
  timeline_copy(&scenario->timeline, timeline);
  scenario->num_links = 0;
  scenario->num_plants = 0;
  scenario->num_zones = 0;
}

void scenario_from_json(struct Scenario* scenario, json_t* j) {
  int is_object = ensure_json_is_object(j);
  error_is_object_scenario(is_object, -1, "");
  
  int object_error_contains_key = ensure_json_object_contains_key(j, JSON_SCENARIO_TIMELINE);
  char* object_error_code = get_object_error_code_contains_key_scenario(object_error_contains_key);
  error_object_contains_key_scenario(object_error_code, -1, "", "timeline, zones, plants, links");
  
  json_t* j_timeline = json_object_get(j, JSON_SCENARIO_TIMELINE);
  is_object = ensure_json_is_object(j_timeline);
  error_is_object_scenario(is_object, 0, "timeline");
  
  struct Timeline timeline;
  char* object_error = timeline_from_json(&timeline, j_timeline);
  error_object_has_size_scenario(object_error, 0, "timeline");
  error_object_contains_key_scenario(object_error, 0, "timeline", "future-durations");
  
  scenario_initialize(scenario, &timeline);
  timeline_free(&timeline);
  
  const json_t* j_zones = json_object_get(j, JSON_SCENARIO_ZONES);
  object_error_contains_key = ensure_json_object_contains_key(j, JSON_SCENARIO_ZONES);
  object_error_code = get_object_error_code_contains_key_scenario(object_error_contains_key);
  error_object_contains_key_scenario(object_error_code, -1, "", "timeline, zones, plants, links");
  if (j_zones != NULL)
    scenario_add_zones_from_json(scenario, j_zones);
    
  const json_t* j_links = json_object_get(j, JSON_SCENARIO_LINKS);
  object_error_contains_key = ensure_json_object_contains_key(j, JSON_SCENARIO_LINKS);
  object_error_code = get_object_error_code_contains_key_scenario(object_error_contains_key);
  error_object_contains_key_scenario(object_error_code, -1, "", "timeline, zones, plants, links");
  if (j_links != NULL)
    scenario_add_links_from_json(scenario, j_links);
    
  const json_t* j_plants = json_object_get(j, JSON_SCENARIO_PLANTS);
  object_error_contains_key = ensure_json_object_contains_key(j, JSON_SCENARIO_PLANTS);
  object_error_code = get_object_error_code_contains_key_scenario(object_error_contains_key);
  error_object_contains_key_scenario(object_error_code, -1, "", "timeline, zones, plants, links");
  if (j_plants != NULL)
    scenario_add_plants_from_json(scenario, j_plants);
}

// Destruction
// -----------

void scenario_free(struct Scenario* scenario) {
  for (int p = 0; p < scenario->num_plants; ++p)
    plant_free(scenario->plants + p);
  for (int z = 0; z < scenario->num_zones; ++z)
    zone_free(scenario->zones + z);
  timeline_free(&scenario->timeline);
}

// Modifiers
// ---------

void scenario_add_link(struct Scenario* scenario, const struct Link* link) {
  link_copy(scenario->links + scenario->num_links, link);
  ++scenario->num_links;
}

void scenario_add_plant(struct Scenario* scenario,
                        const struct Plant* plant) {
  plant_copy(scenario->plants + scenario->num_plants, plant);
  ++scenario->num_plants;
}

void scenario_add_zone(struct Scenario* scenario,
                       const struct Zone* zone) {
  zone_copy(scenario->zones + scenario->num_zones, zone);
  ++scenario->num_zones;
}

// Accessors
// ---------

const struct Zone* scenario_zone_by_id(const struct Scenario* scenario,
                                       const char* id) {
  for (int z = 0; z < scenario->num_zones; ++z) {
    error_segmentation_scenario(z+1, scenario->zones[z].id, "id", "zones");
    if (strcmp(scenario->zones[z].id, id) == 0) {
      return scenario->zones + z;
    }
  }
  return NULL;
}

bool scenario_are_equal(const struct Scenario* scenario1,
                        const struct Scenario* scenario2) {
  if (!timeline_are_equal(&scenario1->timeline, &scenario2->timeline))
    return false;
  if (scenario1->num_links != scenario2->num_links)
    return false;
  for (int l = 0; l < scenario1->num_links; ++l)
    if (!link_are_equal(scenario1->links + l, scenario2->links + l))
      return false;
  if (scenario1->num_plants != scenario2->num_plants)
    return false;
  for (int p = 0; p < scenario1->num_plants; ++p)
    if (!plant_are_equal(scenario1->plants + p, scenario2->plants + p))
      return false;
  if (scenario1->num_zones != scenario2->num_zones)
    return false;
  for (int z = 0; z < scenario1->num_zones; ++z)
    if (!zone_are_equal(scenario1->zones + z, scenario2->zones + z))
      return false;
  return true;
}

void scenario_print(const struct Scenario* scenario) {
  printf("A scenario with the following components:\n  ");
  timeline_print(&scenario->timeline);
  for (unsigned int p = 0; p < scenario->num_plants; ++p)
    plant_print(scenario->plants + p);
  for (unsigned int z = 0; z < scenario->num_zones; ++z)
    zone_print(scenario->zones + z);
}

// JSON serialization
// ------------------

json_t* scenario_to_json(const struct Scenario* scenario) {
  json_t* jlinks = json_array();
  for (int l = 0; l < scenario->num_links; ++l)
    json_array_append_new(jlinks, link_to_json(scenario->links + l));
  json_t* jplants = json_array();
  for (int p = 0; p < scenario->num_plants; ++p)
    json_array_append_new(jplants, plant_to_json(scenario->plants + p));
  json_t* jzones = json_array();
  for (int z = 0; z < scenario->num_zones; ++z)
    json_array_append_new(jzones, zone_to_json(scenario->zones + z));
  return json_pack("{s:o,s:o,s:o,s:o}",
                   JSON_SCENARIO_LINKS,
                   jlinks,
                   JSON_SCENARIO_PLANTS,
                   jplants,
                   JSON_SCENARIO_TIMELINE,
                   timeline_to_json(&scenario->timeline),
                   JSON_SCENARIO_ZONES,
                   jzones);
}
