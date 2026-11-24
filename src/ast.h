// IFJ26 compiler
/**
 * @file ast.h
 * @brief Header file for abstract syntax tree
 * @author Dominik Vattai (xvattad00)
 * @author Pavel Farsa (xfarsap00)
 * @details Includes all types of nodes and their attributes. Structure is created using constructors.
 * If constructor fails, it returns NULL and passed subtrees remain owned by the caller, who must free them.
 * Same applies to append functions returning false.
 * Symbols and scopes are not owned by this structure, their memory is managed by symtable.
 */
#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "symtable.h"

/**
 *  Node type enum
 */
typedef enum {
  AST_PROGRAM,  ///< Main root of the tree
  AST_FUNC,
  AST_BLOCK,
  AST_DEF_VAR,  ///< Define variable
  AST_ASSIGN,
  AST_IF,
  AST_WHILE,
  AST_RETURN,
  AST_BIN_OP,      ///< Binary operation
  AST_UNARY_OP,    ///< Unary operation
  AST_LIT,         ///< Literals such as: Int, Double, String, ()
  AST_VAR,         ///< Use of variable
  AST_CALL,        ///< Call of function
  AST_EXPR_STMT,   ///< Expression posing as statement
  AST_CONVERSION,  ///< Implicit conversion Int->Double
  AST_MEMBER,      ///< Member access introduced in VALMEM
  AST_RANGE,       ///< Range of for loop or list
  AST_FOR,
  AST_LIST,
  AST_LIST_INDEX  ///< List member access using an index
} ast_node_type_t;

/**
 *  Operation type enum
 *  @note Unary operations are marked with _U_
 */
typedef enum {
  AST_OP_ADD,
  AST_OP_SUB,
  AST_OP_MUL,
  AST_OP_DIV,
  AST_OP_LT,
  AST_OP_LTE,  ///< Less than or equal to
  AST_OP_GT,
  AST_OP_GTE,  ///< Greater than or equal to
  AST_OP_EQ,
  AST_OP_NEQ,    ///< Not equal
  AST_OP_U_NEG,  ///< Unary minus
  AST_OP_U_NOT,  ///< Logical negation
  AST_OP_AND,
  AST_OP_OR,
  AST_OP_LIST_CONCAT
} ast_operator_t;

/**
 *  Member type enum, usable with dot notation (VALMEM, LISTS)
 */
typedef enum {
  AST_MEMBER_TO_STR,
  AST_MEMBER_TO_INT,
  AST_MEMBER_FLOOR,
  AST_MEMBER_LENGTH,
  AST_MEMBER_HEAD,
  AST_MEMBER_TAIL,
  AST_MEMBER_TO_LIST,
  AST_MEMBER_SLICE,
  AST_MEMBER_DROP,
  AST_MEMBER_TAKE
} ast_member_type_t;

/**
 * Function analysis state enum, used during semantic analysis.
 */
typedef enum { FN_UNVISITED, FN_VISITING, FN_DONE } function_analysis_state_t;

typedef struct ast_node ast_node_t;

/**
 *  Block or program node, items form a linked list via pointer next
 */
typedef struct {
  ast_node_t* first;       ///< First item of the list, NULL if empty
  ast_node_t* last;        ///< Last node pointer, enabling append to be O(1)
  symtable_node_t* scope;  ///< Pointer to symtable
} block_t;

/**
 *  Structure for function node
 */
typedef struct {
  ast_node_t* body;  ///< Must always be a block (single line bodies are to be wrapped by parser)
  symbol_t* symbol;  ///< Pointer to a symbol from symtable
  function_analysis_state_t analysis_state;  ///< State of semantic analysis of this function.
  bool has_explicit_return_type;
} func_t;

/**
 *  Variable definition node
 */
typedef struct {
  ast_node_t* init;  ///< Initializer, never NULL
  symbol_t* symbol;  ///< Variable symbol containing name, type, is_mutable
} def_var_t;

/**
 *  Assignment node
 */
typedef struct {
  ast_node_t* expr;  ///< Value to be assigned
  symbol_t* symbol;  ///< Target variable
} assign_t;

/**
 *  IF Statement node
 */
