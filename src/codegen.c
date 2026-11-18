// IFJ26 compiler
/**
 * @file codegen.c
 * @brief Module for code generator.
 * @author Jindřich Šmíd (xsmidji00)
 */

#include "codegen.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "ast.h"
#include "error.h"

// SPECIAL VARIABLES
// These are not printed with the cg_var function
// because they are special variables with no scope.
#define VAR_NAME_RET "%ret"
// TMP are for immediate use only.
// There shouldn't be any other operation happening
// that could rewrite these values for a different operation.
#define GV_TMP1 "GF@%tmp1"
#define GV_TMP2 "GF@%tmp2"
// FOR special variables
#define VAR_NAME_FOR_END "%for_end"
#define VAR_NAME_FOR_STEP "%for_step"

// GLOBAL VARIABLES
static bool is_func_unit = false;

/**
 * @brief Generates unique ID.
 * @return Newly generated ID.
 */
static unsigned long new_id(void) {
  static unsigned long id = 0;
  return id++;
}

/**
 * @brief Pops function arguments.
 *
 * Reverses the order of the arguments they were pushed onto the stack.
 * @param param current function parameter
 */
static void pop_params(param_t* param) {
  if (param == NULL) {
    return;
  }

  const char* var_name = param->symbol->identifier;
  const unsigned long scope = param->symbol->symtable_node->id;

  pop_params(param->next);

  printf("DEFVAR ");
  cg_var(FRAME_T, var_name, scope);
  printf("\n");
  printf("POPS ");
  cg_var(FRAME_T, var_name, scope);
  printf("\n");
}

void cg_start(ast_node_t* root) {
  if (root == NULL) {
    error_exit(ERR_INTERNAL, "cg_start: root is NULL.");
  }

  ast_node_t* current = root->data.program.first;

  // CODEGEN START
  printf(".IFJcode26\n");
  printf("\n");

  printf("# [GLOBAL VARIABLES]\n");
  printf("DEFVAR %s\n", GV_TMP1);
  printf("DEFVAR %s\n", GV_TMP2);
  printf("\n");

  // Get MAIN function name
  const char* main_name = NULL;
  while (current != NULL) {
    if (current->data.func.symbol->is_main_function) {
      main_name = current->data.func.symbol->identifier;
      break;
    }
    current = current->next;
  }

  printf("# [MAIN ENTRY]\n");
  printf("CREATEFRAME\n");
  printf("CALL %s\n", main_name);
  printf("EXIT ");
  cg_const_int(0);
  printf("\n\n");

  printf("# [BUILT-IN FUNCTIONS]\n");
  cg_def_builtin_ord();
  cg_def_builtin_subStr();

  printf("# [PROGRAM FUNCTIONS]\n");
  // Generate every function of the program
  current = root->data.program.first;
  while (current != NULL) {
    cg_func(current);
    current = current->next;
  }
}

void cg_func(ast_node_t* func_node) {
  func_t current_func = func_node->data.func;
  is_func_unit = (current_func.symbol->type == UNIT);
  const char* func_name = current_func.symbol->identifier;

  printf(
      "## [FUNCTION %s]\n"
      "LABEL %s\n"
      "PUSHFRAME\n",
      func_name, func_name);

  printf(
      "# Return variable\n"
      "DEFVAR LF@%s\n"
      "# Local variables\n",
      VAR_NAME_RET);
  cg_func_defvars(current_func.body);  // Print every local variable definition

  printf("# Statement block of the function\n");
  cg_block(current_func.body);  // Print entire function statement block
  if (is_func_unit) {
    printf("MOVE LF@%s ", VAR_NAME_RET);
    cg_const_unit();
    printf("\n");
  }
  printf(
      "POPFRAME\n"
      "RETURN\n"
      "\n");
}

