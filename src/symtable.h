// IFJ26 compiler
/**
 * @file symtable.h
 * @brief Symbol table header.
 * @author Pavel Farsa (xfarsap00)
 *
 * @details Hash table is used. To represent scopes, a tree of symtables should be used instead of a single
 * table, use `symtable_node_t`. The root node in the tree is the top-level global symtable (functions only). Each
 * block then gets its own symtable as a child node. Top-level functions set their parent to the root node, blocks in
 * these functions set their parent to the functions, etc.
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "hashtable.h"

/**
 * Symbol table struct pointer.
 */
typedef htab_t* symtable_t;

/**
 * Symbol table tree node.
 */
typedef struct symtable_node symtable_node_t;

struct symtable_node {
  symtable_node_t* parent;        ///< parent symbol table node in the tree, `NULL` when this is the root node
  symtable_node_t* children;      ///< children symbol table nodes linked list, `NULL` when this is a leaf
  symtable_node_t* next_sibling;  ///< if this is a child node, this ia pointer to the next sibling, `NULL` when this is
                                  // the last child
  symtable_t symtable;            ///< symbol table pointer
  unsigned long id;               ///< unique symtable identifier
};

/**
 * @brief Symbol type enum.
 */
typedef enum { TYPE_UNKNOWN, INT, DOUBLE, STRING, UNIT, ANY, BOOL, LIST } symbol_type_t;

/**
 * @brief Symbol kind enum.
 */
typedef enum { KIND_UNKNOWN, VARIABLE, FUNCTION } symbol_kind_t;

/**
 * @brief Built-in function enum.
 */
typedef enum {
  BUILTIN_NONE,
  BUILTIN_PRINT,
  BUILTIN_READLINE,
  BUILTIN_READINT,
  BUILTIN_READDOUBLE,
  BUILTIN_READBOOLEAN,
  BUILTIN_TOSTR,
  BUILTIN_TOINT,
  BUILTIN_STRLENGTH,
  BUILTIN_SUBSTR,
  BUILTIN_ORD,
  BUILTIN_CHR
} builtin_function_t;

/**
 * @brief Function parameter linked list item. Can be the first item of the list.
 */
typedef struct param param_t;

/**
 * @brief List type structure.
 */
typedef struct {
  symbol_type_t type;  ///< type of the elements in the deepest list, can not be LIST
  unsigned depth;      ///< depth/dimension of the list, at least 1
} list_type_t;

/**
 * @brief Symbol structure.
 */
typedef struct symbol symbol_t;

struct param {
  symbol_type_t type;     ///< type of the parameter
  list_type_t list_type;  ///< type of the elements and depth of the list, if the param is of type LIST
  param_t* next;          ///< next param in the linked list, `NULL` when this is the last param
  symbol_t* symbol;       ///< param symbol pointer, `NULL` at first, parser fills it
};

struct symbol {
  htab_key_t identifier;                ///< symbol key copy
  symbol_kind_t kind;                   ///< whether the symbol is a var or a function
  bool is_function_defined;             ///< whether the function is defined if the symbol is a function
  bool is_mutable;                      ///< whether the variable is mutable
  symbol_type_t type;                   ///< the type of the variable or the return type of the function
  param_t* params;                      ///< linked list of params of the function if the symbol is a function
  symtable_node_t* symtable_node;       ///< the table containing this symbol
  bool is_main_function;                ///< whether this is the main function
  builtin_function_t builtin_function;  ///< which built-in function this is, `BUILTIN_NONE` when it is not
  list_type_t list_type;  ///< type of the elements and depth of the list, if the symbol is of type/return type LIST
};

/**
 * @brief Initializes a symtable node. Adds the node to the children node list of the parent.
 * @param parent parent node, `NULL` if this is a root node
 * @return symtable node pointer on success, `NULL` otherwise
 */
symtable_node_t* symtable_node_init(symtable_node_t* parent);

/**
 * @brief Finds a symbol in a symtable node locally (no parent traversal).
 * @param node symtable node to find the symbol in
 * @param identifier symbol key
 * @return symbol pointer on success, `NULL` otherwise
 */
symbol_t* symbol_find_local(symtable_node_t* node, htab_key_t identifier);

/**
 * @brief Finds a symbol in a symtable node and its parents.
 * @param node symtable node to start the search in
 * @param identifier symbol key
 * @return symbol pointer on success, `NULL` otherwise
 */
symbol_t* symbol_find_traverse_parents(symtable_node_t* node, htab_key_t identifier);

/**
 * @brief Declares a symbol in the current node if it does not exist yet, returns an existing symbol if it exists.
 * Call `symbol_find_local` first to check whether the symbol already exists.
 * @param node symtable node to lookup add the symbol to
 * @param identifier key of the symbol
 * @return symbol pointer on success, `NULL` on failure
 */
symbol_t* symbol_lookup_add(symtable_node_t* node, htab_key_t identifier);

/**
 * @brief Appends a paramater to a symbol's param list.
 * @param symbol symbol to append the param to, has to be a function
 * @param type type of the parameter
 * @return pointer to the added parameter on success, `NULL` otherwise
 */
param_t* symbol_add_param(symbol_t* symbol, symbol_type_t type);

/**
 * Frees the symtable tree. Frees all descendant scopes. Only use with the root node.
 * @param root root symtable node
 */
void symtable_tree_free(symtable_node_t* root);

#endif
