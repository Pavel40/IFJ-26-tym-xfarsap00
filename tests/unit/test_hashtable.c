#include <criterion/criterion.h>
#include <sanitizer/lsan_interface.h>
#include <stdio.h>

#include "error.h"
#include "hashtable.h"

#define SUITE_NAME hashtable

static void htab_clear_callback_unsigned(void* value) { free((unsigned*)value); }

// Initializes and right away destroys the hashtable.
Test(SUITE_NAME, init_destroy) {
  htab_t* t = htab_init(100, htab_clear_callback_unsigned);
  cr_assert_not_null(t);
  cr_assert(t->arr_size == 100, "Bucket size not set.");
  cr_assert(t->size == 0, "Non zero size right after initialization");
  cr_assert(t->clear_callback == htab_clear_callback_unsigned);
  htab_free(t);
}

// Invalid arr size arg for the init function.
Test(SUITE_NAME, init_invalid_arg, .exit_code = ERR_INTERNAL) { htab_init(0, htab_clear_callback_unsigned); }

// Initializes a hashtable of unsigned ints, partially fills it, then destroys it.
Test(SUITE_NAME, init_partial_fill_destroy) {
  htab_t* t = htab_init(10, htab_clear_callback_unsigned);

  int* value1 = malloc(sizeof(int));
  *value1 = 10;
  int* value2 = malloc(sizeof(int));
  *value2 = 20;
  int* value3 = malloc(sizeof(int));
  *value3 = 30;

  htab_pair_t* a = htab_lookup_add(t, "a");
  a->value = value1;
  htab_pair_t* b = htab_lookup_add(t, "b");
  b->value = value2;
  htab_pair_t* c = htab_lookup_add(t, "c");
  c->value = value3;

  cr_assert(*((unsigned*)a->value) == 10);
  cr_assert(*((unsigned*)b->value) == 20);
  cr_assert(*((unsigned*)c->value) == 30);

  htab_free(t);
}

// Completely filled hashtable, automatically resizes.
Test(SUITE_NAME, complete_fill) {
  htab_t* t = htab_init(3, htab_clear_callback_unsigned);

  int* value1 = malloc(sizeof(int));
  *value1 = 10;
  int* value2 = malloc(sizeof(int));
  *value2 = 20;
  int* value3 = malloc(sizeof(int));
  *value3 = 30;

  htab_pair_t* a = htab_lookup_add(t, "a");
  a->value = value1;
  cr_assert(t->arr_size == 3);
  htab_pair_t* b = htab_lookup_add(t, "b");
  b->value = value2;
  cr_assert(t->arr_size == 6);  // resize should have happened
  htab_pair_t* c = htab_lookup_add(t, "c");
  c->value = value3;

  cr_assert(*((unsigned*)a->value) == 10);
  cr_assert(*((unsigned*)b->value) == 20);
  cr_assert(*((unsigned*)c->value) == 30);

  htab_free(t);
}

// Does lookup add twice, second time returns the already added pair.
Test(SUITE_NAME, lookup_add_twice) {
  htab_t* t = htab_init(3, htab_clear_callback_unsigned);
  htab_pair_t* a = htab_lookup_add(t, "a");
  htab_pair_t* a2 = htab_lookup_add(t, "a");

  cr_assert(htab_size(t) == 1);
  cr_assert(a == a2);

  htab_free(t);
}

// Lookup add with an empty string.
Test(SUITE_NAME, lookup_add_empty_string, .exit_code = ERR_INTERNAL) { htab_lookup_add(NULL, ""); }

// Lookup with an empty string.
Test(SUITE_NAME, lookup_empty_string, .exit_code = ERR_INTERNAL) { htab_find(NULL, ""); }

// Erase with an empty string.
Test(SUITE_NAME, erase_empty_string, .exit_code = ERR_INTERNAL) { htab_erase(NULL, ""); }

// Computes next index using n+1.
Test(SUITE_NAME, next_idx) {
  size_t next_idx = htab_next_index(10, 5);
  cr_assert(next_idx == 6);
}

// Provides invalid array size for index computation.
Test(SUITE_NAME, next_idx_invalid_arr_size, .exit_code = ERR_INTERNAL) { htab_next_index(0, 0); }

// Provides invalid index for index computation.
Test(SUITE_NAME, next_idx_invalid_idx, .exit_code = ERR_INTERNAL) { htab_next_index(10, 10); }

