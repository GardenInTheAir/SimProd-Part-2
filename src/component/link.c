#include "link.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "validation.h"
#include "zone.h"

// Error messages
// --------------

/**
 * Repports error about a link value not being a string
 *
 * @param error_code    The error code
 * @param key_name      The name of the key checked
 */
void error_is_string_link(int error_code, char* key_name) {
  if (error_code == 1) {
    fprintf(stderr,
      "\t- Cause of the error : One of the values of the key \" %s \" of the attribute \" links \"\n\
      \tis not a string\n", key_name);
    exit(1);
  }
}

// Creation
// --------

void link_initialize(struct Link* link,
                     const char* id,
                     const struct Zone* source,
                     const struct Zone* target) {
  strncpy(link->id, id, ID_MAX_LENGTH);
  link->source = source;
  link->target = target;
}

void link_copy(struct Link* dest, const struct Link* src) {
  link_initialize(dest, src->id, src->source, src->target);
}

char* link_from_json(struct Link* link,
                     const struct Zone* source,
                     const struct Zone* target,
                    json_t* j) {
  int is_object = ensure_json_is_object(j);
  if (is_object == 1) {
    return "not object";
  }
  
  int object_has_size = ensure_json_object_has_size(j, 3);
  if (object_has_size == 1) {
    return "not object";
  } else if (object_has_size == 2) {
    return "object not size";
  }
  
  int contains_key = 0;
  contains_key += ensure_json_object_contains_key(j, JSON_LINK_ID);
  contains_key += ensure_json_object_contains_key(j, JSON_LINK_SOURCE);
  contains_key += ensure_json_object_contains_key(j, JSON_LINK_TARGET);
  if (contains_key != 0) return "object missing keys";
  
  const json_t* j_id = json_object_get(j, JSON_LINK_ID);
  int is_string = ensure_json_is_string(j_id);
  error_is_string_link(is_string, JSON_LINK_ID);
  
  const json_t* j_source = json_object_get(j, JSON_LINK_SOURCE);
  is_string = ensure_json_is_string(j_source);
  error_is_string_link(is_string, JSON_LINK_SOURCE);
  
  
  const json_t* j_target = json_object_get(j, JSON_LINK_TARGET);
  is_string = ensure_json_is_string(j_target);
  error_is_string_link(is_string, JSON_LINK_TARGET);
  
  
  const char* source_id = json_string_value(j_source);
  ensure_zone_identifiers_are_the_same(source_id, source->id);
  const char* target_id = json_string_value(j_target);
  ensure_zone_identifiers_are_the_same(target_id, target->id);

  const char* id = json_string_value(j_id);
  link_initialize(link, id, source, target);
  
  return "";
}

// Destruction
// -----------

void link_free(struct Link* link) {
}

// Accessors
// ---------

bool link_are_equal(const struct Link* link1, const struct Link* link2) {
  if (strcmp(link1->id, link2->id) != 0)
    return false;
  if (!zone_are_equal(link1->source, link2->source))
    return false;
  if (!zone_are_equal(link1->target, link2->target))
    return false;
  return true;
}

void link_print(const struct Link* link) {
  printf("A link with identifier \"%s\"\n", link->id);
  printf("  Source zone: %s\n", link->source->id);
  printf("  Target zone: %s\n", link->target->id);
}

// JSON serialization
// ------------------

json_t* link_to_json(const struct Link* link) {
  return json_pack("{s:s,s:s,s:s}",
                   "id", link->id,
                   "source", link->source->id,
                   "target", link->target->id);
}
