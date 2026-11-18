// IFJ26 compiler
/**
 * @file ast.c
 * @brief Implementation of abstract syntax tree
 * @author Dominik Vattai (xvattad00)
 * @author Pavel Farsa (xfarsap00)
 * @details If a constructor receives NULL for a mandatory argument, the program ends with error_exit, error 99.
 * Append functions return false instead.
 */

#include "ast.h"

#include <stdlib.h>
#include <string.h>

#include "error.h"

static ast_node_t* node_builder(ast_node_type_t node_type) {
  ast_node_t* new_node = calloc(1, sizeof(ast_node_t));
  if (new_node == NULL) {
    return NULL;
  }
  new_node->node_type = node_type;
  new_node->data_type = TYPE_UNKNOWN;
  return new_node;
}

static void null_ptr_arg_check(const void* pointer, const char* function_checked, const char* parameter_info) {
  // if given parameter is NULL, exits with error code 99
  if (pointer == NULL) {
    error_exit(ERR_INTERNAL, "%s got passed NULL argument '%s'", function_checked, parameter_info);
  }
}

// Function to append either functions to program or statements to blocks
static void block_list_append(block_t* list, ast_node_t* node) {
  node->next = NULL;

  if (list->first == NULL) {
    list->first = node;
    list->last = node;
    return;
  }

  list->last->next = node;
  list->last = node;
  return;
}

// Frees members of linked list
static void free_list_members(ast_node_t* current) {
  while (current != NULL) {
    ast_node_t* tmp = current->next;
    ast_free(current);
    current = tmp;
  }
}

ast_node_t* ast_lit_int(int32_t value) {
  ast_node_t* node = node_builder(AST_LIT);
  if (node == NULL) {
    return NULL;
  }
  node->data_type = INT;
  node->data.lit.int_val = value;
  return node;
}

ast_node_t* ast_lit_dbl(double value) {
  ast_node_t* node = node_builder(AST_LIT);
  if (node == NULL) {
    return NULL;
  }
  node->data_type = DOUBLE;
  node->data.lit.double_val = value;
  return node;
}

ast_node_t* ast_lit_str(const char* str) {
  null_ptr_arg_check(str, __func__, "str");

  ast_node_t* node = node_builder(AST_LIT);
  if (node == NULL) {
    return NULL;
  }

  size_t str_length = strlen(str) + 1;
  char* str_copy = malloc(str_length * sizeof(char));

  if (str_copy == NULL) {
    free(node);
    return NULL;
  }

  strcpy(str_copy, str);
  node->data_type = STRING;
  node->data.lit.str_val = str_copy;
  return node;
}

ast_node_t* ast_lit_bool(bool value) {
  ast_node_t* node = node_builder(AST_LIT);
  if (node == NULL) {
    return NULL;
  }

  node->data_type = BOOL;
  node->data.lit.bool_val = value;
  return node;
}

ast_node_t* ast_lit_unit(void) {
  ast_node_t* node = node_builder(AST_LIT);
  if (node == NULL) {
    return NULL;
  }

  node->data_type = UNIT;
  return node;
}

ast_node_t* ast_var(symbol_t* symbol) {
  null_ptr_arg_check(symbol, __func__, "symbol");
  ast_node_t* node = node_builder(AST_VAR);
  if (node == NULL) {
    return NULL;
  }
  node->data.var.symbol = symbol;
  return node;
}

ast_node_t* ast_bin_op(ast_operator_t op_type, ast_node_t* left_opnd, ast_node_t* right_opnd) {
  null_ptr_arg_check(left_opnd, __func__, "left_opnd");
  null_ptr_arg_check(right_opnd, __func__, "right_opnd");

  ast_node_t* node = node_builder(AST_BIN_OP);
  if (node == NULL) {
    return NULL;
  }

  node->data.bin_op.op = op_type;
  node->data.bin_op.left_operand = left_opnd;
  node->data.bin_op.right_operand = right_opnd;
  return node;
}