typedef struct {
  ast_node_t* cond;
  ast_node_t* then_branch;  ///< Needs to be a block, single line bodies are wrapped by parser
  ast_node_t* else_branch;  ///< Can be block, another IF Statement node (else if) or NULL
} if_stmt_t;

/**
 *  WHILE Statement node
 */
typedef struct {
  ast_node_t* cond;
  ast_node_t* body;  ///< Needs to be a block, single line bodies are wrapped by parser
} while_stmt_t;

/**
 *  RETURN Statement node
 */
typedef struct {
  ast_node_t* value;  ///< NULL when simple return command without value is used
} return_stmt_t;

/**
 *  Binary operation node
 */
typedef struct {
  ast_operator_t op;  ///< Operation type defined in enum
  ast_node_t* left_operand;
  ast_node_t* right_operand;
} bin_op_t;

/**
 *  Unary operation node
 */
typedef struct {
  ast_operator_t op;
  ast_node_t* operand;
} unary_op_t;

/**
 *  Union for different types of literal nodes
 */
typedef union {
  long long int_val;
  double double_val;
  char* str_val;  ///< Owned copy of string literal, freed together with node
  bool bool_val;
} lit_t;

/**
 *  Usage of a variable node
 */
typedef struct {
  symbol_t* symbol;
} var_t;

/**
 *  Calling of a function node
 */
typedef struct {
  ast_node_t* first_arg;  ///< NULL if no arguments given, arguments linked by next
  ast_node_t* last_arg;   ///< Used for fast O(1) append
  symbol_t* symbol;
} call_t;

/**
 *  Expression statement node
 *  @note Result is to be discarded unless it is the last statement of function body
 */
typedef struct {
  ast_node_t* expr;
} expr_stmt_t;

/**
 *  Implicit conversion node with target type stored in data_type
 */
typedef struct {
  ast_node_t* operand;  ///< Pointer to operand child node
} conversion_t;

/**
 *  Member access node expr.member (VALMEM, LISTS)
 *
 * AST_MEMBER_TO_LIST:
 * - expr must be AST_RANGE, arguments must be NULL
 * - resulting list items are integers
 * - for both range.toList and List.range(...)
 * - List.range(...) uses include_end==false, step==NULL means step 1
 */
typedef struct {
  ast_node_t* expr;           ///< Expression being accessed
  ast_member_type_t member;   ///< Member as described in ast_member_type_t
  ast_node_t* arguments;      ///< First argument in a linked list of arguments
  ast_node_t* last_argument;  ///< Pointer to the last argument in a linked list of arguments
  size_t argument_count;      ///< Number of arguments in the linked list
} member_t;

/**
 *  Range description of for loop or list
 */
typedef struct {
  ast_node_t* from;  ///< Range start expression
  ast_node_t* to;    ///< Range end expression
  ast_node_t* step;  ///< Step expression, if missing NULL
  bool include_end;  ///< If true, to is included, if not then omitted
} range_t;

/**
 *  For loop node
 */
typedef struct {
  symbol_t* symbol;    ///< Loop control variable
  ast_node_t* source;  ///< Source of values, either AST_RANGE node or a list expression
  ast_node_t* guard;   ///< Multiple guards are combined using binary AST_OP_AND nodes, if none then pointer is NULL
  ast_node_t* body;    ///< Must be a block node, single line bodies are wrapped by parser
  symtable_node_t*
      scope;  ///< Header scope containing the control variable in case control variable is shadowed in the body
} for_stmt_t;

/**
 * List node. Items are stored in a linked list.
 */
typedef struct {
  ast_node_t* first;  ///< First list item in the linked list
  ast_node_t* last;   ///< Last list item in the linked list
  size_t item_count;  ///< Number of items in the linked list
} list_t;

/**
 * List index item access node.
 */
typedef struct {
  ast_node_t* list;
  ast_node_t* index;
} list_index_t;

/**
 *  Generic AST node structure
 */
struct ast_node {
  ast_node_type_t node_type;  ///< Node kind, determines which member of data is valid
  ast_node_t* next;           ///< Next node in a list, NULL if last or not in a list
  symbol_type_t data_type;    ///< data type of result, TYPE_UNKNOWN until later filled in by semantic analysis
  list_type_t list_type;      ///< When data_type is LIST, this is the type of the items and depth of the list

