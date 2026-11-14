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

void cg_start(ast_node_t* root) {
  if (root == NULL) {
    error_exit(ERR_INTERNAL, "cg_start: root is NULL.");
  }

  ast_node_t* current = root->data.program.first;

  // CODEGEN START
  printf(".IFJcode26\n");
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

  printf("# [PROGRAM FUNCTIONS]\n");
  // Generate every function of the program
  current = root->data.program.first;
  while (current != NULL) {
    cg_func(current);
    current = current->next;
  }
}

void cg_func(ast_node_t* func_node) {
  const char* func_name = func_node->data.func.symbol->identifier;
  printf("# [FUNCTION %s]\n", func_name);
  printf("LABEL %s\n", func_name);
  printf("PUSHFRAME\n");
  printf("# Return variable\n");
  printf("DEFVAR LF@%%ret\n");
  printf("# Local variables\n");
  cg_func_defvars(func_node->data.func.body);  // Print every local variable definition
  printf("# Statement block of the function\n");
  cg_block(func_node->data.func.body);  // Print entire function statement block
  // TODO %ret
  printf("POPFRAME\n");
  printf("RETURN\n");
  printf("\n");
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
    // TODO other AST_*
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
    default:
      fprintf(stderr, "UNSUPPORTED STATEMENT!");
      return;
      break;
  }
}

void cg_var(frame_type frame, const char* var_name, unsigned long scope) {
  // Exit with error if var_name is NULL or empty
  if (var_name == NULL || !strcmp(var_name, "")) {
    error_exit(ERR_INTERNAL, "cg_var: var_name cannot be NULL or empty.");
  }

  switch (frame) {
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