ast_node_t* ast_unary_op(ast_operator_t op_type, ast_node_t* operand) {
  null_ptr_arg_check(operand, __func__, "operand");
  ast_node_t* node = node_builder(AST_UNARY_OP);
  if (node == NULL) {
    return NULL;
  }

  node->data.unary_op.op = op_type;
  node->data.unary_op.operand = operand;
  return node;
}

ast_node_t* ast_fn_call(symbol_t* function) {
  null_ptr_arg_check(function, __func__, "function");

  ast_node_t* node = node_builder(AST_CALL);
  if (node == NULL) {
    return NULL;
  }

  // arguments are NULL, because of builder's calloc() function
  node->data.call.symbol = function;
  return node;
}

bool ast_fn_call_add_arg(ast_node_t* called_function, ast_node_t* argument) {
  if (called_function == NULL || called_function->node_type != AST_CALL || argument == NULL) {
    return false;
  }

  // If argument is connected to any other list, disconnect it
  argument->next = NULL;

  if (called_function->data.call.first_arg == NULL) {
    called_function->data.call.first_arg = argument;
    called_function->data.call.last_arg = argument;
    return true;
  }

  called_function->data.call.last_arg->next = argument;
  called_function->data.call.last_arg = argument;
  return true;
}

ast_node_t* ast_if(ast_node_t* condition, ast_node_t* then_block, ast_node_t* else_block) {
  null_ptr_arg_check(condition, __func__, "condition");
  null_ptr_arg_check(then_block, __func__, "then_block");
  // else_block can be NULL, so null check for argument is omitted

  ast_node_t* node = node_builder(AST_IF);
  if (node == NULL) {
    return NULL;
  }

  node->data.if_stmt.cond = condition;
  node->data.if_stmt.then_branch = then_block;
  node->data.if_stmt.else_branch = else_block;
  return node;
}

ast_node_t* ast_while(ast_node_t* condition, ast_node_t* body) {
  null_ptr_arg_check(condition, __func__, "condition");
  null_ptr_arg_check(body, __func__, "body");

  ast_node_t* node = node_builder(AST_WHILE);
  if (node == NULL) {
    return NULL;
  }

  node->data.while_stmt.cond = condition;
  node->data.while_stmt.body = body;
  return node;
}

ast_node_t* ast_return(ast_node_t* value) {
  // value can be NULL, so null check for argument is omitted
  ast_node_t* node = node_builder(AST_RETURN);
  if (node == NULL) {
    return NULL;
  }
  node->data.return_stmt.value = value;
  return node;
}

bool ast_insert_conversion(ast_node_t** operand, ast_node_t** last) {
  null_ptr_arg_check(operand, __func__, "operand(adress)");
  null_ptr_arg_check(*operand, __func__, "operand(value)");

  ast_node_t* node = node_builder(AST_CONVERSION);
  if (node == NULL) {
    return false;
  }

  ast_node_t* original = *operand;
  node->data.conversion.operand = original;
  node->data_type = DOUBLE;
  node->next = original->next;
  original->next = NULL;
  *operand = node;

  // If original operand was last argument, change last_arg to next conversion node
  if (last != NULL && *last == original) {
    *last = node;
  }
  return true;
}

ast_node_t* ast_expr_stmt(ast_node_t* expression) {
  null_ptr_arg_check(expression, __func__, "expression");

  ast_node_t* node = node_builder(AST_EXPR_STMT);
  if (node == NULL) {
    return NULL;
  }

  node->data.expr_stmt.expr = expression;
  return node;
}

ast_node_t* ast_assign(symbol_t* target, ast_node_t* value) {
  null_ptr_arg_check(target, __func__, "target");
  null_ptr_arg_check(value, __func__, "value");

  ast_node_t* node = node_builder(AST_ASSIGN);
  if (node == NULL) {
    return NULL;
  }

  node->data.assign.symbol = target;
  node->data.assign.expr = value;
  return node;
}