void cg_func_defvars(ast_node_t* node) {
  if (node == NULL) {
    return;
  }

  // Decide what to do for different types of nodes
  switch (node->node_type) {
    case AST_BLOCK: {
      ast_node_t* current = node->data.block.first;
      while (current != NULL) {
        cg_func_defvars(current);
        current = current->next;
      }
      break;
    }
    case AST_ASSIGN:
      cg_func_defvars(node->data.assign.expr);
      break;
    case AST_DEF_VAR: {
      // Print normal variable definition
      const char* var_name = node->data.def.symbol->identifier;
      unsigned long scope = node->data.def.symbol->symtable_node->id;
      printf("DEFVAR ");
      cg_var(FRAME_L, var_name, scope);
      printf("\n");
      cg_func_defvars(node->data.def.init);
      break;
    }
    case AST_IF:
      cg_func_defvars(node->data.if_stmt.cond);
      cg_func_defvars(node->data.if_stmt.then_branch);
      cg_func_defvars(node->data.if_stmt.else_branch);
      break;
    case AST_WHILE:
      cg_func_defvars(node->data.while_stmt.cond);
      cg_func_defvars(node->data.while_stmt.body);
      break;
    case AST_RETURN:
      cg_func_defvars(node->data.return_stmt.value);
      break;
    case AST_BIN_OP:
      cg_func_defvars(node->data.bin_op.left_operand);
      cg_func_defvars(node->data.bin_op.right_operand);
      break;
    case AST_UNARY_OP:
      cg_func_defvars(node->data.unary_op.operand);
      break;
    case AST_CALL: {
      ast_node_t* current_arg = node->data.call.first_arg;
      while (current_arg != NULL) {
        cg_func_defvars(current_arg);
        current_arg = current_arg->next;
      }
      break;
    }
    case AST_EXPR_STMT:
      cg_func_defvars(node->data.expr_stmt.expr);
      break;
    case AST_CONVERSION:
      cg_func_defvars(node->data.conversion.operand);
      break;
    case AST_MEMBER:
      cg_func_defvars(node->data.member.expr);
      break;
    case AST_RANGE:
      cg_func_defvars(node->data.range.from);
      cg_func_defvars(node->data.range.to);
      cg_func_defvars(node->data.range.step);
      break;
    case AST_FOR: {
      unsigned long id = node->data.for_stmt.scope->id;
      for_stmt_t for_stmt = node->data.for_stmt;
      cg_func_defvars(for_stmt.guard);
      cg_func_defvars(for_stmt.source);
      cg_func_defvars(for_stmt.body);
      // Control variable
      printf("DEFVAR ");
      cg_var(FRAME_L, for_stmt.symbol->identifier, for_stmt.symbol->symtable_node->id);
      // Step variable
      printf("\nDEFVAR ");
      cg_var(FRAME_L, VAR_NAME_FOR_STEP, id);
      // End variable
      printf("\nDEFVAR ");
      cg_var(FRAME_L, VAR_NAME_FOR_END, id);
      printf("\n");
      break;
    }
    default:
      return;
      break;
  }
}

void cg_block(ast_node_t* block_node) {
  if (block_node == NULL) {
    return;
  }

  ast_node_t* current = block_node->data.block.first;
  while (current != NULL) {
    cg_statement(current);
    current = current->next;
  }
}

void cg_statement(ast_node_t* statement_node) {
  if (statement_node == NULL) {
    return;
  }

  switch (statement_node->node_type) {
    case AST_DEF_VAR: {
      const char* var_name = statement_node->data.def.symbol->identifier;
      unsigned long scope = statement_node->data.def.symbol->symtable_node->id;

      // Evaluate defined expression
      cg_expression(statement_node->data.def.init);

      // Pop the result into a variable
      printf("POPS ");
      cg_var(FRAME_L, var_name, scope);
      printf("\n");
      break;
    }
    case AST_ASSIGN: {
      const char* var_name = statement_node->data.assign.symbol->identifier;
      unsigned long scope = statement_node->data.assign.symbol->symtable_node->id;

      // Evaluate assigned expression
      cg_expression(statement_node->data.assign.expr);

      printf("POPS ");
      cg_var(FRAME_L, var_name, scope);
      printf("\n");
      break;
    }
    case AST_IF:
      cg_if(statement_node);
      break;
    case AST_WHILE:
      cg_while(statement_node);
      break;
    case AST_RETURN: {
      ast_node_t* ret_val = statement_node->data.return_stmt.value;

      // If there is a returning value
      if (ret_val != NULL) {
        cg_expression(ret_val);
        printf("POPS LF@%s\n", VAR_NAME_RET);
      }
      // If the function is type Unit.
      // Unit function should always return nil@nil
      if (is_func_unit) {
        printf("MOVE LF@%s ", VAR_NAME_RET);
        cg_const_unit();
        printf("\n");
      }

      // Pop the frame and return
      printf("POPFRAME\n");
      printf("RETURN\n");
      break;
    }
    case AST_EXPR_STMT:
      cg_expression(statement_node->data.expr_stmt.expr);
      // Saving it to ret for a case when this expression statement is last statement.
      printf("POPS LF@%s\n", VAR_NAME_RET);
      break;
    case AST_FOR:
      cg_for(statement_node);
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_statement: unsupported statement type.");
      return;
      break;
  }
}

void cg_if(ast_node_t* if_node) {
  const unsigned long id = new_id();
  if_stmt_t current_if = if_node->data.if_stmt;

  // IF CONDITION EVALUATION
  cg_expression(current_if.cond);
  printf("POPS %s\n", GV_TMP1);
  // Decide which branch to go to
  printf("JUMPIFNEQ ");
  // Decide the JUMP based on existence of other branches
  if (current_if.else_branch == NULL) {
    cg_internal_label(LABEL_IF_END, id);
  } else {
    cg_internal_label(LABEL_IF_ELSE, id);
  }
  printf(" %s ", GV_TMP1);
  cg_const_bool(true);
  printf("\n");

  // IF BLOCK
  cg_block(current_if.then_branch);

  // ELSE BLOCK
  // Generate ELSE block only if it exists
  if (current_if.else_branch != NULL) {
    printf("JUMP ");
    cg_internal_label(LABEL_IF_END, id);
    printf("\n");
    cg_def_internal_label(LABEL_IF_ELSE, id);
    // Decide if ELSE branch is another if or just ELSE
    if (current_if.else_branch->node_type == AST_IF) {
      cg_if(current_if.else_branch);
    } else {
      cg_block(current_if.else_branch);
    }
  }

  // END OF IF
  cg_def_internal_label(LABEL_IF_END, id);
}

