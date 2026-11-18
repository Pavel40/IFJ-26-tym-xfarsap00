// IFJ26 compiler
/**
 * @file parser.h
 * @brief Main parser header.
 * @author Pavel Farsa (xfarsap00)
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "lexer.h"
#include "symtable.h"

/**
 * @brief Processes tokens from the lexer, fills the symtable and the builds the AST.
 */
void parse(lexer_t* lexer_struct, symtable_node_t* symtable_tree, ast_node_t* ast);

#endif