ast_node_t* ast_block(symtable_node_t* scope) {
  null_ptr_arg_check(scope, __func__, "scope");

  ast_node_t* node = node_builder(AST_BLOCK);
  if (node == NULL) {
    return NULL;
  }

  node->data.block.scope = scope;
  return node;
}

bool ast_block_append_stmt(ast_node_t* block, ast_node_t* statement) {
  if (block == NULL || statement == NULL || block->node_type != AST_BLOCK) {
    return false;
  }

  block_list_append(&block->data.block, statement);
  return true;
}

ast_node_t* ast_def_var(symbol_t* symbol, ast_node_t* initializer) {
  null_ptr_arg_check(symbol, __func__, "symbol");
  null_ptr_arg_check(initializer, __func__, "initializer");

  ast_node_t* node = node_builder(AST_DEF_VAR);
  if (node == NULL) {
    return NULL;
  }

  node->data.def.symbol = symbol;
  node->data.def.init = initializer;
  return node;
}

ast_node_t* ast_def_func(symbol_t* symbol, ast_node_t* body) {
  null_ptr_arg_check(symbol, __func__, "symbol");
  null_ptr_arg_check(body, __func__, "body");

  ast_node_t* node = node_builder(AST_FUNC);
  if (node == NULL) {
    return NULL;
  }

  node->data.func.symbol = symbol;
  node->data.func.body = body;
  return node;
}

ast_node_t* ast_member(ast_node_t* expr, ast_member_type_t member) {
  null_ptr_arg_check(expr, __func__, "expr");

  ast_node_t* node = node_builder(AST_MEMBER);
  if (node == NULL) {
    return NULL;
  }

  node->data.member.expr = expr;
  node->data.member.member = member;
  node->data.member.arguments = NULL;
  node->data.member.last_argument = NULL;
  node->data.member.argument_count = 0;
  return node;
}

bool ast_member_append_arg(ast_node_t* member, ast_node_t* argument) {
  if (member == NULL || argument == NULL || member->node_type != AST_MEMBER) {
    return false;
  }

  ast_node_t** first = &member->data.member.arguments;
  ast_node_t** last = &member->data.member.last_argument;
  argument->next = NULL;

  member->data.member.argument_count++;

  if (*first == NULL) {
    *first = argument;
    *last = argument;
    return true;
  }

  (*last)->next = argument;
  member->data.member.last_argument = argument;

  return true;
}

ast_node_t* ast_range(ast_node_t* from, ast_node_t* to, ast_node_t* step, bool include_end) {
  null_ptr_arg_check(from, __func__, "from");
  null_ptr_arg_check(to, __func__, "to");
  // skipping 'step' check , can be omitted

  ast_node_t* node = node_builder(AST_RANGE);
  if (node == NULL) {
    return NULL;
  }

  node->data.range.from = from;
  node->data.range.to = to;
  node->data.range.step = step;
  node->data.range.include_end = include_end;
  return node;
}

ast_node_t* ast_for(symbol_t* symbol, ast_node_t* source, ast_node_t* guard, ast_node_t* body, symtable_node_t* scope) {
  null_ptr_arg_check(symbol, __func__, "symbol");
  null_ptr_arg_check(source, __func__, "source");
  // Skipping guard check, can be omitted
  null_ptr_arg_check(body, __func__, "body");
  null_ptr_arg_check(scope, __func__, "scope");

  ast_node_t* node = node_builder(AST_FOR);
  if (node == NULL) {
    return NULL;
  }

  node->data.for_stmt.symbol = symbol;
  node->data.for_stmt.source = source;
  node->data.for_stmt.guard = guard;
  node->data.for_stmt.body = body;
  node->data.for_stmt.scope = scope;
  return node;
}

ast_node_t* ast_program(symtable_node_t* global_scope) {
  null_ptr_arg_check(global_scope, __func__, "global_scope");

  ast_node_t* node = node_builder(AST_PROGRAM);
  if (node == NULL) {
    return NULL;
  }

  node->data.program.scope = global_scope;
  return node;
}

