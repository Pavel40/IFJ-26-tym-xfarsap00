// IFJ26 compiler
/**
 * @file codegen.h
 * @brief Header for code generator.
 * @author Jindřich Šmíd (xsmidji00)
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>

#include "ast.h"

// =====
// TYPES
// =====

/**
 * @brief Frame types.
 */
typedef enum {
  FRAME_G,  ///< Global frame value.
  FRAME_T,  ///< Temporary frame value.
  FRAME_L   ///< Local frame value.
} frame_t;

/**
 * @brief Internal label types.
 */
typedef enum {
  // Constructs
  LABEL_IF_ELSE,             ///< Label for ELSE branch
  LABEL_IF_END,              ///< Label for end of an IF construct
  LABEL_WHILE_START,         ///< Label for WHILE start
  LABEL_WHILE_END,           ///< Label for WHILE end
  LABEL_FOR_STEP_CHECK,      ///< Label for FOR step and check
  LABEL_FOR_NEG_STEP_CHECK,  ///< Label for negative FOR step
  LABEL_FOR_CHECK_DONE,      ///< Label for completed FOR check
  LABEL_FOR_NEXT,            ///< Label for skiping false iterations in FOR
  LABEL_FOR_END,             ///< Label for FOR end
  // Logical operations
  LABEL_AND_FALSE,  ///< Label for logical AND being false
  LABEL_AND_END,    ///< Label for logical AND end
  LABEL_OR_TRUE,    ///< Label for logical OR being true
  LABEL_OR_END,     ///< Label for logical OR end
  // Built-in functions
  LABEL_READNUM_OK,  ///< Label for built-in function readInt and readDouble
  LABEL_TOSTR_END,   ///< Label for built-in function toStr bool case end
  LABEL_TOSTR_TRUE,  ///< Label for built-in function toStr bool case
  // Member functions
  LABEL_FLOOR_END,  ///< Label for member function floor end
  // Lists
  LABEL_LIST_IDX_ERR,  ///< Label for LISTS reading IDX error
  LABEL_LIST_IDX_OK    ///< Label for LISTS reading IDX ok
} internal_label_t;

// =======
// GENERAL
// =======

/**
 * @brief Entry point for code generation of the program.
 *
 * Generates the entire IFJcode26 program from the provided AST and prints it to `stdout`.
 * Calls other functions that take care of different parts of the code generation.
 * @param root root of the AST for the program to be generated, cannot be NULL
 */
void cg_start(ast_node_t* root);

/**
 * @brief Prints the function code.
 * @param func_node AST_FUNC node of the function
 */
void cg_func(ast_node_t* func_node);

/**
 * @brief Prints all variable definitions of the subtree of the node.
 * @param node node to start finding variables from, can be NULL
 */
void cg_func_defvars(ast_node_t* node);

/**
 * @brief Generates code for entire statement block.
 * @param block_node AST node of the statement block, can be NULL
 */
void cg_block(ast_node_t* block_node);

/**
 * @brief Generates code for a single statement.
 * @param statement_node AST node of the statement, can be NULL
 */
void cg_statement(ast_node_t* statement_node);

// =========================
// STATEMENTS AND CONSTRUCTS
// =========================

/**
 * @brief Generates code for an if statement.
 * @param if_node AST node with an if statement
 */
void cg_if(ast_node_t* if_node);

/**
 * @brief Generates code for while construct.
 * @param while_node AST node with a while construct
 */
void cg_while(ast_node_t* while_node);

/**
 * @brief Generates for loop construct.
 * @param for_node AST node with a for construct
 */
void cg_for(ast_node_t* for_node);

/**
 * @brief Generates guard for FOR loops.
 *
 * @param for_stmt for statement to do the guard in
 * @param for_label_id unique label_id of the guard
 */
void cg_for_guard(for_stmt_t for_stmt, const unsigned long for_label_id);

// ===========
// EXPRESSIONS
// ===========

/**
 * @brief Entry point for expression code generation.
 *
 * The result is left on top of the data stack.
 * @param expr_node AST node of the expression, cannot be NULL
 */
void cg_expression(ast_node_t* expr_node);

/**
 * @brief Generates code for an if statement as an expression.
 *
 * The result is left on top of the data stack.
 * @param if_expr_node AST node with an if expression
 */
void cg_if_expr(ast_node_t* if_expr_node);

/**
 * @brief Generates code for a branch of an if expression.
 *
 * The value of the branch is left on top of the data stack.
 * @param branch_node AST node with a branch
 */
void cg_if_expr_branch(ast_node_t* branch_node);

/**
 * @brief Generates code for function call.
 *
 * The result of the function is left on top of the data stack.
 * @param call_node AST node with a function call
 */
void cg_call(ast_node_t* call_node);

/**
 * @brief Generates code for built-in function call.
 *
 * Arguments must already be on the data stack.
 * The result is left on top of the data stack.
 * @param call_node AST node of the built-in function
 */
void cg_builtin_call(ast_node_t* call_node);

/**
 * @brief Pops function arguments.
 *
 * Reverses the order of the arguments they were pushed onto the stack.
 * @param param current function parameter
 */
void cg_pop_params(param_t* param);

// ==========
// OPERATIONS
// ==========

/**
 * @brief Generates code for a logical operation.
 *
 * The result is left on top of the data stack.
 * @param blop_node AST node of the logical operation
 */
void cg_bin_logic_op(ast_node_t* blop_node);

/**
 * @brief Generates code for a binary operation.
 *
 * The result is left on top of the data stack.
 * @param bop_node AST binary operation node
 */
