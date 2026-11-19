// IFJ26 compiler
/**
 * @file parser.c
 * @brief Implementation of the parser.
 * @author Pavel Farsa (xfarsap00)
 */

#include "parser.h"

#include <stdlib.h>
#include <string.h>

#include "error.h"
#include "stack.h"

typedef struct {
  lexer_t* lexer;
  symtable_node_t* global_scope;
  symtable_node_t* current_scope;
  symbol_t* current_function;
  ast_node_t* ast;
  token_t token;
  bool is_at_line_start;
  stack_t* read_tokens;
} parser_t;

static parser_t parser;

#define CURR_TYPE (parser.token.type)

// Rule declarations
static bool program(void);
static bool functions(void);
static bool function(ast_node_t** out);
static bool after_function_definition(ast_node_t** out);
static bool after_function(void);
static bool import(void);
static bool main(ast_node_t** out);
static bool optional_eol(void);
static bool optional_fn_unit_type(void);
static bool optional_data_type(void);
static bool fn_params(void);
static bool fn_param(void);
static bool fn_param_separator(void);
static bool after_comma_fn_param(void);
static bool data_type(void);
static bool block(ast_node_t** out);
static bool statements(ast_node_t* target_block);
static bool statement_line(void);
static bool after_statement_semicolon(void);
static bool statement_or_control_line(ast_node_t* target_block);
static bool control_statement_line(void);
static bool line_in_block(ast_node_t* target_block);
static bool after_statement_in_block(ast_node_t* target_block);
static bool statement(ast_node_t** out);
static bool return_expression(void);
static bool after_statement_id(token_t id_token);
static bool after_statement_line(ast_node_t* target_block);
static bool fn_call(token_t id_token, token_t lparen_token);
static bool assign_existing(void);
static bool control_statement(ast_node_t** out);
static bool if_then(void);
static bool after_if_inline(void);
static bool else_rule(void);
static bool after_else(void);
static bool for_header(void);
static bool for_limit(void);
static bool for_step(void);
static bool after_for_do(void);
static bool for_guard(void);

static void next_token() {
  // TODO: free string

  parser.is_at_line_start = CURR_TYPE == T_EOL || CURR_TYPE == T_INDENT || CURR_TYPE == T_DEDENT;

  if (stack_item_count(parser.read_tokens) > 0) {
    token_t* token = stack_pop(parser.read_tokens);
    parser.token = *token;
    free(token);
  } else {
    parser.token = get_next_token(parser.lexer);
  }
}

static void push_read_token(token_t token) {
  token_t* token_copy = malloc(sizeof(token_t));
  if (token_copy == NULL) error_exit(ERR_INTERNAL, "Token copy allocation failed.");
  *token_copy = token;
  if (!stack_push(parser.read_tokens, token_copy)) {
    free(token_copy);
    error_exit(ERR_INTERNAL, "Stack push failed.");
  }
}

typedef bool (*is_valid_end_token_callback_t)(token_t);

ast_node_t* parse_expression(is_valid_end_token_callback_t is_valid_end_token_callback) {
  // TODO: tady zavolam precedencni analyzu vyrazu
  // predam ji parser.lexer, parser.symtable, parser.read_tokens
  // v read_tokens budou uz prectene tokeny z lexeru, ktere ale jsou soucasti vyrazu. analyza je zpracuje drive, nez
  // zacne cist z lexeru.
  // precedencni analyza vrati koncovy token, ktery preda zpet zase pres predany parser.read_tokens.
  return ast_lit_bool(true);
}

