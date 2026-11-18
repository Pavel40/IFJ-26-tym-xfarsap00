// IFJ26 compiler
/**
 * @file stack.h
 * @brief Generic stack structure header.
 * @author Pavel Farsa (xfarsap00)
 */

#ifndef STACK_H
#define STACK_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Stack item type. Void pointer is used to make the stack generic.
 */
typedef struct stack_item stack_item_t;

struct stack_item {
  void* data;
  stack_item_t* next;
};

/**
 * @brief Callback function for freeing a stack item. Cannot be `NULL`. Must accept `NULL`.
 */
typedef void (*stack_item_free_callback_t)(void*);

/**
 * @brief Generic stack struct.
 */
typedef struct {
  stack_item_t* top;                              ///< Item on the top of the stack, added last.
  stack_item_t* bottom;                           ///< Item on the bottom of the stack, added first.
  size_t item_count;                              ///< Number of items in the stack.
  stack_item_free_callback_t item_free_callback;  ///< Callback function called when using `stack_free`.
} stack_t;

/**
 * @brief Initializes a stack.
 * @param item_free_callback callback function to free a stack item
 * @return pointer to a stack on success, `NULL` on failure
 */
stack_t* stack_init(stack_item_free_callback_t item_free_callback);

/**
 * @brief Adds an item to the top of the stack.
 * @param stack pointer to the stack to push the item to
 * @param item pointer to the item to push, cannot be `NULL`
 * @return `true` on success, `false` otherwise
 */
bool stack_push(stack_t* stack, void* item);

/**
 * @brief Removes an item of the top of a stack and returns it.
 * @param stack pointer to the stack to pop the item of
 * @return pointer to the popped item, `NULL` when the stack is empty
 */
void* stack_pop(stack_t* stack);

/**
 * @brief Top item getter.
 * @param stack pointer to the stack to get the top item of
 * @return pointer to the top item of the stack, `NULL` when the stack is empty
 */
void* stack_top(const stack_t* stack);

/**
 * @brief Bottom item getter.
 * @param stack pointer to the stack to get the bottom item of
 * @return pointer to the bottom item of the stack, `NULL` when the stack is empty
 */
void* stack_bottom(const stack_t* stack);

/**
 * @brief Item count getter.
 * @param stack pointer to the stack to get the item count of
 * @return number of items in the stack
 */
size_t stack_item_count(const stack_t* stack);

/**
 * @brief Frees all stack items stored in the stack and then the stack itself.
 * @param stack stack to free
 */
void stack_free(stack_t* stack);

#endif