// Resizes the hash table.
Test(SUITE_NAME, htab_resize) {
  htab_t* t = htab_init(10, htab_clear_callback_unsigned);
  cr_assert_not_null(t);
  cr_assert(t->arr_size == 10);

  bool result = htab_resize(t, 50);
  cr_assert(result == true);
  cr_assert(t->arr_size == 50);

  htab_free(t);
  t = NULL;

  t = htab_init(10, htab_clear_callback_unsigned);

  int* value1 = malloc(sizeof(int));
  *value1 = 10;
  int* value2 = malloc(sizeof(int));
  *value2 = 20;
  int* value3 = malloc(sizeof(int));
  *value3 = 30;

  htab_pair_t* a = htab_lookup_add(t, "a");
  a->value = value1;
  htab_pair_t* b = htab_lookup_add(t, "b");
  b->value = value2;
  htab_pair_t* c = htab_lookup_add(t, "c");
  c->value = value3;
  htab_pair_t* d = htab_lookup_add(t, "d");
  cr_assert(t->size == 4);

  // Delete one, it should get freed completely during resizing.
  htab_erase(t, "d");
  cr_assert(d->deleted == true);

  result = htab_resize(t, 100);
  cr_assert(result == true);
  cr_assert(t->arr_size == 100);
  cr_assert(t->size == 3);

  htab_pair_t* found = htab_find(t, "a");
  cr_assert(*((unsigned*)found->value) == 10);
  found = htab_find(t, "b");
  cr_assert(*((unsigned*)found->value) == 20);
  found = htab_find(t, "c");
  cr_assert(*((unsigned*)found->value) == 30);
  found = htab_find(t, "d");
  cr_assert(found == NULL);

  htab_free(t);
}

// Provides invalid table to the table resize function.
Test(SUITE_NAME, htab_resize_invalid_table, .exit_code = ERR_INTERNAL) { htab_resize(NULL, 20); }

// Provides invalid size argument to the table resize function.
Test(SUITE_NAME, htab_resize_invalid_size, .exit_code = ERR_INTERNAL) {
  htab_t* t = htab_init(10, htab_clear_callback_unsigned);
  htab_resize(t, 0);
}

// Provides size argument smaller than the table's pair count to the table resize function.
Test(SUITE_NAME, htab_resize_invalid_size_too_small, .exit_code = ERR_INTERNAL) {
  htab_t* t = htab_init(10, htab_clear_callback_unsigned);
  t->size = 6;
  htab_resize(t, 5);
}

// Computes a hash.
Test(SUITE_NAME, htab_hash) {
  size_t hash = 0;
  hash = htab_hash_function("lorem ipsum");
  cr_assert(hash != 0);
}

// Checks the returned amount of pairs in the table by htab_size.
Test(SUITE_NAME, htab_size) {
  htab_t* t = htab_init(10, htab_clear_callback_unsigned);
  cr_assert(htab_size(t) == 0);

  htab_lookup_add(t, "a");
  cr_assert(htab_size(t) == 1);

  htab_free(t);
}

// Provides NULL as arg to htab_size.
Test(SUITE_NAME, htab_size_null_arg, .exit_code = ERR_INTERNAL) { htab_size(NULL); }

// Checks the returned bucket count.
Test(SUITE_NAME, htab_bucket_count) {
  htab_t* t = htab_init(1000, htab_clear_callback_unsigned);
  cr_assert(t->arr_size == htab_bucket_count(t));
  cr_assert(htab_bucket_count(t) == 1000);
  htab_free(t);
}

// Provides NULL as arg to htab_bucket_count.
Test(SUITE_NAME, htab_bucket_count_null_arg, .exit_code = ERR_INTERNAL) { htab_bucket_count(NULL); }

// Sets one key-value pair, tests lookup.
Test(SUITE_NAME, one_pair) {
  htab_t* t = htab_init(10, htab_clear_callback_unsigned);

  htab_pair_t* a = htab_lookup_add(t, "a");
  cr_assert_not_null(a);
  cr_assert_null(a->value);

  unsigned* value = malloc(sizeof(unsigned));
  *value = 5;
  a->value = value;
  cr_assert(*((unsigned*)a->value) == 5);

  htab_pair_t* found = htab_find(t, "a");
  cr_assert(strcmp(found->key, "a") == 0);
  cr_assert(*((unsigned*)found->value) == 5);

  htab_free(t);
}