static bool is_statement_start() {
  if (CURR_TYPE == T_KW_RETURN  // rule 42
      || CURR_TYPE == T_INT_LIT || CURR_TYPE == T_DOUBLE_LIT || CURR_TYPE == T_STRING_LIT || CURR_TYPE == T_LPAREN ||
      CURR_TYPE == T_KW_TRUE || CURR_TYPE == T_KW_FALSE || CURR_TYPE == T_KW_LIST ||
      CURR_TYPE == T_INTERP_STRING  // rule 45
      || (!parser.is_at_line_start && (CURR_TYPE == T_PLUS || CURR_TYPE == T_MINUS ||
                                       CURR_TYPE == T_NOT))  // rule 45 if not at line start condition
      || CURR_TYPE == T_ID                                   // rule 46
      || CURR_TYPE == T_KW_VAR                               // rule 54
      || CURR_TYPE == T_KW_VAL                               // rule 55
  ) {
    return true;
  }
  return false;
}

static bool is_control_statement_start() {
  if (CURR_TYPE == T_KW_WHILE || CURR_TYPE == T_KW_IF || CURR_TYPE == T_KW_FOR) return true;
  return false;
}

void free_token(void* pointer) {
  if (pointer == NULL) return;
  token_t* token = (token_t*)pointer;
  if (token->type == T_STRING_LIT || token->type == T_ID || token->type == T_INTERP_STRING) {
    free(token->value.string_value);
  }
  free(token);
}

void parse(lexer_t* lexer, symtable_node_t* symtable_tree, ast_node_t* ast) {
  parser.lexer = lexer;
  parser.global_scope = symtable_tree;
  parser.current_scope = parser.global_scope;
  parser.current_function = NULL;
  parser.ast = ast;

  parser.is_at_line_start = true;
  parser.token = get_next_token(parser.lexer);

  stack_t* read_tokens = stack_init(free_token);
  if (read_tokens == NULL) error_exit(ERR_INTERNAL, "Stack allocation failed.");
  parser.read_tokens = read_tokens;

  // TODO: on lexical error, lexer exits. symtable and ast does not get freed.

  bool result = false;

  result = program();
  if (!result) error_exit(ERR_SYNTAX, "Syntax error.");

  stack_free(parser.read_tokens);
}

static bool program() {
  // First = (T_KW_IMPORT)
  // 1. <program> -> <import> <functions> T_EOF
  bool result = import();
  if (!result) return false;

  result = functions();
  if (!result) return false;

  if (CURR_TYPE != T_EOF) return false;
  next_token();

  return true;
}

static bool functions() {
  // 2. <functions> -> <function> <after function>

  ast_node_t* node = NULL;

  bool result = function(&node);
  if (!result) return false;

  ast_program_append_fn(parser.ast, node);

  result = after_function();
  if (!result) return false;

  return true;
}

static bool function(ast_node_t** out) {
  symtable_node_t* parent_scope = parser.current_scope;
  symbol_t* parent_function = parser.current_function;

  // 3. <function> -> <main>
  if (CURR_TYPE == T_AT_MAIN) {
    bool result = main(out);
    return result;
  }

  // 4. <function> -> T_KW_DEF T_ID T_LPAREN <fn params> T_RPAREN <optional data type> T_ASSIGN <after function
  // definition>
  bool result = CURR_TYPE == T_KW_DEF;
  if (!result) goto fail;
  next_token();

  if (CURR_TYPE != T_ID) goto fail;

  char* id = parser.token.value.string_value;
  symbol_t* symbol = symbol_lookup_add(parser.global_scope, id);
  symbol->kind = FUNCTION;
  symbol->is_function_defined = true;

  symtable_node_t* scope = symtable_node_init(parser.global_scope);
  parser.current_scope = scope;
  parser.current_function = symbol;

  next_token();

  if (CURR_TYPE != T_LPAREN) goto fail;
  next_token();

  result = fn_params();
  if (!result) goto fail;

  if (CURR_TYPE != T_RPAREN) goto fail;
  next_token();

  result = optional_data_type();
  if (!result) goto fail;

  if (CURR_TYPE != T_ASSIGN) goto fail;
  next_token();

  ast_node_t* body = NULL;

  result = after_function_definition(&body);
  if (!result) goto fail;

  *out = ast_def_func(symbol, body);

  parser.current_function = parent_function;
  parser.current_scope = parent_scope;
  return true;

fail:
  parser.current_function = parent_function;
  parser.current_scope = parent_scope;
  return false;
}

