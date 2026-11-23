// IFJ26 compiler
/**
 * @file semantic.c
 * @brief Implementation of the semantic analyzer.
 * @author Pavel Farsa (xfarsap00)
 */

#include "semantic.h"

#include "error.h"

void semantic_analyze(ast_node_t* ast_root) {
  // there has to be exactly one main function
  unsigned main_count = 0;

  ast_node_t* curr_node = ast_root->data.program.first;
  while (curr_node != NULL) {
    if (curr_node->data.func.symbol->is_main_function) {
      main_count++;

      // main has to have zero parameters
      if (curr_node->data.func.symbol->params != NULL) {
        error_exit(ERR_SEM_FN_ARG, "Main function has parameters.");
      }

      // the only allowed explicit return type of main is unit
      if (curr_node->data.func.symbol->type != UNIT && curr_node->data.func.symbol->type != TYPE_UNKNOWN) {
        error_exit(ERR_SEM_TYPE, "Invalid explicit main function type.");
      }
    }

    curr_node = curr_node->next;
  }

  if (main_count == 0) error_exit(ERR_SEM_NDEF, "Missing main function.");
  if (main_count != 1) error_exit(ERR_SEM_REDEF, "Main function defined more than once.");
}
