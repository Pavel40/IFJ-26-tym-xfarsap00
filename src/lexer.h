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
 * @brief Stores the input and current state of the lexer.
 */
typedef struct {
  FILE* input;
  int line;
  int column;
  int prev_column;
  int lookahead[2];      ///< Multi-character lookahead.
  int lookahead_count;   ///< Number of correct characters currently in the lookahead.
  int bracket_depth;     ///< Number of open brackets.
  bool line_empty;       ///< True if the line has no tokens yet.
  bool newline_pending;  ///< True if a newline was skipped inside brackets.
} lexer_t;

/**
 * @brief Sets up the lexer to read from given stream.
 * @param lexer lexer to initialize
 * @param input to read from
 */
void lexer_init(lexer_t* lexer, FILE* input);

/**
 * @brief Returns the next token from the input.
 * @param lexer initialized lexer
 * @return the next token
 * @note On a lexical error the program ends with exit code 1.
 * @note After the end of input it keeps returning T_EOF.
 */
token_t get_next_token(lexer_t* lexer);

#endif