bool expr_end_at_eol(token_t token) { return token.type == T_EOL; }

static bool after_function_definition(ast_node_t** out) {
  // 5. <after function definition> -> T_EOL <block>
  if (CURR_TYPE == T_EOL) {
    next_token();
    return block(out);
  }

  // 6. <after function definition> -> <expression> T_EOL
  push_read_token(parser.token);
  ast_node_t* expression = parse_expression(expr_end_at_eol);
  next_token();

  if (CURR_TYPE != T_EOL) return false;
  next_token();

  ast_node_t* block = ast_block(parser.current_scope);
  if (block == NULL) error_exit(ERR_INTERNAL, "Alloc failed.");
  ast_node_t* stmnt = ast_expr_stmt(expression);
  if (stmnt == NULL) error_exit(ERR_INTERNAL, "Alloc failed.");
  if (!ast_block_append_stmt(block, stmnt)) error_exit(ERR_INTERNAL, "Alloc failed.");

  *out = block;
  return true;
}

static bool after_function() {
  // 8. <after function> -> <functions>
  if (CURR_TYPE == T_AT_MAIN || CURR_TYPE == T_KW_DEF) {
    return functions();
  }

  // 7. <after function> -> ε
  return true;
}

static bool import() {
  // 9.  <import> -> T_KW_IMPORT T_ID="ifj26" T_DOT T_MUL T_EOL
  if (CURR_TYPE != T_KW_IMPORT) return false;
  next_token();

  if (!(CURR_TYPE == T_ID && strcmp(parser.token.value.string_value, "ifj26") == 0)) return false;
  next_token();

  if (CURR_TYPE != T_DOT) return false;
  next_token();

  if (CURR_TYPE != T_MUL) return false;
  next_token();

  if (CURR_TYPE != T_EOL) return false;
  next_token();

  return true;
}

static bool main(ast_node_t** out) {
  // 10. <main> -> T_AT_MAIN <optional eol> T_KW_DEF T_ID T_LPAREN T_RPAREN <optional fn unit type> T_ASSIGN
  // <after function definition>
  symbol_t* parent_function = parser.current_function;
  symtable_node_t* parent_scope = parser.current_scope;

  symtable_node_t* scope = symtable_node_init(parser.global_scope);
  if (scope == NULL) {
    error_exit(ERR_INTERNAL, "Scope allocation failed.");
  }
  parser.current_scope = scope;

  if (CURR_TYPE != T_AT_MAIN) {
    parser.current_function = parent_function;
    parser.current_scope = parent_scope;
    return false;
  }
  next_token();

  bool result = optional_eol();
  if (!result) {
    parser.current_function = parent_function;
    parser.current_scope = parent_scope;
    return false;
  }

  if (CURR_TYPE != T_KW_DEF) {
    parser.current_function = parent_function;
    parser.current_scope = parent_scope;
    return false;
  }
  next_token();

  if (CURR_TYPE != T_ID) {
    parser.current_function = parent_function;
    parser.current_scope = parent_scope;
    return false;
  }
  char* id = parser.token.value.string_value;

  symbol_t* symbol = symbol_lookup_add(parser.global_scope, id);
  if (symbol == NULL) {
    error_exit(ERR_INTERNAL, "Symbol allocation failed.");
  }
  symbol->is_function_defined = true;
  symbol->is_main_function = true;
  symbol->kind = FUNCTION;
  symbol->type = UNIT;

  parser.current_function = symbol;

  next_token();

  if (CURR_TYPE != T_LPAREN) {
    parser.current_function = parent_function;
    parser.current_scope = parent_scope;
    return false;
  }
  next_token();

  if (CURR_TYPE != T_RPAREN) {
    parser.current_function = parent_function;
    parser.current_scope = parent_scope;
    return false;
  }
  next_token();

  result = optional_fn_unit_type();
  if (!result) {
    parser.current_function = parent_function;
    parser.current_scope = parent_scope;
    return false;
  }

  if (CURR_TYPE != T_ASSIGN) {
    parser.current_function = parent_function;
    parser.current_scope = parent_scope;
    return false;
  }
  next_token();

  ast_node_t* body = NULL;

  result = after_function_definition(&body);
  if (!result) {
    parser.current_function = parent_function;
    parser.current_scope = parent_scope;
    return false;
  }

  *out = ast_def_func(symbol, body);

  parser.current_function = parent_function;
  parser.current_scope = parent_scope;
  return true;
}

