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

// Reports a lexical error and exits with error code ERR_LEX.
static void lex_error(int line, int column, const char* message) {
  error_exit(ERR_LEX, "%d:%d: %s", line, column, message);
}

// Creates and returns a token with given type and position.
static token_t make_token(token_type_t type, int line, int column) {
  token_t token = {0};
  token.type = type;
  token.line = line;
  token.column = column;
  return token;
}

// Reads next char, first from lookahead, then from the file.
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

// Puts char back to lookahead (max 2 chars).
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
  lexer->bracket_depth = 0;
  lexer->line_empty = true;
  lexer->newline_pending = false;
  lexer->indent_capacity = INDENT_INITIAL_CAPACITY;
  lexer->indent_stack = malloc((size_t)lexer->indent_capacity * sizeof(int));
  if (!lexer->indent_stack) {
    error_exit(ERR_INTERNAL, "Memory allocation failed in lexer");
  }
  lexer->indent_stack[0] = 0;
  lexer->indent_top = 0;
  lexer->pending_dedents = 0;
  lexer->has_pending_token = false;
  lexer->saw_tab = false;
  lexer->line_indent = 0;
}

void lexer_free(lexer_t* lexer) {
  free(lexer->indent_stack);
  lexer->indent_stack = NULL;
  if (lexer->has_pending_token && (lexer->pending_token.type == T_ID || lexer->pending_token.type == T_STRING_LIT ||
                                   lexer->pending_token.type == T_INTERP_STRING)) {
    free(lexer->pending_token.value.string_value);
    lexer->pending_token.value.string_value = NULL;
  }
  lexer->has_pending_token = false;
}

// Structure for keyword mapping.
typedef struct {
  const char* keyword;
  token_type_t type;
} keyword_t;

// Table of keywords, built-in types and reserved words for IFJ26.
static const keyword_t keywords[] = {
    {"Boolean", T_KW_BOOLEAN}, {"Double", T_KW_DOUBLE}, {"Int", T_KW_INT},   {"List", T_KW_LIST},
    {"String", T_KW_STRING},   {"Unit", T_KW_UNIT},     {"case", T_KW_CASE}, {"class", T_KW_CLASS},
    {"def", T_KW_DEF},         {"do", T_KW_DO},         {"else", T_KW_ELSE}, {"extension", T_KW_EXTENSION},
    {"false", T_KW_FALSE},     {"for", T_KW_FOR},       {"if", T_KW_IF},     {"import", T_KW_IMPORT},
    {"match", T_KW_MATCH},     {"return", T_KW_RETURN}, {"then", T_KW_THEN}, {"true", T_KW_TRUE},
    {"type", T_KW_TYPE},       {"val", T_KW_VAL},       {"var", T_KW_VAR},   {"while", T_KW_WHILE}};

// Checks if the identifier string is a keyword or type.
static token_type_t get_keyword_type(const char* str) {
  size_t n = sizeof(keywords) / sizeof(keywords[0]);
  for (size_t i = 0; i < n; i++) {
    if (strcmp(str, keywords[i].keyword) == 0) {
      return keywords[i].type;
    }
  }
  return T_ID;
}

typedef struct {
  char* data;
  size_t length;
  size_t capacity;
} buffer_t;

static void buffer_init(buffer_t* buf) {
  buf->capacity = 32;
  buf->length = 0;
  buf->data = malloc(buf->capacity);
  if (!buf->data) {
    error_exit(ERR_INTERNAL, "Memory allocation failed in lexer");
  }
  buf->data[0] = '\0';
}

static void buffer_append(buffer_t* buf, int c) {
  if (buf->length + 1 >= buf->capacity) {
    size_t new_capacity = buf->capacity * 2;
    char* new_data = realloc(buf->data, new_capacity);
    if (!new_data) {
      free(buf->data);
      error_exit(ERR_INTERNAL, "Memory reallocation failed in lexer");
    }
    buf->data = new_data;
    buf->capacity = new_capacity;
  }
  buf->data[buf->length++] = (char)c;
  buf->data[buf->length] = '\0';
}

static char* buffer_take(buffer_t* buf) {
  char* data = buf->data;
  buf->data = NULL;
  return data;
}