void cg_if_expr(ast_node_t* if_expr_node) {
  const unsigned long id = new_id();
  if_stmt_t current_if_expr = if_expr_node->data.if_stmt;

  // IF CONDITION EVALUATION
  cg_expression(current_if_expr.cond);
  printf("POPS %s\n", GV_TMP1);
  // Decide which branch to go to
  printf("JUMPIFNEQ ");
  // Else branch is mandatory in IF expressions
  cg_internal_label(LABEL_IF_ELSE, id);
  printf(" %s ", GV_TMP1);
  cg_const_bool(true);
  printf("\n");

  // IF BLOCK
  cg_if_expr_branch(current_if_expr.then_branch);

  // ELSE BLOCK (should always exist if it is an expression)
  printf("JUMP ");
  cg_internal_label(LABEL_IF_END, id);
  printf("\n");
  cg_def_internal_label(LABEL_IF_ELSE, id);
  cg_if_expr_branch(current_if_expr.else_branch);

  // END OF IF
  cg_def_internal_label(LABEL_IF_END, id);
}

void cg_if_expr_branch(ast_node_t* branch_node) {
  if (branch_node->node_type != AST_BLOCK) {
    // If the block contains solo expression
    cg_expression(branch_node);
    return;
  } else {
    // Otherwise evaluate each expression in the block
    // and push the last value.
    ast_node_t* current_stmt = branch_node->data.block.first;
    while (current_stmt != NULL) {
      // Treat every node as a statement except the last one
      if (current_stmt->next != NULL) {
        cg_statement(current_stmt);
      } else {
        // If the last one isn't an expression the return value is ()
        if (current_stmt->node_type == AST_EXPR_STMT) {
          cg_expression(current_stmt->data.expr_stmt.expr);
        } else {
          cg_statement(current_stmt);
          printf("PUSHS ");
          cg_const_unit();
          printf("\n");
        }
      }
      current_stmt = current_stmt->next;
    }
  }
}

void cg_while(ast_node_t* while_node) {
  const unsigned long id = new_id();
  while_stmt_t current_while = while_node->data.while_stmt;

  // TOP
  cg_def_internal_label(LABEL_WHILE_START, id);

  // WHILE CONDITION EVALUATION
  cg_expression(current_while.cond);
  // Skip the body if the condition isn't true
  printf("POPS %s\n", GV_TMP1);
  printf("JUMPIFNEQ ");
  cg_internal_label(LABEL_WHILE_END, id);
  printf(" %s ", GV_TMP1);
  cg_const_bool(true);
  printf("\n");

  // BODY
  cg_block(current_while.body);

  // BOTTOM
  // Jump back to the beginning
  printf("JUMP ");
  cg_internal_label(LABEL_WHILE_START, id);
  printf("\n");
  cg_def_internal_label(LABEL_WHILE_END, id);
}

