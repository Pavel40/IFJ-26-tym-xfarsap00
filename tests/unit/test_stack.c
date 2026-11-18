#include <criterion/criterion.h>
#include <sanitizer/lsan_interface.h>
#include <stdlib.h>
#include <string.h>

#include "error.h"
#include "stack.h"

#define SUITE_NAME stack

// Prompt: "Generate criterion tests in tests/unit/test_stack.c. Create a test for each comment describing a test case.
// Use the same test structure and style used in the already present unit test file tests/unit/test_hashtable.c,
// including using simple readable C syntax in the asserts instead of complex criterion macros. Prefer criterion's new
// cr_assert macros."
// Model used: GPT-6.1-Sol medium, Codex agent
// The test case comments were consulted with the same model, it came up with a lot of them.

static int* stack_create_integer(int value) {
  int* item = malloc(sizeof(int));
  cr_assert(item != NULL);
  *item = value;
  return item;
}

static unsigned free_callback_count = 0;

static void stack_count_free_callback(void* item) {
  free_callback_count++;
  free(item);
}

// Initializes and right away destroys the stack.
Test(SUITE_NAME, init_destroy) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  cr_assert(s->top == NULL);
  cr_assert(s->bottom == NULL);
  cr_assert(s->item_count == 0);
  cr_assert(s->item_free_callback == free);
  stack_free(s);
}

// Provides NULL as the callback arg to the init function.
Test(SUITE_NAME, init_null_callback, .exit_code = ERR_INTERNAL) { stack_init(NULL); }

// Pushes one item, checks top, bottom and item count.
Test(SUITE_NAME, push_one_item) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  int* item = stack_create_integer(10);

  bool result = stack_push(s, item);
  cr_assert(result == true);
  cr_assert(stack_top(s) == item);
  cr_assert(stack_bottom(s) == item);
  cr_assert(stack_item_count(s) == 1);

  stack_free(s);
}

// Pushes multiple items, checks top, bottom and item count.
Test(SUITE_NAME, push_multiple_items) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  int* first = stack_create_integer(10);
  int* second = stack_create_integer(20);
  int* third = stack_create_integer(30);

  cr_assert(stack_push(s, first) == true);
  cr_assert(stack_push(s, second) == true);
  cr_assert(stack_push(s, third) == true);
  cr_assert(stack_top(s) == third);
  cr_assert(stack_bottom(s) == first);
  cr_assert(stack_item_count(s) == 3);

  stack_free(s);
}

// Pops all items, checks that they are returned in reverse order.
Test(SUITE_NAME, pop_reverse_order) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  int* first = stack_create_integer(10);
  int* second = stack_create_integer(20);
  int* third = stack_create_integer(30);
  cr_assert(stack_push(s, first) == true);
  cr_assert(stack_push(s, second) == true);
  cr_assert(stack_push(s, third) == true);

  cr_assert(stack_pop(s) == third);
  cr_assert(stack_item_count(s) == 2);
  cr_assert(stack_pop(s) == second);
  cr_assert(stack_item_count(s) == 1);
  cr_assert(stack_pop(s) == first);
  cr_assert(stack_item_count(s) == 0);

  free(third);
  free(second);
  free(first);
  stack_free(s);
}

// Pops an item from an empty stack, returns NULL.
Test(SUITE_NAME, pop_empty_stack) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  cr_assert(stack_pop(s) == NULL);
  cr_assert(stack_item_count(s) == 0);
  stack_free(s);
}

// Gets the top and bottom of an empty stack, both return NULL.
Test(SUITE_NAME, top_bottom_empty_stack) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  cr_assert(stack_top(s) == NULL);
  cr_assert(stack_bottom(s) == NULL);
  stack_free(s);
}

// Gets the top and bottom repeatedly, item count stays the same.
Test(SUITE_NAME, top_bottom_repeated) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  int* first = stack_create_integer(10);
  int* second = stack_create_integer(20);
  cr_assert(stack_push(s, first) == true);
  cr_assert(stack_push(s, second) == true);

  for (int i = 0; i < 5; i++) {
    cr_assert(stack_top(s) == second);
    cr_assert(stack_bottom(s) == first);
    cr_assert(stack_item_count(s) == 2);
  }

  stack_free(s);
}

// Pops the last item, checks that top and bottom are NULL and item count is zero.
Test(SUITE_NAME, pop_last_item) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  int* item = stack_create_integer(10);
  cr_assert(stack_push(s, item) == true);

  cr_assert(stack_pop(s) == item);
  cr_assert(stack_top(s) == NULL);
  cr_assert(stack_bottom(s) == NULL);
  cr_assert(s->top == NULL);
  cr_assert(s->bottom == NULL);
  cr_assert(stack_item_count(s) == 0);

  free(item);
  stack_free(s);
}

// Empties the stack, pushes an item again, checks top and bottom.
Test(SUITE_NAME, push_after_emptying) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  int* first = stack_create_integer(10);
  int* second = stack_create_integer(20);
  cr_assert(stack_push(s, first) == true);
  cr_assert(stack_pop(s) == first);
  free(first);

  cr_assert(stack_push(s, second) == true);
  cr_assert(stack_top(s) == second);
  cr_assert(stack_bottom(s) == second);
  cr_assert(stack_item_count(s) == 1);

  stack_free(s);
}

