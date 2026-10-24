// IFJ26 compiler
/**
 * @file lexer.h
 * @brief Lexical analyzer and state definition.
 * @author Gregor Kubacka (xkubacg00)
 */

#ifndef LEXER_H
#define LEXER_H

#include <stdbool.h>
#include <stdio.h>

#include "tokens.h"

/**
 * @brief Initial capacity of the indentation stack, including level 0.
 * The stack doubles its capacity when it is full.
 */
#define INDENT_INITIAL_CAPACITY 16

/**
 * @brief Stores the input and current state of the lexer.
 */
typedef struct {
  FILE* input;
  int line;
  int column;
  int prev_column;
  int lookahead[2];        ///< Multi-character lookahead.
  int lookahead_count;     ///< Number of correct characters currently in the lookahead.
  int bracket_depth;       ///< Number of open brackets ' (' ' ['. 
  bool line_empty;         ///< True if the line has no tokens yet.
  bool newline_pending;    ///< True if a newline was skipped inside brackets.
  int* indent_stack;       ///< Dynamic array: spaces of each open block.
  int indent_capacity;     ///< Allocated size of indent_stack.
  int indent_top;          ///< How many blocks are open (depth).
  int pending_dedents;     ///< Number of T_DEDENT tokens left to return.
  bool has_pending_token;  ///< True if the first token of a line is saved.
  token_t pending_token;   ///< First token saved until T_INDENT/T_DEDENT is returned.
  bool saw_tab;            ///< True if a tab was found in the indentation.
  int line_indent;         ///< Number of spaces at the start of line (the line first token).
} lexer_t;

/**
 * @brief Sets up the lexer to read from given stream.
 * @param lexer lexer to initialize
 * @param input to read from
 * @note Allocates memory for the indentation stack, so lexer_free must be called when the lexer is no longer needed.
 * @note If the allocation fails the program ends with ERR_INTERNAL.
 */
void lexer_init(lexer_t* lexer, FILE* input);

/**
 * @brief Frees the memory owned by the lexer.
 * @param lexer lexer initialized by lexer_init
 * @note Frees the indentation stack and the string value of a saved first token of a line, if there is one.
 * @note Can be called right after lexer_init, even if no token was read.
 */
void lexer_free(lexer_t* lexer);

/**
 * @brief Returns the next token from the input.
 * @param lexer initialized lexer
 * @return the next token
 * @note On a lexical error the program ends with exit code 1.
 * @note After the end of input it keeps returning T_EOF.
 */
token_t get_next_token(lexer_t* lexer);

#endif

/**/