void cg_for(ast_node_t* for_node) {
  for_stmt_t for_stmt = for_node->data.for_stmt;  // Var with this FOR statement
  ast_node_t* for_source = for_stmt.source;       // FOR variables from/to/step

  const unsigned long control_var_scope = for_stmt.symbol->symtable_node->id;  // scope of the control variable
  const unsigned long scope_id = for_stmt.scope->id;                           // scope of the FOR statement variables
  const unsigned long label_id = new_id();                                     // scope of the FOR LABELS

  const char* control_var_name = for_stmt.symbol->identifier;

  // TOP
  // Get FOR variables
  cg_expression(for_source->data.range.from);
  // From (control value)
  printf("POPS ");
  cg_var(FRAME_L, control_var_name, control_var_scope);
  printf("\n");
  // To
  cg_expression(for_source->data.range.to);
  printf("POPS ");
  cg_var(FRAME_L, VAR_NAME_FOR_END, scope_id);
  printf("\n");
  // Step
  if (for_source->data.range.step != NULL) {
    cg_expression(for_source->data.range.step);
    printf("POPS ");
    cg_var(FRAME_L, VAR_NAME_FOR_STEP, scope_id);
    printf("\n");
  } else {
    // If the step wasn't specified it's automatically 1
    printf("MOVE ");
    cg_var(FRAME_L, VAR_NAME_FOR_STEP, scope_id);
    printf(" ");
    cg_const_int(1);
    printf("\n");
  }
  // If the step is 0 exit with an error
  printf("JUMPIFNEQ ");
  cg_internal_label(LABEL_FOR_STEP_CHECK, label_id);
  printf(" ");
  cg_var(FRAME_L, VAR_NAME_FOR_STEP, scope_id);
  printf(" ");
  cg_const_int(0);
  printf("\nEXIT ");
  cg_const_int(40);
  printf("\n");
  // CYCLE START
  cg_def_internal_label(LABEL_FOR_STEP_CHECK, label_id);
  // CONDITIONS CHECK
  // STEP > 0 -> (i < end) or (i <= end)
  printf("LT %s ", GV_TMP1);
  cg_var(FRAME_L, VAR_NAME_FOR_STEP, scope_id);
  printf(" ");
  cg_const_int(0);
  // If STEP < 0 (negative)
  printf(
      "\n"
      "JUMPIFEQ ");
  cg_internal_label(LABEL_FOR_NEG_STEP_CHECK, label_id);
  printf(" %s ", GV_TMP1);
  cg_const_bool(true);
  printf("\n");
  if (for_source->data.range.include_end) {
    printf("GT %s ", GV_TMP1);
    cg_var(FRAME_L, control_var_name, control_var_scope);
    printf(" ");
    cg_var(FRAME_L, VAR_NAME_FOR_END, scope_id);
    printf("\nNOT %s %s\n", GV_TMP1, GV_TMP1);
  } else {
    printf("LT %s ", GV_TMP1);
    cg_var(FRAME_L, control_var_name, control_var_scope);
    printf(" ");
    cg_var(FRAME_L, VAR_NAME_FOR_END, scope_id);
    printf("\n");
  }
  printf("JUMP ");
  cg_internal_label(LABEL_FOR_CHECK_DONE, label_id);
  printf("\n");
  // STEP < 0 -> (end < i) or (end <= i) (negative step)
  cg_def_internal_label(LABEL_FOR_NEG_STEP_CHECK, label_id);
  if (for_source->data.range.include_end) {
    printf("LT %s ", GV_TMP1);
    cg_var(FRAME_L, control_var_name, control_var_scope);
    printf(" ");
    cg_var(FRAME_L, VAR_NAME_FOR_END, scope_id);
    printf("\nNOT %s %s\n", GV_TMP1, GV_TMP1);
  } else {
    printf("GT %s ", GV_TMP1);
    cg_var(FRAME_L, control_var_name, control_var_scope);
    printf(" ");
    cg_var(FRAME_L, VAR_NAME_FOR_END, scope_id);
    printf("\n");
  }
  cg_def_internal_label(LABEL_FOR_CHECK_DONE, label_id);
  printf("JUMPIFNEQ ");
  cg_internal_label(LABEL_FOR_END, label_id);
  printf(" %s ", GV_TMP1);
  cg_const_bool(true);
  printf("\n");

  // Guard is one big expression concatenated with ANDs
  if (for_stmt.guard != NULL) {
    cg_expression(for_stmt.guard);
    printf(
        "POPS %s\n"
        "JUMPIFNEQ ",
        GV_TMP1);
    // Just skip this iteration, don't end the cycle
    cg_internal_label(LABEL_FOR_NEXT, label_id);
    printf(" %s ", GV_TMP1);
    cg_const_bool(true);
    printf("\n");
  }

  // BODY
  cg_block(for_stmt.body);

  // STEP
  cg_def_internal_label(LABEL_FOR_NEXT, label_id);
  printf("ADD ");
  cg_var(FRAME_L, control_var_name, control_var_scope);
  printf(" ");
  cg_var(FRAME_L, control_var_name, control_var_scope);
  printf(" ");
  cg_var(FRAME_L, VAR_NAME_FOR_STEP, scope_id);
  printf("\n");

  // BOTTOM
  printf("JUMP ");
  cg_internal_label(LABEL_FOR_STEP_CHECK, label_id);
  printf("\n");
  cg_def_internal_label(LABEL_FOR_END, label_id);
}

void cg_expression(ast_node_t* expr_node) {
  if (expr_node == NULL) {
    return;
  }

  // Every branch must leave exactly one value on the data stack
  switch (expr_node->node_type) {
    case AST_LIT:
      printf("PUSHS ");
      cg_lit(expr_node);
      printf("\n");
      break;
    case AST_VAR: {
      printf("PUSHS ");
      const char* var_name = expr_node->data.var.symbol->identifier;
      unsigned long scope = expr_node->data.var.symbol->symtable_node->id;
      cg_var(FRAME_L, var_name, scope);
      printf("\n");
      break;
    }
    case AST_IF:
      cg_if_expr(expr_node);
      break;
    case AST_BIN_OP: {
      // Decide which kind of binary operation is this and call a function according to it
      ast_operator_t bin_op_type = expr_node->data.bin_op.op;
      if (bin_op_type == AST_OP_AND || bin_op_type == AST_OP_OR) {
        cg_bin_logic_op(expr_node);
      } else {
        cg_bin_op(expr_node);
      }
      break;
    }
    case AST_UNARY_OP:
      cg_unar_op(expr_node);
      break;
    case AST_CONVERSION:
      // Evaluate the operand all the way to the bottom
      cg_expression(expr_node->data.conversion.operand);
      printf("INT2FLOATS\n");
      break;
    case AST_CALL:
      cg_call(expr_node);
      break;
    case AST_MEMBER:
      cg_member(expr_node);
      break;
    // TODO other AST_*
    default:
      error_exit(ERR_INTERNAL, "cg_expression: unsupported expression.");
      break;
  }
}

