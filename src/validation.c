#include "validation.h"

#include <string.h>

// Validating relations
// ====================

void ensure_zone_identifiers_are_the_same(const char* id1, const char* id2) {
  if (strcmp(id1, id2) != 0) {
    fprintf(stderr, "Different zone identifiers: %s and %s\n", id1, id2);
    exit(1);
  }
}

// Validating JSON
// ===============

// JSON value content
// ------------------

int ensure_json_is_string(const json_t* j) {
  if (!json_is_string(j)) {
    fprintf(stderr, "JSON value is not a string\n");
    return 1;
  }
  return 0;
}

int ensure_json_is_object(const json_t* j) {
  if (!json_is_object(j)) {
    fprintf(stderr, "JSON value is not an object\n");
    return 1;
  }
  return 0;
}

int ensure_json_is_array(const json_t* j) {
  if (!json_is_array(j)) {
    fprintf(stderr, "JSON value is not an array\n");
    return 1;
  }
  return 0;
}

int ensure_json_is_array_of_integers(const json_t* j) {
  int is_array = ensure_json_is_array(j);
  if (is_array == 1) return 1;
  int size = json_array_size(j);
  for (int i = 0; i < size; ++i) {
    if (!json_is_integer(json_array_get(j, i))) {
      fprintf(stderr,
              "The value number %d of JSON array is not an integer\n",
              i+1);
      return 2;
    }
  }
  return 0;
}

int ensure_json_is_array_of_numbers(const json_t* j) {
  int is_array = ensure_json_is_array(j);
  if (is_array == 1) return 1;
  int size = json_array_size(j);
  for (int i = 0; i < size; ++i) {
    if (!json_is_number(json_array_get(j, i))) {
      fprintf(stderr, "The value number %d of JSON array is not a number\n", i+1);
      return 2;
    }
  }
  return 0;
}

// JSON object content
// -------------------

int ensure_json_object_has_size(const json_t* j, int size) {
  int is_object = ensure_json_is_object(j);
  if (is_object == 1) return 1;
  if (json_object_size(j) != size) {
    fprintf(stderr, "Size of JSON object is not %d\n", size);
    return 2;
  }
  return 0;
}

int ensure_json_object_contains_key(const json_t* j, const char* key) {
  int is_object = ensure_json_is_object(j);
  if (is_object == 1) return 1;
  if (json_object_get(j, key) == NULL) {
    fprintf(stderr, "JSON object does not contain the key \"%s\"\n", key);
    return 2;
  }
  return 0;
}

// JSON array content
// ------------------

int ensure_json_array_has_size(const json_t* j, int size) {
  int is_array = ensure_json_is_array(j);
  if (is_array == 1) return 1;
  if (json_array_size(j) != size) {
    fprintf(stderr, "Size of JSON array is not %d\n", size);
    return 2;
  }
  return 0;
}
