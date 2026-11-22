// IFJ26 compiler
/**
 * @file expr_parser.h
 * @brief Header file for precedential analysis
 * @author Dominik Vattai (xvattad00)
 */
#ifndef EXPR_PARSER_H
#define EXPR_PARSER_H

#include <stdbool.h>
#include <stdint.h>

#include "ast.h"
#include "lexer.h"
#include "stack.h"
#include "symtable.h"

/**
 * @brief Precedential analysis parser
 * @param lexer pointer to lexer
 * @param symtable pointer to symtable node
 * @param token_stack Stack with tokens read
 * @param is_ending_token function passed from parser, returns true when token can end the expression
 * @return AST root node of the parsed expression, ending token will be pushed back in token_stack
 */
ast_node_t* parse_expr(lexer_t* lexer, symtable_node_t* symtable, stack_t* token_stack,
                       bool (*is_ending_token)(token_t));

#endif