bool ast_program_append_fn(ast_node_t* program, ast_node_t* function) {
  if (program == NULL || function == NULL || program->node_type != AST_PROGRAM || function->node_type != AST_FUNC) {
    return false;
  }

  block_list_append(&program->data.program, function);
  return true;
}

ast_node_t* ast_list(void) {
  ast_node_t* node = node_builder(AST_LIST);
  if (node == NULL) {
    return NULL;
  }

  node->data_type = LIST;
  node->list_type.depth = 1;
  node->list_type.type = TYPE_UNKNOWN;

  return node;
}

bool ast_list_append_item(ast_node_t* list, ast_node_t* item) {
  if (list == NULL || item == NULL || list->node_type != AST_LIST) {
    return false;
  }

  list_t* linked_list = &list->data.list;
  item->next = NULL;

  linked_list->item_count++;
  if (linked_list->first == NULL) {
    linked_list->first = item;
    linked_list->last = item;
    return true;
  }

  linked_list->last->next = item;
  linked_list->last = item;

  return true;
}

ast_node_t* ast_list_index(ast_node_t* list, ast_node_t* index) {
  null_ptr_arg_check(list, __func__, "list");
  null_ptr_arg_check(index, __func__, "index");

  ast_node_t* node = node_builder(AST_LIST_INDEX);
  if (node == NULL) {
    return NULL;
  }

  node->data.list_index.list = list;
  node->data.list_index.index = index;

  return node;
}

void ast_free(ast_node_t* node) {
  if (node == NULL) {
    return;
  }
  switch (node->node_type) {
    case AST_LIT: {
      if (node->data_type == STRING) {
        free(node->data.lit.str_val);
      }
      break;
    }
    case AST_VAR: {
      break;
    }
    case AST_BIN_OP: {
      ast_free(node->data.bin_op.left_operand);
      ast_free(node->data.bin_op.right_operand);
      break;
    }
    case AST_UNARY_OP: {
      ast_free(node->data.unary_op.operand);
      break;
    }
    case AST_CALL: {
      free_list_members(node->data.call.first_arg);
      break;
    }
    case AST_IF: {
      ast_free(node->data.if_stmt.cond);
      ast_free(node->data.if_stmt.then_branch);
      ast_free(node->data.if_stmt.else_branch);
      break;
    }
    case AST_WHILE: {
      ast_free(node->data.while_stmt.cond);
      ast_free(node->data.while_stmt.body);
      break;
    }
    case AST_RETURN: {
      ast_free(node->data.return_stmt.value);
      break;
    }
    case AST_CONVERSION: {
      ast_free(node->data.conversion.operand);
      break;
    }
    case AST_EXPR_STMT: {
      ast_free(node->data.expr_stmt.expr);
      break;
    }
    case AST_ASSIGN: {
      ast_free(node->data.assign.expr);
      break;
    }
    case AST_BLOCK: {
      free_list_members(node->data.block.first);
      break;
    }
    case AST_DEF_VAR: {
      ast_free(node->data.def.init);
      break;
    }
    case AST_FUNC: {
      ast_free(node->data.func.body);
      break;
    }
    case AST_MEMBER: {
      ast_free(node->data.member.expr);
      free_list_members(node->data.member.arguments);
      break;
    }
    case AST_RANGE: {
      ast_free(node->data.range.from);
      ast_free(node->data.range.to);
      ast_free(node->data.range.step);
      break;
    }
    case AST_FOR: {
      ast_free(node->data.for_stmt.source);
      ast_free(node->data.for_stmt.guard);
      ast_free(node->data.for_stmt.body);
      break;
    }
    case AST_PROGRAM: {
      free_list_members(node->data.program.first);
      break;
    }
    case AST_LIST: {
      free_list_members(node->data.list.first);
      break;
    }
    case AST_LIST_INDEX: {
      ast_free(node->data.list_index.index);
      ast_free(node->data.list_index.list);
      break;
    }
  }
  free(node);
}