// Erases a pair, tests lookup.
Test(SUITE_NAME, htab_erase) {
  htab_t* t = htab_init(3, htab_clear_callback_unsigned);

  int* value1 = malloc(sizeof(int));
  *value1 = 10;
  int* value2 = malloc(sizeof(int));
  *value2 = 20;
  int* value3 = malloc(sizeof(int));
  *value3 = 30;

  htab_pair_t* a = htab_lookup_add(t, "a");
  a->value = value1;
  htab_pair_t* b = htab_lookup_add(t, "b");
  b->value = value2;
  htab_pair_t* c = htab_lookup_add(t, "c");
  c->value = value3;

  bool result = htab_erase(t, "b");
  cr_assert(result == true);
  cr_assert(htab_size(t) == 2);

  htab_pair_t* found = htab_find(t, "b");
  cr_assert(found == NULL);

  htab_free(t);
}

// Attempts erasing by an invalid key.
Test(SUITE_NAME, htab_erase_invalid_key) {
  htab_t* t = htab_init(3, htab_clear_callback_unsigned);
  bool result = htab_erase(t, "foo");
  cr_assert(result == false);
  htab_free(t);
}

// Second erase returns false.
Test(SUITE_NAME, htab_erase_twice) {
  htab_t* t = htab_init(3, htab_clear_callback_unsigned);
  htab_lookup_add(t, "foo");
  bool result = htab_erase(t, "foo");
  cr_assert(result == true);
  result = htab_erase(t, "foo");
  cr_assert(result == false);
  htab_free(t);
}

// Provides null arg to the erase function for the table param.
Test(SUITE_NAME, htab_erase_null_arg, .exit_code = ERR_INTERNAL) { htab_erase(NULL, "bar"); }

static void htab_print(htab_pair_t* pair) {
  printf("Key: %s Value: %d\n", pair->key, *(unsigned*)pair->value);

  // This function should only receive a and c pairs, and only once.
  static bool a_received = false;
  static bool c_received = false;
  if (strcmp(pair->key, "a") == 0) {
    if (a_received) cr_assert_fail("Received a pair twice.");
    a_received = true;
  } else if (strcmp(pair->key, "c") == 0) {
    if (c_received) cr_assert_fail("Received a pair twice.");
    c_received = true;
  } else {
    cr_assert_fail("Invalid key provided to the foreach callback.");
  }
};

// Runs a printf for each element.
Test(SUITE_NAME, htab_foreach) {
  htab_t* t = htab_init(3, htab_clear_callback_unsigned);

  int* value1 = malloc(sizeof(int));
  *value1 = 10;
  int* value2 = malloc(sizeof(int));
  *value2 = 20;
  int* value3 = malloc(sizeof(int));
  *value3 = 30;

  htab_pair_t* a = htab_lookup_add(t, "a");
  a->value = value1;
  htab_pair_t* b = htab_lookup_add(t, "b");
  b->value = value2;
  htab_pair_t* c = htab_lookup_add(t, "c");
  c->value = value3;

  htab_erase(t, "b");
  htab_for_each(t, htab_print);

  htab_free(t);
}

// Provides NULL as the table arg to the for each function.
Test(SUITE_NAME, htab_foreach_null_arg, .exit_code = ERR_INTERNAL) { htab_for_each(NULL, htab_print); }

// Fills the table, clears it, checks lookup, adds an item again.
Test(SUITE_NAME, htab_clear_fill) {
  htab_t* t = htab_init(3, htab_clear_callback_unsigned);

  int* value1 = malloc(sizeof(int));
  *value1 = 10;
  int* value2 = malloc(sizeof(int));
  *value2 = 20;
  int* value3 = malloc(sizeof(int));
  *value3 = 30;

  htab_pair_t* a = htab_lookup_add(t, "a");
  a->value = value1;
  htab_pair_t* b = htab_lookup_add(t, "b");
  b->value = value2;
  htab_pair_t* c = htab_lookup_add(t, "c");
  c->value = value3;

  htab_clear(t);

  htab_pair_t* result = htab_find(t, "a");
  cr_assert(result == NULL);
  cr_assert(htab_size(t) == 0);

  int* value4 = malloc(sizeof(int));
  *value4 = 40;
  htab_pair_t* d = htab_lookup_add(t, "d");
  d->value = value4;

  result = htab_lookup_add(t, "d");
  cr_assert(result == d);
  cr_assert(htab_size(t) == 1);

  htab_free(t);
}

