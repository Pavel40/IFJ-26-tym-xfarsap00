// IFJ26 compiler
/**
 * @file semantic.c
 * @brief Implementation of the semantic analyzer.
 * @author Pavel Farsa (xfarsap00)
 */

#include "semantic.h"

#include <stdbool.h>

#include "error.h"

// Private global variables for convenience
static ast_node_t* ast_root;
static func_t* curr_func;

// Static helper functions predefinition
static void analyze_block(ast_node_t* block_node);
static void analyze_statement(ast_node_t* statement_node);
static void analyze_function(ast_node_t* function_node);
static symbol_type_t analyze_expression(ast_node_t* expression_node);
static void analyze_range(ast_node_t* range_node, bool reject_step_zero);
static symbol_type_t analyze_list(ast_node_t* list_node, list_type_t* expected_list_type);

void semantic_analyze(ast_node_t* root) {
  ast_root = root;

  // There has to be exactly one main function.
  unsigned main_count = 0;

  ast_node_t* curr_node = ast_root->data.program.first;
  ast_node_t* main_function;
  while (curr_node != NULL) {
    // If type is not known, the function does not have explicit return type.
    curr_node->data.func.has_explicit_return_type = curr_node->data.func.symbol->type != TYPE_UNKNOWN;

    if (curr_node->data.func.symbol->is_main_function) {
      main_count++;

      // Main has to have zero parameters.
      if (curr_node->data.func.symbol->params != NULL) {
        error_exit(ERR_SEM_FN_ARG, "Main function has parameters.");
      }

      // The only allowed explicit return type of main is unit.
      if (curr_node->data.func.symbol->type != UNIT && curr_node->data.func.symbol->type != TYPE_UNKNOWN) {
        error_exit(ERR_SEM_TYPE, "Invalid explicit main function type.");
      }

      main_function = curr_node;
    }

    curr_node = curr_node->next;
  }

  if (main_count == 0) error_exit(ERR_SEM_NDEF, "Missing main function.");
  if (main_count != 1) error_exit(ERR_SEM_REDEF, "Main function defined more than once.");

  // Check implicit main function return type, it has to be UNIT.
  analyze_function(main_function);
  if (main_function->data.func.symbol->type != UNIT) {
    error_exit(ERR_SEM_TYPE, "Invalid implicit main function type.");
  }

  // Analyze all function bodies.
  ast_node_t* curr_function = ast_root->data.program.first;
  while (curr_function != NULL) {
    analyze_function(curr_function);
    curr_function = curr_function->next;
  }

  ast_root = NULL;
  curr_func = NULL;
}

// Checks whether the block body can finish without executing a return.
static bool block_can_fall_through(const ast_node_t* block_node);

static bool statement_can_fall_through(const ast_node_t* stmt) {
  switch (stmt->node_type) {
    case AST_RETURN:
      return false;
    case AST_BLOCK:
      return block_can_fall_through(stmt);
    case AST_IF:
      return statement_can_fall_through(stmt->data.if_stmt.then_branch) || stmt->data.if_stmt.else_branch == NULL ||
             statement_can_fall_through(stmt->data.if_stmt.else_branch);
    default:
      return true;
  }
}

static bool block_can_fall_through(const ast_node_t* block_node) {
  for (ast_node_t* stmt = block_node->data.block.first; stmt != NULL; stmt = stmt->next) {
    if (!statement_can_fall_through(stmt)) return false;
  }
  return true;
}

// Checks whether a block/statement ends with a statement of type Unit
static bool has_unit_result(ast_node_t* node) {
  switch (node->node_type) {
    case AST_BLOCK:
      return has_unit_result(node->data.block.last);
    case AST_IF:
      return has_unit_result(node->data.if_stmt.then_branch) &&
             (node->data.if_stmt.else_branch != NULL ? has_unit_result(node->data.if_stmt.else_branch)
                                                     : true);  // else branch is optional
    case AST_EXPR_STMT:
      return node->data.expr_stmt.expr->data_type == UNIT;
    case AST_DEF_VAR:
    case AST_ASSIGN:
    case AST_WHILE:
    case AST_FOR:
      return true;
    default:
      return false;
  }
}

