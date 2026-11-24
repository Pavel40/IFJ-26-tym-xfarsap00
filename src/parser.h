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
#include "stack.h"
#include "symtable.h"

/**
 * @brief Processes tokens from the lexer, fills the symtable and the builds the AST.
 * @param lexer_struct
 * @param symtable_tree root symtable node
 * @param ast root AST node
 */
void parse(lexer_t* lexer_struct, symtable_node_t* symtable_tree, ast_node_t* ast);

/**
 * @brief Analyzes a block. Called by the expression analyzer for blocks in expression if statements.
 * @param lexer_struct
 * @param block_scope symtable node of the block
 * @param read_tokens stack of tokens already read from the lexer needed for the block analysis
 * @return AST node of the parsed block
 * @note Expects T_EOL at the top of the read_tokens stack. Called during parse(). Consumes tokens from the stack and
 * the lexer until the block's T_DEDENT.
 */
ast_node_t* parse_block(lexer_t* lexer_struct, symtable_node_t* block_scope, stack_t* read_tokens);

#endif
