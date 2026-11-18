// IFJ26 compiler
/**
 * @file parser.c
 * @brief Implementation of the parser.
 * @author Pavel Farsa (xfarsap00)
 */

#include "parser.h"

#include "error.h"

typedef struct {
  lexer_t* lexer;
  symtable_node_t* symtable;
  ast_node_t* ast;
  token_t token;
  token_type_t token_type;
} parser_t;

static parser_t parser;

// Rule declarations
static bool program(void);
static bool functions(void);
static bool function(void);
static bool after_function_definition(void);
static bool after_function(void);
static bool import(void);
static bool main(void);
static bool optional_eol(void);
static bool optional_fn_unit_type(void);
static bool optional_data_type(void);
static bool fn_params(void);
static bool fn_param(void);
static bool fn_param_separator(void);
static bool after_comma_fn_param(void);
static bool data_type(void);
static bool block(void);
static bool statements(void);
static bool statement_line(void);
static bool after_statement_semicolon(void);
static bool statement_or_control_line(void);
static bool control_statement_line(void);
static bool line_in_block(void);
static bool after_statement_in_block(void);
static bool statement(void);
static bool return_expression(void);
static bool after_statement_id(void);
static bool after_statement_line(void);
static bool fn_call(void);
static bool assign_existing(void);
static bool control_statement(void);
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
  parser.token = get_next_token(parser.lexer);
  parser.token_type = parser.token.type;
}

void parse(lexer_t* lexer, symtable_node_t* symtable_tree, ast_node_t* ast) {
  parser.lexer = lexer;
  parser.symtable = symtable_tree;
  parser.ast = ast;

  // TODO: on lexical error, lexer exits. symtable and ast does not get freed.

  bool result = false;

  result = program();
  if (!result) error_exit(ERR_SYNTAX, "Syntax error.");
}

static bool program() {
  // First = (T_KW_IMPORT)
  // 1. <program> -> <import> <functions> T_EOF
  bool result = import();
  if (!result) return false;

  result = functions();
  if (!result) return false;

  next_token();
  if (!(parser.token_type == T_EOF)) return false;

  return true;
}

static bool functions() {
  // 2. <functions> -> <function> <after function>
  bool result = function();
  if (!result) return false;

  result = after_function();
  if (!result) return false;

  return true;
}

static bool function() {
  // 3. <function> -> <main>
  // 4. <function> -> T_KW_DEF T_ID T_LPAREN <fn params> T_RPAREN <optional data type> T_ASSIGN <after function
  // definition>
  return true;
}

static bool after_function_definition() {
  // 5. <after function definition> -> T_EOL <block>
  // 6. <after function definition> -> <expression> T_EOL
  return true;
}

static bool after_function() {
  // 7. <after function> -> ε
  // 8.  <after function> -> <functions>
  return true;
}

static bool import() {
  // 9.  <import> -> T_KW_IMPORT T_ID="ifj26" T_DOT T_MUL T_EOL
  token_t curr_token = get_next_token(parser.lexer);
  if (!(parser.token_type == T_KW_IMPORT)) return false;

  curr_token = get_next_token(parser.lexer);
  if (!(parser.token_type == T_ID && strcmp(curr_token.value.string_value, "ifj26") == 0)) return false;
  curr_token = get_next_token(parser.lexer);
  if (!(parser.token_type == T_DOT)) return false;
  curr_token = get_next_token(parser.lexer);
  if (!(parser.token_type == T_MUL)) return false;
  curr_token = get_next_token(parser.lexer);
  if (!(parser.token_type == T_EOL)) return false;

  return true;
}

static bool main() {
  // 10. <main> -> T_AT_MAIN <optional eol> T_KW_DEF T_ID T_LPAREN T_RPAREN <optional fn unit type> T_ASSIGN
  // <after function definition>
  return true;
}

static bool optional_eol() {
  // 11. <optional eol> -> ε
  // 12. <optional eol> -> T_EOL
  return true;
}

static bool optional_fn_unit_type() {
  // 13. <optional fn unit type> -> ε
  // 14. <optional fn unit type> -> T_COLON T_KW_UNIT
  return true;
}

static bool optional_data_type() {
  // 15. <optional data type> -> ε
  // 16. <optional data type> -> T_COLON <data type>
  return true;
}

static bool fn_params() {
  // 17. <fn params> -> ε
  // 18. <fn params> -> <fn param>
  return true;
}

static bool fn_param() {
  // 19. <fn param> -> T_ID T_COLON <data type> <fn param separator>
  return true;
}

static bool fn_param_separator() {
  // 20. <fn param separator> -> ε
  // 21. <fn param separator> -> T_COMMA <after comma fn param>
  return true;
}

static bool after_comma_fn_param() {
  // 22. <after comma fn param> -> <fn param>
  // 23. <after comma fn param> -> ε
  return true;
}

static bool data_type() {
  // 24. <data type> -> T_KW_INT
  // 25. <data type> -> T_KW_DOUBLE
  // 26. <data type> -> T_KW_STRING
  // 27. <data type> -> T_KW_UNIT
  // 28. <data type> -> T_KW_BOOLEAN
  // 29. <data type> -> T_KW_LIST T_LBRACKET <data type> T_RBRACKET
  return true;
}

static bool block() {
  // 30. <block> -> T_INDENT <statements> T_DEDENT
  return true;
}

static bool statements() {
  // 31. <statements> -> <line in block> <after statement line>
  // 32. <statements> -> <control statement line> <after statement line>
  //     Bloky control statements končí T_DEDENT, nenásleduje po nich ještě další T_EOL.
  return true;
}