static void buffer_free(buffer_t* buf) {
  free(buf->data);
  buf->data = NULL;
}

static void buffer_error(buffer_t* buf, int line, int column, const char* message) {
  buffer_free(buf);
  lex_error(line, column, message);
}

// Scans an identifier or keyword using a dynamically growing buffer.
static token_t scan_identifier(lexer_t* lexer, int first_char, int line, int column) {
  buffer_t buf;
  buffer_init(&buf);
  buffer_append(&buf, first_char);

  while (true) {
    int next = get_char(lexer);
    if (is_ident_char(next)) {
      buffer_append(&buf, next);
    } else {
      unget_char(lexer, next);
      break;
    }
  }

  // A lone underscore is not an ID. It is returned as a token and the parser decides what to do.
  if (strcmp(buf.data, "_") == 0) {
    buffer_free(&buf);
    return make_token(T_UNDERSCORE, line, column);
  }

  token_type_t type = get_keyword_type(buf.data);
  token_t token = make_token(type, line, column);

  // If it's a regular identifier, store string value into token
  if (type == T_ID) {
    token.value.string_value = buffer_take(&buf);
  }

  buffer_free(&buf);
  return token;
}

// States for the integer, fractional, and exponent parts of a numeric literal.
typedef enum {
  NUM_ZERO,
  NUM_INT,
  NUM_INT_SEP,
  NUM_ZEROS,
  NUM_ZEROS_SEP,
  NUM_INT_DOT,
  NUM_ZEROS_DOT,
  NUM_FRAC,
  NUM_FRAC_SEP,
  NUM_EXP_E,
  NUM_EXP_SIGN,
  NUM_EXP_DIGITS,
  NUM_EXP_SEP,
  NUM_SUFFIX
} num_state_t;

static token_t finish_number(buffer_t* buf, bool is_double, int line, int column) {
  token_t token = make_token(is_double ? T_DOUBLE_LIT : T_INT_LIT, line, column);
  if (is_double) {
    token.value.double_value = strtod(buf->data, NULL);
  } else {
    token.value.int_value = strtoll(buf->data, NULL, 10);
  }
  buffer_free(buf);
  return token;
}

// After a complete numeric literal the next character must not continue a word.
static void check_number_end(buffer_t* buf, int c, int line, int column) {
  if (is_ident_char(c)) {
    buffer_error(buf, line, column, "Invalid numeric literal");
  }
}