void cg_member(ast_node_t* member_node) {
  member_t current_member = member_node->data.member;

  cg_expression(current_member.expr);

  switch (current_member.member) {
    case AST_MEMBER_TO_STR:
      cg_builtin_toStr(current_member.expr->data_type);
      break;
    case AST_MEMBER_TO_INT:
      printf("FLOAT2INTS\n");
      break;
    case AST_MEMBER_FLOOR: {
      const unsigned long id = new_id();
      printf(
          "POPS %s\n"
          "FLOAT2INT %s %s\n"
          "INT2FLOAT %s %s\n"
          "PUSHS %s\n"
          "PUSHS %s\n"
          "LTS\n"
          "PUSHS ",
          GV_TMP1, GV_TMP2, GV_TMP1, GV_TMP2, GV_TMP2, GV_TMP1, GV_TMP2);
      cg_const_bool(true);
      printf("\nJUMPIFNEQS ");
      cg_internal_label(LABEL_FLOOR_END, id);
      printf("\nSUB %s %s ", GV_TMP2, GV_TMP2);
      cg_const_double(1.0);
      printf("\n");
      cg_def_internal_label(LABEL_FLOOR_END, id);
      printf("PUSHS %s\n", GV_TMP2);
      break;
    }
    case AST_MEMBER_LENGTH:
      printf(
          "POPS %s\n"
          "STRLEN %s %s\n"
          "PUSHS %s\n",
          GV_TMP1, GV_TMP1, GV_TMP1, GV_TMP1);
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_member: unsupported member type.");
      break;
  }
}

void cg_call(ast_node_t* call_node) {
  ast_node_t* current_arg = call_node->data.call.first_arg;
  // Push every function argument
  while (current_arg != NULL) {
    cg_expression(current_arg);
    current_arg = current_arg->next;
  }

  // If the called function is a built-in function
  if (call_node->data.call.symbol->builtin_function != BUILTIN_NONE) {
    cg_builtin_call(call_node);
    return;
  }

  printf("CREATEFRAME\n");

  // Pop all parameters in reverse order
  pop_params(call_node->data.call.symbol->params);

  printf(
      "CALL %s\n"
      "PUSHS TF@%s\n",
      call_node->data.call.symbol->identifier, VAR_NAME_RET);
}

void cg_builtin_call(ast_node_t* call_node) {
  call_t call = call_node->data.call;

  switch (call.symbol->builtin_function) {
    case BUILTIN_PRINT:
      printf("POPS %s\n", GV_TMP1);
      if (call.first_arg->data_type == UNIT) {
        // UNIT should print "()"
        printf("WRITE ");
        cg_const_string("()");
        printf("\n");
      } else {
        // Otherwise print normally
        printf("WRITE %s\n", GV_TMP1);
      }
      printf("PUSHS ");
      cg_const_unit();
      printf("\n");
      break;
    case BUILTIN_READLINE:
      printf(
          "READ %s string\n"
          "PUSHS %s\n",
          GV_TMP1, GV_TMP1);
      break;
    case BUILTIN_READINT:
      cg_builtin_readNum(INT);
      break;
    case BUILTIN_READDOUBLE:
      cg_builtin_readNum(DOUBLE);
      break;
    case BUILTIN_READBOOLEAN:
      printf(
          "READ %s bool\n"
          "PUSHS %s\n",
          GV_TMP1, GV_TMP1);
      break;
    case BUILTIN_TOSTR:
      cg_builtin_toStr(call.first_arg->data_type);
      break;
    case BUILTIN_TOINT:
      printf("FLOAT2INTS\n");
      break;
    case BUILTIN_STRLENGTH:
      printf(
          "POPS %s\n"
          "STRLEN %s %s\n"
          "PUSHS %s\n",
          GV_TMP1, GV_TMP1, GV_TMP1, GV_TMP1);
      break;
    case BUILTIN_SUBSTR:
      printf(
          "CREATEFRAME\n"
          "CALL $subStr\n");
      break;
    case BUILTIN_ORD:
      printf(
          "CREATEFRAME\n"
          "CALL $ord\n");
      break;
    case BUILTIN_CHR:
      printf("INT2CHARS\n");
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_builtin_call: unsupported built-in function.");
      break;
  }
}

void cg_bin_logic_op(ast_node_t* blop_node) {
  if (blop_node == NULL) {
    return;
  }

  switch (blop_node->data.bin_op.op) {
    case AST_OP_AND: {
      // Evaluate left expression
      cg_expression(blop_node->data.bin_op.left_operand);
      unsigned long id = new_id();
      printf("POPS %s\n", GV_TMP1);
      // If the left expression is FALSE, the whole expression is too.
      // Skip other checks and evaluate the expression to FALSE immediately.
      printf("JUMPIFNEQ ");
      cg_internal_label(LABEL_AND_FALSE, id);
      printf(" %s ", GV_TMP1);
      cg_const_bool(true);
      printf("\n");
      // Otherwise evaluate right expression
      cg_expression(blop_node->data.bin_op.right_operand);
      // Skip the enforcement of FALSE evaluation if everything was evaluated
      printf("JUMP ");
      cg_internal_label(LABEL_AND_END, id);
      printf("\n");
      // Evaluation to FALSE
      cg_def_internal_label(LABEL_AND_FALSE, id);
      printf("PUSHS ");
      cg_const_bool(false);
      printf("\n");
      // End of evaluation
      cg_def_internal_label(LABEL_AND_END, id);
      break;
    }
    case AST_OP_OR: {
      // Evaluate left expression
      cg_expression(blop_node->data.bin_op.left_operand);
      unsigned long id = new_id();
      printf("POPS %s\n", GV_TMP1);
      // If the left expression is TRUE, the whole expression is too.
      // Skip other checks and evaluate the expression to TRUE immediately.
      printf("JUMPIFEQ ");
      cg_internal_label(LABEL_OR_TRUE, id);
      printf(" %s ", GV_TMP1);
      cg_const_bool(true);
      printf("\n");
      // Otherwise evaluate right expression
      cg_expression(blop_node->data.bin_op.right_operand);
      // Skip the enforcement of TRUE evaluation if everything was evaluated
      printf("JUMP ");
      cg_internal_label(LABEL_OR_END, id);
      printf("\n");
      // Evaluation to TRUE
      cg_def_internal_label(LABEL_OR_TRUE, id);
      printf("PUSHS ");
      cg_const_bool(true);
      printf("\n");
      // End of evaluation
      cg_def_internal_label(LABEL_OR_END, id);
      break;
    }
    default:
      error_exit(ERR_INTERNAL, "cg_bin_logic_op: unsupported logical operation type.");
      break;
  }
}

