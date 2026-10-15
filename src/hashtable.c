// IFJ26 compiler
/**
 * @file hashtable.c
 * @brief Implementation of the hash table.
 * @author Pavel Farsa (xfarsap00)
 */

// NOTE: This has been adapted from Pavel Farsa's second IJC project (2026).

#include "hashtable.h"

#include <stdint.h>
#include <stdlib.h>

#include "error.h"

size_t htab_next_index(size_t arr_size, size_t index) {
  if (arr_size <= 0) error_exit(ERR_INTERNAL, "Invalid array size.");
  if (index >= arr_size) error_exit(ERR_INTERNAL, "Invalid index.");

  return (index + 1) % arr_size;
}

htab_t* htab_init(size_t n, htab_clear_callback_t clear_callback) {
  if (n <= 0) error_exit(ERR_INTERNAL, "Invalid bucket count.");

  // Allocate the hash table.
  htab_t* htab = malloc(sizeof(htab_t));
  if (htab == NULL) return NULL;

  htab_pair_t** arr = calloc(n, sizeof(htab_pair_t*));
  if (arr == NULL) {
    free(htab);
    return NULL;
  }
  htab->arr = arr;

  // Initialize the hash table.
  htab->arr_size = n;
  htab->size = 0;
  htab->clear_callback = clear_callback;

  return htab;
}

bool htab_resize(htab_t* t, size_t n) {
  if (t == NULL) error_exit(ERR_INTERNAL, "Null provided as the table argument.");
  if (n <= 0) error_exit(ERR_INTERNAL, "Invalid size argument.");
  if (n < t->size) error_exit(ERR_INTERNAL, "Bucket count can't be smaller than the number of pairs stored.");

  // Allocate a new array for the buckets.
  htab_pair_t** new_arr = calloc(n, sizeof(htab_pair_t*));
  if (new_arr == NULL) return false;

  // Rehash the existing pairs into the new bucket array.
  for (size_t i = 0; i < t->arr_size; i++) {
    htab_pair_t* curr_item = t->arr[i];
    if (curr_item != NULL && !curr_item->deleted) {
      size_t new_index = (htab_hash_function(curr_item->key) % n);
      htab_pair_t* bucket = new_arr[new_index];

      // Find an empty bucket.
      while (bucket != NULL) {
        new_index = htab_next_index(n, new_index);
        bucket = new_arr[new_index];
      }

      new_arr[new_index] = curr_item;
    } else if (curr_item != NULL && curr_item->deleted) {  // free deleted pairs
      free(curr_item->key);
      t->clear_callback(curr_item->value);
      free(curr_item);
    }
  }

  // Free the old bucket array and set the new one.
  free(t->arr);
  t->arr = new_arr;
  t->arr_size = n;

  return true;
}

size_t htab_hash_function(htab_key_t str) {
  // NOTE: copied from the assignment of the second IJC project (2026)
  // source: <http://www.cse.yorku.ca/~oz/hash.html>, sdbm variant
  uint32_t h = 0;  // 32 bits are necessary
  const unsigned char* p;
  for (p = (const unsigned char*)str; *p != '\0'; p++) h = 65599 * h + *p;
  return h;
}

size_t htab_size(const htab_t* t) {
  if (t == NULL) error_exit(ERR_INTERNAL, "Null provided as the table argument.");
  return t->size;
}

size_t htab_bucket_count(const htab_t* t) {
  if (t == NULL) error_exit(ERR_INTERNAL, "Null provided as the table argument.");
  return t->arr_size;
}

htab_pair_t* htab_find(const htab_t* t, htab_key_t key) {
  if (strlen(key) == 0) error_exit(ERR_INTERNAL, "Empty string key is not allowed.");

  // Calculate the index of the bucket the key-value pair should be in based on the key hash.
  size_t index = (htab_hash_function(key) % t->arr_size);

  htab_pair_t* curr_item = t->arr[index];
  size_t counter = 0;
  while (curr_item != NULL) {
    if (strcmp(curr_item->key, key) == 0) {
      if (curr_item->deleted) return NULL;
      return curr_item;
    }

    index = htab_next_index(t->arr_size, index);

    curr_item = t->arr[index];
    counter++;
    if (counter >= t->arr_size) break;
  }

  return NULL;
}

htab_pair_t* htab_lookup_add(htab_t* t, htab_key_t key) {
  if (strlen(key) == 0) error_exit(ERR_INTERNAL, "Empty string key is not allowed.");

  htab_pair_t* pair = htab_find(t, key);
  if (pair != NULL) return pair;

  // Pair not found, let's add it.

  if (((t->size + 1) / (float)t->arr_size) >= MAX_LOAD_FACTOR) {  // not enough space, let's resize
    bool result = htab_resize(t, t->arr_size * 2);
    if (!result) {
      return NULL;
    }
  }

  // Create key copy.
  char* key_copy = malloc(strlen(key) + 1);
  if (key_copy == NULL) return NULL;
  strcpy(key_copy, key);

  // Find the bucket.
  size_t index = (htab_hash_function(key) % t->arr_size);
  htab_pair_t* bucket = t->arr[index];

  // If the bucket is not empty, find another one that is.
  while (bucket != NULL && !bucket->deleted) {
    index = htab_next_index(t->arr_size, index);
    bucket = t->arr[index];
  }

  // Reusing a deleted bucket, no need to malloc a new one. Have to free the key and the value.
  if (bucket != NULL && bucket->deleted) {
    free(bucket->key);
    t->clear_callback(bucket->value);
  } else {
    // Allocate the bucket.
    bucket = malloc(sizeof(htab_pair_t));
    if (bucket == NULL) {
      free(key_copy);
      return NULL;
    }
  }

  // Initialize the bucket.
  bucket->key = key_copy;
  bucket->value = NULL;
  bucket->deleted = false;
  t->arr[index] = bucket;
  t->size++;

  return bucket;
}

bool htab_erase(htab_t* t, htab_key_t key) {
  if (t == NULL) error_exit(ERR_INTERNAL, "Null provided as the table argument.");
  if (strlen(key) == 0) error_exit(ERR_INTERNAL, "Empty string key is not allowed.");

  htab_pair_t* pair = htab_find(t, key);
  if (pair == NULL) return false;

  pair->deleted = true;
  t->size--;
  return true;
}

void htab_for_each(const htab_t* t, void (*f)(htab_pair_t* data)) {
  if (t == NULL) error_exit(ERR_INTERNAL, "Null provided as the table argument.");

  for (size_t i = 0; i < t->arr_size; i++) {  // traverse through the buckets array
    htab_pair_t* bucket = t->arr[i];

    if (bucket == NULL) continue;
    if (bucket->deleted) continue;

    f(bucket);
  }
}

void htab_clear(htab_t* t) {
  for (size_t i = 0; i < t->arr_size; i++) {
    htab_pair_t* curr_bucket = t->arr[i];
    if (curr_bucket == NULL) continue;

    free(curr_bucket->key);
    t->clear_callback(curr_bucket->value);
    free(curr_bucket);
    t->arr[i] = NULL;
  }
  t->size = 0;
}

void htab_free(htab_t* t) {
  if (t == NULL) error_exit(ERR_INTERNAL, "Null provided as the table argument.");

  htab_clear(t);
  free(t->arr);
  free(t);
}