  union {
    block_t program;
    block_t block;
    func_t func;
    def_var_t def;
    assign_t assign;
    if_stmt_t if_stmt;
    while_stmt_t while_stmt;
    return_stmt_t return_stmt;
    bin_op_t bin_op;
    unary_op_t unary_op;
    lit_t lit;
    var_t var;
    call_t call;
    expr_stmt_t expr_stmt;
    conversion_t conversion;
    member_t member;
    range_t range;
    for_stmt_t for_stmt;
    list_t list;
    list_index_t list_index;
  } data;  ///< Only member matching node_type is valid
};

/**
 * @brief Creates Int literal
 * @param value value of the literal, range needs to be checked by parser
 * @return new literal node, or NULL on allocation failure
 */
ast_node_t* ast_lit_int(int32_t value);

/**
 * @brief Creates Double literal
 * @param value value of the literal
 * @return new literal node, or NULL on allocation failure
 */
ast_node_t* ast_lit_dbl(double value);

/**
 * @brief Creates String literal
 * @param str value of the string to be copied
 * @return new literal node, or NULL on allocation failure
 */
ast_node_t* ast_lit_str(const char* str);

/**
 * @brief Creates boolean literal
 * @param value boolean value of the literal
 * @return new literal node, or NULL on allocation failure
 */
ast_node_t* ast_lit_bool(bool value);

/**
 * @brief Creates Unit literal
 * @return new literal node, or NULL on allocation failure
 */
ast_node_t* ast_lit_unit(void);

/**
 * @brief Creates a variable reference node
 * @param symbol pointer to a corresponding symbol in symtable
 * @return new variable node, or NULL on allocation failure
 */
ast_node_t* ast_var(symbol_t* symbol);

/**
 * @brief Creates node with binary operation
 * @param op_type operation label defined in ast_operator_t
 * @param left_opnd left operand
 * @param right_opnd right operand
 * @return new binary operation node, or NULL on allocation failure
 */
ast_node_t* ast_bin_op(ast_operator_t op_type, ast_node_t* left_opnd, ast_node_t* right_opnd);

/**
 * @brief Creates node with unary operation
 * @param op_type operation label defined in ast_operator_t, only AST_OP_U_XXX
 * @param operand operand of the operation
 * @return new unary operation node, or NULL on allocation failure
 */
ast_node_t* ast_unary_op(ast_operator_t op_type, ast_node_t* operand);

/**
 * @brief Creates function call node
 * @param function pointer to a corresponding symbol in symtable
 * @return new function call node, or NULL on allocation failure
 */
ast_node_t* ast_fn_call(symbol_t* function);

/**
 * @brief Appends argument to a list of arguments of existing function call node
 * @param called_function pointer to a function call node
 * @param argument pointer to a node with argument
 * @return true on success, false when any of the parameters is NULL or called_function is not AST_CALL
 */
bool ast_fn_call_add_arg(ast_node_t* called_function, ast_node_t* argument);

/**
 * @brief Creates if statement node
 * @param condition node with statement condition
 * @param then_block block node
 * @param else_block block node, another if node (else if), or NULL when none
 * @return new if statement node, or NULL on allocation failure
 */
ast_node_t* ast_if(ast_node_t* condition, ast_node_t* then_block, ast_node_t* else_block);

/**
 * @brief Creates while loop node
 * @param condition node with loop condition
 * @param body block node
 * @return new while loop node, or NULL on allocation failure
 */
ast_node_t* ast_while(ast_node_t* condition, ast_node_t* body);

/**
 * @brief Creates explicit return statement
 * @param value return value
 * @note  If value == NULL, returns without value
 * @return new return node, or NULL on allocation failure
 */
ast_node_t* ast_return(ast_node_t* value);

/**
 * @brief Inserts conversion node, wraps operand in Int->Double conversion node
 * @param operand address of the pointer to the operand
 * @param last address of last_arg if the operand is a call argument, NULL otherwise
 * @note Conversion takes over the next pointer of operand
 * @return true on successful insertion, or false on failure
 */
bool ast_insert_conversion(ast_node_t** operand, ast_node_t** last);