static void analyze_function(ast_node_t* function_node) {
  if (function_node->data.func.analysis_state == FN_DONE) return;
  if (function_node->data.func.analysis_state == FN_VISITING) {
    // visiting twice means `def f() = f()` is being processed
    error_exit(ERR_SEM_TYPE, "Recursive function with no explicit type.");
  }

  function_node->data.func.analysis_state = FN_VISITING;
  // Restore the caller's context after analyzing a forward call.
  func_t* previous_func = curr_func;
  curr_func = &function_node->data.func;
  analyze_block(curr_func->body);
  curr_func = previous_func;

  if (!block_can_fall_through(function_node->data.func.body)) {
    // All paths return before the end of the function.
    function_node->data.func.analysis_state = FN_DONE;
    return;
  }

  // Check last statement's return type
  ast_node_t* last_stmt = function_node->data.func.body->data.block.last;
  symbol_t* fn_symbol = function_node->data.func.symbol;

  if (function_node->data.func.has_explicit_return_type) {
    if (fn_symbol->type != UNIT && last_stmt->node_type == AST_EXPR_STMT) {
      ast_node_t* expr = last_stmt->data.expr_stmt.expr;
      symbol_type_t expected = fn_symbol->type;
      symbol_type_t actual = expr->data_type;

      if (actual == INT && expected == DOUBLE) {  // convert last statement to double
        if (!ast_insert_conversion(&last_stmt->data.expr_stmt.expr, NULL))
          error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");
      } else if (actual != expected || (actual == LIST && (expr->list_type.type != fn_symbol->list_type.type ||
                                                           expr->list_type.depth != fn_symbol->list_type.depth))) {
        error_exit(ERR_SEM_TYPE, "Incompatible implicit return type.");
      }
    }
    // Var def, assign, loop are of type Unit
    if (last_stmt->node_type == AST_DEF_VAR || last_stmt->node_type == AST_ASSIGN ||
        last_stmt->node_type == AST_WHILE || last_stmt->node_type == AST_FOR) {
      if (fn_symbol->type != UNIT) error_exit(ERR_SEM_TYPE, "Incompatible implicit return type.");
    }
  } else {
    // If the last statement is an expression, it has the return type of the function.
    if (last_stmt->node_type == AST_EXPR_STMT) {
      function_node->data_type = last_stmt->data.expr_stmt.expr->data_type;
      function_node->data.func.symbol->type = function_node->data_type;
      if (last_stmt->data.expr_stmt.expr->data_type == LIST) {
        function_node->list_type = last_stmt->data.expr_stmt.expr->list_type;
        function_node->data.func.symbol->list_type = function_node->list_type;
      }
    }
    // Var def, assign, loop are of type Unit.
    if (last_stmt->node_type == AST_DEF_VAR || last_stmt->node_type == AST_ASSIGN ||
        last_stmt->node_type == AST_WHILE || last_stmt->node_type == AST_FOR) {
      function_node->data_type = UNIT;
      function_node->data.func.symbol->type = UNIT;
    }
  }

  // Check last statement IF.
  if (last_stmt->node_type == AST_IF) {
    // If at the end of a function that returns Unit explicitly is allowed.
    if (function_node->data.func.has_explicit_return_type && fn_symbol->type == UNIT) {
      function_node->data.func.analysis_state = FN_DONE;
      return;
    }

    // Other explicit return types don't allow if as the last statement.
    if (function_node->data.func.has_explicit_return_type) {
      error_exit(ERR_SEM_TYPE, "If as the last statement of a function that is not of explicit type Unit.");
    }

    if (has_unit_result(last_stmt)) {
      function_node->data_type = UNIT;
      function_node->data.func.symbol->type = UNIT;
    } else {
      error_exit(ERR_SEM_TYPE,
                 "If without a Unit result as the last statement of a function without an explicit type.");
    }
  }

  function_node->data.func.analysis_state = FN_DONE;
}

static void analyze_block(ast_node_t* block_node) {
  ast_node_t* curr_statement = block_node->data.block.first;
  while (curr_statement != NULL) {
    analyze_statement(curr_statement);
    curr_statement = curr_statement->next;
  }
}

