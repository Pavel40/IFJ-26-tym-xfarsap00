// IFJ26 compiler
/**
 * @file codegen.c
 * @brief Module for code generator.
 * @author Jindřich Šmíd (xsmidji00)
 */

#include "codegen.h"

#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "ast.h"
#include "error.h"

// =======
// DEFINES
// =======

// SPECIAL VARIABLES
// These are not printed with the cg_var function
// because they are special variables with no scope.
#define VAR_NAME_RET "%ret"

// TMP are for immediate use only. There shouldn't be any other operation happening
// that could rewrite these values for a different operation.
#define GV_TMP1 "GF@%tmp1"
#define GV_TMP2 "GF@%tmp2"
#define GV_TMP3 "GF@%tmp3"

// FOR special variables
#define VAR_NAME_FOR_END "%for_end"
#define VAR_NAME_FOR_STEP "%for_step"
#define VAR_NAME_FOR_LIST "%for_list"
#define VAR_NAME_FOR_IDX "%for_idx"

// ================
// GLOBAL VARIABLES
// ================

static bool is_func_unit = false;

// ================
// STATIC FUNCTIONS
// ================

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

// ================
// PUBLIC FUNCTIONS
// ================

// -------
// GENERAL
// -------

void cg_start(ast_node_t* root) {
  if (root == NULL) {
    error_exit(ERR_INTERNAL, "cg_start: root is NULL.");
  }

  ast_node_t* current = root->data.program.first;

  // CODEGEN START
  printf(
      ".IFJcode26\n"
      "\n");

  printf(
      "# [GLOBAL VARIABLES]\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "\n",
      GV_TMP1, GV_TMP2, GV_TMP3);

  // Get MAIN function name
  const char* main_name = NULL;
  // For every function in the top of the tree
  while (current != NULL) {
    // See if it is MAIN
    if (current->data.func.symbol->is_main_function) {
      // If it is save its name
      main_name = current->data.func.symbol->identifier;
      break;
    }
    current = current->next;
  }

  // MAIN ENTRY
  printf(
      "# [MAIN ENTRY]\n"
      "CREATEFRAME\n"
      "CALL %s\n",
      main_name);

  printf("EXIT ");
  cg_const_int(0);
  printf("\n\n");

  // BUILT-IN FUNCTIONS GENERATION
  printf("# [BUILT-IN FUNCTIONS]\n");
  cg_def_builtin_ord();
  cg_def_builtin_subStr();
  cg_list_toStr();
  cg_list_slice();
  cg_list_concat();
  cg_list_range();

  // PROGRAM FUNCTIONS GENERATION
  printf("# [PROGRAM FUNCTIONS]\n");
  // Generate every function of the program
  current = root->data.program.first;
  while (current != NULL) {
    cg_func(current);
    current = current->next;
  }
}

void cg_func(ast_node_t* func_node) {
  func_t current_func = func_node->data.func;               // Structure with the current function
  const char* func_name = current_func.symbol->identifier;  // Current function name

  // Determine if the function type is UNIT.
  // This is for overwriting the return value to `nil@nil`.
  is_func_unit = (current_func.symbol->type == UNIT);

  // FUNCTION START
  printf(
      "## [FUNCTION %s]\n"
      "LABEL %s\n"
      "PUSHFRAME\n",
      func_name, func_name);

  // DEFINE FUNCTION's VARIABLES
  printf(
      "# Return variable\n"
      "DEFVAR LF@%s\n"
      "# Local variables\n",
      VAR_NAME_RET);
  cg_func_defvars(current_func.body);  // Print every local variable definition

  // FUNCTION BLOCK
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

  // Pre-define variables based on it's node type
  // Step down...
  switch (node->node_type) {
    case AST_BLOCK: {
      ast_node_t* current = node->data.block.first;
      // For each node (statement) in the block call this function and decide again
      while (current != NULL) {
        cg_func_defvars(current);
        current = current->next;
      }
      break;
    }
    case AST_ASSIGN:
      // Evaluate the assigned expression
      cg_func_defvars(node->data.assign.expr);
      break;
    case AST_DEF_VAR: {
      // Print normal variable definition
      const char* var_name = node->data.def.symbol->identifier;
      unsigned long scope = node->data.def.symbol->symtable_node->id;

      printf("DEFVAR ");
      cg_var(FRAME_L, var_name, scope);
      printf("\n");

      // Evaluate the initial value
      cg_func_defvars(node->data.def.init);
      break;
    }
    case AST_IF:
      // ...into the conditions and both branches
      cg_func_defvars(node->data.if_stmt.cond);
      cg_func_defvars(node->data.if_stmt.then_branch);
      cg_func_defvars(node->data.if_stmt.else_branch);
      break;
    case AST_WHILE:
      // ...into the condition and body
      cg_func_defvars(node->data.while_stmt.cond);
      cg_func_defvars(node->data.while_stmt.body);
      break;
    case AST_RETURN:
      // ...into the return value
      cg_func_defvars(node->data.return_stmt.value);
      break;
    case AST_BIN_OP:
      // ...into both operands
      cg_func_defvars(node->data.bin_op.left_operand);
      cg_func_defvars(node->data.bin_op.right_operand);
      break;
    case AST_UNARY_OP:
      // ...into the operand
      cg_func_defvars(node->data.unary_op.operand);
      break;
    case AST_CALL: {
      ast_node_t* current_arg = node->data.call.first_arg;
      // For each function argument
      while (current_arg != NULL) {
        // ...into the argument
        cg_func_defvars(current_arg);
        current_arg = current_arg->next;
      }
      break;
    }
    case AST_EXPR_STMT:
      // ...into the expression
      cg_func_defvars(node->data.expr_stmt.expr);
      break;
    case AST_CONVERSION:
      // ...into the conversion operand
      cg_func_defvars(node->data.conversion.operand);
      break;
    case AST_MEMBER: {
      // ...into the member expression
      cg_func_defvars(node->data.member.expr);
      // ...into every argument
      ast_node_t* current_argument = node->data.member.arguments;
      while (current_argument != NULL) {
        cg_func_defvars(current_argument);
        current_argument = current_argument->next;
      }
      break;
    }
    case AST_RANGE:
      // ...into the range variables (from/to/step)
      cg_func_defvars(node->data.range.from);
      cg_func_defvars(node->data.range.to);
      cg_func_defvars(node->data.range.step);
      break;
    case AST_FOR: {
      unsigned long id = node->data.for_stmt.scope->id;
      for_stmt_t for_stmt = node->data.for_stmt;

      // ...into guard, source and body
      cg_func_defvars(for_stmt.guard);
      cg_func_defvars(for_stmt.source);
      cg_func_defvars(for_stmt.body);

      // Control variable
      printf("DEFVAR ");
      cg_var(FRAME_L, for_stmt.symbol->identifier, for_stmt.symbol->symtable_node->id);
      printf("\n");

      // End variable
      printf("DEFVAR ");
      cg_var(FRAME_L, VAR_NAME_FOR_END, id);
      printf("\n");

      // If the source is List...
      if(node->data.for_stmt.source->node_type != AST_RANGE) {
        // ...then just define the LIST and INDEX variable...
        // List
        printf("DEFVAR ");
        cg_var(FRAME_L, VAR_NAME_FOR_LIST, id);
        printf("\n");

        // Idx
        printf("DEFVAR ");
        cg_var(FRAME_L, VAR_NAME_FOR_IDX, id);
        printf("\n");
      } else {
        // ...otherwise just define the step variable
        // Step variable
        printf("DEFVAR ");
        cg_var(FRAME_L, VAR_NAME_FOR_STEP, id);
        printf("\n");

      }

      break;
    }
    case AST_LIST: {
      // ...into every item of the list
      ast_node_t* current_list_var = node->data.list.first;
      while (current_list_var != NULL) {
        cg_func_defvars(current_list_var);
        current_list_var = current_list_var->next;
      }
      break;
    }
    case AST_LIST_INDEX:
      // ...into the index and list
      cg_func_defvars(node->data.list_index.index);
      cg_func_defvars(node->data.list_index.list);
      break;
    default:
      // Anything else shouldn't have variables inside it so just return back
      return;
      break;
  }
}