/**
 * @brief Creates node which wraps expression used as statement
 * @param expression node with expression to be wrapped
 * @return new expression statement node, or NULL on allocation failure
 */
ast_node_t* ast_expr_stmt(ast_node_t* expression);

/**
 * @brief Creates assignment node
 * @param target variable from symtable
 * @param value value node to be assigned to the variable
 * @return new assigment node, or NULL on allocation failure
 */
ast_node_t* ast_assign(symbol_t* target, ast_node_t* value);

/**
 * @brief Creates empty block node
 * @param scope symtable node of the block
 * @return new block node, or NULL on allocation failure
 */
ast_node_t* ast_block(symtable_node_t* scope);

/**
 * @brief Appends statement to a list of statements in block node
 * @param block pointer to a block node
 * @param statement pointer to a statement node
 * @return true on success, false when any of the parameters is NULL or block parameter is not AST_BLOCK
 */
bool ast_block_append_stmt(ast_node_t* block, ast_node_t* statement);

/**
 * @brief Creates variable definition node
 * @param symbol symbol from symtable
 * @param initializer node with initialization value
 * @return new variable definition node, or NULL on allocation failure
 */
ast_node_t* ast_def_var(symbol_t* symbol, ast_node_t* initializer);

/**
 * @brief Creates function definition node
 * @param symbol symbol from symtable
 * @param body node with body of this function
 * @return new function definition node, or NULL on allocation failure
 */
ast_node_t* ast_def_func(symbol_t* symbol, ast_node_t* body);

/**
 * @brief Creates member access node
 * @param expr expression before the dot
 * @param member value from ast_member_type_t
 * @return new member access node, or NULL on allocation failure
 */
ast_node_t* ast_member(ast_node_t* expr, ast_member_type_t member);

/**
 * @brief Appends an argument to a list of arguments in a member node
 * @param member pointer to a member node
 * @param argument pointer to an argument node
 * @return true on success, false when any of the parameters is NULL or the member parameter is not AST_MEMBER
 */
bool ast_member_append_arg(ast_node_t* member, ast_node_t* argument);

/**
 * @brief Creates range node (from to/until to [by step]), used as for loop source
 * @param from start of the range
 * @param to end of the range
 * @param step step expression, NULL if 'by' is missing
 * @param include_end true for 'to' (end included), false for 'until' (end excluded)
 * @return new range node, or NULL on allocation failure
 */
ast_node_t* ast_range(ast_node_t* from, ast_node_t* to, ast_node_t* step, bool include_end);

/**
 * @brief Constructs for cycle node
 * @param symbol
 * @note  Does not free symbols or scopes. NULL is ignored
 */
ast_node_t* ast_for(symbol_t* symbol, ast_node_t* source, ast_node_t* guard, ast_node_t* body, symtable_node_t* scope);

/**
 * @brief Creates program root node
 * @param global_scope pointer to global symtable
 * @return new ast root node, or NULL on allocation failure
 */
ast_node_t* ast_program(symtable_node_t* global_scope);

/**
 * @brief Appends function to a list of function in program(block) node
 * @param program pointer to a program node
 * @param function pointer to a function node
 * @return true on success, false when any of the parameters is NULL or program parameter is not AST_PROGRAM
 */
bool ast_program_append_fn(ast_node_t* program, ast_node_t* function);

/**
 * @brief Constructs a list node
 * @return new list node, NULL on allocation failure
 */
ast_node_t* ast_list(void);

/**
 * @brief Appends a list item to a list node
 * @param list pointer to a list node
 * @param item pointer to an item node
 * @return true on success, false when any of the parameters is NULL or the list parameter is not AST_LIST
 */
bool ast_list_append_item(ast_node_t* list, ast_node_t* item);

/**
 * @brief Constructs a list index item access node
 * @param list pointer to an expression that results in a list
 * @param index index of the item to access
 */
ast_node_t* ast_list_index(ast_node_t* list, ast_node_t* index);

/**
 * @brief Frees abstract syntax tree. Only use with node not connected to any parent
 * @param root_node root node for deletion
 * @note  Does not free symbols or scopes. NULL is ignored
 */
void ast_free(ast_node_t* root_node);

#endif