void cg_bin_op(ast_node_t* bop_node) {
  if (bop_node == NULL) {
    return;
  }

  ast_node_t* left = bop_node->data.bin_op.left_operand;
  ast_node_t* right = bop_node->data.bin_op.right_operand;

  // Evaluate left and right
  cg_expression(left);
  cg_expression(right);

  // Apply the operation for both left and right
  switch (bop_node->data.bin_op.op) {
    case AST_OP_ADD:
      // Decide if it is an arithmetical ADD or CONCATENATION
      if (left->data_type == STRING && right->data_type == STRING) {
        printf("POPS %s\n", GV_TMP2);
        printf("POPS %s\n", GV_TMP1);
        printf("CONCAT %s %s %s\n", GV_TMP1, GV_TMP1, GV_TMP2);
        printf("PUSHS %s\n", GV_TMP1);
      } else {
        printf("ADDS\n");
      }
      break;
    // ARITHMETICAL
    case AST_OP_SUB:
      printf("SUBS\n");
      break;
    case AST_OP_MUL:
      printf("MULS\n");
      break;
    case AST_OP_DIV:
      if (left->data_type == INT && right->data_type == INT) {
        printf("IDIVS\n");
      } else {
        printf("DIVS\n");
      }
      break;
    // RELATIONAL
    case AST_OP_LT:
      printf("LTS\n");
      break;
    case AST_OP_LTE:
      // (x <= y) = !(x > y)
      printf("GTS\n");
      printf("NOTS\n");
      break;
    case AST_OP_GT:
      printf("GTS\n");
      break;
    case AST_OP_GTE:
      // (x >= y) = !(x < y)
      printf("LTS\n");
      printf("NOTS\n");
      break;
    case AST_OP_EQ:
      printf("EQS\n");
      break;
    case AST_OP_NEQ:
      printf("EQS\n");
      printf("NOTS\n");
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_bin_op: unsupported binary operation.");
      break;
  }
}

void cg_unar_op(ast_node_t* uop_node) {
  if (uop_node == NULL) {
    return;
  }

  // Evaluate the operand first
  cg_expression(uop_node->data.unary_op.operand);

  // Apply the unary operation
  switch (uop_node->data.unary_op.op) {
    // Arithmetical negation
    case AST_OP_U_NEG:
      printf("PUSHS ");
      if (uop_node->data_type == DOUBLE) {
        cg_const_double(-1.0);
      } else {
        cg_const_int(-1);
      }
      printf("\n");
      printf("MULS\n");
      break;
    // Logical negation
    case AST_OP_U_NOT:
      printf("NOTS\n");
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_unar_op: unsupported unary operation.");
      break;
  }
}

void cg_var(frame_t frame_type, const char* var_name, unsigned long scope) {
  // Exit with error if var_name is NULL or empty
  if (var_name == NULL || !strcmp(var_name, "")) {
    error_exit(ERR_INTERNAL, "cg_var: var_name cannot be NULL or empty.");
  }

  switch (frame_type) {
    case FRAME_G:
      printf("GF");
      break;
    case FRAME_T:
      printf("TF");
      break;
    case FRAME_L:
      printf("LF");
      break;
    // Exit with error in case of wrong enum value
    default:
      error_exit(ERR_INTERNAL, "cg_var: invalid enum value for frame argument.");
      break;
  }

  printf("@%s$%lu", var_name, scope);
}

void cg_def_internal_label(internal_label_t internal_label_type, unsigned long id) {
  printf("LABEL ");
  cg_internal_label(internal_label_type, id);
  printf("\n");
}