static bool optional_eol() {
  // 12. <optional eol> -> T_EOL
  if (CURR_TYPE == T_EOL) {
    next_token();
    return true;
  }

  // 11. <optional eol> -> ε
  return true;
}

static bool optional_fn_unit_type() {
  // 14. <optional fn unit type> -> T_COLON T_KW_UNIT
  if (CURR_TYPE == T_COLON) {
    next_token();
    if (CURR_TYPE != T_KW_UNIT) return false;
    next_token();
    return true;
  }

  // 13. <optional fn unit type> -> ε
  return true;
}

static bool optional_data_type() {
  // 16. <optional data type> -> T_COLON <data type>
  if (CURR_TYPE == T_COLON) {
    next_token();
    return data_type();
  }

  // 15. <optional data type> -> ε
  return true;
}

static bool fn_params() {
  // 18. <fn params> -> <fn param>
  if (CURR_TYPE == T_ID) {
    return fn_param();
  }

  // 17. <fn params> -> ε
  return true;
}

static bool fn_param() {
  // 19. <fn param> -> T_ID T_COLON <data type> <fn param separator>
  if (CURR_TYPE != T_ID) return false;
  char* id = parser.token.value.string_value;
  next_token();

  if (CURR_TYPE != T_COLON) return false;
  next_token();

  bool result = data_type();
  if (!result) return false;

  result = fn_param_separator();
  if (!result) return false;

  return true;
}

static bool fn_param_separator() {
  // 21. <fn param separator> -> T_COMMA <after comma fn param>
  if (CURR_TYPE == T_COMMA) {
    next_token();
    return after_comma_fn_param();
  }

  // 20. <fn param separator> -> ε
  return true;
}

static bool after_comma_fn_param() {
  // 22. <after comma fn param> -> <fn param>
  if (CURR_TYPE == T_ID) {
    return fn_param();
  }

  // 23. <after comma fn param> -> ε
  //     podmínka: aktuální token je T_RPAREN s newline_before=true
  if (CURR_TYPE == T_RPAREN && parser.token.newline_before) return true;

  return false;
}

static bool data_type() {
  // 24. <data type> -> T_KW_INT
  if (CURR_TYPE == T_KW_INT) {
    next_token();
    return true;
  }
  // 25. <data type> -> T_KW_DOUBLE
  if (CURR_TYPE == T_KW_DOUBLE) {
    next_token();
    return true;
  }
  // 26. <data type> -> T_KW_STRING
  if (CURR_TYPE == T_KW_STRING) {
    next_token();
    return true;
  }
  // 27. <data type> -> T_KW_UNIT
  if (CURR_TYPE == T_KW_UNIT) {
    next_token();
    return true;
  }
  // 28. <data type> -> T_KW_BOOLEAN
  if (CURR_TYPE == T_KW_BOOLEAN) {
    next_token();
    return true;
  }
  // 29. <data type> -> T_KW_LIST T_LBRACKET <data type> T_RBRACKET
  if (CURR_TYPE == T_KW_LIST) {
    next_token();

    if (CURR_TYPE != T_LBRACKET) return false;
    next_token();

    bool result = data_type();
    if (!result) return false;

    if (CURR_TYPE != T_RBRACKET) return false;
    next_token();

    return true;
  }

  return false;
}

static bool block(ast_node_t** out) {
  ast_node_t* block = ast_block(parser.current_scope);

  // 30. <block> -> T_INDENT <statements> T_DEDENT
  if (CURR_TYPE != T_INDENT) return false;
  next_token();

  bool result = statements(block);
  if (!result) return false;

  if (CURR_TYPE != T_DEDENT) return false;
  next_token();

  *out = block;
  return true;
}