static void analyze_statement(ast_node_t* statement_node) {
  switch (statement_node->node_type) {
    case AST_DEF_VAR: {
      symbol_type_t type;
      // analyze List literal type
      if (statement_node->data.def.symbol->type == LIST && statement_node->data.def.init->node_type == AST_LIST)
        type = analyze_list(statement_node->data.def.init, &(statement_node->data.def.symbol->list_type));
      else
        type = analyze_expression(statement_node->data.def.init);

      if (statement_node->data.def.symbol->type == TYPE_UNKNOWN) {
        statement_node->data.def.symbol->type = type;
        statement_node->data.def.symbol->list_type = statement_node->data.def.init->list_type;
      } else if (statement_node->data.def.symbol->type != type) {
        // INT and DOUBLE is allowed
        if ((type == INT && statement_node->data.def.symbol->type == DOUBLE)) {
          if (!ast_insert_conversion(&(statement_node->data.def.init), NULL))
            error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");
        } else {
          error_exit(ERR_SEM_TYPE, "Var type incompatible with assigned expression.");
        }
      }

      // List type check
      if (type == LIST) {
        list_type_t target_list_type = statement_node->data.def.symbol->list_type;
        list_type_t expr_list_type = statement_node->data.def.init->list_type;
        if (target_list_type.depth != expr_list_type.depth || target_list_type.type != expr_list_type.type)
          error_exit(ERR_SEM_TYPE, "Var type incompatible with assigned expression.");
      }

      break;
    }
    case AST_ASSIGN: {
      if (!statement_node->data.assign.symbol->is_mutable)
        error_exit(ERR_SEM_WRITE, "Assignment to an immutable variable.");

      symbol_type_t expr_type;
      if (statement_node->data.assign.symbol->type == LIST && statement_node->data.assign.expr->node_type == AST_LIST) {
        expr_type = analyze_list(statement_node->data.assign.expr, &(statement_node->data.assign.symbol->list_type));
      } else {
        expr_type = analyze_expression(statement_node->data.assign.expr);
      }

      // List type check
      if (expr_type == statement_node->data.assign.symbol->type && expr_type == LIST) {
        list_type_t target_list_type = statement_node->data.assign.symbol->list_type;
        list_type_t expr_list_type = statement_node->data.assign.expr->list_type;
        if (target_list_type.depth != expr_list_type.depth || target_list_type.type != expr_list_type.type)
          error_exit(ERR_SEM_TYPE, "Var type incompatible with assigned expression.");
      }

      if (expr_type != statement_node->data.assign.symbol->type) {
        // INT and DOUBLE is allowed
        if ((expr_type == INT && statement_node->data.assign.symbol->type == DOUBLE)) {
          if (!ast_insert_conversion(&(statement_node->data.assign.expr), NULL))
            error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");
        } else {
          error_exit(ERR_SEM_TYPE, "Var type incompatible with assigned expression.");
        }
      }

      break;
    }
    case AST_IF: {
      if (analyze_expression(statement_node->data.if_stmt.cond) != BOOL)
        error_exit(ERR_SEM_TYPE, "If condition must be bool.");

      analyze_block(statement_node->data.if_stmt.then_branch);
      if (statement_node->data.if_stmt.else_branch != NULL) {  // optional else
        if (statement_node->data.if_stmt.else_branch->node_type == AST_BLOCK)
          analyze_block(statement_node->data.if_stmt.else_branch);
        else if (statement_node->data.if_stmt.else_branch->node_type == AST_IF)  // can be else if
          analyze_statement(statement_node->data.if_stmt.else_branch);
      }

      break;
    }
    case AST_WHILE: {
      if (analyze_expression(statement_node->data.while_stmt.cond) != BOOL)
        error_exit(ERR_SEM_TYPE, "While condition must be bool.");

      analyze_block(statement_node->data.while_stmt.body);
      break;
    }
    case AST_FOR: {
      if (statement_node->data.for_stmt.source->node_type == AST_RANGE) {  // Range, is of type INT
        analyze_range(statement_node->data.for_stmt.source, true);
        statement_node->data.for_stmt.symbol->type = INT;
      } else {  // LIST
        if (analyze_expression(statement_node->data.for_stmt.source) != LIST)
          error_exit(ERR_SEM_TYPE, "Invalid for source.");

        if (statement_node->data.for_stmt.source->list_type.depth > 1) {  // List[List[Int]] -> LIST
          statement_node->data.for_stmt.symbol->type = LIST;
          statement_node->data.for_stmt.symbol->list_type.type = statement_node->data.for_stmt.source->list_type.type;
          statement_node->data.for_stmt.symbol->list_type.depth =
              statement_node->data.for_stmt.source->list_type.depth - 1;
        } else {  // List[Int] -> INT
          statement_node->data.for_stmt.symbol->type = statement_node->data.for_stmt.source->list_type.type;
        }
      }

      if (statement_node->data.for_stmt.guard != NULL &&
          analyze_expression(statement_node->data.for_stmt.guard) != BOOL)
        error_exit(ERR_SEM_TYPE, "For guard must be bool.");

      analyze_block(statement_node->data.for_stmt.body);
      break;
    }
    case AST_RETURN: {
      // Explicit return type is required when return or recursion is used.
      if (!curr_func->has_explicit_return_type) error_exit(ERR_SEM_TYPE, "Return with no explicit return type.");

      // If the return type is not unit, return has to return the correct type.
      if (statement_node->data.return_stmt.value == NULL && curr_func->symbol->type != UNIT)
        error_exit(ERR_SEM_TYPE, "Invalid return statement.");

      if (statement_node->data.return_stmt.value == NULL) break;
      symbol_type_t return_type;

      if (statement_node->data.return_stmt.value->node_type == AST_LIST && curr_func->symbol->type == LIST) {
        return_type = analyze_list(statement_node->data.return_stmt.value, &(curr_func->symbol->list_type));
      } else
        return_type = analyze_expression(statement_node->data.return_stmt.value);

      if (curr_func->symbol->type == UNIT) break;  // if the return type is UNIT, any return type is allowed

      // List type check
      if (return_type == curr_func->symbol->type && return_type == LIST) {
        list_type_t return_list_type = statement_node->data.return_stmt.value->list_type;
        if (curr_func->symbol->list_type.depth != return_list_type.depth ||
            curr_func->symbol->list_type.type != return_list_type.type)
          error_exit(ERR_SEM_TYPE, "Incompatible return type.");
      }

      if (return_type != curr_func->symbol->type) {
        // INT and DOUBLE is allowed
        if ((return_type == INT && curr_func->symbol->type == DOUBLE)) {
          if (!ast_insert_conversion(&(statement_node->data.return_stmt.value), NULL))
            error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");
        } else {
          error_exit(ERR_SEM_TYPE, "Var type incompatible with assigned expression.");
        }
      }

      break;
    }
    case AST_EXPR_STMT:
      // Use the declared return type for an implicitly returned list literal.
      if (statement_node == curr_func->body->data.block.last && curr_func->symbol->type == LIST &&
          statement_node->data.expr_stmt.expr->node_type == AST_LIST) {
        analyze_list(statement_node->data.expr_stmt.expr, &(curr_func->symbol->list_type));
      } else {
        analyze_expression(statement_node->data.expr_stmt.expr);
      }
      break;
    default:
      error_exit(ERR_INTERNAL, "Unexpected statement.");
  }
}