void cg_block(ast_node_t* block_node) {
  // TODO maybe block cannot be null so maybe remove this?
  if (block_node == NULL) {
    return;
  }

  ast_node_t* current = block_node->data.block.first;
  // For every statement function
  while (current != NULL) {
    // Evaluate the statement
    cg_statement(current);
    current = current->next;
  }
}

void cg_statement(ast_node_t* statement_node) {
  // TODO maybe statement cannote be NULL so remove this?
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
      // Call special function for IF handling
      cg_if(statement_node);
      break;
    case AST_WHILE:
      // Call special function for WHILE handling
      cg_while(statement_node);
      break;
    case AST_RETURN: {
      ast_node_t* ret_val = statement_node->data.return_stmt.value;

      // If there is a returning value
      if (ret_val != NULL) {
        // POP it into the returning variable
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

      // POP the current frame and return
      printf(
          "POPFRAME\n"
          "RETURN\n");
      break;
    }
    case AST_EXPR_STMT:
      // Evaluate the expression statement
      cg_expression(statement_node->data.expr_stmt.expr);

      // Saving it to ret for a case when this expression statement is last statement.
      printf("POPS LF@%s\n", VAR_NAME_RET);
      break;
    case AST_FOR:
      // Call special function for FOR LOOP handling
      // Decide if it is the normal or list version base on the node_type of the source
      if(statement_node->data.for_stmt.source->node_type == AST_RANGE) {
        // Normal version
        cg_for(statement_node);
      } else {
        // List version
        cg_list_for(statement_node);
      }
      break;
    default:
      // Any other type shouldn't be supported and should exit with an error
      error_exit(ERR_INTERNAL, "cg_statement: unsupported statement type.");
      return;
      break;
  }
}

// -------------------------
// STATEMENTS AND CONSTRUCTS
// -------------------------

void cg_if(ast_node_t* if_node) {
  if_stmt_t current_if = if_node->data.if_stmt;
  const unsigned long current_if_id = new_id();

  // IF CONDITION EVALUATION
  cg_expression(current_if.cond);
  // POP the evaluation into the temporary variable
  printf("POPS %s\n", GV_TMP1);

  // Decide which branch to go to
  printf("JUMPIFNEQ ");
  // Decide the JUMP based on existence of other branches
  if (current_if.else_branch == NULL) {
    // Jump to END if there is no ELSE
    cg_internal_label(LABEL_IF_END, current_if_id);
  } else {
    // Jump to ELSE if there is an ELSE
    cg_internal_label(LABEL_IF_ELSE, current_if_id);
  }
  printf(" %s ", GV_TMP1);
  cg_const_bool(true);
  printf("\n");

  // IF BLOCK
  cg_block(current_if.then_branch);

  // ELSE BLOCK
  // Generate ELSE block only if it exists
  if (current_if.else_branch != NULL) {
    // If there is an ELSE block
    // the IF block should jump to the end after its execution.
    printf("JUMP ");
    cg_internal_label(LABEL_IF_END, current_if_id);
    printf("\n");

    cg_def_internal_label(LABEL_IF_ELSE, current_if_id);

    // Decide if ELSE branch is another IF branch or just ELSE
    if (current_if.else_branch->node_type == AST_IF) {
      // If it is IF start generation of IF within ELSE of an IF
      cg_if(current_if.else_branch);
    } else {
      // If it is ELSE just generate the block
      cg_block(current_if.else_branch);
    }
  }

  // END OF IF
  cg_def_internal_label(LABEL_IF_END, current_if_id);
}

void cg_while(ast_node_t* while_node) {
  while_stmt_t current_while = while_node->data.while_stmt;
  const unsigned long current_while_id = new_id();

  // WHILE TOP
  cg_def_internal_label(LABEL_WHILE_START, current_while_id);

  // WHILE CONDITION EVALUATION
  // Evalueate the expression
  cg_expression(current_while.cond);

  // POP the evaluation and save it into the temp variable
  printf("POPS %s\n", GV_TMP1);

  // Skip the body if the condition isn't true
  printf("JUMPIFNEQ ");
  cg_internal_label(LABEL_WHILE_END, current_while_id);
  printf(" %s ", GV_TMP1);
  cg_const_bool(true);
  printf("\n");

  // BODY
  cg_block(current_while.body);

  // BOTTOM
  // Jump back to the beginning
  printf("JUMP ");
  cg_internal_label(LABEL_WHILE_START, current_while_id);
  printf("\n");

  cg_def_internal_label(LABEL_WHILE_END, current_while_id);
}

void cg_for(ast_node_t* for_node) {
  for_stmt_t current_for_stmt = for_node->data.for_stmt;
  ast_node_t* current_for_source = current_for_stmt.source;

  const char* control_var_name = current_for_stmt.symbol->identifier;
  const unsigned long control_var_scope = current_for_stmt.symbol->symtable_node->id;

  const unsigned long current_for_scope_id = current_for_stmt.scope->id;
  const unsigned long current_for_label_id = new_id();

  // TOP
  // Evaluate From/To/Step and POP the into the local variables
  // From (control value)
  cg_expression(current_for_source->data.range.from);

  printf("POPS ");
  cg_var(FRAME_L, control_var_name, control_var_scope);
  printf("\n");

  // To
  cg_expression(current_for_source->data.range.to);

  printf("POPS ");
  cg_var(FRAME_L, VAR_NAME_FOR_END, current_for_scope_id);
  printf("\n");

  // Step
  if (current_for_source->data.range.step != NULL) {
    // Evaluate the expression
    cg_expression(current_for_source->data.range.step);

    // POP the evaluation into STEP variable
    printf("POPS ");
    cg_var(FRAME_L, VAR_NAME_FOR_STEP, current_for_scope_id);
    printf("\n");

  } else {
    // If the step wasn't specified it's automatically 1
    printf("MOVE ");
    cg_var(FRAME_L, VAR_NAME_FOR_STEP, current_for_scope_id);
    printf(" ");
    cg_const_int(1);
    printf("\n");
  }

  // Check if the step is 0
  // Jump over the exit if it isn't
  printf("JUMPIFNEQ ");
  cg_internal_label(LABEL_FOR_STEP_CHECK, current_for_label_id);
  printf(" ");
  cg_var(FRAME_L, VAR_NAME_FOR_STEP, current_for_scope_id);
  printf(" ");
  cg_const_int(0);
  printf("\n");

  // EXIT with 40 if it is
  printf("EXIT ");
  cg_const_int(40);
  printf("\n");

  // CYCLE START
  cg_def_internal_label(LABEL_FOR_STEP_CHECK, current_for_label_id);

  // CONDITIONS CHECK
  // Check if the step is negative
  printf("LT %s ", GV_TMP1);
  cg_var(FRAME_L, VAR_NAME_FOR_STEP, current_for_scope_id);
  printf(" ");
  cg_const_int(0);
  printf("\n");

  // Jump to negative step check the STEP is negative
  printf("JUMPIFEQ ");
  cg_internal_label(LABEL_FOR_NEG_STEP_CHECK, current_for_label_id);
  printf(" %s ", GV_TMP1);
  cg_const_bool(true);
  printf("\n");

  // STEP > 0 (positive step)
  if (current_for_source->data.range.include_end) {
    // TO - (i <= end) = !(i > end)
    printf("GT %s ", GV_TMP1);
    cg_var(FRAME_L, control_var_name, control_var_scope);
    printf(" ");
    cg_var(FRAME_L, VAR_NAME_FOR_END, current_for_scope_id);
    printf("\n");

    printf("NOT %s %s\n", GV_TMP1, GV_TMP1);
  } else {
    // UNTIL - (i < end)
    printf("LT %s ", GV_TMP1);
    cg_var(FRAME_L, control_var_name, control_var_scope);
    printf(" ");
    cg_var(FRAME_L, VAR_NAME_FOR_END, current_for_scope_id);
    printf("\n");
  }

  // Skip the negative step check if the STEP is positive
  printf("JUMP ");
  cg_internal_label(LABEL_FOR_CHECK_DONE, current_for_label_id);
  printf("\n");

  // STEP < 0 (negative step)
  cg_def_internal_label(LABEL_FOR_NEG_STEP_CHECK, current_for_label_id);
  if (current_for_source->data.range.include_end) {
    // TO - (end <= i) = !(end > i)
    printf("LT %s ", GV_TMP1);
    cg_var(FRAME_L, control_var_name, control_var_scope);
    printf(" ");
    cg_var(FRAME_L, VAR_NAME_FOR_END, current_for_scope_id);
    printf("\n");

    printf("NOT %s %s\n", GV_TMP1, GV_TMP1);
  } else {
    // UNTIL - (end < i)
    printf("GT %s ", GV_TMP1);
    cg_var(FRAME_L, control_var_name, control_var_scope);
    printf(" ");
    cg_var(FRAME_L, VAR_NAME_FOR_END, current_for_scope_id);
    printf("\n");
  }
  cg_def_internal_label(LABEL_FOR_CHECK_DONE, current_for_label_id);

  printf("JUMPIFNEQ ");
  cg_internal_label(LABEL_FOR_END, current_for_label_id);
  printf(" %s ", GV_TMP1);
  cg_const_bool(true);
  printf("\n");
  // ...Step check completed

  // GUARD CHECK
  // If there are any guards...
  if (current_for_stmt.guard != NULL) {
    // Guard is one big expression concatenated with ANDs
    cg_expression(current_for_stmt.guard);

    // POP the evaluation to the temp variable
    printf("POPS %s\n", GV_TMP1);

    // Just skip this iteration, don't end the cycle
    printf("JUMPIFNEQ ");
    cg_internal_label(LABEL_FOR_NEXT, current_for_label_id);
    printf(" %s ", GV_TMP1);
    cg_const_bool(true);
    printf("\n");
  }

  // BODY
  cg_block(current_for_stmt.body);

  // APPLY STEP
  cg_def_internal_label(LABEL_FOR_NEXT, current_for_label_id);
  printf("ADD ");
  cg_var(FRAME_L, control_var_name, control_var_scope);
  printf(" ");
  cg_var(FRAME_L, control_var_name, control_var_scope);
  printf(" ");
  cg_var(FRAME_L, VAR_NAME_FOR_STEP, current_for_scope_id);
  printf("\n");

  // BOTTOM
  printf("JUMP ");
  cg_internal_label(LABEL_FOR_STEP_CHECK, current_for_label_id);
  printf("\n");

  cg_def_internal_label(LABEL_FOR_END, current_for_label_id);
}