static bool statements(ast_node_t* target_block) {
  // 31. <statements> -> <line in block> <after statement line>
  if (is_statement_start()) {
    bool result = line_in_block(target_block);
    if (!result) return false;

    result = after_statement_line(target_block);
    if (!result) return false;

    return true;
  }

  // 32. <statements> -> <control statement line> <after statement line>
  //     Bloky control statements končí T_DEDENT, nenásleduje po nich ještě další T_EOL.
  if (is_control_statement_start()) {
    bool result = control_statement_line();
    if (!result) return false;

    result = after_statement_line(target_block);
    if (!result) return false;

    return true;
  }

  return false;
}

static bool statement_line() {
  // 33. <statement line> -> <statement> <after statement semicolon>
  if (is_statement_start()) {
    ast_node_t* node = NULL;
    bool result = statement(&node);
    if (!result) return false;

    result = after_statement_semicolon();
    if (!result) return false;

    return true;
  }
  return false;
}

static bool after_statement_semicolon() {
  // 35. <after statement semicolon> -> T_SEMICOLON <statement line>
  if (CURR_TYPE == T_SEMICOLON) {
    next_token();
    return statement_line();
  }

  // 34. <after statement semicolon> -> ε
  return true;
}

static bool statement_or_control_line(ast_node_t* target_block) {
  // 36. <statement or control line> -> <line in block>
  if (is_statement_start()) {
    return line_in_block(target_block);
  }

  // 37. <statement or control line> -> <control statement line>
  if (is_control_statement_start()) {
    return control_statement_line();
  }

  return false;
}

static bool control_statement_line() {
  // 38. <control statement line> -> <control statement>
  if (is_control_statement_start()) {
    ast_node_t* node = NULL;
    return control_statement(&node);
  }
  return false;
}

static bool line_in_block(ast_node_t* target_block) {
  // 39. <line in block> -> <statement> <after statement in block>
  if (is_statement_start()) {
    ast_node_t* node = NULL;
    bool result = statement(&node);
    if (!result) return false;

    result = after_statement_in_block(target_block);
    if (!result) return false;

    return true;
  }
  return false;
}

static bool after_statement_in_block(ast_node_t* target_block) {
  // 40. <after statement in block> -> T_EOL
  if (CURR_TYPE == T_EOL) {
    next_token();
    return true;
  }

  // 41. <after statement in block> -> T_SEMICOLON <statement or control line>
  if (CURR_TYPE == T_SEMICOLON) {
    next_token();

    bool result = statement_or_control_line(target_block);
    if (!result) return false;

    return true;
  }

  return false;
}

bool expr_end_at_statement(token_t token) {
  return token.type == T_SEMICOLON || token.type == T_EOL || token.type == T_KW_ELSE;
}