static bool is_numeric_symbol(symbol_type_t symbol) { return symbol == INT || symbol == DOUBLE; }

static symbol_type_t analyze_expression(ast_node_t* expression_node) {
  switch (expression_node->node_type) {
    case AST_LIT:
      return expression_node->data_type;
    case AST_VAR:
      expression_node->data_type = expression_node->data.var.symbol->type;
      expression_node->list_type = expression_node->data.var.symbol->list_type;
      return expression_node->data_type;
    case AST_LIST:
      return analyze_list(expression_node, NULL);
    case AST_BIN_OP:
      switch (expression_node->data.bin_op.op) {
        case AST_OP_ADD:
        case AST_OP_SUB:
        case AST_OP_MUL:
        case AST_OP_DIV: {
          symbol_type_t left_type = analyze_expression(expression_node->data.bin_op.left_operand);
          symbol_type_t right_type = analyze_expression(expression_node->data.bin_op.right_operand);

          bool both_numeric = is_numeric_symbol(left_type) && is_numeric_symbol(right_type);
          bool is_string_concat =
              left_type == STRING && right_type == STRING && expression_node->data.bin_op.op == AST_OP_ADD;

          if (!both_numeric && !is_string_concat) {
            error_exit(ERR_SEM_TYPE, "Incompatible binary operand types.");
          }

          if (left_type != right_type) {
            // Both operands have known types, they are not equal.
            if (left_type == INT && right_type == DOUBLE) {
              if (!ast_insert_conversion(&expression_node->data.bin_op.left_operand, NULL))
                error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");
              expression_node->data_type = right_type;
              return right_type;
            }
            if (left_type == DOUBLE && right_type == INT) {
              if (!ast_insert_conversion(&expression_node->data.bin_op.right_operand, NULL))
                error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");
              expression_node->data_type = left_type;
              return left_type;
            }
            error_exit(ERR_SEM_TYPE, "Incompatible binary operand types.");
          }

          // The operands have equal types.
          expression_node->data_type = left_type;
          return left_type;
        }
        case AST_OP_LT:
        case AST_OP_LTE:
        case AST_OP_GT:
        case AST_OP_GTE: {
          symbol_type_t left_type = analyze_expression(expression_node->data.bin_op.left_operand);
          symbol_type_t right_type = analyze_expression(expression_node->data.bin_op.right_operand);

          bool both_numeric = is_numeric_symbol(left_type) && is_numeric_symbol(right_type);
          bool both_strings = left_type == STRING && right_type == STRING;

          if (!both_numeric && !both_strings) {
            error_exit(ERR_SEM_TYPE, "Incompatible binary operand types.");
          }

          if (left_type != right_type) {
            // Both operands have known types, they are not equal.
            if (left_type == INT && right_type == DOUBLE) {
              if (!ast_insert_conversion(&expression_node->data.bin_op.left_operand, NULL))
                error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");
            }
            if (left_type == DOUBLE && right_type == INT) {
              if (!ast_insert_conversion(&expression_node->data.bin_op.right_operand, NULL))
                error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");
            }
          }

          // Comparison is always BOOL.
          expression_node->data_type = BOOL;
          return BOOL;
        }
        case AST_OP_EQ:
        case AST_OP_NEQ: {
          symbol_type_t left_type = analyze_expression(expression_node->data.bin_op.left_operand);
          symbol_type_t right_type = analyze_expression(expression_node->data.bin_op.right_operand);

          bool both_numeric = is_numeric_symbol(left_type) && is_numeric_symbol(right_type);
          bool both_same_known_type =
              left_type != TYPE_UNKNOWN && right_type != TYPE_UNKNOWN && left_type == right_type;

          if (!both_numeric && !both_same_known_type) {
            error_exit(ERR_SEM_TYPE, "Incompatible binary operand types.");
          }

          if (left_type == right_type && left_type == LIST) error_exit(ERR_SEM_TYPE, "List comparison is not allowed.");

          if (left_type != right_type) {
            // Both operands have known types, they are not equal.
            if (left_type == INT && right_type == DOUBLE) {
              if (!ast_insert_conversion(&expression_node->data.bin_op.left_operand, NULL))
                error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");
            }
            if (left_type == DOUBLE && right_type == INT) {
              if (!ast_insert_conversion(&expression_node->data.bin_op.right_operand, NULL))
                error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");
            }
          }

          // Logical operators always return BOOL.
          expression_node->data_type = BOOL;
          return BOOL;
        }
        case AST_OP_AND:
        case AST_OP_OR: {
          symbol_type_t left_type = analyze_expression(expression_node->data.bin_op.left_operand);
          symbol_type_t right_type = analyze_expression(expression_node->data.bin_op.right_operand);

          bool both_bool = left_type == BOOL && right_type == BOOL;

          if (!both_bool) {
            error_exit(ERR_SEM_TYPE, "Incompatible binary operand types.");
          }

          // Comparison is always BOOL.
          expression_node->data_type = BOOL;
          return BOOL;
        }
        case AST_OP_LIST_CONCAT: {
          symbol_type_t left_type = analyze_expression(expression_node->data.bin_op.left_operand);
          symbol_type_t right_type = analyze_expression(expression_node->data.bin_op.right_operand);

          bool both_list = left_type == LIST && right_type == LIST;
          bool both_same_list_depth = expression_node->data.bin_op.left_operand->list_type.depth ==
                                      expression_node->data.bin_op.right_operand->list_type.depth;
          bool both_same_list_item_type = expression_node->data.bin_op.left_operand->list_type.type ==
                                          expression_node->data.bin_op.right_operand->list_type.type;

          if (!both_list || !both_same_list_depth || !both_same_list_item_type) {
            error_exit(ERR_SEM_TYPE, "Incompatible binary operand types.");
          }

          expression_node->data_type = LIST;
          expression_node->list_type = expression_node->data.bin_op.left_operand->list_type;
          return LIST;
        }
        default:
          error_exit(ERR_INTERNAL, "Unexpected binary operator.");
      }
      break;
    case AST_UNARY_OP: {
      symbol_type_t expr_type = analyze_expression(expression_node->data.unary_op.operand);
      if (expression_node->data.unary_op.op == AST_OP_U_NEG) {
        if (!is_numeric_symbol(expr_type)) {
          error_exit(ERR_SEM_TYPE, "Incompatible unary operand operator type.");
        }
        expression_node->data_type = expr_type;  // double or int
        return expr_type;
      } else if (expression_node->data.unary_op.op == AST_OP_U_NOT) {
        if (expr_type != BOOL) {
          error_exit(ERR_SEM_TYPE, "Incompatible unary operand operator type.");
        }
        expression_node->data_type = BOOL;  // logical negation is bool
        return BOOL;
      }
      error_exit(ERR_INTERNAL, "Unexpected unary operator.");
      return TYPE_UNKNOWN;  // Unreachable. Suppress the fallthrough warning.
    }
    case AST_CALL: {
      symbol_t* symbol = expression_node->data.call.symbol;

      // Check if the function is defined.
      if (!symbol->is_function_defined) error_exit(ERR_SEM_NDEF, "Function undefined.");

      // Check if the args correspond to the params.
      param_t* curr_param = symbol->params;
      ast_node_t* curr_arg = expression_node->data.call.first_arg;
      ast_node_t* prev_arg = NULL;

      while (curr_arg != NULL && curr_param != NULL) {
        symbol_type_t arg_type;
        if (curr_arg->node_type == AST_LIST && curr_param->type == LIST) {
          arg_type = analyze_list(curr_arg, &(curr_param->list_type));
        } else {
          arg_type = analyze_expression(curr_arg);
        }

        if (curr_param->type == ANY) {
          // do nothing, ANY allows any type
        } else if (curr_param->type == DOUBLE && arg_type == INT) {  // INT arg for DOUBLE param allowed
          if (!ast_insert_conversion(&curr_arg, &expression_node->data.call.last_arg))
            error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");

          if (prev_arg == NULL)
            expression_node->data.call.first_arg = curr_arg;
          else
            prev_arg->next = curr_arg;
        } else if (arg_type == LIST && curr_param->type == LIST) {  // list has to have the same item type and depth
          if (curr_param->list_type.depth != curr_arg->list_type.depth ||
              curr_param->list_type.type != curr_arg->list_type.type) {
            error_exit(ERR_SEM_FN_ARG, "Invalid argument.");
          }
        } else if (arg_type != curr_param->type) {
          error_exit(ERR_SEM_FN_ARG, "Invalid argument.");
        }

        prev_arg = curr_arg;
        curr_arg = curr_arg->next;
        curr_param = curr_param->next;
      }

      // The count of args and params does not match.
      if (curr_arg != NULL || curr_param != NULL) error_exit(ERR_SEM_FN_ARG, "Invalid argument.");

      // If function type is unknown, process the function.
      if (symbol->type == TYPE_UNKNOWN) {
        // Find function by symbol.
        ast_node_t* found = ast_root->data.program.first;
        while (found != NULL && found->data.func.symbol != symbol) {
          found = found->next;
        }
        if (found == NULL) error_exit(ERR_INTERNAL, "Function definition missing from AST.");

        analyze_function(found);
      }

      expression_node->data_type = symbol->type;
      expression_node->list_type = symbol->list_type;
      return symbol->type;
    }
    case AST_CONVERSION: {
      return DOUBLE;
    }
    case AST_MEMBER: {
      member_t* member = &expression_node->data.member;
      if (member->member == AST_MEMBER_TO_LIST) {  // target is range, can't analyze with analyze_expression
        if (member->expr->node_type != AST_RANGE) error_exit(ERR_SEM_TYPE, "Invalid member target type.");

        analyze_range(member->expr, false);

        expression_node->data_type = LIST;
        expression_node->list_type = (list_type_t){.type = INT, .depth = 1};
        return LIST;
      }

      symbol_type_t target_type = analyze_expression(expression_node->data.member.expr);

      // Check if the member target has the correct type based on the member.
      switch (expression_node->data.member.member) {
        case AST_MEMBER_TO_STR:
          expression_node->data_type = STRING;
          break;
        case AST_MEMBER_TO_INT:
          if (target_type != DOUBLE) error_exit(ERR_SEM_TYPE, "Invalid member target type.");
          expression_node->data_type = INT;
          break;
        case AST_MEMBER_FLOOR:
          if (target_type != DOUBLE) error_exit(ERR_SEM_TYPE, "Invalid member target type.");
          expression_node->data_type = DOUBLE;
          break;
        case AST_MEMBER_LENGTH:
          if (target_type != STRING) error_exit(ERR_SEM_TYPE, "Invalid member target type.");
          expression_node->data_type = INT;
          break;
        case AST_MEMBER_HEAD: {
          if (target_type != LIST) error_exit(ERR_SEM_TYPE, "Invalid member target type.");
          list_type_t source = expression_node->data.member.expr->list_type;

          // Set data type to data type of first item of the list.
          if (source.depth == 1) {
            expression_node->data_type = source.type;
          } else {
            expression_node->data_type = LIST;
            expression_node->list_type = source;
            expression_node->list_type.depth--;
          }
          break;
        }
        case AST_MEMBER_TAIL: {
          if (target_type != LIST) error_exit(ERR_SEM_TYPE, "Invalid member target type.");
          expression_node->data_type = LIST;
          expression_node->list_type = expression_node->data.member.expr->list_type;
          break;
        }
        case AST_MEMBER_DROP:
        case AST_MEMBER_TAKE: {
          if (target_type != LIST) error_exit(ERR_SEM_TYPE, "Invalid member target type.");

          if (expression_node->data.member.argument_count != 1)
            error_exit(ERR_SEM_FN_ARG, "Invalid member argument count.");
          symbol_type_t arg_type = analyze_expression(expression_node->data.member.arguments);
          if (arg_type != INT) error_exit(ERR_SEM_FN_ARG, "Invalid member argument type.");

          expression_node->data_type = LIST;
          expression_node->list_type = expression_node->data.member.expr->list_type;
          break;
        }
        case AST_MEMBER_SLICE: {
          if (target_type != LIST) error_exit(ERR_SEM_TYPE, "Invalid member target type.");

          if (expression_node->data.member.argument_count != 2)
            error_exit(ERR_SEM_FN_ARG, "Invalid member argument count.");
          symbol_type_t arg_type = analyze_expression(expression_node->data.member.arguments);
          if (arg_type != INT) error_exit(ERR_SEM_FN_ARG, "Invalid member argument type.");

          arg_type = analyze_expression(expression_node->data.member.arguments->next);
          if (arg_type != INT) error_exit(ERR_SEM_FN_ARG, "Invalid member argument type.");

          expression_node->data_type = LIST;
          expression_node->list_type = expression_node->data.member.expr->list_type;
          break;
        }
        default:
          error_exit(ERR_INTERNAL, "Unsupported member.");
          break;
      }

      return expression_node->data_type;
    }
    case AST_LIST_INDEX: {
      symbol_type_t index_type = analyze_expression(expression_node->data.list_index.index);
      if (index_type != INT) error_exit(ERR_SEM_TYPE, "Invalid index type.");

      symbol_type_t target_type = analyze_expression(expression_node->data.list_index.list);
      if (target_type != LIST) error_exit(ERR_SEM_TYPE, "Invalid index target.");

      if (expression_node->data.list_index.list->list_type.depth == 1) {
        expression_node->data_type = expression_node->data.list_index.list->list_type.type;
        return expression_node->data.list_index.list->list_type.type;
      } else {
        expression_node->data_type = LIST;
        expression_node->list_type = expression_node->data.list_index.list->list_type;
        expression_node->list_type.depth--;
        return LIST;
      }
    }
    case AST_IF: {  // CONTROL extension
      if (analyze_expression(expression_node->data.if_stmt.cond) != BOOL)
        error_exit(ERR_SEM_TYPE, "If condition must be bool.");

      // Check both branches before determining the result type.
      analyze_block(expression_node->data.if_stmt.then_branch);
      analyze_block(expression_node->data.if_stmt.else_branch);

      // A final expression supplies the branch result.
      ast_node_t* then_last = expression_node->data.if_stmt.then_branch->data.block.last;
      ast_node_t* else_last = expression_node->data.if_stmt.else_branch->data.block.last;

      ast_node_t* then_expr = then_last->node_type == AST_EXPR_STMT ? then_last->data.expr_stmt.expr : NULL;
      ast_node_t* else_expr = else_last->node_type == AST_EXPR_STMT ? else_last->data.expr_stmt.expr : NULL;

      symbol_type_t then_type = then_expr != NULL ? then_expr->data_type : UNIT;
      symbol_type_t else_type = else_expr != NULL ? else_expr->data_type : UNIT;

      if (then_type == else_type) {
        if (then_type == LIST) {
          // List types must also match in element type and depth.
          if (then_expr->list_type.depth != else_expr->list_type.depth ||
              then_expr->list_type.type != else_expr->list_type.type)
            error_exit(ERR_SEM_TYPE, "Invalid if expression branch type.");

          expression_node->data_type = LIST;
          expression_node->list_type = then_expr->list_type;
          return LIST;
        } else {
          expression_node->data_type = then_type;
          return then_type;
        }
      } else {
        if (then_type == INT && else_type == DOUBLE) {
          if (!ast_insert_conversion(&then_last->data.expr_stmt.expr, NULL))
            error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");

          expression_node->data_type = DOUBLE;
          return DOUBLE;
        } else if (then_type == DOUBLE && else_type == INT) {
          if (!ast_insert_conversion(&else_last->data.expr_stmt.expr, NULL))
            error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");

          expression_node->data_type = DOUBLE;
          return DOUBLE;
        }

        error_exit(ERR_SEM_TYPE, "Invalid if expression branch type.");
      }

      break;
    }
    default:
      error_exit(ERR_INTERNAL, "Unexpected expression.");
  }
  return TYPE_UNKNOWN;  // Unreachable. Suppress the missing return warning.
}

