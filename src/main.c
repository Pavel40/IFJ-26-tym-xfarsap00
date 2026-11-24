// IFJ26 compiler
/**
 * @file main.c
 * @brief Entry point of the compiler.
 * @author Jindřich Šmíd (xsmidji00)
 * @author Pavel Farsa (xfarsap00)
 */

#include <stdio.h>

#include "ast.h"
#include "codegen.h"
#include "error.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "symtable.h"

// Prompt: "Create basic main.c implementation. It should initialize lexer, symtable tree, AST. The filled in AST should
// then be passed to the codegen."
// Model: GPT-6.1 Sol (Medium), Codex

/**
 * @brief Entry function of the compiler.
 * @return 0 on success, non-zero on error.
 */
int main(void) {
  lexer_t lexer;
  lexer_init(&lexer, stdin);

  symtable_node_t* symtable_tree = symtable_node_init(NULL);
  if (symtable_tree == NULL) {
    lexer_free(&lexer);
    error_exit(ERR_INTERNAL, "Symbol table allocation failed.");
  }

  ast_node_t* ast = ast_program(symtable_tree);
  if (ast == NULL) {
    symtable_tree_free(symtable_tree);
    lexer_free(&lexer);
    error_exit(ERR_INTERNAL, "AST allocation failed.");
  }

  parse(&lexer, symtable_tree, ast);
  semantic_analyze(ast);
  cg_start(ast);

  ast_free(ast);
  symtable_tree_free(symtable_tree);
  lexer_free(&lexer);
  return 0;
}