// Scans a numeric literal and returns an integer or double token.
static token_t scan_number(lexer_t* lexer, int first, int line, int column) {
  buffer_t buf;
  buffer_init(&buf);

  num_state_t state;
  if (first == '.') {
    state = NUM_INT_DOT;
  } else {
    buffer_append(&buf, first);
    state = (first == '0') ? NUM_ZERO : NUM_INT;
  }

  while (true) {
    int c = get_char(lexer);

    switch (state) {
      case NUM_ZERO:
        if (is_digit(c)) {
          buffer_append(&buf, c);
          state = NUM_ZEROS;
        } else if (c == '_') {
          state = NUM_ZEROS_SEP;
        } else if (c == '.') {
          state = NUM_INT_DOT;
        } else if (c == 'e' || c == 'E') {
          buffer_append(&buf, c);
          state = NUM_EXP_E;
        } else {
          check_number_end(&buf, c, line, column);
          unget_char(lexer, c);
          return finish_number(&buf, false, line, column);
        }
        break;

      case NUM_INT:
        if (is_digit(c)) {
          buffer_append(&buf, c);
        } else if (c == '_') {
          state = NUM_INT_SEP;
        } else if (c == '.') {
          state = NUM_INT_DOT;
        } else if (c == 'e' || c == 'E') {
          buffer_append(&buf, c);
          state = NUM_EXP_E;
        } else {
          check_number_end(&buf, c, line, column);
          unget_char(lexer, c);
          return finish_number(&buf, false, line, column);
        }
        break;

      case NUM_INT_SEP:
        if (c == '_') {
          // another '_', stay in this state
        } else if (is_digit(c)) {
          buffer_append(&buf, c);
          state = NUM_INT;
        } else {
          buffer_error(&buf, line, column, "Digit expected after '_' in a number");
        }
        break;

      case NUM_ZEROS:
        if (is_digit(c)) {
          buffer_append(&buf, c);
        } else if (c == '_') {
          state = NUM_ZEROS_SEP;
        } else if (c == '.') {
          state = NUM_ZEROS_DOT;
        } else if (c == 'e' || c == 'E') {
          buffer_append(&buf, c);
          state = NUM_EXP_E;
        } else {
          buffer_error(&buf, line, column, "Integer literal can't have leading zeros");
        }
        break;

      case NUM_ZEROS_SEP:
        if (c == '_') {
          // another '_', stay in this state
        } else if (is_digit(c)) {
          buffer_append(&buf, c);
          state = NUM_ZEROS;
        } else {
          buffer_error(&buf, line, column, "Digit expected after '_' in a number");
        }
        break;

      case NUM_INT_DOT:
        if (is_digit(c)) {
          buffer_append(&buf, '.');
          buffer_append(&buf, c);
          state = NUM_FRAC;
        } else {
          unget_char(lexer, c);
          unget_char(lexer, '.');
          return finish_number(&buf, false, line, column);
        }
        break;

      case NUM_ZEROS_DOT:
        if (!is_digit(c)) {
          buffer_error(&buf, line, column, "Digit expected after '.' in a number");
        }
        buffer_append(&buf, '.');
        buffer_append(&buf, c);
        state = NUM_FRAC;
        break;

      case NUM_FRAC:
        if (is_digit(c)) {
          buffer_append(&buf, c);
        } else if (c == '_') {
          state = NUM_FRAC_SEP;
        } else if (c == 'e' || c == 'E') {
          buffer_append(&buf, c);
          state = NUM_EXP_E;
        } else if (c == 'd' || c == 'D') {
          state = NUM_SUFFIX;
        } else {
          check_number_end(&buf, c, line, column);
          unget_char(lexer, c);
          return finish_number(&buf, true, line, column);
        }
        break;

      case NUM_FRAC_SEP:
        if (c == '_') {
          // another '_', stay in this state
        } else if (is_digit(c)) {
          buffer_append(&buf, c);
          state = NUM_FRAC;
        } else {
          buffer_error(&buf, line, column, "Digit expected after '_' in a number");
        }
        break;

      case NUM_EXP_E:
        if (is_digit(c)) {
          buffer_append(&buf, c);
          state = NUM_EXP_DIGITS;
        } else if (c == '+' || c == '-') {
          buffer_append(&buf, c);
          state = NUM_EXP_SIGN;
        } else {
          buffer_error(&buf, line, column, "Exponent digits expected");
        }
        break;

      case NUM_EXP_SIGN:
        if (!is_digit(c)) {
          buffer_error(&buf, line, column, "Exponent digits expected");
        }
        buffer_append(&buf, c);
        state = NUM_EXP_DIGITS;
        break;

      case NUM_EXP_DIGITS:
        if (is_digit(c)) {
          buffer_append(&buf, c);
        } else if (c == '_') {
          state = NUM_EXP_SEP;
        } else if (c == 'd' || c == 'D') {
          state = NUM_SUFFIX;
        } else {
          check_number_end(&buf, c, line, column);
          unget_char(lexer, c);
          return finish_number(&buf, true, line, column);
        }
        break;

      case NUM_EXP_SEP:
        if (c == '_') {
          // if another '_' stay in this state.
        } else if (is_digit(c)) {
          buffer_append(&buf, c);
          state = NUM_EXP_DIGITS;
        } else {
          buffer_error(&buf, line, column, "Digit expected after '_' in a number");
        }
        break;

      case NUM_SUFFIX:
        check_number_end(&buf, c, line, column);
        unget_char(lexer, c);
        return finish_number(&buf, true, line, column);
    }
  }
}

// States for ordinary strings, escape sequences, and triple-quoted strings.
typedef enum {
  STR_OPEN,
  STR_EMPTY,
  STR_STR,
  STR_ESCAPE,
  STR_ML_BODY,
  STR_ML_QUOTE,
  STR_ML_QUOTES,
  STR_ML_CLOSE
} str_state_t;