static bool statement(ast_node_t** out) {
  // 42. <statement> -> T_KW_RETURN <return expression>
  if (CURR_TYPE == T_KW_RETURN) {
    next_token();
    return return_expression();
  }

  // 45. <statement> -> <expression>
  // podmínka: aktuální token je jeden z (T_INT_LIT, T_DOUBLE_LIT, T_STRING_LIT, T_LPAREN, T_KW_TRUE, T_KW_FALSE,
  // T_KW_LIST, T_INTERP_STRING) pokud je <statement> uvnitř řádku, ne na začátku, může být aktuální token navíc ještě
  // z (T_PLUS, T_MINUS, T_NOT)
  if (CURR_TYPE == T_INT_LIT || CURR_TYPE == T_DOUBLE_LIT || CURR_TYPE == T_STRING_LIT || CURR_TYPE == T_LPAREN ||
      CURR_TYPE == T_KW_TRUE || CURR_TYPE == T_KW_FALSE || CURR_TYPE == T_KW_LIST || CURR_TYPE == T_INTERP_STRING ||
      (!parser.is_at_line_start && (CURR_TYPE == T_PLUS || CURR_TYPE == T_MINUS || CURR_TYPE == T_NOT))) {
    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_statement);
    next_token();

    return true;
  }

  // 46. <statement> -> T_ID <after statement id>
  if (CURR_TYPE == T_ID) {
    token_t id_token = parser.token;
    next_token();
    return after_statement_id(id_token);
  }

  // 54. <statement> -> T_KW_VAR T_ID <optional data type> T_ASSIGN <expression>
  if (CURR_TYPE == T_KW_VAR) {
    next_token();

    if (CURR_TYPE != T_ID) return false;
    next_token();

    bool result = optional_data_type();
    if (!result) return false;

    if (CURR_TYPE != T_ASSIGN) return false;
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_statement);
    next_token();

    return true;
  }

  // 55. <statement> -> T_KW_VAL T_ID <optional data type> T_ASSIGN <expression>
  if (CURR_TYPE == T_KW_VAL) {
    next_token();

    if (CURR_TYPE != T_ID) return false;
    next_token();

    bool result = optional_data_type();
    if (!result) return false;

    if (CURR_TYPE != T_ASSIGN) return false;
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_statement);
    next_token();

    return true;
  }

  return false;
}

static bool return_expression() {
  // 43. <return expression> -> ε
  if (expr_end_at_statement(parser.token)) {
    return true;
  }

  // 44. <return expression> -> <expression>
  push_read_token(parser.token);
  ast_node_t* expression = parse_expression(expr_end_at_statement);
  next_token();

  return true;
}

static bool after_statement_id(token_t id_token) {
  // 47. <after statement id> -> [PŘEDÁNÍ ANALYZÁTORU VÝRAZŮ]
  // podmínka: aktuální token je jeden z (T_PLUS, T_MINUS, T_MUL, T_DIV, T_EQ, T_NEQ, T_LT, T_LTE, T_GT, T_GTE, T_AND,
  // T_OR, T_DOT, T_PLUS_PLUS) Předání včetně úvodního T_ID ze <statement>
  if (CURR_TYPE == T_PLUS || CURR_TYPE == T_MINUS || CURR_TYPE == T_MUL || CURR_TYPE == T_DIV || CURR_TYPE == T_EQ ||
      CURR_TYPE == T_NEQ || CURR_TYPE == T_LT || CURR_TYPE == T_LTE || CURR_TYPE == T_GT || CURR_TYPE == T_GTE ||
      CURR_TYPE == T_AND || CURR_TYPE == T_OR || CURR_TYPE == T_DOT || CURR_TYPE == T_PLUS_PLUS) {
    push_read_token(parser.token);
    push_read_token(id_token);
    ast_node_t* expression = parse_expression(expr_end_at_statement);
    next_token();

    return true;
  }

  // 48. <after statement id> -> <fn call>
  // podmínka: aktuální token je T_LPAREN
  // Analyzátoru výrazů je předán celý výraz včetně T_ID a závorek.
  if (CURR_TYPE == T_LPAREN) {
    return fn_call(id_token, parser.token);
  }

  // 49. <after statement id> -> <assign existing>
  // Analyzátoru výrazů je předán pouze výraz za T_ASSIGN.
  if (CURR_TYPE == T_ASSIGN) {
    return assign_existing();
  }

  // 50. <after statement id> -> ε [PŘEDÁNÍ ANALYZÁTORU VÝRAZŮ]
  // podmínka: aktuální token je T_EOL, T_SEMICOLON, nebo T_KW_ELSE
  // Analyzátoru výrazů je předáno T_ID
  if (CURR_TYPE == T_EOL || CURR_TYPE == T_SEMICOLON || CURR_TYPE == T_KW_ELSE) {
    push_read_token(parser.token);
    push_read_token(id_token);
    ast_node_t* expression = parse_expression(expr_end_at_statement);
    next_token();
    return true;
  }

  return false;
}

