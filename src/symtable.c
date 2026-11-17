// IFJ26 compiler
/**
 * @file symtable.c
 * @brief Implementation of the symbols table.
 * @author Pavel Farsa (xfarsap00)
 */

#include "symtable.h"

#include <stdlib.h>

#include "error.h"

// With load factor 0.6, this allows for 10 symbols before resizing.
// It is a prime number which is good for the chosen hash function.
#define INITIAL_BUCKET_COUNT 17

// Global unique symtable id counter, private to this module.
static unsigned long symtable_id_counter = 0;

static void htab_clear_callback_symtable(void* value) {
  if (value == NULL) return;

  symbol_t* symbol = (symbol_t*)value;
  free(symbol->identifier);

  param_t* curr_param = symbol->params;
  while (curr_param != NULL) {
    param_t* next_param = curr_param->next;
    free(curr_param);
    curr_param = next_param;
  }

  free(symbol);
}

symtable_node_t* symtable_node_init(symtable_node_t* parent) {
  htab_t* table = htab_init(INITIAL_BUCKET_COUNT, htab_clear_callback_symtable);
  if (table == NULL) return NULL;

  symtable_node_t* node = malloc(sizeof(symtable_node_t));
  if (node == NULL) {
    htab_free(table);
    return NULL;
  }
  node->parent = parent;
  node->children = NULL;
  node->next_sibling = NULL;
  node->symtable = table;
  node->id = ++symtable_id_counter;

  // Add the node to the children list of its parent.
  if (parent != NULL) {
    symtable_node_t* last_child = parent->children;
    while (last_child != NULL && last_child->next_sibling != NULL) {
      last_child = last_child->next_sibling;
    }

    if (last_child == NULL)
      parent->children = node;
    else
      last_child->next_sibling = node;
  }

  return node;
}

symbol_t* symbol_find_local(symtable_node_t* node, htab_key_t identifier) {
  if (node == NULL) error_exit(ERR_INTERNAL, "Null provided as the node argument.");
  if (node->symtable == NULL) error_exit(ERR_INTERNAL, "Node symtable field is null.");

  htab_pair_t* pair = htab_find(node->symtable, identifier);

  if (pair == NULL) return NULL;
  return (symbol_t*)(pair->value);
}

symbol_t* symbol_find_traverse_parents(symtable_node_t* node, htab_key_t identifier) {
  if (node == NULL) error_exit(ERR_INTERNAL, "Null provided as the node argument.");
  symtable_node_t* curr_node = node;

  while (curr_node != NULL) {
    if (curr_node->symtable == NULL) error_exit(ERR_INTERNAL, "Node symtable field is null.");
    htab_pair_t* pair = htab_find(curr_node->symtable, identifier);

    if (pair != NULL) return (symbol_t*)(pair->value);

    curr_node = curr_node->parent;
  }

  return NULL;
}

symbol_t* symbol_lookup_add(symtable_node_t* node, htab_key_t identifier) {
  if (node == NULL) error_exit(ERR_INTERNAL, "Null provided as the node argument.");
  if (node->symtable == NULL) error_exit(ERR_INTERNAL, "Node symtable field is null.");

  htab_pair_t* found_pair = htab_find(node->symtable, identifier);

  // The key-value pair was already present.
  if (found_pair != NULL) return (symbol_t*)(found_pair->value);

  // Key-value pair not found, let's create the symbol.

  // Create identifier copy.
  char* identifier_copy = malloc(strlen(identifier) + 1);
  if (identifier_copy == NULL) return NULL;
  strcpy(identifier_copy, identifier);

  // Initialize the symbol.
  symbol_t* symbol = malloc(sizeof(symbol_t));
  if (symbol == NULL) {
    free(identifier_copy);
    return NULL;
  }
  symbol->identifier = identifier_copy;
  symbol->is_function_defined = false;
  symbol->is_mutable = false;
  symbol->kind = KIND_UNKNOWN;
  symbol->type = TYPE_UNKNOWN;
  symbol->params = NULL;
  symbol->symtable_node = node;
  symbol->is_main_function = false;
  symbol->builtin_function = BUILTIN_NONE;
  symbol->list_type.type = TYPE_UNKNOWN;
  symbol->list_type.depth = 1;

  // Create a new key-value pair.
  htab_pair_t* pair = htab_lookup_add(node->symtable, identifier);
  if (pair == NULL) {
    free(identifier_copy);
    free(symbol);
    return NULL;
  }
  pair->value = symbol;

  return symbol;
}

param_t* symbol_add_param(symbol_t* symbol, symbol_type_t type) {
  if (symbol == NULL) error_exit(ERR_INTERNAL, "Null provided as the symbol argument.");

  param_t* new_param = malloc(sizeof(param_t));
  if (new_param == NULL) return NULL;
  new_param->type = type;
  new_param->next = NULL;
  new_param->symbol = NULL;
  new_param->list_type.depth = 1;
  new_param->list_type.type = TYPE_UNKNOWN;

  param_t* last_param = symbol->params;
  while (last_param != NULL && last_param->next != NULL) {
    last_param = last_param->next;
  }

  if (last_param == NULL)
    symbol->params = new_param;
  else
    last_param->next = new_param;

  return new_param;
}

void symtable_tree_free(symtable_node_t* root) {
  if (root == NULL) error_exit(ERR_INTERNAL, "Null provided as the root argument.");

  // Recursively process all children.
  symtable_node_t* curr_child = root->children;
  while (curr_child != NULL) {
    symtable_node_t* next_child = curr_child->next_sibling;
    symtable_tree_free(curr_child);
    curr_child = next_child;
  }

  // All children processed, free the root itself.
  htab_free(root->symtable);
  free(root);
}
