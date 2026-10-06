// IFJ26 compiler
/**
 * @file htab_private.h
 * @brief Header for private structs of the hash table.
 * @author Pavel Farsa (xfarsap00)
 */

// NOTE: This is a modified version of `htab_private.h`
// from Pavel Farsa's second IJC project (2026).

#ifndef HTAB_PRIVATE_H
#define HTAB_PRIVATE_H

#include <stdlib.h>

#include "hashtable.h"

/**
 * @brief List item, contains a key-value pair and a pointer to the next list
 * item.
 */
typedef struct htab_item htab_item_t;

struct htab_item {
  htab_pair_t pair;
  htab_item_t* next;  ///< Pointer to the next list item, `NULL` when this is the last item.
};

/**
 * @brief Linked list of `htab_item_t` items.
 */
typedef htab_item_t* htab_pair_list_t;

/**
 * @brief Private hash table struct.
 */
struct htab {
  size_t size;             ///< Number of key-value pairs in the hash table.
  size_t arr_size;         ///< Number of buckets (`htab_pair_list_t`) in the hash table.
  htab_pair_list_t arr[];  ///< Array of buckets (`htab_pair_list_t`).
};

#endif