// Copies everything after "${" up to the closing '}'.
// Strings inside the expression are copied whole, so a '}' in a string is not the end.
static void copy_interp_expression(lexer_t* lexer, buffer_t* buf, int line, int column, bool multiline) {
  while (true) {
    int c = get_char(lexer);
    if (c == EOF || (c == '\n' && !multiline)) {
      buffer_error(buf, line, column, "Unterminated expression");
    }
    buffer_append(buf, c);
    if (c == '}') return;

    if (c == '"') {
      int d;
      do {
        d = get_char(lexer);
        if (d == EOF || d == '\n') {
          buffer_error(buf, line, column, "Unterminated string in an interpolated expression");
        }
        buffer_append(buf, d);
        if (d == '\\') {
          int e = get_char(lexer);
          if (e == EOF || e == '\n') {
            buffer_error(buf, line, column, "Unterminated string in an interpolated expression");
          }
          buffer_append(buf, e);
        }
      } while (d != '"');
    }
  }
}

static token_t scan_string(lexer_t* lexer, int line, int column, token_type_t type) {
  buffer_t buf;
  buffer_init(&buf);

  str_state_t state = STR_OPEN;

  while (true) {
    int c = get_char(lexer);

    // "${...}" is copied as it is "$$" is kept so "$${" is not an expression.
    if (type == T_INTERP_STRING && c == '$' && (state == STR_OPEN || state == STR_STR || state == STR_ML_BODY)) {
      int next = get_char(lexer);
      if (next == '{' || next == '$') {
        buffer_append(&buf, c);
        buffer_append(&buf, next);
        if (next == '{') copy_interp_expression(lexer, &buf, line, column, state == STR_ML_BODY);
        if (state == STR_OPEN) state = STR_STR;
        continue;
      }

      // Otherwise "$" must start an ID: a letter, or '_' followed by another ID character.
      bool starts_identifier = is_letter(next);
      if (next == '_') {
        int after = get_char(lexer);
        unget_char(lexer, after);
        starts_identifier = is_ident_char(after);
      }
      if (!starts_identifier) {
        buffer_error(&buf, line, column, "Invalid '$' in an interpolated string");
      }
      unget_char(lexer, next);
    }

    switch (state) {
      case STR_OPEN:
        if (c == '"') {
          state = STR_EMPTY;
        } else if (c == '\\') {
          state = STR_ESCAPE;
        } else if (c == '\n' || c == EOF) {
          buffer_error(&buf, line, column, "Unterminated string literal");
        } else {
          buffer_append(&buf, c);
          state = STR_STR;
        }
        break;

      case STR_EMPTY:
        if (c == '"') {
          state = STR_ML_BODY;
        } else {
          unget_char(lexer, c);
          token_t token = make_token(type, line, column);
          token.value.string_value = buffer_take(&buf);
          buffer_free(&buf);
          return token;
        }
        break;

      case STR_STR:
        if (c == '"') {
          token_t token = make_token(type, line, column);
          token.value.string_value = buffer_take(&buf);
          buffer_free(&buf);
          return token;
        } else if (c == '\\') {
          state = STR_ESCAPE;
        } else if (c == '\n' || c == EOF) {
          buffer_error(&buf, line, column, "Unterminated string literal");
        } else {
          buffer_append(&buf, c);
        }
        break;

      case STR_ESCAPE:
        if (c == '\\' || c == '"') {
          buffer_append(&buf, c);
        } else if (c == 'n') {
          buffer_append(&buf, '\n');
        } else if (c == 'r') {
          buffer_append(&buf, '\r');
        } else if (c == 't') {
          buffer_append(&buf, '\t');
        } else {
          buffer_error(&buf, line, column, "Invalid escape sequence in string literal");
        }
        state = STR_STR;
        break;

      case STR_ML_BODY:
        if (c == EOF) {
          buffer_error(&buf, line, column, "Unterminated multi-line string literal");
        } else if (c == '"') {
          state = STR_ML_QUOTE;
        } else {
          buffer_append(&buf, c);
        }
        break;

      case STR_ML_QUOTE:
        if (c == EOF) {
          buffer_error(&buf, line, column, "Unterminated multi-line string literal");
        } else if (c == '"') {
          state = STR_ML_QUOTES;
        } else {
          buffer_append(&buf, '"');
          buffer_append(&buf, c);
          state = STR_ML_BODY;
        }
        break;

      case STR_ML_QUOTES:
        if (c == EOF) {
          buffer_error(&buf, line, column, "Unterminated multi-line string literal");
        } else if (c == '"') {
          state = STR_ML_CLOSE;
        } else {
          buffer_append(&buf, '"');
          buffer_append(&buf, '"');
          buffer_append(&buf, c);
          state = STR_ML_BODY;
        }
        break;

      case STR_ML_CLOSE:
        if (c == '"') {
          buffer_append(&buf, c);
        } else {
          unget_char(lexer, c);
          token_t token = make_token(type, line, column);
          token.value.string_value = buffer_take(&buf);
          buffer_free(&buf);
          return token;
        }
        break;
    }
  }
}