void cg_internal_label(internal_label_t internal_label_type, unsigned long id) {
  switch (internal_label_type) {
    case LABEL_IF_ELSE:
      printf("if_else$%lu", id);
      break;
    case LABEL_IF_END:
      printf("if_end$%lu", id);
      break;
    case LABEL_WHILE_START:
      printf("while_start$%lu", id);
      break;
    case LABEL_WHILE_END:
      printf("while_end$%lu", id);
      break;
    case LABEL_AND_FALSE:
      printf("and_false$%lu", id);
      break;
    case LABEL_AND_END:
      printf("and_end$%lu", id);
      break;
    case LABEL_OR_TRUE:
      printf("or_true$%lu", id);
      break;
    case LABEL_OR_END:
      printf("or_end$%lu", id);
      break;
    case LABEL_FOR_STEP_CHECK:
      printf("for_step_check$%lu", id);
      break;
    case LABEL_FOR_NEG_STEP_CHECK:
      printf("for_neg_step_check$%lu", id);
      break;
    case LABEL_FOR_CHECK_DONE:
      printf("for_check_done$%lu", id);
      break;
    case LABEL_FOR_NEXT:
      printf("for_next$%lu", id);
      break;
    case LABEL_FOR_END:
      printf("for_end$%lu", id);
      break;
    // Built-in
    case LABEL_READNUM_OK:
      printf("readnum_ok$%lu", id);
      break;
    case LABEL_TOSTR_END:
      printf("tostr_end$%lu", id);
      break;
    case LABEL_TOSTR_TRUE:
      printf("tostr_true$%lu", id);
      break;
    // Member
    case LABEL_FLOOR_END:
      printf("floor_end$%lu", id);
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_internal_label: unsupported internal_label_type.");
      break;
  }
}

void cg_lit(ast_node_t* lit_node) {
  // `data_type` decides which member of the union is valid
  switch (lit_node->data_type) {
    case BOOL:
      cg_const_bool(lit_node->data.lit.bool_val);
      break;
    case DOUBLE:
      cg_const_double(lit_node->data.lit.double_val);
      break;
    case INT:
      cg_const_int(lit_node->data.lit.int_val);
      break;
    case STRING:
      cg_const_string(lit_node->data.lit.str_val);
      break;
    case UNIT:
      cg_const_unit();
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_lit: unsupported literal/constant.");
      return;
      break;
  }
}

void cg_const_bool(bool value) {
  if (value) {
    printf("bool@true");
  } else {
    printf("bool@false");
  }
}

void cg_const_double(double value) { printf("float@%a", value); }

void cg_const_int(long long value) { printf("int@%lld", value); }

void cg_const_string(const char* string) {
  if (string == NULL) {
    error_exit(ERR_INTERNAL, "cg_const_string: argument cannot be NULL.");
  }

  printf("string@");

  // Apply special rules for some characters
  for (int i = 0; string[i] != '\0'; i++) {
    unsigned char c = (unsigned char)string[i];
    if (c <= 32 || c == 35 || c == 92) {
      // Escape sequence made of exactly three digits
      printf("\\%03d", c);
    } else {
      // Normal character
      printf("%c", c);
    }
  }
}

void cg_const_unit(void) { printf("nil@nil"); }

// ------------------
// BUILT-IN FUNCTIONS
// ------------------

void cg_builtin_readNum(symbol_type_t read_type) {
  const unsigned long id = new_id();

  switch (read_type) {
    case DOUBLE:
      printf(
          "READ %s float\n"
          "JUMPIFNEQ ",
          GV_TMP1);
      cg_internal_label(LABEL_READNUM_OK, id);
      printf(" %s ", GV_TMP1);
      cg_const_unit();
      printf("\nMOVE %s ", GV_TMP1);
      cg_const_double(0.0);
      printf("\n");
      cg_def_internal_label(LABEL_READNUM_OK, id);
      printf("PUSHS %s\n", GV_TMP1);
      break;
    case INT:
      printf(
          "READ %s int\n"
          "JUMPIFNEQ ",
          GV_TMP1);
      cg_internal_label(LABEL_READNUM_OK, id);
      printf(" %s ", GV_TMP1);
      cg_const_unit();
      printf("\nMOVE %s ", GV_TMP1);
      cg_const_int(0);
      printf("\n");
      cg_def_internal_label(LABEL_READNUM_OK, id);
      printf("PUSHS %s\n", GV_TMP1);
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_builtin_readNum: unknown data type.");
      break;
  }
}

void cg_builtin_toStr(symbol_type_t conversion_type) {
  switch (conversion_type) {
    case INT:
      printf("INT2STRS\n");
      break;
    case DOUBLE:
      printf("FLOAT2STRS\n");
      break;
    case STRING:
      // Nothing to do
      break;
    case UNIT:
      // Throw the value away and push "()"
      printf(
          "POPS %s\n"
          "PUSHS ",
          GV_TMP1);
      cg_const_string("()");
      printf("\n");
      break;
    case BOOL: {
      const unsigned long id = new_id();
      printf(
          "POPS %s\n"
          "JUMPIFEQ ",
          GV_TMP1);
      cg_internal_label(LABEL_TOSTR_TRUE, id);
      printf(" %s ", GV_TMP1);
      cg_const_bool(true);
      printf("\nPUSHS ");
      cg_const_string("false");
      printf("\nJUMP ");
      cg_internal_label(LABEL_TOSTR_END, id);
      printf("\n");
      cg_def_internal_label(LABEL_TOSTR_TRUE, id);
      printf("PUSHS ");
      cg_const_string("true");
      printf("\n");
      cg_def_internal_label(LABEL_TOSTR_END, id);
      break;
    }
    default:
      error_exit(ERR_INTERNAL, "cg_builtin_toStr: unknown data type for toStr built-in function.");
      break;
  }
}

