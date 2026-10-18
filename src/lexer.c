// IFJ26 compiler
/**
 * @file lexer.c
 * @brief Lexical analyzer.
 * @author Gregor Kubacka (xkubacg00)
 */

#include "lexer.h"

#include "error.h"

/**
 * @brief Reads next char, first from lookahead, then from the file.
 * @return Read char or EOF.
 */
static int get_char(lexer_t* lexer) {
  int c;

  if (lexer->lookahead_count > 0) {
    lexer->lookahead_count--;
    c = lexer->lookahead[lexer->lookahead_count];
  } else {
    c = getc(lexer->input);
  }

  // update position
  if (c == '\n') {
    lexer->prev_column = lexer->column;  // needed when '\n' is put back
    lexer->line++;
    lexer->column = 0;
  } else if (c != EOF) {
    lexer->column++;
  }

  return c;
}

/**
 * @brief Puts char back to lookahead (max 2 chars).
 */
static void unget_char(lexer_t* lexer, int c) {
  if (lexer->lookahead_count >= 2) {
    error_exit(ERR_INTERNAL, "line %d: unget_char: lookahead is full", lexer->line);
  }
  lexer->lookahead[lexer->lookahead_count] = c;
  lexer->lookahead_count++;

  // go back with position
  if (c == '\n') {
    lexer->line--;
    lexer->column = lexer->prev_column;
  } else if (c != EOF) {
    lexer->column--;
  }
}

void lexer_init(lexer_t* lexer, FILE* input) {
  lexer->input = input;
  lexer->line = 1;
  lexer->column = 0;
  lexer->prev_column = 0;
  lexer->lookahead_count = 0;
}

/**
 * @brief Reads next token from the input.
 * @return Next token, T_EOF at the end.
 */
token_t get_next_token(lexer_t* lexer) {
  token_t token = {0};
  token.line = lexer->line;
  token.column = lexer->column + 1;

  // TODO
  token.type = T_EOF;
  return token;
}
