// IFJ26 compiler
/**
 * @file stack.c
 * @brief Implementation of the generic stack.
 * @author Pavel Farsa (xfarsap00)
 */

#include "stack.h"

#include <stdlib.h>

#include "error.h"

stack_t* stack_init(stack_item_free_callback_t item_free_callback) {
  if (item_free_callback == NULL) error_exit(ERR_INTERNAL, "Null provided as the callback function argument.");

  stack_t* stack = malloc(sizeof(stack_t));
  if (stack == NULL) return NULL;

  stack->top = NULL;
  stack->bottom = NULL;
  stack->item_count = 0;
  stack->item_free_callback = item_free_callback;

  return stack;
}

bool stack_push(stack_t* stack, void* item) {
  if (stack == NULL) error_exit(ERR_INTERNAL, "Null provided as the stack argument.");
  if (item == NULL) error_exit(ERR_INTERNAL, "Null provided as the item argument.");

  stack_item_t* stack_item = malloc(sizeof(stack_item_t));
  if (stack_item == NULL) return false;

  stack_item->data = item;
  stack_item->next = stack->top;

  stack->item_count++;
  stack->top = stack_item;

  if (stack->bottom == NULL) stack->bottom = stack_item;

  return true;
}

void* stack_pop(stack_t* stack) {
  if (stack == NULL) error_exit(ERR_INTERNAL, "Null provided as the stack argument.");
  if (stack->item_count == 0) return NULL;

  stack_item_t* top_orig = stack->top;
  void* data = top_orig->data;
  stack->top = top_orig->next;
  stack->item_count--;
  free(top_orig);

  if (stack->item_count == 0) stack->bottom = NULL;

  return data;
}

void* stack_top(const stack_t* stack) {
  if (stack == NULL) error_exit(ERR_INTERNAL, "Null provided as the stack argument.");
  if (stack->item_count == 0) return NULL;
  return stack->top->data;
}

void* stack_bottom(const stack_t* stack) {
  if (stack == NULL) error_exit(ERR_INTERNAL, "Null provided as the stack argument.");
  if (stack->item_count == 0) return NULL;
  return stack->bottom->data;
}

size_t stack_item_count(const stack_t* stack) {
  if (stack == NULL) error_exit(ERR_INTERNAL, "Null provided as the stack argument.");
  return stack->item_count;
}

void stack_free(stack_t* stack) {
  if (stack == NULL) error_exit(ERR_INTERNAL, "Null provided as the stack argument.");
  stack_item_t* curr_item = stack->top;

  while (curr_item != NULL) {
    stack_item_t* orig_curr_item = curr_item;
    curr_item = curr_item->next;
    stack->item_free_callback(orig_curr_item->data);
    free(orig_curr_item);
  }

  free(stack);
}