// Alternates pushing and popping items, checks order and item count.
Test(SUITE_NAME, alternate_push_pop) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  int* first = stack_create_integer(10);
  int* second = stack_create_integer(20);
  int* third = stack_create_integer(30);

  cr_assert(stack_push(s, first) == true);
  cr_assert(stack_item_count(s) == 1);
  cr_assert(stack_push(s, second) == true);
  cr_assert(stack_item_count(s) == 2);
  cr_assert(stack_pop(s) == second);
  cr_assert(stack_item_count(s) == 1);
  cr_assert(stack_top(s) == first);
  cr_assert(stack_push(s, third) == true);
  cr_assert(stack_item_count(s) == 2);
  cr_assert(stack_top(s) == third);
  cr_assert(stack_bottom(s) == first);
  cr_assert(stack_pop(s) == third);
  cr_assert(stack_item_count(s) == 1);
  cr_assert(stack_pop(s) == first);
  cr_assert(stack_item_count(s) == 0);

  free(third);
  free(second);
  free(first);
  stack_free(s);
}

// Pops an item, checks that its data is still valid and the free callback was not called.
Test(SUITE_NAME, pop_preserves_data) {
  free_callback_count = 0;
  stack_t* s = stack_init(stack_count_free_callback);
  cr_assert(s != NULL);
  int* item = stack_create_integer(42);
  cr_assert(stack_push(s, item) == true);

  int* popped = stack_pop(s);
  cr_assert(popped == item);
  cr_assert(*popped == 42);
  cr_assert(free_callback_count == 0);
  stack_free(s);
  cr_assert(*popped == 42);
  cr_assert(free_callback_count == 0);
  free(popped);
}

// Destroys a partially emptied stack, calls the free callback once for each remaining item.
Test(SUITE_NAME, free_partially_emptied_stack) {
  free_callback_count = 0;
  stack_t* s = stack_init(stack_count_free_callback);
  cr_assert(s != NULL);
  int* first = stack_create_integer(10);
  int* second = stack_create_integer(20);
  int* third = stack_create_integer(30);
  cr_assert(stack_push(s, first) == true);
  cr_assert(stack_push(s, second) == true);
  cr_assert(stack_push(s, third) == true);

  cr_assert(stack_pop(s) == third);
  cr_assert(free_callback_count == 0);
  free(third);
  stack_free(s);
  cr_assert(free_callback_count == 2);
}

// Destroys an empty stack, the free callback should not be called.
Test(SUITE_NAME, free_empty_stack) {
  free_callback_count = 0;
  stack_t* s = stack_init(stack_count_free_callback);
  cr_assert(s != NULL);
  stack_free(s);
  cr_assert(free_callback_count == 0);
}

static void init_and_destroy_stack(void) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  for (int i = 0; i < 100; i++) {
    int* item = stack_create_integer(i);
    cr_assert(stack_push(s, item) == true);
  }
  stack_free(s);
}

// Frees a filled stack, checks for memory leaks.
Test(SUITE_NAME, free_filled_stack) {
  init_and_destroy_stack();
  // https://clang.llvm.org/docs/LeakSanitizer.html, see "Explicit leak checking"
  cr_assert(__lsan_do_recoverable_leak_check() == 0, "Memory leak found, stack_free doesn't work right.");
}

// Custom struct with a dynamically allocated string as the item type.
typedef struct custom_test_struct {
  int integer;
  bool boolean;
  char* string;
} custom_test_struct_t;

static void stack_free_callback_custom_struct(void* item) {
  custom_test_struct_t* value = (custom_test_struct_t*)item;
  free(value->string);
  free(value);
}

Test(SUITE_NAME, custom_struct) {
  stack_t* s = stack_init(stack_free_callback_custom_struct);
  cr_assert(s != NULL);
  custom_test_struct_t* item = malloc(sizeof(custom_test_struct_t));
  cr_assert(item != NULL);
  item->integer = 42;
  item->boolean = true;
  item->string = malloc(sizeof("Lorem ipsum."));
  cr_assert(item->string != NULL);
  strcpy(item->string, "Lorem ipsum.");

  cr_assert(stack_push(s, item) == true);
  cr_assert(stack_top(s) == item);
  cr_assert(stack_bottom(s) == item);
  custom_test_struct_t* found = stack_top(s);
  cr_assert(found->integer == 42);
  cr_assert(found->boolean == true);
  cr_assert(strcmp(found->string, "Lorem ipsum.") == 0);

  stack_free(s);
}

// Provides NULL as the stack arg to the push function.
Test(SUITE_NAME, push_null_stack, .exit_code = ERR_INTERNAL) {
  int item = 10;
  stack_push(NULL, &item);
}

// Provides NULL as the item arg to the push function.
Test(SUITE_NAME, push_null_item, .exit_code = ERR_INTERNAL) {
  stack_t* s = stack_init(free);
  cr_assert(s != NULL);
  stack_push(s, NULL);
}

// Provides NULL as the stack arg to the pop function.
Test(SUITE_NAME, pop_null_stack, .exit_code = ERR_INTERNAL) { stack_pop(NULL); }

// Provides NULL as the stack arg to the top function.
Test(SUITE_NAME, top_null_stack, .exit_code = ERR_INTERNAL) { stack_top(NULL); }

// Provides NULL as the stack arg to the bottom function.
Test(SUITE_NAME, bottom_null_stack, .exit_code = ERR_INTERNAL) { stack_bottom(NULL); }

// Provides NULL as the stack arg to the item count function.
Test(SUITE_NAME, item_count_null_stack, .exit_code = ERR_INTERNAL) { stack_item_count(NULL); }

// Provides NULL as the stack arg to the free function.
Test(SUITE_NAME, free_null_stack, .exit_code = ERR_INTERNAL) { stack_free(NULL); }