static bool after_statement_line(ast_node_t* target_block) {
  // 52. <after statement line> -> <statements>
  if (is_statement_start() || is_control_statement_start()) {
    return statements(target_block);
  }

  // 51. <after statement line> -> ε
  // podmínka: aktuální token je T_DEDENT
  if (CURR_TYPE == T_DEDENT) return true;

  return false;
}

static bool fn_call(token_t id_token, token_t lparen_token) {
  // 53. <fn call> -> [PŘEDÁNÍ ANALYZÁTORU VÝRAZŮ]
  // Předání včetně T_ID a otevírací T_LPAREN.
  push_read_token(lparen_token);
  push_read_token(id_token);
  ast_node_t* expression = parse_expression(expr_end_at_statement);
  next_token();
  return true;
}

static bool assign_existing() {
  // 56. <assign existing> -> T_ASSIGN <expression>
  if (CURR_TYPE != T_ASSIGN) return false;
  next_token();

  push_read_token(parser.token);
  ast_node_t* expression = parse_expression(expr_end_at_statement);
  next_token();

  return true;
}

bool expr_end_at_do(token_t token) { return token.type == T_KW_DO; }
bool expr_end_at_then(token_t token) { return token.type == T_KW_THEN; }

static bool control_statement(ast_node_t** out) {
  // 57. <control statement> -> T_KW_WHILE <expression> T_KW_DO T_EOL <block>
  if (CURR_TYPE == T_KW_WHILE) {
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_do);
    next_token();

    if (CURR_TYPE != T_KW_DO) return false;
    next_token();

    if (CURR_TYPE != T_EOL) return false;
    next_token();

    ast_node_t* body = NULL;
    bool result = block(&body);
    ast_free(body);
    return result;
  }

  // 58. <control statement> -> T_KW_IF <expression> T_KW_THEN <if then> <else>
  if (CURR_TYPE == T_KW_IF) {
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_then);
    next_token();

    if (CURR_TYPE != T_KW_THEN) return false;
    next_token();

    bool result = if_then();
    if (!result) return false;

    return else_rule();
  }

  // 68. <control statement> -> T_KW_FOR <for header>
  if (CURR_TYPE == T_KW_FOR) {
    next_token();
    return for_header();
  }

  return false;
}

static bool if_then() {
  // 59. <if then> -> T_EOL <block>
  if (CURR_TYPE == T_EOL) {
    next_token();
    ast_node_t* body = NULL;
    bool result = block(&body);
    ast_free(body);
    return result;
  }

  // 60. <if then> -> <statement line> <after if inline>
  if (is_statement_start()) {
    bool result = statement_line();
    if (!result) return false;

    return after_if_inline();
  }

  return false;
}

static bool after_if_inline() {
  // 62. <after if inline> -> T_EOL
  if (CURR_TYPE == T_EOL) {
    next_token();
    return true;
  }

  // 61. <after if inline> -> ε
  // podmínka: aktuální token je T_KW_ELSE
  if (CURR_TYPE == T_KW_ELSE) {
    return true;
  }

  return false;
}

static bool else_rule() {
  // 64. <else> -> T_KW_ELSE <after else>
  if (CURR_TYPE == T_KW_ELSE) {
    next_token();
    return after_else();
  }

  // 63. <else> -> ε
  return true;
}

static bool after_else() {
  // 65. <after else> -> T_EOL <block>
  if (CURR_TYPE == T_EOL) {
    next_token();
    ast_node_t* body = NULL;
    bool result = block(&body);
    ast_free(body);
    return result;
  }

  // 66. <after else> -> <statement line> T_EOL
  if (is_statement_start()) {
    bool result = statement_line();
    if (!result) return false;

    if (CURR_TYPE != T_EOL) return false;
    next_token();

    return true;
  }

  // 67. <after else> -> T_KW_IF <expression> T_KW_THEN <if then> <else>
  if (CURR_TYPE == T_KW_IF) {
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_then);
    next_token();

    if (CURR_TYPE != T_KW_THEN) return false;
    next_token();

    bool result = if_then();
    if (!result) return false;

    return else_rule();
  }

  return false;
}

