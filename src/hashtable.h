// IFJ26 compiler
/**
 * @file htab.h
 * @brief Public hashtable header.
 * @author Pavel Farsa (xfarsap00)
 */

// NOTE: This has been adapted from the second IJC project's assignment (2026).
// Original author's comment:
// htab.h -- rozhraní knihovny htab (řešení IJC-DU2)
// Licence: žádná (Public domain)

#ifndef HTAB_H
#define HTAB_H

#include <stdbool.h>
#include <string.h>

/**
 * @brief Public hash table structure, member definition hidden on purpose.
 */
typedef struct htab htab_t;

/**
 * @brief Hash table key.
 */
typedef const char* htab_key_t;

/**
 * @brief Hash table value.
 */
typedef unsigned htab_value_t;

/**
 * @brief Hash table key-value pair.
 */
typedef struct htab_pair {
  htab_key_t key;
  htab_value_t value;
} htab_pair_t;

/**
 * @brief Creates a hash of the provided hash table key string.
 * @param str string to hash
 * @return hash of the `str`
 */
size_t htab_hash_function(htab_key_t str);

/**
 * @brief Allocates and initializes the hash table
 * @param n number of buckets
 * @return pointer to the allocated hash table, `NULL` on failure
 */
htab_t* htab_init(size_t n);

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