// -----------
// EXPRESSIONS
// -----------

void cg_expression(ast_node_t* expr_node) {
  // TODO maybe expr_node cannot be NULL
  if (expr_node == NULL) {
    return;
  }

  // Every branch must (EXCEPTIONs exist) leave exactly one value on the data stack
  switch (expr_node->node_type) {
    case AST_LIT:

      printf("PUSHS ");
      cg_lit(expr_node);
      printf("\n");

      break;
    case AST_VAR: {
      const char* var_name = expr_node->data.var.symbol->identifier;
      unsigned long var_scope = expr_node->data.var.symbol->symtable_node->id;

      printf("PUSHS ");
      cg_var(FRAME_L, var_name, var_scope);
      printf("\n");

      break;
    }
    case AST_IF:
      // With CONTROL extension IF can be expression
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
      // Apply the conversion directly on the stack
      printf("INT2FLOATS\n");
      break;
    case AST_CALL:
      cg_call(expr_node);
      break;
    case AST_MEMBER:
      cg_member(expr_node);
      break;
    case AST_RANGE:
      // EXCEPTION
      // This is for AST_MEMBER_TO_LIST and List.range()
      printf("PUSHS ");
      if (expr_node->data.range.include_end) {
        cg_const_bool(true);
      } else {
        cg_const_bool(false);
      }
      printf("\n");

      cg_expression(expr_node->data.range.from);
      cg_expression(expr_node->data.range.to);

      // Step doesn't have to be specified
      if (expr_node->data.range.step != NULL) {
        cg_expression(expr_node->data.range.step);
      } else {
        printf("PUSHS ");
        cg_const_int(1);
        printf("\n");
      }
      break;
    case AST_LIST:
      // This case should be only called when the list is being initialized
      cg_list(expr_node);
      break;
    case AST_LIST_INDEX: {
      cg_list_index(expr_node);
      break;
    }
    default:
      error_exit(ERR_INTERNAL, "cg_expression: unsupported expression.");
      break;
  }
}

void cg_if_expr(ast_node_t* if_expr_node) {
  if_stmt_t current_if_expr = if_expr_node->data.if_stmt;
  const unsigned long current_id = new_id();

  // IF CONDITION EVALUATION
  cg_expression(current_if_expr.cond);
  printf("POPS %s\n", GV_TMP1);

  // Go to ELSE branch if the condition isn't true.
  // For IF as an expression ELSE branch is mandatory.
  printf("JUMPIFNEQ ");
  cg_internal_label(LABEL_IF_ELSE, current_id);
  printf(" %s ", GV_TMP1);
  cg_const_bool(true);
  printf("\n");

  // IF BLOCK
  cg_if_expr_branch(current_if_expr.then_branch);

  // Jump over ELSE if IF branch path was taken
  printf("JUMP ");
  cg_internal_label(LABEL_IF_END, current_id);
  printf("\n");

  // ELSE BLOCK (IF expression should always have ELSE branch)
  cg_def_internal_label(LABEL_IF_ELSE, current_id);
  cg_if_expr_branch(current_if_expr.else_branch);

  // END OF IF
  cg_def_internal_label(LABEL_IF_END, current_id);
}

