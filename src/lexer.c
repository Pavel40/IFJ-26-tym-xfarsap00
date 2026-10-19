// IFJ26 compiler
/**
 * @file lexer.c
 * @brief Lexical analyzer.
 * @author Gregor Kubacka (xkubacg00)
 */

#include "lexer.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "error.h"

static bool is_letter(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

static bool is_digit(int c) { return c >= '0' && c <= '9'; }

static bool is_ident_char(int c) { return is_letter(c) || is_digit(c) || c == '_'; }

/**
 * @brief Reports a lexical error and exits with error code ERR_LEX.
 */
static void lex_error(int line, int column, const char* message) {
  error_exit(ERR_LEX, "%d:%d: %s", line, column, message);
}

/**
 * @brief Creates and returns a token with given type and position.
 */
static token_t make_token(token_type_t type, int line, int column) {
  token_t token = {0};
  token.type = type;
  token.line = line;
  token.column = column;
  return token;
}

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
 * @brief Structure for keyword mapping.
 */
typedef struct {
  const char* keyword;
  token_type_t type;
} keyword_t;

/**
 * @brief Table of keywords, built-in types and reserved words for IFJ26.
 */
static const keyword_t keywords[] = {
    {"Boolean", T_KW_BOOLEAN}, {"Double", T_KW_DOUBLE}, {"Int", T_KW_INT},   {"List", T_KW_LIST},
    {"String", T_KW_STRING},   {"Unit", T_KW_UNIT},     {"case", T_KW_CASE}, {"class", T_KW_CLASS},
    {"def", T_KW_DEF},         {"do", T_KW_DO},         {"else", T_KW_ELSE}, {"extension", T_KW_EXTENSION},
    {"false", T_KW_FALSE},     {"for", T_KW_FOR},       {"if", T_KW_IF},     {"import", T_KW_IMPORT},
    {"match", T_KW_MATCH},     {"return", T_KW_RETURN}, {"then", T_KW_THEN}, {"true", T_KW_TRUE},
    {"type", T_KW_TYPE},       {"val", T_KW_VAL},       {"var", T_KW_VAR},   {"while", T_KW_WHILE}};

/**
 * @brief Checks if the identifier string is a keyword or type.
 */
static token_type_t get_keyword_type(const char* str) {
  size_t n = sizeof(keywords) / sizeof(keywords[0]);
  for (size_t i = 0; i < n; i++) {
    if (strcmp(str, keywords[i].keyword) == 0) {
      return keywords[i].type;
    }
  }
  return T_ID;
}

/**
 * @brief Scans an identifier or keyword using a dynamically growing buffer.
 */
static token_t scan_identifier(lexer_t* lexer, int first_char, int line, int column) {
  size_t capacity = 16;
  size_t length = 0;
  char* buf = malloc(capacity);
  if (!buf) {
    error_exit(ERR_INTERNAL, "Memory allocation failed in lexer");
  }

  buf[length++] = (char)first_char;

  while (true) {
    int next = get_char(lexer);
    if (is_ident_char(next)) {
      if (length + 1 >= capacity) {
        capacity *= 2;
        char* new_buf = realloc(buf, capacity);
        if (!new_buf) {
          free(buf);
          error_exit(ERR_INTERNAL, "Memory reallocation failed in lexer");
        }
        buf = new_buf;
      }
      buf[length++] = (char)next;
    } else {
      unget_char(lexer, next);
      break;
    }
  }
  buf[length] = '\0';

  // underscore alone is an error
  if (strcmp(buf, "_") == 0) {
    free(buf);
    lex_error(line, column, "Standalone underscore '_' is not a valid identifier");
  }

  token_type_t type = get_keyword_type(buf);
  token_t token = make_token(type, line, column);

  // If it's a regular identifier, store string value into token
  if (type == T_ID) {
    token.value.string_value = malloc(length + 1);
    if (!token.value.string_value) {
      free(buf);
      error_exit(ERR_INTERNAL, "Memory allocation failed for token value");
    }
    memcpy(token.value.string_value, buf, length + 1);
  }

  free(buf);
  return token;
}

/**
 * @brief Scans the next token from the input.
 */
static token_t scan_token(lexer_t* lexer) {
  int line = 1;
  int column = 1;
  int c;

  // Loop skipping whitespace characters (spaces, tabs, '\r')
  while (true) {
    line = lexer->line;
    column = lexer->column + 1;
    c = get_char(lexer);

    if (c == ' ' || c == '\t' || c == '\r') {
      continue;
    }
    break;
  }

  // Identifiers and keywords start with a letter or underscore
  if (is_letter(c) || c == '_') {
    return scan_identifier(lexer, c, line, column);
  }

  switch (c) {
    case EOF:
      return make_token(T_EOF, line, column);
    case '\n':
      return make_token(T_EOL, line, column);

    // Single-character operators and punctuation
    case '-':
      return make_token(T_MINUS, line, column);
    case '*':
      return make_token(T_MUL, line, column);
    case '/':
      return make_token(T_DIV, line, column);
    case '(':
      return make_token(T_LPAREN, line, column);
    case ')':
      return make_token(T_RPAREN, line, column);
    case '[':
      return make_token(T_LBRACKET, line, column);
    case ']':
      return make_token(T_RBRACKET, line, column);
    case ',':
      return make_token(T_COMMA, line, column);
    case ';':
      return make_token(T_SEMICOLON, line, column);
    case ':':
      return make_token(T_COLON, line, column);
    case '.':
      return make_token(T_DOT, line, column);

    // Operators with possible lookahead
    case '+': {
      int next = get_char(lexer);
      if (next == '+') {
        return make_token(T_PLUS_PLUS, line, column);
      }
      unget_char(lexer, next);
      return make_token(T_PLUS, line, column);
    }
    case '=': {
      int next = get_char(lexer);
      if (next == '=') {
        return make_token(T_EQ, line, column);
      }
      unget_char(lexer, next);
      return make_token(T_ASSIGN, line, column);
    }
    case '!': {
      int next = get_char(lexer);
      if (next == '=') {
        return make_token(T_NEQ, line, column);
      }
      unget_char(lexer, next);
      return make_token(T_NOT, line, column);
    }
    case '<': {
      int next = get_char(lexer);
      if (next == '=') {
        return make_token(T_LTE, line, column);
      } else if (next == '-') {
        return make_token(T_LEFT_ARROW, line, column);
      }
      unget_char(lexer, next);
      return make_token(T_LT, line, column);
    }
    case '>': {
      int next = get_char(lexer);
      if (next == '=') {
        return make_token(T_GTE, line, column);
      }
      unget_char(lexer, next);
      return make_token(T_GT, line, column);
    }

    // Logical operators
    case '&': {
      int next = get_char(lexer);
      if (next == '&') {
        return make_token(T_AND, line, column);
      }
      lex_error(line, column, "Invalid operator, '&&' expected");
      break;
    }
    case '|': {
      int next = get_char(lexer);
      if (next == '|') {
        return make_token(T_OR, line, column);
      }
      lex_error(line, column, "Invalid operator, '||' expected");
      break;
    }

    // Special token @main
    case '@': {
      char buf[16] = "@";
      int len = 1;
      while (true) {
        int next = get_char(lexer);
        if (is_ident_char(next)) {
          if (len >= (int)sizeof(buf) - 1) {
            lex_error(line, column, "Expected '@main'");
            break;
          }
          buf[len++] = (char)next;
        } else {
          unget_char(lexer, next);
          break;
        }
      }
      buf[len] = '\0';
      if (strcmp(buf, "@main") == 0) {
        return make_token(T_AT_MAIN, line, column);
      }
      lex_error(line, column, "Expected '@main'");
      break;
    }

    default:
      lex_error(line, column, "Unknown character");
      break;
  }

  return make_token(T_EOF, line, column);
}

/**
 * @brief Returns the next token from the input.
 * @return Next token, T_EOF at the end.
 */
token_t get_next_token(lexer_t* lexer) { return scan_token(lexer); }