static void skip_line_comment(lexer_t* lexer) {
  int c;
  while (true) {
    c = get_char(lexer);
    if (c == '\n' || c == EOF) {
      unget_char(lexer, c);
      break;
    }
  }
}

// Skips whitespace and comments and returns the next character.
// If the token is the first one on its line, it also stores the number of leading spaces in lexer->line_indent.
// A comment before the token is not counted as indentation.
// NOTE: A multi-line comment acts as an end of line, so only whitespace or comments may follow it.
// This also applies inside brackets, the specification does not cover this case.
static int skip_whitespace_and_comments(lexer_t* lexer, int* line, int* column) {
  // The column is 0 only before the first character of a physical line.
  bool at_line_start = (lexer->column == 0);
  bool only_spaces = at_line_start;
  int spaces = 0;
  bool after_ml_comment = false;

  while (true) {
    *line = lexer->line;
    *column = lexer->column + 1;
    int c = get_char(lexer);

    if (c == '\t' && (lexer->line_empty || only_spaces)) {
      lexer->saw_tab = true;
    }

    if (c == ' ' || c == '\t' || c == '\r') {
      if (c == ' ' && only_spaces) {
        spaces++;
      }
      continue;
    }

    only_spaces = false;

    if (c != '/') {
      if (after_ml_comment && c != '\n' && c != EOF) {
        lex_error(*line, *column, "only whitespace or comments may follow a multi-line comment");
      }
      if (at_line_start) lexer->line_indent = spaces;
      return c;
    }

    int next = get_char(lexer);
    if (next == '/') {
      skip_line_comment(lexer);
    } else if (next == '*') {
      int c_line = *line;
      int c_col = *column;
      int depth = 1;
      int prev = 0;
      bool had_newline = false;

      while (depth > 0) {
        int curr = get_char(lexer);
        if (curr == EOF) {
          lex_error(c_line, c_col, "Unterminated block comment");
        }
        if (curr == '\n') {
          had_newline = true;
        }
        if (prev == '/' && curr == '*') {
          depth++;
          curr = 0;
        } else if (prev == '*' && curr == '/') {
          depth--;
          if (depth == 0) {
            break;
          }
          curr = 0;
        }
        prev = curr;
      }

      if (had_newline) {
        after_ml_comment = true;
      }
    } else {
      unget_char(lexer, next);
      if (after_ml_comment) {
        lex_error(*line, *column, "only whitespace or comments may follow a multi-line comment");
      }
      if (at_line_start) lexer->line_indent = spaces;
      return '/';
    }
  }
}

