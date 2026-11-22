// IFJ26 compiler
/**
 * @file tokens.h
 * @brief Token types and structures.
 * @author Gregor Kubacka (xkubacg00)
 */

#ifndef TOKENS_H
#define TOKENS_H

#include <stdbool.h>

typedef enum {
  // Special tokens for lines and indentation
  // T_INDENT starts a block, T_DEDENT ends it
  T_EOF,
  T_EOL,
  T_INDENT,  ///< Indentation increased, a block starts.
  T_DEDENT,  ///< Indentation decreased, a block ends.

  // Identifiers and literals
  T_ID,  ///< Text in string_value (name of a variable or a function).
  T_INT_LIT,
  T_DOUBLE_LIT,
  T_STRING_LIT,  ///< Text in string_value, string literal.

  // Math and assignment operators
  T_PLUS,
  T_MINUS,
  T_MUL,
  T_DIV,
  T_ASSIGN,

  // Comparison and logical operators
  T_EQ,          ///< '=='
  T_NEQ,         ///< '!='
  T_LT,          ///< '<'
  T_LTE,         ///< '<='
  T_GT,          ///< '>'
  T_GTE,         ///< '>='
  T_NOT,         ///< '!'
  T_AND,         ///< '&&'
  T_OR,          ///< '||'
  T_PLUS_PLUS,   ///< '++'
  T_LEFT_ARROW,  ///< '<-'

  // Brackets and punctuation
  T_LPAREN,     ///< '('
  T_RPAREN,     ///< ')'
  T_LBRACKET,   ///< '['
  T_RBRACKET,   ///< ']'
  T_COMMA,      ///< ','
  T_SEMICOLON,  ///< ';'
  T_COLON,      ///< ':'
  T_DOT,        ///< '.'
  T_AT_MAIN,    ///< The '@main'

  // Keywords
  T_KW_DEF,
  T_KW_DO,
  T_KW_ELSE,
  T_KW_IF,
  T_KW_IMPORT,
  T_KW_RETURN,
  T_KW_THEN,
  T_KW_VAL,
  T_KW_VAR,
  T_KW_WHILE,
  T_KW_FOR,
  T_KW_BOOLEAN,
  T_KW_TRUE,
  T_KW_FALSE,
  T_KW_LIST,

  // Data types
  T_KW_INT,
  T_KW_DOUBLE,
  T_KW_STRING,
  T_KW_UNIT,

  // Reserved keywords
  T_KW_CASE,
  T_KW_CLASS,
  T_KW_EXTENSION,
  T_KW_MATCH,
  T_KW_TYPE,

  // Interpolated string
  T_INTERP_STRING,

  // A lone '_'
  T_UNDERSCORE
} token_type_t;

/**
 * @brief Values stored in a token, which one is valid depends on the token type (only one).
 */
typedef union {
  long long int_value;  ///< T_INT_LIT
  double double_value;  ///< T_DOUBLE_LIT
  char* string_value;   ///< Only for T_ID and T_STRING_LIT and T_INTERP_STRING, must be freed by the caller!
} token_val_t;

typedef struct {
  token_type_t type;
  int line;
  int column;
  bool newline_before;  ///< Set if a newline was skipped inside brackets (needed for the trailing comma rule).
  token_val_t value;
} token_t;

#endif