static bool statement_line() {
  // 33. <statement line> -> <statement> <after statement semicolon>
  return true;
}

static bool after_statement_semicolon() {
  // 34. <after statement semicolon> -> ε
  // 35. <after statement semicolon> -> T_SEMICOLON <statement line>
  return true;
}

static bool statement_or_control_line() {
  // 36. <statement or control line> -> <line in block>
  // 37. <statement or control line> -> <control statement line>
  return true;
}

static bool control_statement_line() {
  // 38. <control statement line> -> <control statement>
  return true;
}

static bool line_in_block() {
  // 39. <line in block> -> <statement> <after statement in block>
  return true;
}

static bool after_statement_in_block() {
  // 40. <after statement in block> -> T_EOL
  // 41. <after statement in block> -> T_SEMICOLON <statement or control line>
  return true;
}

static bool statement() {
  // 42. <statement> -> T_KW_RETURN <return expression>

  // 45. <statement> -> <expression>
  // podmínka: aktuální token je jeden z (T_INT_LIT, T_DOUBLE_LIT, T_STRING_LIT, T_LPAREN, T_KW_TRUE, T_KW_FALSE,
  // T_KW_LIST, T_INTERP_STRING) pokud je <statement> uvnitř řádku, ne na začátku, může být aktuální token navíc ještě
  // z (T_PLUS, T_MINUS, T_NOT)

  // 46. <statement> -> T_ID <after statement id>

  // 54. <statement> -> T_KW_VAR T_ID <optional data type> T_ASSIGN <expression>
  // 55. <statement> -> T_KW_VAL T_ID <optional data type> T_ASSIGN <expression>
  return true;
}

static bool return_expression() {
  // 43. <return expression> -> ε
  // 44. <return expression> -> <expression>
  return true;
}

static bool after_statement_id() {
  // 47. <after statement id> -> [PŘEDÁNÍ ANALYZÁTORU VÝRAZŮ]
  // podmínka: aktuální token je jeden z (T_PLUS, T_MINUS, T_MUL, T_DIV, T_EQ, T_NEQ, T_LT, T_LTE, T_GT, T_GTE, T_AND,
  // T_OR, T_DOT, T_PLUS_PLUS) Předání včetně úvodního T_ID ze <statement>

  // 48. <after statement id> -> <fn call>
  // podmínka: aktuální token je T_LPAREN
  // Analyzátoru výrazů je předán celý výraz včetně T_ID a závorek.

  // 49. <after statement id> -> <assign existing>
  // Analyzátoru výrazů je předán pouze výraz za T_ASSIGN.

  // 50. <after statement id> -> ε [PŘEDÁNÍ ANALYZÁTORU VÝRAZŮ]
  // podmínka: aktuální token je T_EOL, T_SEMICOLON, nebo T_KW_ELSE
  // Analyzátoru výrazů je předáno T_ID
  return true;
}

static bool after_statement_line() {
  // 51. <after statement line> -> ε
  // podmínka: aktuální token je T_DEDENT

  // 52. <after statement line> -> <statements>
  return true;
}

static bool fn_call() {
  // 53. <fn call> -> [PŘEDÁNÍ ANALYZÁTORU VÝRAZŮ]
  // Předání včetně T_ID a otevírací T_LPAREN.
  return true;
}

static bool assign_existing() {
  // 56. <assign existing> -> T_ASSIGN <expression>
  return true;
}

static bool control_statement() {
  // 57. <control statement> -> T_KW_WHILE <expression> T_KW_DO T_EOL <block>
  // 58. <control statement> -> T_KW_IF <expression> T_KW_THEN <if then> <else>
  // 68. <control statement> -> T_KW_FOR <for header>
  return true;
}

static bool if_then() {
  // 59. <if then> -> T_EOL <block>
  // 60. <if then> -> <statement line> <after if inline>
  return true;
}

static bool after_if_inline() {
  // 61. <after if inline> -> ε
  // podmínka: aktuální token je T_KW_ELSE

  // 62. <after if inline> -> T_EOL
  return true;
}

static bool else_rule() {
  // 63. <else> -> ε
  // 64. <else> -> T_KW_ELSE <after else>
  return true;
}

static bool after_else() {
  // 65. <after else> -> T_EOL <block>
  // 66. <after else> -> <statement line> T_EOL
  // 67. <after else> -> T_KW_IF <expression> T_KW_THEN <if then> <else>
  return true;
}

static bool for_header() {
  // 69. <for header> -> T_ID T_LEFT_ARROW <expression> <for limit> T_KW_DO <after for do>
  // 70. <for header> -> T_EOL T_INDENT T_ID T_LEFT_ARROW <expression> <for limit> T_EOL <for guard> T_DEDENT
  // T_KW_DO <after for do>
  return true;
}

static bool for_limit() {
  // 71. <for limit> -> T_ID="to" <expression> <for step>
  // 72. <for limit> -> T_ID="until" <expression>
  // 73. <for limit> -> ε
  return true;
}

static bool for_step() {
  // 74. <for step> -> ε
  // 75. <for step> -> T_ID="by" <expression>
  return true;
}

static bool after_for_do() {
  // 76. <after for do> -> T_EOL <block>
  // 77. <after for do> -> <line in block>
  return true;
}

static bool for_guard() {
  // 78. <for guard> -> ε
  // 79. <for guard> -> T_KW_IF <expression> T_EOL <for guard>
  return true;
}