bool expr_end_at_for_limit(token_t token) {
  return (token.type == T_ID && strcmp(token.value.string_value, "to") == 0) ||
         (token.type == T_ID && strcmp(token.value.string_value, "until") == 0) || token.type == T_KW_DO;
}

bool expr_end_at_for_limit_multiline(token_t token) {
  return (token.type == T_ID && strcmp(token.value.string_value, "to") == 0) ||
         (token.type == T_ID && strcmp(token.value.string_value, "until") == 0) || token.type == T_EOL;
}

static bool for_header() {
  // 69. <for header> -> T_ID T_LEFT_ARROW <expression> <for limit> T_KW_DO <after for do>
  if (CURR_TYPE == T_ID) {
    next_token();

    if (CURR_TYPE != T_LEFT_ARROW) return false;
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_for_limit);
    next_token();

    bool result = for_limit();
    if (!result) return false;

    if (CURR_TYPE != T_KW_DO) return false;
    next_token();

    return after_for_do();
  }

  // 70. <for header> -> T_EOL T_INDENT T_ID T_LEFT_ARROW <expression> <for limit> T_EOL <for guard> T_DEDENT
  // T_KW_DO <after for do>
  if (CURR_TYPE == T_EOL) {
    next_token();

    if (CURR_TYPE != T_INDENT) return false;
    next_token();

    if (CURR_TYPE != T_ID) return false;
    next_token();

    if (CURR_TYPE != T_LEFT_ARROW) return false;
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_for_limit_multiline);
    next_token();

    bool result = for_limit();
    if (!result) return false;

    if (CURR_TYPE != T_EOL) return false;
    next_token();

    result = for_guard();
    if (!result) return false;

    if (CURR_TYPE != T_DEDENT) return false;
    next_token();

    if (CURR_TYPE != T_KW_DO) return false;
    next_token();

    return after_for_do();
  }

  return false;
}

bool expr_end_at_for_step(token_t token) {
  return (token.type == T_ID && strcmp(token.value.string_value, "by") == 0) || (token.type == T_KW_DO) ||
         (token.type == T_EOL);
}

bool expr_end_at_do_eol(token_t token) { return token.type == T_EOL || token.type == T_KW_DO; }

static bool for_limit() {
  // 71. <for limit> -> T_ID="to" <expression> <for step>
  if (CURR_TYPE == T_ID && strcmp(parser.token.value.string_value, "to") == 0) {
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_for_step);
    next_token();

    return for_step();
  }

  // 72. <for limit> -> T_ID="until" <expression>
  if (CURR_TYPE == T_ID && strcmp(parser.token.value.string_value, "until") == 0) {
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_do_eol);
    next_token();

    return true;
  }

  // 73. <for limit> -> ε
  return true;
}

static bool for_step() {
  // 75. <for step> -> T_ID="by" <expression>
  if (CURR_TYPE == T_ID && strcmp(parser.token.value.string_value, "by") == 0) {
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_do_eol);
    next_token();

    return true;
  }

  // 74. <for step> -> ε
  return true;
}

static bool after_for_do() {
  // 76. <after for do> -> T_EOL <block>
  if (CURR_TYPE == T_EOL) {
    next_token();
    ast_node_t* body = NULL;
    bool result = block(&body);
    ast_free(body);
    return result;
  }

  // 77. <after for do> -> <line in block>
  if (is_statement_start()) {
    ast_node_t* body = ast_block(parser.current_scope);
    bool result = line_in_block(body);
    ast_free(body);
    return result;
  }

  return false;
}

static bool for_guard() {
  // 79. <for guard> -> T_KW_IF <expression> T_EOL <for guard>
  if (CURR_TYPE == T_KW_IF) {
    next_token();

    push_read_token(parser.token);
    parse_expression(expr_end_at_eol);
    next_token();

    if (CURR_TYPE != T_EOL) return false;
    next_token();

    return for_guard();
  }

  // 78. <for guard> -> ε
  return true;
}