void cg_bin_op(ast_node_t* bop_node);

/**
 * @brief Generates code for a unary operation.
 *
 * The result is left on top of the data stack.
 * @param uop_node AST unary operation node
 */
void cg_unar_op(ast_node_t* uop_node);

/**
 * @brief Generates code for AND operation.
 *
 * The result is left on the top of the data stack.
 * @param and_node AST node of the AND operation
 */
void cg_and(ast_node_t* and_node);

/**
 * @brief Generates code for OR operation.
 *
 * The result is left on the top of the data stack.
 * @param or_node AST node of the OR operation
 */
void cg_or(ast_node_t* or_node);

// ======================
// MEMBER ACCESS (VALMEM)
// ======================

/**
 * @brief Generates code for VALMEM dot notation function calling.
 *
 * The result is left on top of the data stack.
 * @param member_node AST node of the member
 */
void cg_member(ast_node_t* member_node);

// =====
// LISTS
// =====

/**
 * @brief Generates code for LISTS.
 *
 * Creates an array of size n+1.
 * Index 0 holds the size of the LIST (n). Rest of the indexes are items.
 * The reference to the array is left on top of the data stack.
 * @param list_node AST node of the LIST
 */
void cg_list(ast_node_t* list_node);

/**
 * @brief Generates code for accessing a LIST value.
 *
 * Leaves the value at the top of the data stack.
 * @param list_index_node AST node of the LIST
 */
void cg_list_index(ast_node_t* list_index_node);

/**
 * @brief Generates code for LIST to string conversion.
 *
 * Leaves the string at the top of the data stack.
 */
void cg_list_toStr(void);

/**
 * @brief Generates code for LIST slice.
 *
 * Expects on the data stack (top last): list, from, until.
 * Leaves the newly sliced LIST at the top of the data stack.
 */
void cg_list_slice(void);

/**
 * @brief Generates code for LIST concatenation.
 *
 * Expects on the data stack (top last): left list, right list.
 * Leaves the result at the top of the data stack.
 */
void cg_list_concat(void);

/**
 * @brief Generates code for LIST range.
 *
 * For both `toList` and `List.range`.
 * Expects on the data stack (top last): include_end, from, end, step.
 * Leaves the result at the top of the data stack.
 */
void cg_list_range(void);

/**
 * @brief Generates FOR statement code for LIST source.
 *
 * @param lfor_node AST node with LIST FOR cycle
 */
void cg_list_for(ast_node_t* lfor_node);

// =========
// VARIABLES
// =========

/**
 * @brief Prints variable as `FRAME@name$scope`.
 * @param frame_type frame type of the variable
 * @param var_name variable name, cannot be NULL or empty
 * @param scope unique scope ID of the variable
 */
void cg_var(frame_t frame_type, const char* var_name, unsigned long scope);

// ======
// LABELS
// ======

/**
 * @brief Prints internal label definition.
 * @param internal_label_type type of the internal label
 * @param id unique internal label id
 */
void cg_def_internal_label(internal_label_t internal_label_type, unsigned long id);

/**
 * @brief Decides the type of internal label and prints it.
 * @param internal_label_type type of internal label
 * @param id unique internal label id
 */
void cg_internal_label(internal_label_t internal_label_type, unsigned long id);

// ==================
// CONSTANTS/LITERALS
// ==================

/**
 * @brief Prints constant/literal.
 *
 * Decides what kind of constant is provided.
 * Calls cg_const_* functions based on its decision.
 * @param lit_node AST_LIT node
 */
void cg_lit(ast_node_t* lit_node);

/**
 * @brief Prints boolean constant as `bool@bool_value`.
 * @param value value to be printed
 */
void cg_const_bool(bool value);

/**
 * @brief Prints double constant as `float@double_value`.
 *
 * The formatting is `float@x` instead of `double@x` because IFJ26's double is IFJcode26's float.
 * The value after @ is formatted with printf's `%a`.
 * @param value value to be printed
 */
void cg_const_double(double value);

/**
 * @brief Prints int constant as `int@int_value`.
 * @param value value to be printed
 */
void cg_const_int(long long value);

/**
 * @brief Prints string constant as `string@given_string`.
 *
 * Special conversion is applied for values 0-32, 35 and 92.
 * The target format is `\xyz`, where `xyz` is a decimal code of exactly three digits ranging from 000 to 255.
 * @param string string to be printed, cannot be NULL
 */
void cg_const_string(const char* string);

/**
 * @brief Prints unit constant as `nil@nil`.
 */
void cg_const_unit(void);

// ==================
// BUILT-IN FUNCTIONS
// ==================

/**
 * @brief Generates code for built-in functions for reading numbers.
 *
 * Based on the `read_type` either prints code for readInt or readDouble.
 * Leaves the result at the top of the data stack.
 * @param read_type data type to read
 */
void cg_builtin_readNum(symbol_type_t read_type);

/**
 * @brief Generates code for built-in function toStr.
 *
 * Prints different conversion types based on the provided `conversion_type`.
 * Takes value from the top of the data stack and leaves result there.
 * @param conversion_type data type to convert from
 */
void cg_builtin_toStr(symbol_type_t conversion_type);

/**
 * @brief Generates definition of a built-in subStr function.
 *
 * Arguments are taken from the data stack and the result is left there.
 */
void cg_def_builtin_subStr(void);

/**
 * @brief Generates definition of a built-in ord function.
 *
 * Arguments are taken from the data stack and the result is left there.
 */
void cg_def_builtin_ord(void);

#endif