static void analyze_range(ast_node_t* range_node, bool reject_step_zero) {
  if (analyze_expression(range_node->data.range.from) != INT) {
    error_exit(ERR_SEM_TYPE, "Invalid for from.");
  }

  if (range_node->data.range.step != NULL) {
    if (analyze_expression(range_node->data.range.step) != INT) {
      error_exit(ERR_SEM_TYPE, "Invalid for step.");
    }
    if (reject_step_zero) {  // List.range(1, 5, 0) should lead to a runtime error
      if (range_node->data.range.step->node_type == AST_LIT && range_node->data.range.step->data.lit.int_val == 0) {
        error_exit(ERR_SEM_OTHER, "Invalid for step.");
      }
    }
  }

  if (analyze_expression(range_node->data.range.to) != INT) {
    error_exit(ERR_SEM_TYPE, "Invalid for to.");
  }
}

static symbol_type_t analyze_list(ast_node_t* list_node, list_type_t* expected_list_type) {
  // Set empty list type to the expected list type based on the var declaration.
  if (list_node->data.list.first == NULL) {
    if (expected_list_type == NULL || expected_list_type->type == TYPE_UNKNOWN)
      error_exit(ERR_SEM_TYPE, "Empty list requires an explicit type.");

    list_node->data_type = LIST;
    list_node->list_type = *expected_list_type;
    return LIST;
  }

  // Check that all items have the same type.
  list_type_t item_type = {.type = TYPE_UNKNOWN, .depth = 0};  // initial type, depth 0 means it is the inner item type

  bool is_first = true;
  ast_node_t* curr_item = list_node->data.list.first;
  while (curr_item != NULL) {
    symbol_type_t expr_type;
    if (curr_item->node_type == AST_LIST && expected_list_type != NULL &&
        expected_list_type->depth > 1) {  // analyze inner list
      list_type_t new_expected = *expected_list_type;
      new_expected.depth--;
      expr_type = analyze_list(curr_item, &new_expected);
    } else {  // analyze the items of the most inner list
      expr_type = analyze_expression(curr_item);
    }
    list_type_t curr_type = expr_type == LIST ? curr_item->list_type : (list_type_t){.type = expr_type, .depth = 0};

    if (is_first) {
      item_type = curr_type;
      is_first = false;
    } else {  // rest of the list
      if (curr_type.depth != item_type.depth || curr_type.type != item_type.type) {
        // If some of the items are INT and some are DOUBLE, DOUBLE conversions will be used.
        // Only do this on the inner list items, when the depth is 0.
        if (((curr_type.type == DOUBLE && item_type.type == INT) ||
             (curr_type.type == INT && item_type.type == DOUBLE)) &&
            curr_type.depth == 0 && item_type.depth == 0) {
          item_type.type = DOUBLE;
        } else {
          error_exit(ERR_SEM_TYPE, "List items have incompatible types.");
        }
      }
    }

    curr_item = curr_item->next;
  }

  // When expected type is List[Double] and the actual type is List[Int], add conversions
  if (expected_list_type != NULL && expected_list_type->depth == 1 && expected_list_type->type == DOUBLE &&
      item_type.depth == 0 && item_type.type == INT)
    item_type.type = DOUBLE;

  // If the item type is DOUBLE, add conversions.
  if (item_type.depth == 0 && item_type.type == DOUBLE) {
    list_t* items = &list_node->data.list;
    ast_node_t* prev = NULL;

    for (ast_node_t* curr = items->first; curr != NULL; curr = curr->next) {
      if (curr->data_type == INT) {
        if (!ast_insert_conversion(&curr, &items->last))
          error_exit(ERR_INTERNAL, "Failed to insert a conversion node.");

        if (prev == NULL)
          items->first = curr;
        else
          prev->next = curr;
      }

      prev = curr;
    }
  }

  list_node->data_type = LIST;
  list_node->list_type = item_type;
  list_node->list_type
      .depth++;  // because the depth is set to the depth of the item, which is 1 lower than the depth of the list
  return LIST;
}
