// IFJ26 compiler
/**
 * @file semantic.h
 * @brief Semantic analyzer header.
 * @author Pavel Farsa (xfarsap00)
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

/**
 * @brief Semantically analyzes the AST. Infers types, adds conversions, finds semantic errors.
 */
void semantic_analyze(ast_node_t* ast_root);

#endif