void cg_if_expr_branch(ast_node_t* branch_node) {
  // If the block contains solo expression
  if (branch_node->node_type != AST_BLOCK) {
    // Just evaluate the expression and return
    cg_expression(branch_node);
    return;
  }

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

void cg_call(ast_node_t* call_node) {
  call_t current_call = call_node->data.call;

  // Push every function argument
  ast_node_t* current_arg = call_node->data.call.first_arg;
  while (current_arg != NULL) {
    cg_expression(current_arg);
    current_arg = current_arg->next;
  }

  // If the called function is a built-in function
  if (current_call.symbol->builtin_function != BUILTIN_NONE) {
    cg_builtin_call(call_node);
    return;
  }

  printf("CREATEFRAME\n");

  // Pop all parameters in reverse order
  pop_params(current_call.symbol->params);

  printf(
      "CALL %s\n"
      "PUSHS TF@%s\n",
      current_call.symbol->identifier, VAR_NAME_RET);
}

void cg_builtin_call(ast_node_t* call_node) {
  call_t current_builtin_call = call_node->data.call;

  // Needed arguments should be on the stack because of the caller.
  // Some builtin functions are implemented as an inline functions
  // and some are normal functions with CALL to LABEL.
  switch (current_builtin_call.symbol->builtin_function) {
    case BUILTIN_PRINT:
      // Convert LIST to String before printing
      if (current_builtin_call.first_arg->data_type == LIST) {
        printf(
            "CREATEFRAME\n"
            "CALL $list_toStr\n");
      }

      printf("POPS %s\n", GV_TMP1);
      if (current_builtin_call.first_arg->data_type == UNIT) {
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
      // LIST toStr
      if (current_builtin_call.first_arg->data_type == LIST) {
        printf(
            "CREATEFRAME\n"
            "CALL $list_toStr\n");
      } else {
        // Normal toStr
        cg_builtin_toStr(current_builtin_call.first_arg->data_type);
      }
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

// ----------
// OPERATIONS
// ----------

void cg_bin_logic_op(ast_node_t* blop_node) {
  // TODO should there be NULL guard?
  if (blop_node == NULL) {
    return;
  }

  // TODO comment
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
  // TODO should there be NULL guard?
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
      // Concat or Arithmetical +?
      if (left->data_type == STRING && right->data_type == STRING) {
        // ADD as CONCAT
        printf(
            "POPS %s\n"
            "POPS %s\n"
            "CONCAT %s %s %s\n"
            "PUSHS %s\n",
            GV_TMP2, GV_TMP1, GV_TMP1, GV_TMP1, GV_TMP2, GV_TMP1);
      } else {
        // ADD as ARITHMETICAL +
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
        // Division of two Integrals
        printf("IDIVS\n");
      } else {
        // Double(s)/Integral Division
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
    case AST_OP_LIST_CONCAT:
      printf(
          "CREATEFRAME\n"
          "CALL $list_concat\n");
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_bin_op: unsupported binary operation.");
      break;
  }
}

void cg_unar_op(ast_node_t* uop_node) {
  // TODO should NULL control?
  if (uop_node == NULL) {
    return;
  }

  // Evaluate the operand first
  cg_expression(uop_node->data.unary_op.operand);

  // Apply the unary operation
  switch (uop_node->data.unary_op.op) {
    // Arithmetical negation
    case AST_OP_U_NEG:
      // Negate by (-1) multiplication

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

// ----------------------
// MEMBER ACCESS (VALMEM)
// ----------------------

void cg_member(ast_node_t* member_node) {
  member_t current_member = member_node->data.member;

  // Evaluate the expression
  cg_expression(current_member.expr);

  switch (current_member.member) {
    case AST_MEMBER_TO_STR:
      // LIST toStr
      if (current_member.expr->data_type == LIST) {
        printf(
            "CREATEFRAME\n"
            "CALL $list_toStr\n");
      } else {
        // Normal toStr
        cg_builtin_toStr(current_member.expr->data_type);
      }
      break;
    case AST_MEMBER_TO_INT:
      printf("FLOAT2INTS\n");
      break;
    case AST_MEMBER_FLOOR: {
      // TODO comment
      const unsigned long id = new_id();
      printf(
          "POPS %s\n"
          "FLOAT2INT %s %s\n"
          "INT2FLOAT %s %s\n"
          "PUSHS %s\n"
          "PUSHS %s\n"
          "LTS\n",
          GV_TMP1, GV_TMP2, GV_TMP1, GV_TMP2, GV_TMP2, GV_TMP1, GV_TMP2);

      printf("PUSHS ");
      cg_const_bool(true);
      printf("\n");

      printf("JUMPIFNEQS ");
      cg_internal_label(LABEL_FLOOR_END, id);
      printf("\n");

      printf("SUB %s %s ", GV_TMP2, GV_TMP2);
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
    // LISTS
    case AST_MEMBER_HEAD: {
      // Head accesses the 0 index
      const unsigned long label_id = new_id();

      // Get the list
      printf("POPS %s\n", GV_TMP1);

      // Get the LIST size
      printf("ARRAYGET %s %s ", GV_TMP2, GV_TMP1);
      cg_const_int(0);
      printf("\n");

      // Exit with error if the LIST size is 0
      printf("JUMPIFNEQ ");
      cg_internal_label(LABEL_LIST_IDX_OK, label_id);
      printf(" %s ", GV_TMP2);
      cg_const_int(0);
      printf("\n");

      printf("EXIT ");
      cg_const_int(40);
      printf("\n");

      // Otherwise continue to get the first index
      cg_def_internal_label(LABEL_LIST_IDX_OK, label_id);

      // Get and PUSH the first item
      printf("ARRAYGET %s %s ", GV_TMP2, GV_TMP1);
      cg_const_int(1);
      printf("\n");

      printf("PUSHS %s\n", GV_TMP2);

      break;
    }
    case AST_MEMBER_TAIL: {
      // Use slice with 1 to INF
      const unsigned long label_id = new_id();

      printf("POPS %s\n", GV_TMP1);

      // Get the LIST size
      printf("ARRAYGET %s %s ", GV_TMP2, GV_TMP1);
      cg_const_int(0);
      printf("\n");

      // Exit with error if the LIST size is 0
      printf("JUMPIFNEQ ");
      cg_internal_label(LABEL_LIST_IDX_OK, label_id);
      printf(" %s ", GV_TMP2);
      cg_const_int(0);
      printf("\n");

      printf("EXIT ");
      cg_const_int(40);
      printf("\n");

      // Otherwise continue to slice
      cg_def_internal_label(LABEL_LIST_IDX_OK, label_id);

      // PUSH List
      printf("PUSHS %s\n", GV_TMP1);

      // PUSH From
      printf("PUSHS ");
      cg_const_int(1);
      printf("\n");

      // PUSH Until
      printf("PUSHS ");
      cg_const_int(LLONG_MAX);
      printf("\n");

      // Call slice
      printf(
          "CREATEFRAME\n"
          "CALL $list_slice\n");
      break;
    }
    case AST_MEMBER_TO_LIST:
      printf(
          "CREATEFRAME\n"
          "CALL $list_range\n");
      break;
    case AST_MEMBER_SLICE:
      // Evaluate From and Until
      cg_expression(current_member.arguments);
      cg_expression(current_member.arguments->next);
      printf(
          "CREATEFRAME\n"
          "CALL $list_slice\n");
      break;
    case AST_MEMBER_DROP:
      // AI-BEGIN
      // [AI generated] Claude Opus 5.5
      // Prompt: "How do I pass infinity as 'until' in drop?"
      // NOTE: Minor commentary and visual changes were applied
      // from = argument
      cg_expression(current_member.arguments);

      // until = "infinity", the subroutine clamps it to the list length
      printf("PUSHS ");
      cg_const_int(LLONG_MAX);
      printf("\n");

      printf(
          "CREATEFRAME\n"
          "CALL $list_slice\n");
      break;
      // AI-END
    case AST_MEMBER_TAKE:
      // Use the slice function with From=0...
      printf("PUSHS ");
      cg_const_int(0);
      printf("\n");

      // ...and until=argument
      cg_expression(current_member.arguments);

      printf(
          "CREATEFRAME\n"
          "CALL $list_slice\n");
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_member: unsupported member type.");
      break;
  }
}

// -----
// LISTS
// -----

void cg_list(ast_node_t* list_node) {
  list_t current_list = list_node->data.list;

  // Evaluate every LIST item
  // These should be left on the top of the data stack
  ast_node_t* current_list_item = current_list.first;
  while (current_list_item != NULL) {
    cg_expression(current_list_item);
    current_list_item = current_list_item->next;
  }

  // Create the LIST
  printf("NEWARRAY %s ", GV_TMP1);
  cg_const_int(1 + current_list.item_count);
  printf("\n");

  int current_item_count = (int)current_list.item_count;

  // First item is the size of the LIST
  printf("ARRAYSET %s ", GV_TMP1);
  cg_const_int(0);
  printf(" ");
  cg_const_int(current_item_count);
  printf("\n");

  // POP every item and add into the LIST
  for (int i = current_item_count; i > 0; i--) {
    printf("POPS %s\n", GV_TMP2);

    printf("ARRAYSET %s ", GV_TMP1);
    cg_const_int(i);
    printf(" %s", GV_TMP2);
    printf("\n");
  }

  // Leave the ARRAY address on the data stack
  printf("PUSHS %s\n", GV_TMP1);
}

void cg_list_index(ast_node_t* list_index_node) {
  list_index_t current_index = list_index_node->data.list_index;
  const unsigned long current_index_id = new_id();

  // Get the list and evaluate the index
  cg_expression(current_index.list);
  cg_expression(current_index.index);

  // POP and save the list and the index (POP in reverse order)
  printf("POPS %s\n", GV_TMP2);  // Index
  printf("POPS %s\n", GV_TMP1);  // List

  // INDEX >= 0 = !(INDEX < 0)
  printf("LT %s %s ", GV_TMP3, GV_TMP2);
  cg_const_int(0);
  printf("\n");

  printf("NOT %s %s\n", GV_TMP3, GV_TMP3);

  // JUMP to EXIT if not ok
  printf("JUMPIFNEQ ");
  cg_internal_label(LABEL_LIST_IDX_ERR, current_index_id);
  printf(" %s ", GV_TMP3);
  cg_const_bool(true);
  printf("\n");

  // INDEX < LIST.SIZE
  // Get the size from the first index
  printf("ARRAYGET %s %s ", GV_TMP3, GV_TMP1);
  cg_const_int(0);
  printf("\n");

  printf("LT %s %s %s\n", GV_TMP3, GV_TMP2, GV_TMP3);

  // Skip if ok
  printf("JUMPIFEQ ");
  cg_internal_label(LABEL_LIST_IDX_OK, current_index_id);
  printf(" %s ", GV_TMP3);
  cg_const_bool(true);
  printf("\n");

  // EXIT if not
  cg_def_internal_label(LABEL_LIST_IDX_ERR, current_index_id);
  printf("EXIT ");
  cg_const_int(40);
  printf("\n");

  // Read
  cg_def_internal_label(LABEL_LIST_IDX_OK, current_index_id);

  // Skip the LIST length index
  printf("ADD %s %s ", GV_TMP2, GV_TMP2);
  cg_const_int(1);
  printf("\n");

  // Get the index item
  printf(
      "ARRAYGET %s %s %s\n"
      "PUSHS %s\n",
      GV_TMP3, GV_TMP1, GV_TMP2, GV_TMP3);
}

void cg_list_toStr(void) {
  // LABELS
  const char* lbl_cycle_start = "$list_toStr$cycle_start";
  const char* lbl_cycle_skip_sep = "$list_toStr$cycle_skip_sep";
  const char* lbl_cycle_concat = "$list_toStr$cycle_concat";
  const char* lbl_cycle_end = "$list_toStr$cycle_end";
  const char* lbl_int = "$list_toStr$int";
  const char* lbl_float = "$list_toStr$float";
  const char* lbl_bool = "$list_toStr$bool";
  const char* lbl_bool_t = "$list_toStr$bool$true";
  const char* lbl_unit = "$list_toStr$unit";
  const char* lbl_array = "$list_toStr$array";

  // VARS
  const char* result_var = "LF@$list_toStr_result";
  const char* list_var = "LF@$list_toStr_list";
  const char* list_len_var = "LF@$list_toStr_list_len";
  const char* list_i_var = "LF@$list_toStr_i";
  const char* list_item = "LF@$list_toStr_item";
  const char* item_type = "LF@$list_toStr_item_type";
  const char* bool_var = "LF@$list_toStr_bool";

  printf(
      "## [BUILT-IN FUNCTION $list_toStr]\n"
      "LABEL $list_toStr\n"
      "PUSHFRAME\n"
      "# Local variables\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n",
      result_var, list_var, list_len_var, list_i_var, list_item, item_type, bool_var);

  // Add the prefix
  printf("MOVE %s ", result_var);
  cg_const_string("List(");
  printf("\n");

  // POP the list
  printf("POPS %s\n", list_var);

  // Get the list length from the first index
  printf("ARRAYGET %s %s ", list_len_var, list_var);
  cg_const_int(0);
  printf("\n");

  // Get the control variable
  printf("MOVE %s ", list_i_var);
  cg_const_int(1);
  printf("\n");

  // CYCLE START
  printf("LABEL %s\n", lbl_cycle_start);
  // If i > len then end the cycle
  printf("GT %s %s %s\n", bool_var, list_i_var, list_len_var);

  printf("JUMPIFEQ %s %s ", lbl_cycle_end, bool_var);
  cg_const_bool(true);
  printf("\n");

  // Skip separator for first item
  printf("JUMPIFEQ %s %s ", lbl_cycle_skip_sep, list_i_var);
  cg_const_int(1);
  printf("\n");

  printf("CONCAT %s %s ", result_var, result_var);
  cg_const_string(", ");
  printf("\n");

  printf("LABEL %s\n", lbl_cycle_skip_sep);

  // Get the item
  printf("ARRAYGET %s %s %s\n", list_item, list_var, list_i_var);

  // Decide the type and jump to it
  printf("TYPE %s %s\n", item_type, list_item);

  // JUMP
  // ...INT
  printf("JUMPIFEQ %s %s ", lbl_int, item_type);
  cg_const_string("int");
  printf("\n");
  // ...FLOAT
  printf("JUMPIFEQ %s %s ", lbl_float, item_type);
  cg_const_string("float");
  printf("\n");
  // ...BOOL
  printf("JUMPIFEQ %s %s ", lbl_bool, item_type);
  cg_const_string("bool");
  printf("\n");
  // ...UNIT
  printf("JUMPIFEQ %s %s ", lbl_unit, item_type);
  cg_const_string("nil");
  printf("\n");
  // ...ARRAY
  printf("JUMPIFEQ %s %s ", lbl_array, item_type);
  cg_const_string("array");
  printf("\n");
  // String doesn't need conversion
  printf("JUMPIFEQ %s %s ", lbl_cycle_concat, item_type);
  cg_const_string("string");
  printf("\n");

  // Conversion based on types
  // INT
  printf(
      "LABEL %s\n"
      "INT2STR %s %s\n"
      "JUMP %s\n",
      lbl_int, list_item, list_item, lbl_cycle_concat);

  // FLOAT
  printf(
      "LABEL %s\n"
      "FLOAT2STR %s %s\n"
      "JUMP %s\n",
      lbl_float, list_item, list_item, lbl_cycle_concat);

  // BOOL
  printf("LABEL %s\n", lbl_bool);

  // Evaluate as true if true
  printf("JUMPIFEQ %s %s ", lbl_bool_t, list_item);
  cg_const_bool(true);
  printf("\n");

  // Otherwise evaluate as false
  printf("MOVE %s ", list_item);
  cg_const_string("false");
  printf("\n");

  printf(
      "JUMP %s\n"
      "LABEL %s\n",
      lbl_cycle_concat, lbl_bool_t);

  printf("MOVE %s ", list_item);
  cg_const_string("true");
  printf("\n");

  printf("JUMP %s\n", lbl_cycle_concat);

  // UNIT
  printf("LABEL %s\n", lbl_unit);

  printf("MOVE %s ", list_item);
  cg_const_string("()");
  printf("\n");

  printf("JUMP %s\n", lbl_cycle_concat);

  // ARRAY
  printf(
      "LABEL %s\n"
      "CREATEFRAME\n"
      "PUSHS %s\n"
      "CALL $list_toStr\n"
      "POPS %s\n",
      lbl_array, list_item, list_item);

  // Concat the item into the List print string and continue
  printf(
      "LABEL %s\n"
      "CONCAT %s %s %s\n",
      lbl_cycle_concat, result_var, result_var, list_item);

  // Move to the next item
  printf("ADD %s %s ", list_i_var, list_i_var);
  cg_const_int(1);
  printf("\n");

  // JUMP cycle start
  printf("JUMP %s\n", lbl_cycle_start);

  // CYCLE END
  printf("LABEL %s\n", lbl_cycle_end);

  // Add the postfix
  printf("CONCAT %s %s ", result_var, result_var);
  cg_const_string(")");
  printf("\n");

  // END
  printf(
      "\n"
      "PUSHS %s\n"
      "POPFRAME\n"
      "RETURN\n"
      "\n",
      result_var);
}

void cg_list_slice(void) {
  // LABELS
  const char* lbl_from_ok = "$list_slice$from_ok";
  const char* lbl_until_ok = "$list_slice$until_ok";
  const char* lbl_new_len_ok = "$list_slice$new_len";
  const char* lbl_cycle_start = "$list_slice$cycle_start";
  const char* lbl_cycle_end = "$list_slice$cycle_end";

  // VARS
  const char* result = "LF@$list_slice_result";
  const char* list = "LF@$list_slice_list";
  const char* list_len = "LF@$list_slice_len";
  const char* list_from = "LF@$list_slice_from";
  const char* list_until = "LF@$list_slice_until";
  const char* new_list_len = "LF@$list_slice_new_len";
  const char* list_i = "LF@$list_slice_i";
  const char* current_item = "LF@$list_current_item";
  const char* list_bool = "LF@$list_slice_bool";

  printf(
      "## [BUILT-IN FUNCTION $list_slice]\n"
      "LABEL $list_slice\n"
      "PUSHFRAME\n"
      "# Local variables\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n",
      result, list, list_len, list_from, list_until, new_list_len, list_i, current_item, list_bool);

  // POP List, From and Until
  printf("POPS %s\n", list_until);
  printf("POPS %s\n", list_from);
  printf("POPS %s\n", list);

  // Get length
  printf("ARRAYGET %s %s ", list_len, list);
  cg_const_int(0);
  printf("\n");

  // Check From
  printf("LT %s %s ", list_bool, list_from);
  cg_const_int(0);
  printf("\n");

  printf("JUMPIFNEQ %s %s ", lbl_from_ok, list_bool);
  cg_const_bool(true);
  printf("\n");

  printf("MOVE %s ", list_from);
  cg_const_int(0);
  printf("\n");

  printf("LABEL %s\n", lbl_from_ok);

  // Check Until
  printf("GT %s %s %s\n", list_bool, list_until, list_len);

  printf("JUMPIFNEQ %s %s ", lbl_until_ok, list_bool);
  cg_const_bool(true);
  printf("\n");

  printf("MOVE %s %s\n", list_until, list_len);

  printf("LABEL %s\n", lbl_until_ok);

  // Calculate new len and add it (and add 1 to then len for len index)
  printf("SUB %s %s %s\n", new_list_len, list_until, list_from);

  // Zero the new len if it is negative
  printf("LT %s %s ", list_bool, new_list_len);
  cg_const_int(0);
  printf("\n");

  printf("JUMPIFNEQ %s %s ", lbl_new_len_ok, list_bool);
  cg_const_bool(true);
  printf("\n");

  printf("MOVE %s ", new_list_len);
  cg_const_int(0);
  printf("\n");

  printf("LABEL %s\n", lbl_new_len_ok);

  // Just for array creation...
  printf("ADD %s %s ", new_list_len, new_list_len);
  cg_const_int(1);
  printf("\n");

  // Create new array and add its length
  printf("NEWARRAY %s %s\n", result, new_list_len);

  // ...now rever it...
  printf("SUB %s %s ", new_list_len, new_list_len);
  cg_const_int(1);
  printf("\n");

  // Add the length as a first item
  printf("ARRAYSET %s ", result);
  cg_const_int(0);
  printf(" %s\n", new_list_len);

  // Add 1 to from because of the first index containing length
  printf("ADD %s %s ", list_from, list_from);
  cg_const_int(1);
  printf("\n");

  // Prepare the control value
  printf("MOVE %s ", list_i);
  cg_const_int(1);
  printf("\n");

  // CYCLE
  printf("LABEL %s\n", lbl_cycle_start);

  // Check condition (from <= until) = !(from > until)
  printf(
      "GT %s %s %s\n"
      "NOT %s %s\n",
      list_bool, list_from, list_until, list_bool, list_bool);

  printf("JUMPIFNEQ %s %s ", lbl_cycle_end, list_bool);
  cg_const_bool(true);
  printf("\n");

  // Move the item to the other list
  printf("ARRAYGET %s %s %s\n", current_item, list, list_from);
  printf("ARRAYSET %s %s %s\n", result, list_i, current_item);

  // Move to the next
  printf("ADD %s %s ", list_i, list_i);
  cg_const_int(1);
  printf("\n");

  printf("ADD %s %s ", list_from, list_from);
  cg_const_int(1);
  printf("\n");

  printf("JUMP %s\n", lbl_cycle_start);

  printf("LABEL %s\n", lbl_cycle_end);

  // END
  printf(
      "\n"
      "PUSHS %s\n"
      "POPFRAME\n"
      "RETURN\n"
      "\n",
      result);
}

void cg_list_concat(void) {
  // LABELS
  const char* lbl_l_cycle_start = "$list_concat$l_cycle_start";
  const char* lbl_l_cycle_end = "$list_concat$l_cycle_end";
  const char* lbl_r_cycle_start = "$list_concat$r_cycle_start";
  const char* lbl_r_cycle_end = "$list_concat$r_cycle_end";

  // VARS
  const char* result = "LF@$list_concat_result";
  const char* result_len = "LF@$list_concat_result_len";
  const char* left_list = "LF@$list_concat_left_list";
  const char* right_list = "LF@$list_concat_right_list";
  const char* l_list_len = "LF@$list_concat_l_list_len";
  const char* r_list_len = "LF@$list_concat_r_list_len";
  const char* list_i = "LF@$list_concat_i";
  const char* list_j = "LF@$list_concat_j";
  const char* current_item = "LF@$list_concat_current_item";
  const char* list_bool = "LF@$list_concat_bool";

  printf(
      "## [BUILT-IN FUNCTION $list_concat]\n"
      "LABEL $list_concat\n"
      "PUSHFRAME\n"
      "# Local variables\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n",
      result, result_len, left_list, right_list, l_list_len, r_list_len, list_i, list_j, current_item, list_bool);

  // POP the LISTS
  printf(
      "POPS %s\n"
      "POPS %s\n",
      right_list, left_list);

  // Get their length
  printf("ARRAYGET %s %s ", l_list_len, left_list);
  cg_const_int(0);
  printf("\n");

  printf("ARRAYGET %s %s ", r_list_len, right_list);
  cg_const_int(0);
  printf("\n");

  // Calculate the new LIST len
  printf("ADD %s %s %s\n", result_len, l_list_len, r_list_len);

  // Make a room for length index
  printf("ADD %s %s ", result_len, result_len);
  cg_const_int(1);
  printf("\n");

  // Create the new list
  printf("NEWARRAY %s %s\n", result, result_len);

  // Add its length to the 0 index
  printf("SUB %s %s ", result_len, result_len);
  cg_const_int(1);
  printf("\n");

  printf("ARRAYSET %s ", result);
  cg_const_int(0);
  printf(" %s\n", result_len);

  // Init control var
  printf("MOVE %s ", list_i);
  cg_const_int(1);
  printf("\n");

  // LEFT CYCLE
  // Add left LIST to the new one
  printf("LABEL %s\n", lbl_l_cycle_start);

  // Condtion (Until i > len is False || until i <= len True)
  printf("GT %s %s %s\n", list_bool, list_i, l_list_len);

  printf("JUMPIFNEQ %s %s ", lbl_l_cycle_end, list_bool);
  cg_const_bool(false);
  printf("\n");

  printf(
      "ARRAYGET %s %s %s\n"
      "ARRAYSET %s %s %s\n",
      current_item, left_list, list_i, result, list_i, current_item);

  // Inc control var
  printf("ADD %s %s ", list_i, list_i);
  cg_const_int(1);
  printf("\n");

  // Next
  printf("JUMP %s\n", lbl_l_cycle_start);

  printf("LABEL %s\n", lbl_l_cycle_end);

  // Init second control variable
  printf("MOVE %s ", list_j);
  cg_const_int(1);
  printf("\n");

  // RIGHT CYCLE
  // Add left LIST to the new one
  printf("LABEL %s\n", lbl_r_cycle_start);

  // Condtion (Until i > len is False || until i <= len True)
  printf("GT %s %s %s\n", list_bool, list_j, r_list_len);

  printf("JUMPIFNEQ %s %s ", lbl_r_cycle_end, list_bool);
  cg_const_bool(false);
  printf("\n");

  printf(
      "ARRAYGET %s %s %s\n"
      "ARRAYSET %s %s %s\n",
      current_item, right_list, list_j, result, list_i, current_item);

  // Inc control var
  printf("ADD %s %s ", list_i, list_i);
  cg_const_int(1);
  printf("\n");

  // Inc second control var
  printf("ADD %s %s ", list_j, list_j);
  cg_const_int(1);
  printf("\n");

  // Next
  printf("JUMP %s\n", lbl_r_cycle_start);

  printf("LABEL %s\n", lbl_r_cycle_end);

  // END
  printf(
      "PUSHS %s\n"
      "POPFRAME\n"
      "RETURN\n"
      "\n",
      result);
}

void cg_list_range(void) {
  // LABELS
  const char* lbl_step_not_zero = "$list_range$step_not_zero";
  const char* lbl_size_exclude_sign_neg = "$list_range$size_sign_neg";
  const char* lbl_size_exclude_done = "$list_range$size_exclude_done";
  const char* lbl_size_done = "$list_range$size_done";
  const char* lbl_cycle_start = "$list_range$cycle_start";
  const char* lbl_cycle_end = "$list_range$cycle_end";

  // VARS
  const char* result = "LF@$list_range_result";
  const char* result_len = "LF@$list_range_result_len";
  const char* list_from = "LF@$list_range_from";
  const char* list_until = "LF@$list_range_until";
  const char* list_step = "LF@$list_range_step";
  const char* list_include_end = "LF@$list_range_include_end";
  const char* list_i = "LF@$list_range_i";
  const char* list_bool = "LF@$list_range_bool";

  printf(
      "## [BUILT-IN FUNCTION $list_range]\n"
      "LABEL $list_range\n"
      "PUSHFRAME\n"
      "# Local variables\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n"
      "DEFVAR %s\n",
      result, result_len, list_from, list_until, list_step, list_include_end, list_i, list_bool);

  // POP Step, End, From and bool_include_end
  printf(
      "POPS %s\n"
      "POPS %s\n"
      "POPS %s\n"
      "POPS %s\n",
      list_step, list_until, list_from, list_include_end);

  // EXIT if the step is zero
  printf("JUMPIFNEQ %s %s ", lbl_step_not_zero, list_step);
  cg_const_int(0);
  printf("\n");

  printf("EXIT ");
  cg_const_int(40);
  printf("\n");

  printf("LABEL %s\n", lbl_step_not_zero);

  // Calculate the size before the filling cycle
  // AI-BEGIN
  // [AI generated] Claude Opus 5.5
  // Prompt: "Can you give me a formula that calculates the list size before the filling loop?"
  // Given formula:
  // n = (end - from + step) / step               ... `to`    (end included)
  // n = (end - from + step - sgn(step)) / step   ... `until` (end excluded)
  // if n < 0 then n = 0                          ... wrong direction → empty list
  // e.g. range(0, 10, 2): (10 - 0 + 2 - 1) / 2 = 5  → 0, 2, 4, 6, 8
  // NOTE: AI also suggested the IFJcode26 instruction sequence for the size
  // calculation and the fill loop; the C implementation was written manually.
  // AI-END

  // Calculate the shared part of the equation
  printf(
      "SUB %s %s %s\n"
      "ADD %s %s %s\n",
      result_len, list_until, list_from, result_len, result_len, list_step);

  // Dont exclude end if it should be included (To)
  printf("JUMPIFEQ %s %s ", lbl_size_exclude_done, list_include_end);
  cg_const_bool(true);
  printf("\n");

  printf("LT %s ", list_bool);
  cg_const_int(0);
  printf(" %s\n", list_step);

  // Positive step end exclusion
  printf("JUMPIFNEQ %s %s ", lbl_size_exclude_sign_neg, list_bool);
  cg_const_bool(true);
  printf("\n");

  printf("SUB %s %s ", result_len, result_len);
  cg_const_int(1);
  printf("\n");

  printf("JUMP %s\n", lbl_size_exclude_done);

  // Negative step end exclusion
  printf("LABEL %s\n", lbl_size_exclude_sign_neg);

  printf("SUB %s %s ", result_len, result_len);
  cg_const_int(-1);
  printf("\n");

  printf("LABEL %s\n", lbl_size_exclude_done);

  // Do the divison that is in both equations
  printf("IDIV %s %s %s\n", result_len, result_len, list_step);

  printf("LT %s %s ", list_bool, result_len);
  cg_const_int(0);
  printf("\n");

  printf("JUMPIFNEQ %s %s ", lbl_size_done, list_bool);
  cg_const_bool(true);
  printf("\n");

  printf("MOVE %s ", result_len);
  cg_const_int(0);
  printf("\n");

  printf("LABEL %s\n", lbl_size_done);

  // Create the array
  printf("ADD %s %s ", result_len, result_len);
  cg_const_int(1);
  printf("\n");

  printf("NEWARRAY %s %s\n", result, result_len);

  printf("SUB %s %s ", result_len, result_len);
  cg_const_int(1);
  printf("\n");

  // Set the array size
  printf("ARRAYSET %s ", result);
  cg_const_int(0);
  printf(" %s\n", result_len);

  // Init item_count set it to one because the cycle should start filling from index 1
  printf("MOVE %s ", list_i);
  cg_const_int(1);
  printf("\n");

  // FILL CYCLE
  printf("LABEL %s\n", lbl_cycle_start);

  // Condition check
  printf("GT %s %s %s\n", list_bool, list_i, result_len);

  printf("JUMPIFEQ %s %s ", lbl_cycle_end, list_bool);
  cg_const_bool(true);
  printf("\n");

  // Fill
  printf("ARRAYSET %s %s %s\n", result, list_i, list_from);

  // Keep track of how many items were added
  printf("ADD %s %s ", list_i, list_i);
  cg_const_int(1);
  printf("\n");

  // Move to the next step
  printf(
      "ADD %s %s %s\n"
      "JUMP %s\n",
      list_from, list_from, list_step, lbl_cycle_start);

  // CYCLE END
  printf("LABEL %s\n", lbl_cycle_end);

  // END
  printf(
      "PUSHS %s\n"
      "POPFRAME\n"
      "RETURN\n"
      "\n",
      result);
}

void cg_list_for(ast_node_t* lfor_node) {
  for_stmt_t current_for_stmt = lfor_node->data.for_stmt;
  ast_node_t* current_for_source = current_for_stmt.source;

  const char* control_var_name = current_for_stmt.symbol->identifier;
  const unsigned long control_var_scope = current_for_stmt.symbol->symtable_node->id;

  const unsigned long current_for_scope_id = current_for_stmt.scope->id;
  const unsigned long current_for_label_id = new_id();

  // TOP
  // Get the LIST
  cg_expression(current_for_source);

  printf("POPS ");
  cg_var(FRAME_L, VAR_NAME_FOR_LIST, current_for_scope_id);
  printf("\n");

  // Set the starting index (0 is arr size)
  printf("MOVE ");
  cg_var(FRAME_L, VAR_NAME_FOR_IDX, current_for_scope_id);
  printf(" ");
  cg_const_int(1);
  printf("\n");

  // Get the array size and save it as END
  printf("ARRAYGET ");
  cg_var(FRAME_L, VAR_NAME_FOR_END, current_for_scope_id);
  printf(" ");
  cg_var(FRAME_L, VAR_NAME_FOR_LIST, current_for_scope_id);
  printf(" ");                                                                                                            printf(" ");
  cg_const_int(0);
  printf("\n");

  // CYCLE START
  cg_def_internal_label(LABEL_FOR_STEP_CHECK, current_for_label_id);

  // CONDITIONS CHECK
  printf("GT %s ", GV_TMP1);
  cg_var(FRAME_L, VAR_NAME_FOR_IDX, current_for_scope_id);
  printf(" ");
  cg_var(FRAME_L, VAR_NAME_FOR_END, current_for_scope_id);
  printf("\n");

  printf("JUMPIFNEQ ");
  cg_internal_label(LABEL_FOR_END, current_for_label_id);
  printf(" %s ", GV_TMP1);
  cg_const_bool(false);
  printf("\n");

  // Get the value into the control variable
  printf("ARRAYGET ");
  cg_var(FRAME_L, control_var_name, control_var_scope);
  printf(" ");
  cg_var(FRAME_L, VAR_NAME_FOR_LIST, current_for_scope_id);
  printf(" ");
  cg_var(FRAME_L, VAR_NAME_FOR_IDX, current_for_scope_id);
  printf("\n");

  // GUARD CHECK
  // If there are any guards...
  if (current_for_stmt.guard != NULL) {
    // Guard is one big expression concatenated with ANDs
    cg_expression(current_for_stmt.guard);

    // POP the evaluation to the temp variable
    printf("POPS %s\n", GV_TMP1);

    // Just skip this iteration, don't end the cycle
    printf("JUMPIFNEQ ");
    cg_internal_label(LABEL_FOR_NEXT, current_for_label_id);
    printf(" %s ", GV_TMP1);
    cg_const_bool(true);
    printf("\n");
  }

  // BODY
  cg_block(current_for_stmt.body);

  // APPLY STEP
  cg_def_internal_label(LABEL_FOR_NEXT, current_for_label_id);

  printf("ADD ");
  cg_var(FRAME_L, VAR_NAME_FOR_IDX, current_for_scope_id);
  printf(" ");
  cg_var(FRAME_L, VAR_NAME_FOR_IDX, current_for_scope_id);
  printf(" ");
  cg_const_int(1);
  printf("\n");

  // BOTTOM
  printf("JUMP ");
  cg_internal_label(LABEL_FOR_STEP_CHECK, current_for_label_id);
  printf("\n");

  cg_def_internal_label(LABEL_FOR_END, current_for_label_id);
}

// ---------
// VARIABLES
// ---------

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

// ------
// LABELS
// ------

void cg_def_internal_label(internal_label_t internal_label_type, unsigned long id) {
  printf("LABEL ");
  cg_internal_label(internal_label_type, id);
  printf("\n");
}

void cg_internal_label(internal_label_t internal_label_type, unsigned long id) {
  switch (internal_label_type) {
    // Constructs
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
    // Logical operations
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
    // Lists
    case LABEL_LIST_IDX_ERR:
      printf("list_index_err$%lu", id);
      break;
    case LABEL_LIST_IDX_OK:
      printf("list_index_ok$%lu", id);
      break;
    default:
      error_exit(ERR_INTERNAL, "cg_internal_label: unsupported internal_label_type.");
      break;
  }
}

// ------------------
// CONSTANTS/LITERALS
// ------------------

void cg_lit(ast_node_t* lit_node) {
  lit_t current_lit = lit_node->data.lit;

  // `data_type` decides which member of the union is valid
  switch (lit_node->data_type) {
    case BOOL:
      cg_const_bool(current_lit.bool_val);
      break;
    case DOUBLE:
      cg_const_double(current_lit.double_val);
      break;
    case INT:
      cg_const_int(current_lit.int_val);
      break;
    case STRING:
      cg_const_string(current_lit.str_val);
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

  // Print the STRING char by char
  for (int i = 0; string[i] != '\0'; i++) {
    unsigned char c = (unsigned char)string[i];
    // Apply special rules for some characters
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
      // TODO comment
      printf("READ %s float\n", GV_TMP1);

      printf("JUMPIFNEQ ");
      cg_internal_label(LABEL_READNUM_OK, id);
      printf(" %s ", GV_TMP1);
      cg_const_unit();
      printf("\n");

      printf("MOVE %s ", GV_TMP1);
      cg_const_double(0.0);
      printf("\n");

      cg_def_internal_label(LABEL_READNUM_OK, id);
      printf("PUSHS %s\n", GV_TMP1);
      break;
    case INT:
      // TODO comment
      printf("READ %s int\n", GV_TMP1);

      printf("JUMPIFNEQ ");
      cg_internal_label(LABEL_READNUM_OK, id);
      printf(" %s ", GV_TMP1);
      cg_const_unit();
      printf("\n");

      printf("MOVE %s ", GV_TMP1);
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
      // String to String like that
      break;
    case UNIT:
      // Throw the value away and push "()"
      printf("POPS %s\n", GV_TMP1);

      printf("PUSHS ");
      cg_const_string("()");
      printf("\n");

      break;
    case BOOL: {
      const unsigned long id = new_id();
      printf("POPS %s\n", GV_TMP1);

      printf("JUMPIFEQ ");
      cg_internal_label(LABEL_TOSTR_TRUE, id);
      printf(" %s ", GV_TMP1);
      cg_const_bool(true);
      printf("\n");

      printf("PUSHS ");
      cg_const_string("false");
      printf("\n");

      printf("JUMP ");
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
      "DEFVAR LF@subStr_result\n");

  printf("MOVE LF@subStr_result ");
  cg_const_string("");  // Default value is empty string
  printf("\n");

  // VALIDATE
  printf(
      "\n"
      "# Check if values are correct\n");

  // 1. Check (start < 0)
  printf("LT LF@subStr_bool LF@subStr_start ");
  cg_const_int(0);
  printf("\n");

  printf("JUMPIFEQ $subStr$err LF@subStr_bool ");
  cg_const_bool(true);
  printf("\n");

  // 2. Check (end < 0)
  printf("LT LF@subStr_bool LF@subStr_end ");
  cg_const_int(0);
  printf("\n");

  printf("JUMPIFEQ $subStr$err LF@subStr_bool ");
  cg_const_bool(true);
  printf("\n");

  // 3. Check (start > end)
  printf("GT LF@subStr_bool LF@subStr_start LF@subStr_end\n");

  printf("JUMPIFEQ $subStr$err LF@subStr_bool ");
  cg_const_bool(true);
  printf("\n");

  // 4. Check (start >= strLength(value))
  printf(
      "STRLEN LF@subStr_len LF@subStr_value\n"
      "LT LF@subStr_bool LF@subStr_start LF@subStr_len\n"
      "NOT LF@subStr_bool LF@subStr_bool\n");

  printf("JUMPIFEQ $subStr$err LF@subStr_bool ");
  cg_const_bool(true);
  printf("\n");

  // 5. Check (end > strLength(value))
  printf("GT LF@subStr_bool LF@subStr_end LF@subStr_len\n");

  printf("JUMPIFEQ $subStr$err LF@subStr_bool ");
  cg_const_bool(true);
  printf("\n");

  printf("JUMP $subStr$check_end\n");
  printf("LABEL $subStr$err\n");

  printf("EXIT ");
  cg_const_int(40);
  printf("\n");

  printf(
      "LABEL $subStr$check_end\n"
      "\n"
      // OPERATION
      "LABEL $subStr$op_cycle_start\n"
      "JUMPIFEQ $subStr$op_cycle_end LF@subStr_i LF@subStr_end\n"
      "GETCHAR LF@subStr_cat_char LF@subStr_value LF@subStr_i\n"
      "CONCAT LF@subStr_result LF@subStr_result LF@subStr_cat_char\n");

  printf("ADD LF@subStr_i LF@subStr_i ");
  cg_const_int(1);
  printf("\n");

  printf(
      "JUMP $subStr$op_cycle_start\n"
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
      "DEFVAR LF@ord_result\n");

  printf("MOVE LF@ord_result ");
  cg_const_int(-1);
  printf("\n");

  // FALLBACK
  // 1. Check (empty string)
  printf("# Check fallback\n");

  printf("JUMPIFEQ $ord$end LF@ord_len ");
  cg_const_int(0);
  printf("\n");

  // 2. Check (index out of array)
  // 2.1 ord_index must be greater or equal 0 (or it cannot be less than 0)
  printf("LT LF@ord_bool LF@ord_index ");
  cg_const_int(0);
  printf("\n");

  printf("JUMPIFEQ $ord$end LF@ord_bool ");
  cg_const_bool(true);
  printf("\n");

  // 2.2 ord_index < ord_len
  printf("LT LF@ord_bool LF@ord_index LF@ord_len\n");

  printf("JUMPIFEQ $ord$end LF@ord_bool ");
  cg_const_bool(false);
  printf("\n");

  // OPERATION
  printf(
      "STRI2INT LF@ord_result LF@ord_value LF@ord_index\n"
      "LABEL $ord$end\n"
      "PUSHS LF@ord_result\n"
      "POPFRAME\n"
      "RETURN\n"
      "\n");
}
