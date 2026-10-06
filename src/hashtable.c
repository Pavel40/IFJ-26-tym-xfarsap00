// IFJ26 compiler
/**
 * @file htab.c
 * @brief Implementation of the hash table.
 * @author Pavel Farsa (xfarsap00)
 */

// NOTE: This has been adapted from Pavel Farsa's second IJC project (2026).

#include <stdint.h>

#include "hashtable_private.h"

htab_t* htab_init(size_t n) {
  // The array 'arr' contains 'n' linked lists (buckets) of type 'hab_pair_list_t'.
  htab_t* htab = malloc(sizeof(htab_t) + sizeof(htab_pair_list_t) * n);
  if (htab == NULL) return NULL;

  // Initialize the hash table.
  htab->arr_size = n;
  htab->size = 0;
  for (size_t i = 0; i < n; i++) {
    htab->arr[i] = NULL;
  }

  return htab;
}

size_t htab_hash_function(const char* str) {
  // NOTE: copied from the assignment of the second IJC project (2026)
  // source: <http://www.cse.yorku.ca/~oz/hash.html>, sdbm variant
  uint32_t h = 0;  // 32 bits are necessary
  const unsigned char* p;
  for (p = (const unsigned char*)str; *p != '\0'; p++) h = 65599 * h + *p;
  return h;
}

size_t htab_size(const htab_t* t) { return t->size; }

size_t htab_bucket_count(const htab_t* t) { return t->arr_size; }

htab_pair_t* htab_find(const htab_t* t, htab_key_t key) {
  // Calculate the index of the bucket the key-value pair should be in based on the key hash.
  size_t index = (htab_hash_function(key) % t->arr_size);
  htab_pair_list_t list = t->arr[index];

  // Traverse the bucket until the key-value pair is found or the end of the list is reached.
  htab_item_t* curr_item = list;
  while (curr_item != NULL) {
    if (strcmp(curr_item->pair.key, key) == 0) {
      return &curr_item->pair;
    }

    curr_item = curr_item->next;
  }

  return NULL;
}

htab_pair_t* htab_lookup_add(htab_t* t, htab_key_t key) {
  htab_pair_t* pair = htab_find(t, key);
  if (pair != NULL) return pair;

  // Pair not found, let's add it.

  // Create key copy.
  char* key_copy = malloc(strlen(key) + 1);
  strcpy(key_copy, key);

  size_t index = (htab_hash_function(key) % t->arr_size);
  htab_pair_list_t list = t->arr[index];
  if (list == NULL) {  // if there are no list items yet, create the first one
    list = malloc(sizeof(htab_item_t));
    if (list == NULL) return NULL;

    list->pair.key = key_copy;
    list->pair.value = 0;
    list->next = NULL;
    t->arr[index] = list;
    t->size++;
    return &list->pair;
  }

  htab_item_t* last_item = list;

  while (last_item->next != NULL) {  // traverse through the list and find the last item
    last_item = last_item->next;
  }

  // Create the new item.
  htab_item_t* next_item = malloc(sizeof(htab_item_t));
  if (next_item == NULL) return NULL;

  next_item->pair.key = key_copy;
  next_item->pair.value = 0;
  next_item->next = NULL;
  last_item->next = next_item;
  t->size++;

  return &next_item->pair;
}

bool htab_erase(htab_t* t, htab_key_t key) {
  // Compute the bucket's index.
  size_t index = (htab_hash_function(key) % t->arr_size);
  htab_pair_list_t list = t->arr[index];

  htab_item_t* curr_item = list;
  htab_item_t* last_item = NULL;
  htab_item_t* next_item = NULL;

  // Find the item in the bucket.
  while (curr_item != NULL) {
    if (strcmp(curr_item->pair.key, key) == 0) {
      next_item = curr_item->next;
      break;
    }

    last_item = curr_item;
    curr_item = curr_item->next;
  }
  if (curr_item == NULL) return false;

  // Deallocate the item and reconnect the linked list.
  free((char*)curr_item->pair.key);
  free(curr_item);
  if (last_item != NULL) {
    last_item->next = next_item;
  }
  // TODO: there may be an issue when removing the first item, investigate
  t->size--;

  return true;
}

void htab_for_each(const htab_t* t, void (*f)(htab_pair_t* data)) {
  for (size_t i = 0; i < t->arr_size; i++) {  // traverse through the buckets array
    htab_pair_list_t list = t->arr[i];

    htab_item_t* curr_item = list;
    while (curr_item != NULL) {                  // traverse through the items in the current bucket
      htab_item_t* next_item = curr_item->next;  // backup in case 'f' changes 'curr_item->next'
      f(&curr_item->pair);
      curr_item = next_item;
    }
  }
}

void htab_clear(htab_t* t) {
  for (size_t i = 0; i < t->arr_size; i++) {  // traverse through the buckets array
    htab_pair_list_t list = t->arr[i];

    htab_item_t* curr_item = list;
    while (curr_item != NULL) {  // traverse through each item in the current bucket and deallocate it
      htab_item_t* next_item = curr_item->next;
      free((char*)curr_item->pair.key);
      free(curr_item);
      curr_item = next_item;
    }

    t->arr[i] = NULL;
  }

  t->size = 0;
}

void htab_free(htab_t* t) {
  htab_clear(t);
  free(t);
}