void cg_def_builtin_subStr(void) {
  printf(
      "## [BUILT-IN FUNCTION $subStr]\n"
      "LABEL $subStr\n"
      "PUSHFRAME\n"
      "# Local variables\n"
      "DEFVAR LF@subStr_end\n"
      "POPS LF@subStr_end\n"
      "DEFVAR LF@subStr_start\n"
      "POPS LF@subStr_start\n"
      "DEFVAR LF@subStr_value\n"
      "POPS LF@subStr_value\n"
      "DEFVAR LF@subStr_bool\n"
      "DEFVAR LF@subStr_len\n"
      "DEFVAR LF@subStr_i\n"
      "MOVE LF@subStr_i LF@subStr_start\n"
      "DEFVAR LF@subStr_cat_char\n"
      "DEFVAR LF@subStr_result\n"
      "MOVE LF@subStr_result ");
  cg_const_string("");  // Default value is empty string
  // VALIDATE
  printf(
      "\n\n# Check if values are correct\n"
      // 1. Check (start < 0)
      "LT LF@subStr_bool LF@subStr_start ");
  cg_const_int(0);
  printf("\nJUMPIFEQ $subStr$err LF@subStr_bool ");
  cg_const_bool(true);
  // 2. Check (end < 0)
  printf("\nLT LF@subStr_bool LF@subStr_end ");
  cg_const_int(0);
  printf("\nJUMPIFEQ $subStr$err LF@subStr_bool ");
  cg_const_bool(true);
  // 3. Check (start > end)
  printf(
      "\nGT LF@subStr_bool LF@subStr_start LF@subStr_end\n"
      "JUMPIFEQ $subStr$err LF@subStr_bool ");
  cg_const_bool(true);
  // 4. Check (start >= strLength(value))
  printf(
      "\nSTRLEN LF@subStr_len LF@subStr_value\n"
      "LT LF@subStr_bool LF@subStr_start LF@subStr_len\n"
      "NOT LF@subStr_bool LF@subStr_bool\n"
      "JUMPIFEQ $subStr$err LF@subStr_bool ");
  cg_const_bool(true);
  // 5. Check (end > strLength(value))
  printf(
      "\nGT LF@subStr_bool LF@subStr_end LF@subStr_len\n"
      "JUMPIFEQ $subStr$err LF@subStr_bool ");
  cg_const_bool(true);
  printf("\nJUMP $subStr$check_end\n");
  printf(
      "LABEL $subStr$err\n"
      "EXIT ");
  cg_const_int(40);
  printf(
      "\nLABEL $subStr$check_end\n"
      "\n"
      // OPERATION
      "LABEL $subStr$op_cycle_start\n"
      "JUMPIFEQ $subStr$op_cycle_end LF@subStr_i LF@subStr_end\n"
      "GETCHAR LF@subStr_cat_char LF@subStr_value LF@subStr_i\n"
      "CONCAT LF@subStr_result LF@subStr_result LF@subStr_cat_char\n"
      "ADD LF@subStr_i LF@subStr_i ");
  cg_const_int(1);
  printf(
      "\nJUMP $subStr$op_cycle_start\n"
      // END
      "LABEL $subStr$op_cycle_end\n"
      "\n"
      "PUSHS LF@subStr_result\n"
      "POPFRAME\n"
      "RETURN\n"
      "\n");
}

void cg_def_builtin_ord(void) {
  printf(
      "## [BUILT-IN FUNCTION $ord]\n"
      "LABEL $ord\n"
      "PUSHFRAME\n"
      "# Local variables\n"
      "DEFVAR LF@ord_index\n"
      "POPS LF@ord_index\n"
      "DEFVAR LF@ord_value\n"
      "POPS LF@ord_value\n"
      "DEFVAR LF@ord_len\n"
      "STRLEN LF@ord_len LF@ord_value\n"
      "DEFVAR LF@ord_bool\n"
      "DEFVAR LF@ord_result\n"
      "MOVE LF@ord_result ");
  cg_const_int(-1);
  printf("\n\n");
  // FALLBACK
  // 1. Check (empty string)
  printf(
      "# Check fallback\n"
      "JUMPIFEQ $ord$end LF@ord_len ");
  cg_const_int(0);
  // 2. Check (index out of array)
  // 2.1 ord_index must be greater or equal 0 (or it cannot be less than 0)
  printf("\nLT LF@ord_bool LF@ord_index ");
  cg_const_int(0);
  printf("\nJUMPIFEQ $ord$end LF@ord_bool ");
  cg_const_bool(true);
  // 2.2 ord_index < ord_len
  printf(
      "\nLT LF@ord_bool LF@ord_index LF@ord_len\n"
      "JUMPIFEQ $ord$end LF@ord_bool ");
  cg_const_bool(false);
  // OPERATION
  printf(
      "\nSTRI2INT LF@ord_result LF@ord_value LF@ord_index\n"
      "\n"
      "LABEL $ord$end\n"
      "PUSHS LF@ord_result\n"
      "POPFRAME\n"
      "RETURN\n"
      "\n");
}