// Scans the next token from the input.
static token_t scan_token(lexer_t* lexer) {
  int line = 1;
  int column = 1;
  int c;

  c = skip_whitespace_and_comments(lexer, &line, &column);

  // Identifiers and keywords start with a letter or underscore
  if (is_letter(c) || c == '_') {
    // "s" directly followed by a quote starts an interpolated string
    if (c == 's') {
      int next = get_char(lexer);
      if (next == '"') {
        return scan_string(lexer, line, column, T_INTERP_STRING);
      }
      unget_char(lexer, next);
    }
    return scan_identifier(lexer, c, line, column);
  }

  if (is_digit(c)) {
    return scan_number(lexer, c, line, column);
  }

  switch (c) {
    case EOF:
      return make_token(T_EOF, line, column);
    case '\n':
      return make_token(T_EOL, line, column);

    case '"':
      return scan_string(lexer, line, column, T_STRING_LIT);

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

    case '.': {
      int next = get_char(lexer);
      unget_char(lexer, next);
      if (is_digit(next)) {
        return scan_number(lexer, '.', line, column);
      }
      return make_token(T_DOT, line, column);
    }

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

// Handles newlines, indentation and brackets before returning the next token.
token_t get_next_token(lexer_t* lexer) {
  if (lexer->pending_dedents > 0) {
    lexer->pending_dedents--;
    return make_token(T_DEDENT, lexer->pending_token.line, lexer->pending_token.column);
  }

  if (lexer->has_pending_token) {
    lexer->has_pending_token = false;
    return lexer->pending_token;
  }

  while (true) {
    token_t token = scan_token(lexer);

    if (token.type == T_EOL) {
      lexer->saw_tab = false;
      if (lexer->bracket_depth > 0) {
        lexer->newline_pending = true;
        continue;
      }
      if (lexer->line_empty) {
        continue;
      }
      lexer->line_empty = true;
      return token;
    }

    if (token.type == T_EOF) {
      if (!lexer->line_empty) {
        lexer->line_empty = true;
        token.type = T_EOL;
        return token;
      }
      // Return remaining DEDENTs before EOF.
      if (lexer->indent_top > 0) {
        lexer->pending_dedents = lexer->indent_top - 1;
        lexer->indent_top = 0;
        lexer->has_pending_token = true;
        lexer->pending_token = make_token(T_EOF, token.line, token.column);
        return make_token(T_DEDENT, token.line, token.column);
      }
      return token;
    }

    token.newline_before = lexer->newline_pending;
    lexer->newline_pending = false;
    bool was_line_empty = lexer->line_empty;
    lexer->line_empty = false;

    if (token.type == T_LPAREN || token.type == T_LBRACKET) {
      lexer->bracket_depth++;
    } else if ((token.type == T_RPAREN || token.type == T_RBRACKET) && lexer->bracket_depth > 0) {
      lexer->bracket_depth--;
    }

    // Next line inside brackets: no tab and indented more than the statement (a lone ')' is fine).
    if (token.newline_before) {
      if (lexer->saw_tab) {
        lex_error(token.line, token.column, "Tabs are not allowed in indentation");
      }
      bool closes_bracket = (token.type == T_RPAREN || token.type == T_RBRACKET);
      if (!closes_bracket && lexer->line_indent <= lexer->indent_stack[lexer->indent_top]) {
        lex_error(token.line, token.column,
                  "A line inside brackets must be indented more than the start of its statement");
      }
    }

    // Check indentation only at the start of a line.
    if (was_line_empty) {
      if (lexer->saw_tab) {
        lex_error(token.line, token.column, "Tabs are not allowed in indentation");
      }

      int indent = lexer->line_indent;
      int current_indent = lexer->indent_stack[lexer->indent_top];

      if (indent > current_indent) {
        if (lexer->indent_top + 1 >= lexer->indent_capacity) {
          int new_capacity = lexer->indent_capacity * 2;
          int* new_stack = realloc(lexer->indent_stack, (size_t)new_capacity * sizeof(int));
          if (!new_stack) {
            free(lexer->indent_stack);
            error_exit(ERR_INTERNAL, "Memory reallocation failed in lexer");
          }
          lexer->indent_stack = new_stack;
          lexer->indent_capacity = new_capacity;
        }
        lexer->indent_stack[++lexer->indent_top] = indent;
        lexer->has_pending_token = true;
        lexer->pending_token = token;
        return make_token(T_INDENT, token.line, token.column);
      } else if (indent < current_indent) {
        int count = 0;
        int temp_top = lexer->indent_top;
        while (temp_top > 0 && lexer->indent_stack[temp_top] > indent) {
          temp_top--;
          count++;
        }
        if (lexer->indent_stack[temp_top] != indent) {
          lex_error(token.line, token.column, "Invalid indentation (does not match any outer level)");
        }
        lexer->indent_top = temp_top;
        lexer->pending_dedents = count - 1;
        lexer->has_pending_token = true;
        lexer->pending_token = token;
        return make_token(T_DEDENT, token.line, token.column);
      }
    }

    return token;
  }
}