static void init_and_destroy_table() {
  htab_t* t = htab_init(10, htab_clear_callback_unsigned);
  cr_assert(t != NULL);

  int* value1 = malloc(sizeof(int));
  cr_assert(value1 != NULL);
  *value1 = 10;
  int* value2 = malloc(sizeof(int));
  cr_assert(value2 != NULL);
  *value2 = 20;
  int* value3 = malloc(sizeof(int));
  cr_assert(value3 != NULL);
  *value3 = 30;

  htab_pair_t* a = htab_lookup_add(t, "a");
  a->value = value1;
  htab_pair_t* b = htab_lookup_add(t, "b");
  b->value = value2;
  htab_pair_t* c = htab_lookup_add(t, "c");
  c->value = value3;

  htab_free(t);
}

// Frees the table.
Test(SUITE_NAME, htab_free_test) {
  init_and_destroy_table();
  // https://clang.llvm.org/docs/LeakSanitizer.html, see "Explicit leak checking"
  cr_assert(__lsan_do_recoverable_leak_check() == 0, "Memory leak found, htab_free doesn't work right.");
}

// Provides null as an arg to the free table function.
Test(SUITE_NAME, htab_free_null_arg, .exit_code = ERR_INTERNAL) { htab_free(NULL); }

// Custom struct as the value type complex test.
typedef struct custom_test_struct {
  int integer;
  bool boolean;
  char* string;  // dynamically allocated
} custom_test_struct_t;

static void htab_clear_callback_custom_struct(void* value) {
  custom_test_struct_t* value_struct = (custom_test_struct_t*)value;
  free(value_struct->string);
  free(value_struct);
}

Test(SUITE_NAME, htab_custom_struct) {
  htab_t* t = htab_init(10, htab_clear_callback_custom_struct);
  cr_assert(t != NULL);
  cr_assert(t->size == 0);
  cr_assert(t->arr_size == 10);
  cr_assert(t->clear_callback == htab_clear_callback_custom_struct);

  custom_test_struct_t* foo = malloc(sizeof(custom_test_struct_t));
  cr_assert(foo != NULL);
  foo->boolean = true;
  foo->integer = 42;

  char* bar = malloc(sizeof(char) * 100);
  cr_assert(bar != NULL);
  strcpy(bar, "Lorem ipsum.");
  foo->string = bar;

  htab_pair_t* pair = htab_lookup_add(t, "foo");
  cr_assert(pair != NULL);
  cr_assert(strcmp(pair->key, "foo") == 0);
  cr_assert(pair->value == NULL);
  pair->value = foo;

  htab_pair_t* found = htab_find(t, "bar");
  cr_assert(found == NULL);
  found = htab_find(t, "foo");
  cr_assert(found == pair);
  cr_assert(((custom_test_struct_t*)found->value)->integer == 42);

  htab_free(t);
}

// Collision of the same index.
Test(SUITE_NAME, htab_collision) {
  htab_t* t = htab_init(10, htab_clear_callback_unsigned);

  // htab_hash_function("a") returns 97
  // htab_hash_function("k") returns 107
  // after mod 10 (bucket count), the index for both is the same

  unsigned* a_val = malloc(sizeof(unsigned));
  *a_val = 10;
  unsigned* k_val = malloc(sizeof(unsigned));
  *k_val = 20;

  htab_pair_t* a = htab_lookup_add(t, "a");
  a->value = a_val;
  htab_pair_t* k = htab_lookup_add(t, "k");
  k->value = k_val;

  htab_pair_t* found_a = htab_find(t, "a");
  cr_assert(strcmp(found_a->key, "a") == 0);
  cr_assert(*(unsigned*)found_a->value == 10);

  htab_pair_t* found_k = htab_find(t, "k");
  cr_assert(strcmp(found_k->key, "k") == 0);
  cr_assert(*(unsigned*)found_k->value == 20);

  // both are findable
  // now let's remove "a" and test whether "k" is still findable

  htab_erase(t, "a");
  found_a = htab_find(t, "a");
  cr_assert(found_a == NULL);
  found_k = htab_find(t, "k");
  cr_assert(strcmp(found_k->key, "k") == 0);
  cr_assert(*(unsigned*)found_k->value == 20);

  htab_free(t);
}

Test(SUITE_NAME, htab_wraparound) {
  // htab_hash_function("c") return 99
  // htab_hash_function("m") return 109
  // after mod 10 (bucket count), the index for both is the same (9)
  // inserting the second key leads to a wraparound, it should get index 0

  htab_t* t = htab_init(10, htab_clear_callback_unsigned);

  htab_lookup_add(t, "c");
  htab_lookup_add(t, "m");

  cr_assert(strcmp(t->arr[9]->key, "c") == 0);
  cr_assert(strcmp(t->arr[0]->key, "m") == 0);

  htab_free(t);
}
