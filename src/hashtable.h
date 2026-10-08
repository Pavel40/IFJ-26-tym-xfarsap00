// IFJ26 compiler
/**
 * @file htab.h
 * @brief Public hashtable header.
 * @author Pavel Farsa (xfarsap00)
 */

// NOTE: This header file has been adapted from the second IJC project's assignment (2026).
// Original author's comment:
// htab.h -- rozhraní knihovny htab (řešení IJC-DU2)
// Licence: žádná (Public domain)

#ifndef HTAB_H
#define HTAB_H

#include <stdbool.h>
#include <string.h>

#define MAX_LOAD_FACTOR 0.6  // https://en.wikipedia.org/wiki/Hash_table#Load_factor

/**
 * @brief Hash table key.
 */
typedef const char* htab_key_t;

/**
 * @brief Hash table value.
 */
typedef void* htab_value_t;

/**
 * @brief Callback function to call when clearing a value stored in the hash table for deallocation.
 */
typedef void (*htab_clear_callback_t)(void*);

/**
 * @brief Hash table key-value pair.
 */
typedef struct htab_pair {
  htab_key_t key;
  htab_value_t value;
  bool deleted;
} htab_pair_t;

/**
 * @brief Open addressed hash table struct.
 * Allows the storage of any dynamically allocated value type, a void pointer is used. A callback for proper
 * deallocation when clearing has to be provided.
 */
typedef struct htab {
  size_t size;      ///< Number of key-value pairs in the hash table.
  size_t arr_size;  ///< Number of buckets (`htab_pair_list_t`) in the hash table.
  htab_clear_callback_t clear_callback;
  htab_pair_t** arr;  ///< Array of buckets
} htab_t;

/**
 * @brief Creates a hash of the provided hash table key string.
 * @param str string to hash
 * @return hash of the `str`
 */
size_t htab_hash_function(htab_key_t str);

/**
 * @brief Allocates and initializes the hash table.
 * @param n number of buckets
 * @param clear_callback callback function to call when clearing a value
 * @return pointer to the allocated hash table, `NULL` on failure
 */
htab_t* htab_init(size_t n, htab_clear_callback_t clear_callback);

/**
 * @brief Resizes and rehashes the hash table.
 * @param t pointer to the hash table
 * @param n new bucket size
 * @return `true` on success, `false` otherwise
 */
bool htab_resize(htab_t* t, size_t n);

/**
 * @brief Returns the number of key-value pairs in the hash table.
 * @param t pointer to the hash table
 * @return number of the key-value pairs
 */
size_t htab_size(const htab_t* t);

/**
 * @brief Returns the number of the hash table's buckets.
 * @param t pointer to the hash table
 * @return number of the buckets
 */
size_t htab_bucket_count(const htab_t* t);

/**
 * @brief Finds a key-value pair in the hash table based on the provided key.
 * @param t pointer to the hash table
 * @param key key of the key-value pair to look up
 * @return key-value pair on success, `NULL` on failure
 */
htab_pair_t* htab_find(const htab_t* t, htab_key_t key);

/**
 * @brief Finds a key-value pair based on the provided key and creates it if it does not exist.
 * @param t pointer to the hash table
 * @param key key of the key-value pair to look up or create
 * @return key-value pair on success, `NULL` on failure
 */
htab_pair_t* htab_lookup_add(htab_t* t, htab_key_t key);

/**
 * @brief Removes the key-value pair specified by the key.
 * @param t pointer to the hash table
 * @param key key of the key-value pair to remove
 * @return `true` on success, `false` otherwise
 */
bool htab_erase(htab_t* t, htab_key_t key);

/**
 * @brief Computes the next index to look at when collisions occur.
 * @param arr_size number of buckets
 * @param index current index where collision occurred
 */
size_t htab_next_index(size_t arr_size, size_t index);

/**
 * @brief Calls a function with each hash table item as its argument.
 * @param t pointer to the hash table
 * @param f function to call for each item
 * @warning `f` must not modify the key or add or remove items, this could disrupt the table traversal or lead to
 * undefined behavior
 */
void htab_for_each(const htab_t* t, void (*f)(htab_pair_t* data));

/**
 * @brief Removes all of the items in the hash table.
 * @param t pointer to the hash table
 */
void htab_clear(htab_t* t);

/**
 * @brief Removes all of the items and deallocates the hash table.
 * @param t pointer to the hash table
 */
void htab_free(htab_t* t);

#endif
