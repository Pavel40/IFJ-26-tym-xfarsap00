// IFJ26 compiler
/**
 * @file parser.c
 * @brief Implementation of the LL parser.
 * @author Pavel Farsa (xfarsap00)
 */

#include "parser.h"

#include <stdlib.h>
#include <string.h>

#include "error.h"
#include "expr_parser.h"
#include "stack.h"

// Helper structure for the global private parser var.
typedef struct {
  lexer_t* lexer;
  symtable_node_t* global_scope;
  symtable_node_t* curr_scope;
  symbol_t* curr_function;
  ast_node_t* ast;
  token_t token;
  bool is_at_line_start;
  stack_t* read_tokens;  ///< Stack of tokens read from the lexer that the expression parser still needs.
} parser_t;

// Private global parser state variable for convenience.
static parser_t parser;

// Macro for convenience. This is checked in every single rule.
#define CURR_TYPE (parser.token.type)

// Common error messages.
#define AST_NODE_ERR_MSG "AST node allocation failed."
#define STMT_APPEND_ERR_MSG "Statement append failed."
#define TOKEN_COPY_ERR_MSG "Token copy allocation failed."
#define STACK_PUSH_ERR_MSG "Stack push failed."
#define STACK_ALLOC_ERR_MSG "Stack allocation failed."
#define SYNTAX_ERR_MSG "Syntax error."
#define SYMTABLE_SCOPE_ALLOC_ERR_MSG "Symtable scope allocation failed."
#define SYMBOL_ALLOC_ERR_MSG "Symbol allocation failed."
#define AST_FN_APPEND_ERR_MSG "AST function node append failed."
#define PARAM_ALLOC_ERR_MSG "Param allocation failed."
#define ASSIGN_UNDEFINED_VAR_ERR_MSG "Assignment error, variable not defined."
#define SCOPE_ALLOC_ERR_MSG "Scope allocation failed."
#define SAME_SCOPE_REDEF_MSG "Same scope redefinition not allowed."
#define SAME_NAME_PARAMS_MSG "Two parameters of the same name are not allowed."

// Rule declarations. These implement the LL grammar rules.
// Recursive descent is used. The functions return true on parse success, false on syntax error.
// AST is built when possible, symtable scopes and symbols are inserted as well.
static bool program(void);
static bool functions(void);
static bool function(void);
static bool after_function_definition(ast_node_t* function_body);
static bool after_function(void);
static bool import(void);
static bool main_rule(void);
static bool optional_eol(void);
static bool optional_data_type(symbol_t* symbol);
static bool fn_params(void);
static bool fn_param(void);
static bool fn_param_separator(void);
static bool after_comma_fn_param(void);
static bool data_type(symbol_t* symbol);
static bool block(ast_node_t* parent_block);
static bool statements(ast_node_t* parent_block);
static bool statement_line(ast_node_t* parent_block);
static bool after_statement_semicolon(ast_node_t* parent_block);
static bool statement_or_control_line(ast_node_t* parent_block);
static bool control_statement_line(ast_node_t* parent_block);
static bool line_in_block(ast_node_t* parent_block);
static bool after_statement_in_block(ast_node_t* parent_block);
static bool statement(ast_node_t* parent_block);
static bool return_expression(ast_node_t* parent_block);
static bool after_statement_id(token_t* id_token, ast_node_t* parent_block);
static bool after_statement_line(ast_node_t* parent_block);
static bool fn_call(token_t id_token, token_t lparen_token, ast_node_t* parent_block);
static bool assign_existing(token_t* id_token, ast_node_t* parent_block);
static bool control_statement(ast_node_t* parent_block);
static bool if_then(ast_node_t* parent_block);
static bool after_if_inline(void);
static bool else_rule(ast_node_t** parent_block, symtable_node_t** else_scope);
static bool after_else(ast_node_t* parent_block);
static bool for_header(ast_node_t* parent_block);
static bool for_limit(ast_node_t** for_source);
static bool for_step(ast_node_t* range_node);
static bool after_for_do(ast_node_t* parent_block);
static bool for_guard(ast_node_t** guard);

// Fetches the next token from the lexer. If a token is on the read tokens stack, pops and returns it instead.
// Expression parser may leave tokens it fetched from the lexer there.
static void next_token() {
  parser.is_at_line_start = CURR_TYPE == T_EOL || CURR_TYPE == T_INDENT || CURR_TYPE == T_DEDENT;

  if (CURR_TYPE == T_STRING_LIT || CURR_TYPE == T_ID || CURR_TYPE == T_INTERP_STRING) {
    free(parser.token.value.string_value);
  }

  if (stack_item_count(parser.read_tokens) > 0) {
    token_t* token = stack_pop(parser.read_tokens);
    parser.token = *token;
    free(token);
  } else {
    parser.token = get_next_token(parser.lexer);
  }
}

// Creates a deep copy of a token.
static token_t* token_copy(token_t orig_token) {
  token_t* new_token = malloc(sizeof(token_t));
  if (new_token == NULL) error_exit(ERR_INTERNAL, TOKEN_COPY_ERR_MSG);
  *new_token = orig_token;

  if (orig_token.type == T_STRING_LIT || orig_token.type == T_ID || orig_token.type == T_INTERP_STRING) {
    new_token->value.string_value = malloc(sizeof(char) * strlen(orig_token.value.string_value) + 1);
    if (new_token->value.string_value == NULL) error_exit(ERR_INTERNAL, TOKEN_COPY_ERR_MSG);
    strcpy(new_token->value.string_value, orig_token.value.string_value);
  }

  return new_token;
}

// Frees a token, including string value.
void free_token(void* pointer) {
  if (pointer == NULL) return;
  token_t* token = (token_t*)pointer;
  if (token->type == T_STRING_LIT || token->type == T_ID || token->type == T_INTERP_STRING) {
    free(token->value.string_value);
  }
  free(token);
}

// Creates a deep copy of a token and pushes it to the read_tokens stack for the expression parser.
static void push_read_token(token_t token) {
  token_t* copy = token_copy(token);
  if (!stack_push(parser.read_tokens, copy)) {
    free_token(copy);
    error_exit(ERR_INTERNAL, STACK_PUSH_ERR_MSG);
  }
}

typedef bool (*is_valid_end_token_callback_t)(token_t);

// Convenience wrapper around the expression parser's public function.
static ast_node_t* parse_expression(is_valid_end_token_callback_t is_valid_end_token_callback) {
  ast_node_t* expression = parse_expr(parser.lexer, parser.curr_scope, parser.read_tokens, is_valid_end_token_callback);
  return expression;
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

// Fills the global symtable with builtin function symbols.
static void builtin_functions_symtable_fill(symtable_node_t* root_symtable_node) {
  // codegen does not need param symbols for built in functions

  // print(value: Any): Unit
  symbol_t* fn_symbol = symbol_lookup_add(root_symtable_node, "print");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_PRINT;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = UNIT;
  param_t* fn_param = symbol_add_param(fn_symbol, ANY);
  if (fn_param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);

  // readLine(): String
  fn_symbol = symbol_lookup_add(root_symtable_node, "readLine");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_READLINE;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = STRING;

  // readInt(): Int
  fn_symbol = symbol_lookup_add(root_symtable_node, "readInt");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_READINT;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = INT;

  // readDouble(): Double
  fn_symbol = symbol_lookup_add(root_symtable_node, "readDouble");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_READDOUBLE;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = DOUBLE;

  // readBoolean(): Boolean
  fn_symbol = symbol_lookup_add(root_symtable_node, "readBoolean");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_READBOOLEAN;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = BOOL;

  // toStr(value: Any): String
  fn_symbol = symbol_lookup_add(root_symtable_node, "toStr");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_TOSTR;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = STRING;
  fn_param = symbol_add_param(fn_symbol, ANY);
  if (fn_param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);

  // toInt(value: Double): Int
  fn_symbol = symbol_lookup_add(root_symtable_node, "toInt");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_TOINT;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = INT;
  fn_param = symbol_add_param(fn_symbol, DOUBLE);
  if (fn_param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);

  // strLength(value: String): Int
  fn_symbol = symbol_lookup_add(root_symtable_node, "strLength");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_STRLENGTH;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = INT;
  fn_param = symbol_add_param(fn_symbol, STRING);
  if (fn_param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);

  // subStr(value: String, start: Int, end: Int): String
  fn_symbol = symbol_lookup_add(root_symtable_node, "subStr");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_SUBSTR;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = STRING;
  fn_param = symbol_add_param(fn_symbol, STRING);
  if (fn_param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);
  fn_param = symbol_add_param(fn_symbol, INT);
  if (fn_param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);
  fn_param = symbol_add_param(fn_symbol, INT);
  if (fn_param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);

  // ord(value: String, index: Int): Int
  fn_symbol = symbol_lookup_add(root_symtable_node, "ord");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_ORD;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = INT;
  fn_param = symbol_add_param(fn_symbol, STRING);
  if (fn_param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);
  fn_param = symbol_add_param(fn_symbol, INT);
  if (fn_param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);

  // chr(code: Int): String
  fn_symbol = symbol_lookup_add(root_symtable_node, "chr");
  if (fn_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  fn_symbol->builtin_function = BUILTIN_CHR;
  fn_symbol->is_function_defined = true;
  fn_symbol->kind = FUNCTION;
  fn_symbol->type = STRING;
  fn_param = symbol_add_param(fn_symbol, INT);
  if (fn_param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);
}

void parse(lexer_t* lexer, symtable_node_t* symtable_tree, ast_node_t* ast) {
  parser.lexer = lexer;
  parser.global_scope = symtable_tree;
  parser.curr_scope = symtable_tree;
  parser.curr_function = NULL;
  parser.ast = ast;

  parser.is_at_line_start = true;
  parser.token = get_next_token(parser.lexer);

  stack_t* read_tokens = stack_init(free_token);
  if (read_tokens == NULL) error_exit(ERR_INTERNAL, STACK_ALLOC_ERR_MSG);
  parser.read_tokens = read_tokens;

  bool result = false;

  builtin_functions_symtable_fill(symtable_tree);

  result = program();
  if (!result) error_exit(ERR_SYNTAX, SYNTAX_ERR_MSG);

  stack_free(parser.read_tokens);
}

ast_node_t* parse_block(lexer_t* lexer_struct, symtable_node_t* block_scope, stack_t* read_tokens) {
  parser_t backup = parser;
  parser.lexer = lexer_struct;
  parser.curr_scope = block_scope;
  parser.read_tokens = read_tokens;
  parser.token = (token_t){.type = T_EOL};  // just to make sure next_token does not free the backed up token's string

  next_token();  // loads the expected T_EOL from the stack
  if (CURR_TYPE != T_EOL) error_exit(ERR_SYNTAX, SYNTAX_ERR_MSG);
  next_token();

  // 30. <block> -> T_INDENT <statements> T_DEDENT
  ast_node_t* block = ast_block(block_scope);
  if (block == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);

  if (CURR_TYPE != T_INDENT) error_exit(ERR_SYNTAX, SYNTAX_ERR_MSG);
  next_token();

  bool result = statements(block);
  if (!result) error_exit(ERR_SYNTAX, "Syntax error.");

  if (CURR_TYPE != T_DEDENT) error_exit(ERR_SYNTAX, SYNTAX_ERR_MSG);

  parser = backup;
  return block;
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

  bool result = function();
  if (!result) return false;

  result = after_function();
  if (!result) return false;

  return true;
}

static bool function_definition(bool is_main_definition) {
  symtable_node_t* parent_scope = parser.curr_scope;
  symbol_t* parent_function = parser.curr_function;
  symtable_node_t* curr_scope = symtable_node_init(parent_scope);
  if (curr_scope == NULL) error_exit(ERR_INTERNAL, SYMTABLE_SCOPE_ALLOC_ERR_MSG);
  parser.curr_scope = curr_scope;

  bool result = CURR_TYPE == T_KW_DEF;
  if (!result) return false;
  next_token();

  if (CURR_TYPE != T_ID) return false;

  symbol_t* symbol = symbol_lookup_add(parser.global_scope, parser.token.value.string_value);
  if (symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);

  // function redefinition is not allowed
  if (symbol->is_function_defined) error_exit(ERR_SEM_REDEF, SAME_SCOPE_REDEF_MSG);

  symbol->is_main_function = is_main_definition;
  symbol->is_function_defined = true;
  symbol->kind = FUNCTION;
  parser.curr_function = symbol;

  next_token();

  ast_node_t* body = ast_block(curr_scope);
  if (body == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);

  ast_node_t* function_node = ast_def_func(symbol, body);
  if (function_node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
  if (!ast_program_append_fn(parser.ast, function_node)) error_exit(ERR_INTERNAL, AST_FN_APPEND_ERR_MSG);

  if (CURR_TYPE != T_LPAREN) return false;
  next_token();

  result = fn_params();
  if (!result) return false;

  if (CURR_TYPE != T_RPAREN) return false;
  next_token();

  result = optional_data_type(parser.curr_function);
  if (!result) return false;

  if (CURR_TYPE != T_ASSIGN) return false;
  next_token();

  result = after_function_definition(body);
  if (!result) return false;

  parser.curr_scope = parent_scope;
  parser.curr_function = parent_function;

  return true;
}

static bool function() {
  // 3. <function> -> <main>
  if (CURR_TYPE == T_AT_MAIN) {
    bool result = main_rule();
    return result;
  }

  // 4. <function> -> T_KW_DEF T_ID T_LPAREN <fn params> T_RPAREN <optional data type> T_ASSIGN <after function
  // definition>

  return function_definition(false);
}

bool expr_end_at_eol(token_t token) { return token.type == T_EOL; }

static bool after_function_definition(ast_node_t* function_body) {
  // 5. <after function definition> -> T_EOL <block>
  if (CURR_TYPE == T_EOL) {
    next_token();
    return block(function_body);
  }

  // 6. <after function definition> -> <expression> T_EOL
  push_read_token(parser.token);
  ast_node_t* expression = parse_expression(expr_end_at_eol);
  ast_node_t* expr_statement = ast_expr_stmt(expression);
  if (expr_statement == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
  if (!ast_block_append_stmt(function_body, expr_statement)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);
  next_token();

  if (CURR_TYPE != T_EOL) return false;
  next_token();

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

static bool main_rule() {
  // 10. <main> -> T_AT_MAIN <optional eol> T_KW_DEF T_ID T_LPAREN <fn params> T_RPAREN <optional data type> T_ASSIGN
  // <after function definition>
  if (CURR_TYPE != T_AT_MAIN) return false;
  next_token();

  bool result = optional_eol();
  if (!result) return false;

  return function_definition(true);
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

static bool optional_data_type(symbol_t* symbol) {
  // 16. <optional data type> -> T_COLON <data type>
  if (CURR_TYPE == T_COLON) {
    next_token();
    return data_type(symbol);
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

  // two params of the same name are not allowed
  if (symbol_find_local(parser.curr_scope, parser.token.value.string_value) != NULL)
    error_exit(ERR_SEM_REDEF, SAME_NAME_PARAMS_MSG);

  param_t* param = symbol_add_param(parser.curr_function, TYPE_UNKNOWN);
  if (param == NULL) error_exit(ERR_INTERNAL, PARAM_ALLOC_ERR_MSG);

  symbol_t* param_symbol = symbol_lookup_add(parser.curr_scope, parser.token.value.string_value);
  if (param_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
  param_symbol->is_mutable = false;
  param_symbol->kind = VARIABLE;
  param->symbol = param_symbol;

  next_token();

  if (CURR_TYPE != T_COLON) return false;
  next_token();

  bool result = data_type(param_symbol);
  if (!result) return false;

  param->type = param_symbol->type;
  param->list_type = param_symbol->list_type;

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
  // Allow a trailing comma only if a newline precedes T_RPAREN.
  if (CURR_TYPE == T_RPAREN && parser.token.newline_before) return true;

  return false;
}

static bool data_type(symbol_t* symbol) {
  // 24. <data type> -> T_KW_INT
  if (CURR_TYPE == T_KW_INT) {
    if (symbol->type == LIST) {
      symbol->list_type.type = INT;
    } else
      symbol->type = INT;
    next_token();
    return true;
  }
  // 25. <data type> -> T_KW_DOUBLE
  if (CURR_TYPE == T_KW_DOUBLE) {
    if (symbol->type == LIST) {
      symbol->list_type.type = DOUBLE;
    } else
      symbol->type = DOUBLE;
    next_token();
    return true;
  }
  // 26. <data type> -> T_KW_STRING
  if (CURR_TYPE == T_KW_STRING) {
    if (symbol->type == LIST) {
      symbol->list_type.type = STRING;
    } else
      symbol->type = STRING;
    next_token();
    return true;
  }
  // 27. <data type> -> T_KW_UNIT
  if (CURR_TYPE == T_KW_UNIT) {
    if (symbol->type == LIST) {
      symbol->list_type.type = UNIT;
    } else
      symbol->type = UNIT;
    next_token();
    return true;
  }
  // 28. <data type> -> T_KW_BOOLEAN
  if (CURR_TYPE == T_KW_BOOLEAN) {
    if (symbol->type == LIST) {
      symbol->list_type.type = BOOL;
    } else
      symbol->type = BOOL;
    next_token();
    return true;
  }
  // 29. <data type> -> T_KW_LIST T_LBRACKET <data type> T_RBRACKET
  if (CURR_TYPE == T_KW_LIST) {
    symbol->type = LIST;
    symbol->list_type.depth++;
    next_token();

    if (CURR_TYPE != T_LBRACKET) return false;
    next_token();

    bool result = data_type(symbol);
    if (!result) return false;

    if (CURR_TYPE != T_RBRACKET) return false;
    next_token();

    return true;
  }

  return false;
}

static bool block(ast_node_t* parent_block) {
  // 30. <block> -> T_INDENT <statements> T_DEDENT
  if (CURR_TYPE != T_INDENT) return false;
  next_token();

  bool result = statements(parent_block);
  if (!result) return false;

  if (CURR_TYPE != T_DEDENT) return false;
  next_token();

  return true;
}

static bool statements(ast_node_t* parent_block) {
  // 31. <statements> -> <line in block> <after statement line>
  if (is_statement_start()) {
    bool result = line_in_block(parent_block);
    if (!result) return false;

    result = after_statement_line(parent_block);
    if (!result) return false;

    return true;
  }

  // 32. <statements> -> <control statement line> <after statement line>
  // Control statement blocks end with T_DEDENT and have no trailing T_EOL.
  if (is_control_statement_start()) {
    bool result = control_statement_line(parent_block);
    if (!result) return false;

    result = after_statement_line(parent_block);
    if (!result) return false;

    return true;
  }

  return false;
}

static bool statement_line(ast_node_t* parent_block) {
  // 33. <statement line> -> <statement> <after statement semicolon>
  if (is_statement_start()) {
    bool result = statement(parent_block);
    if (!result) return false;

    result = after_statement_semicolon(parent_block);
    if (!result) return false;

    return true;
  }
  return false;
}

static bool after_statement_semicolon(ast_node_t* parent_block) {
  // 35. <after statement semicolon> -> T_SEMICOLON <statement line>
  if (CURR_TYPE == T_SEMICOLON) {
    next_token();
    return statement_line(parent_block);
  }

  // 34. <after statement semicolon> -> ε
  return true;
}

static bool statement_or_control_line(ast_node_t* parent_block) {
  // 36. <statement or control line> -> <line in block>
  if (is_statement_start()) {
    return line_in_block(parent_block);
  }

  // 37. <statement or control line> -> <control statement line>
  if (is_control_statement_start()) {
    return control_statement_line(parent_block);
  }

  return false;
}

static bool control_statement_line(ast_node_t* parent_block) {
  // 38. <control statement line> -> <control statement>
  if (is_control_statement_start()) {
    return control_statement(parent_block);
  }
  return false;
}

static bool line_in_block(ast_node_t* parent_block) {
  // 39. <line in block> -> <statement> <after statement in block>
  if (is_statement_start()) {
    bool result = statement(parent_block);
    if (!result) return false;

    result = after_statement_in_block(parent_block);
    if (!result) return false;

    return true;
  }
  return false;
}

static bool after_statement_in_block(ast_node_t* parent_block) {
  // 40. <after statement in block> -> T_EOL
  if (CURR_TYPE == T_EOL) {
    next_token();
    return true;
  }

  // 41. <after statement in block> -> T_SEMICOLON <statement or control line>
  if (CURR_TYPE == T_SEMICOLON) {
    next_token();

    bool result = statement_or_control_line(parent_block);
    if (!result) return false;

    return true;
  }

  return false;
}

bool expr_end_at_statement(token_t token) {
  return token.type == T_SEMICOLON || token.type == T_EOL || token.type == T_KW_ELSE;
}

static bool statement(ast_node_t* parent_block) {
  // 42. <statement> -> T_KW_RETURN <return expression>
  if (CURR_TYPE == T_KW_RETURN) {
    next_token();
    return return_expression(parent_block);
  }

  // 45. <statement> -> <expression>
  // Allow unary +, -, and ! only after the start of a line.
  if (CURR_TYPE == T_INT_LIT || CURR_TYPE == T_DOUBLE_LIT || CURR_TYPE == T_STRING_LIT || CURR_TYPE == T_LPAREN ||
      CURR_TYPE == T_KW_TRUE || CURR_TYPE == T_KW_FALSE || CURR_TYPE == T_KW_LIST || CURR_TYPE == T_INTERP_STRING ||
      (!parser.is_at_line_start && (CURR_TYPE == T_PLUS || CURR_TYPE == T_MINUS || CURR_TYPE == T_NOT))) {
    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_statement);
    ast_node_t* expr_statement = ast_expr_stmt(expression);
    if (expr_statement == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
    if (!ast_block_append_stmt(parent_block, expr_statement)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);
    next_token();

    return true;
  }

  // 46. <statement> -> T_ID <after statement id>
  if (CURR_TYPE == T_ID) {
    token_t* id_token = token_copy(parser.token);
    next_token();
    bool result = after_statement_id(id_token, parent_block);
    free_token(id_token);
    return result;
  }

  // 54. <statement> -> T_KW_VAR T_ID <optional data type> T_ASSIGN <expression>
  if (CURR_TYPE == T_KW_VAR) {
    next_token();

    if (CURR_TYPE != T_ID) return false;
    token_t* id_token = token_copy(parser.token);
    next_token();

    symbol_t declared_type = {
        0};  // can't add the var to the symtable yet, as the expr analyzer would use the currently declared symbol
    bool result = optional_data_type(&declared_type);
    if (!result) return false;

    if (CURR_TYPE != T_ASSIGN) return false;
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_statement);

    // var redeclaration in the same scope is not allowed
    if (symbol_find_local(parser.curr_scope, id_token->value.string_value) != NULL)
      error_exit(ERR_SEM_REDEF, SAME_SCOPE_REDEF_MSG);

    symbol_t* var_symbol = symbol_lookup_add(parser.curr_scope, id_token->value.string_value);
    if (var_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
    var_symbol->is_mutable = true;
    var_symbol->kind = VARIABLE;
    var_symbol->type = declared_type.type;
    var_symbol->list_type = declared_type.list_type;

    ast_node_t* node = ast_def_var(var_symbol, expression);
    if (node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
    if (!ast_block_append_stmt(parent_block, node)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);
    next_token();

    free_token(id_token);
    return true;
  }

  // 55. <statement> -> T_KW_VAL T_ID <optional data type> T_ASSIGN <expression>
  if (CURR_TYPE == T_KW_VAL) {
    next_token();

    if (CURR_TYPE != T_ID) return false;
    token_t* id_token = token_copy(parser.token);
    next_token();

    symbol_t declared_type = {
        0};  // can't add the var to the symtable yet, as the expr analyzer would use the currently declared symbol
    bool result = optional_data_type(&declared_type);
    if (!result) return false;

    if (CURR_TYPE != T_ASSIGN) return false;
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_statement);

    // var redeclaration in the same scope is not allowed
    if (symbol_find_local(parser.curr_scope, id_token->value.string_value) != NULL)
      error_exit(ERR_SEM_REDEF, SAME_SCOPE_REDEF_MSG);

    symbol_t* var_symbol = symbol_lookup_add(parser.curr_scope, id_token->value.string_value);
    if (var_symbol == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
    var_symbol->is_mutable = false;
    var_symbol->kind = VARIABLE;
    var_symbol->type = declared_type.type;
    var_symbol->list_type = declared_type.list_type;

    ast_node_t* node = ast_def_var(var_symbol, expression);
    if (node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
    if (!ast_block_append_stmt(parent_block, node)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);
    next_token();

    free_token(id_token);
    return true;
  }

  return false;
}

static bool return_expression(ast_node_t* parent_block) {
  // 43. <return expression> -> ε
  if (expr_end_at_statement(parser.token)) {
    ast_node_t* return_statement = ast_return(NULL);
    if (return_statement == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
    if (!ast_block_append_stmt(parent_block, return_statement)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);
    return true;
  }

  // 44. <return expression> -> <expression>
  push_read_token(parser.token);
  ast_node_t* expression = parse_expression(expr_end_at_statement);
  ast_node_t* return_statement = ast_return(expression);
  if (return_statement == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
  if (!ast_block_append_stmt(parent_block, return_statement)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);
  next_token();

  return true;
}

static bool after_statement_id(token_t* id_token, ast_node_t* parent_block) {
  // 47. <after statement id> -> [EXPRESSION PARSER]
  // Pass the leading identifier and the operator to the expression parser.
  if (CURR_TYPE == T_PLUS || CURR_TYPE == T_MINUS || CURR_TYPE == T_MUL || CURR_TYPE == T_DIV || CURR_TYPE == T_EQ ||
      CURR_TYPE == T_NEQ || CURR_TYPE == T_LT || CURR_TYPE == T_LTE || CURR_TYPE == T_GT || CURR_TYPE == T_GTE ||
      CURR_TYPE == T_AND || CURR_TYPE == T_OR || CURR_TYPE == T_DOT || CURR_TYPE == T_PLUS_PLUS) {
    push_read_token(parser.token);
    push_read_token(*id_token);
    ast_node_t* expression = parse_expression(expr_end_at_statement);
    ast_node_t* expr_statement = ast_expr_stmt(expression);
    if (expr_statement == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
    if (!ast_block_append_stmt(parent_block, expr_statement)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);
    next_token();

    return true;
  }

  // 48. <after statement id> -> <fn call>
  if (CURR_TYPE == T_LPAREN) {
    return fn_call(*id_token, parser.token, parent_block);
  }

  // 49. <after statement id> -> <assign existing>
  // Pass only the expression after T_ASSIGN.
  if (CURR_TYPE == T_ASSIGN) {
    return assign_existing(id_token, parent_block);
  }

  // 50. <after statement id> -> ε [EXPRESSION PARSER]
  // Pass the identifier and the statement delimiter to the expression parser.
  if (CURR_TYPE == T_EOL || CURR_TYPE == T_SEMICOLON || CURR_TYPE == T_KW_ELSE) {
    push_read_token(parser.token);
    push_read_token(*id_token);
    ast_node_t* expression = parse_expression(expr_end_at_statement);
    ast_node_t* expr_statement = ast_expr_stmt(expression);
    if (expr_statement == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
    if (!ast_block_append_stmt(parent_block, expr_statement)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);
    next_token();
    return true;
  }

  return false;
}

static bool after_statement_line(ast_node_t* parent_block) {
  // 52. <after statement line> -> <statements>
  if (is_statement_start() || is_control_statement_start()) {
    return statements(parent_block);
  }

  // 51. <after statement line> -> ε
  if (CURR_TYPE == T_DEDENT) return true;

  return false;
}

static bool fn_call(token_t id_token, token_t lparen_token, ast_node_t* parent_block) {
  // 53. <fn call> -> [EXPRESSION PARSER]
  // Pass the identifier and opening parenthesis to the expression parser.
  push_read_token(lparen_token);
  push_read_token(id_token);
  ast_node_t* expression = parse_expression(expr_end_at_statement);
  ast_node_t* expr_statement = ast_expr_stmt(expression);
  if (expr_statement == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
  if (!ast_block_append_stmt(parent_block, expr_statement)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);
  next_token();
  return true;
}

static bool assign_existing(token_t* id_token, ast_node_t* parent_block) {
  // 56. <assign existing> -> T_ASSIGN <expression>
  if (CURR_TYPE != T_ASSIGN) return false;
  next_token();

  push_read_token(parser.token);
  ast_node_t* expression = parse_expression(expr_end_at_statement);
  symbol_t* target = symbol_find_traverse_parents(parser.curr_scope, id_token->value.string_value);
  if (target == NULL) error_exit(ERR_SEM_NDEF, ASSIGN_UNDEFINED_VAR_ERR_MSG);
  ast_node_t* assign_node = ast_assign(target, expression);
  if (assign_node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
  if (!ast_block_append_stmt(parent_block, assign_node)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);
  next_token();

  return true;
}

bool expr_end_at_do(token_t token) { return token.type == T_KW_DO; }
bool expr_end_at_then(token_t token) { return token.type == T_KW_THEN; }

static bool if_statement(ast_node_t* parent_block) {
  next_token();

  symtable_node_t* parent_scope = parser.curr_scope;
  symtable_node_t* then_scope = symtable_node_init(parent_scope);
  if (then_scope == NULL) error_exit(ERR_INTERNAL, SYMTABLE_SCOPE_ALLOC_ERR_MSG);

  push_read_token(parser.token);
  ast_node_t* expression = parse_expression(expr_end_at_then);
  ast_node_t* then_body = ast_block(then_scope);
  if (then_body == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
  ast_node_t* if_node = ast_if(expression, then_body, NULL);
  if (if_node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
  next_token();

  if (CURR_TYPE != T_KW_THEN) return false;
  next_token();

  parser.curr_scope = then_scope;
  bool result = if_then(then_body);
  if (!result) return false;

  parser.curr_scope = parent_scope;
  ast_node_t* else_body = NULL;
  symtable_node_t* else_scope = NULL;
  result = else_rule(&else_body, &else_scope);
  if (!result) return false;
  if_node->data.if_stmt.else_branch = else_body;

  if (!ast_block_append_stmt(parent_block, if_node)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);

  parser.curr_scope = parent_scope;
  return result;
}

static bool control_statement(ast_node_t* parent_block) {
  // 57. <control statement> -> T_KW_WHILE <expression> T_KW_DO T_EOL <block>
  if (CURR_TYPE == T_KW_WHILE) {
    next_token();

    symtable_node_t* parent_scope = parser.curr_scope;
    symtable_node_t* curr_scope = symtable_node_init(parent_scope);
    if (curr_scope == NULL) error_exit(ERR_INTERNAL, SYMTABLE_SCOPE_ALLOC_ERR_MSG);

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_do);
    ast_node_t* body = ast_block(curr_scope);
    if (body == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
    ast_node_t* while_node = ast_while(expression, body);
    if (while_node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
    next_token();

    if (CURR_TYPE != T_KW_DO) return false;
    next_token();

    if (CURR_TYPE != T_EOL) return false;
    next_token();

    parser.curr_scope = curr_scope;
    bool result = block(body);
    if (!result) return false;
    if (!ast_block_append_stmt(parent_block, while_node)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);

    parser.curr_scope = parent_scope;
    return result;
  }

  // 58. <control statement> -> T_KW_IF <expression> T_KW_THEN <if then> <else>
  if (CURR_TYPE == T_KW_IF) {
    return if_statement(parent_block);
  }

  // 68. <control statement> -> T_KW_FOR <for header>
  if (CURR_TYPE == T_KW_FOR) {
    next_token();
    return for_header(parent_block);
  }

  return false;
}

static bool if_then(ast_node_t* parent_block) {
  // 59. <if then> -> T_EOL <block>
  if (CURR_TYPE == T_EOL) {
    next_token();
    return block(parent_block);
  }

  // 60. <if then> -> <statement line> <after if inline>
  if (is_statement_start()) {
    bool result = statement_line(parent_block);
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
  if (CURR_TYPE == T_KW_ELSE) {
    return true;
  }

  return false;
}

static bool else_rule(ast_node_t** parent_block, symtable_node_t** else_scope) {
  // 64. <else> -> T_KW_ELSE <after else>
  if (CURR_TYPE == T_KW_ELSE) {
    next_token();
    *else_scope = symtable_node_init(parser.curr_scope);
    if (*else_scope == NULL) error_exit(ERR_INTERNAL, SCOPE_ALLOC_ERR_MSG);
    symtable_node_t* parent_scope = parser.curr_scope;
    parser.curr_scope = *else_scope;
    *parent_block = ast_block(*else_scope);
    if (*parent_block == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);

    bool result = after_else(*parent_block);
    parser.curr_scope = parent_scope;
    return result;
  }

  // 63. <else> -> ε
  return true;
}

static bool after_else(ast_node_t* parent_block) {
  // 65. <after else> -> T_EOL <block>
  if (CURR_TYPE == T_EOL) {
    next_token();
    return block(parent_block);
  }

  // 66. <after else> -> <statement line> T_EOL
  if (is_statement_start()) {
    bool result = statement_line(parent_block);
    if (!result) return false;

    if (CURR_TYPE != T_EOL) return false;
    next_token();

    return true;
  }

  // 67. <after else> -> T_KW_IF <expression> T_KW_THEN <if then> <else>
  if (CURR_TYPE == T_KW_IF) {
    return if_statement(parent_block);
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

static bool for_header(ast_node_t* parent_block) {
  // 69. <for header> -> T_ID T_LEFT_ARROW <expression> <for limit> T_KW_DO <after for do>
  if (CURR_TYPE == T_ID) {
    symtable_node_t* parent_scope = parser.curr_scope;
    symtable_node_t* header_scope = symtable_node_init(parent_scope);
    if (header_scope == NULL) error_exit(ERR_INTERNAL, SCOPE_ALLOC_ERR_MSG);

    symbol_t* control_var = symbol_lookup_add(header_scope, parser.token.value.string_value);
    if (control_var == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
    control_var->is_mutable = false;
    control_var->kind = VARIABLE;
    next_token();

    if (CURR_TYPE != T_LEFT_ARROW) return false;
    next_token();

    push_read_token(parser.token);
    ast_node_t* source = parse_expression(expr_end_at_for_limit);
    next_token();

    bool result = for_limit(&source);
    if (!result) return false;

    if (CURR_TYPE != T_KW_DO) return false;
    next_token();

    symtable_node_t* do_scope = symtable_node_init(header_scope);
    if (do_scope == NULL) error_exit(ERR_INTERNAL, SCOPE_ALLOC_ERR_MSG);
    parser.curr_scope = do_scope;

    ast_node_t* do_body = ast_block(do_scope);
    if (do_body == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);

    result = after_for_do(do_body);
    ast_node_t* for_node = ast_for(control_var, source, NULL, do_body, header_scope);
    if (for_node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);

    if (!ast_block_append_stmt(parent_block, for_node)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);

    parser.curr_scope = parent_scope;
    return result;
  }

  // 70. <for header> -> T_EOL T_INDENT T_ID T_LEFT_ARROW <expression> <for limit> T_EOL <for guard> T_DEDENT
  // T_KW_DO <after for do>
  if (CURR_TYPE == T_EOL) {
    next_token();

    if (CURR_TYPE != T_INDENT) return false;
    next_token();

    if (CURR_TYPE != T_ID) return false;
    symtable_node_t* parent_scope = parser.curr_scope;
    symtable_node_t* header_scope = symtable_node_init(parent_scope);
    if (header_scope == NULL) error_exit(ERR_INTERNAL, SCOPE_ALLOC_ERR_MSG);

    symbol_t* control_var = symbol_lookup_add(header_scope, parser.token.value.string_value);
    if (control_var == NULL) error_exit(ERR_INTERNAL, SYMBOL_ALLOC_ERR_MSG);
    control_var->is_mutable = false;
    control_var->kind = VARIABLE;
    next_token();

    if (CURR_TYPE != T_LEFT_ARROW) return false;
    next_token();

    push_read_token(parser.token);
    ast_node_t* source = parse_expression(expr_end_at_for_limit_multiline);
    next_token();

    bool result = for_limit(&source);
    parser.curr_scope = header_scope;  // activate here to allow for a variable of the same name (different scope) as
                                       // the control var in the limit
    if (!result) return false;

    if (CURR_TYPE != T_EOL) return false;
    next_token();

    ast_node_t* guard = NULL;
    result = for_guard(&guard);
    if (!result) return false;

    if (CURR_TYPE != T_DEDENT) return false;
    next_token();

    if (CURR_TYPE != T_KW_DO) return false;
    next_token();

    symtable_node_t* do_scope = symtable_node_init(header_scope);
    if (do_scope == NULL) error_exit(ERR_INTERNAL, SCOPE_ALLOC_ERR_MSG);
    parser.curr_scope = do_scope;

    ast_node_t* do_body = ast_block(do_scope);
    if (do_body == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);

    result = after_for_do(do_body);

    ast_node_t* for_node = ast_for(control_var, source, guard, do_body, header_scope);
    if (for_node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);

    if (!ast_block_append_stmt(parent_block, for_node)) error_exit(ERR_INTERNAL, STMT_APPEND_ERR_MSG);

    parser.curr_scope = parent_scope;
    return result;
  }

  return false;
}

bool expr_end_at_for_step(token_t token) {
  return (token.type == T_ID && strcmp(token.value.string_value, "by") == 0) || (token.type == T_KW_DO) ||
         (token.type == T_EOL);
}

bool expr_end_at_do_eol(token_t token) { return token.type == T_EOL || token.type == T_KW_DO; }

static bool for_limit(ast_node_t** for_source) {
  // 71. <for limit> -> T_ID="to" <expression> <for step>
  if (CURR_TYPE == T_ID && strcmp(parser.token.value.string_value, "to") == 0) {
    next_token();
    ast_node_t* for_source_orig = *for_source;

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_for_step);
    ast_node_t* range_node = ast_range(for_source_orig, expression, NULL, true);
    if (range_node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
    next_token();

    bool result = for_step(range_node);

    *for_source = range_node;
    return result;
  }

  // 72. <for limit> -> T_ID="until" <expression>
  if (CURR_TYPE == T_ID && strcmp(parser.token.value.string_value, "until") == 0) {
    next_token();
    ast_node_t* for_source_orig = *for_source;

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_do_eol);
    ast_node_t* range_node = ast_range(for_source_orig, expression, NULL, false);
    if (range_node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
    next_token();

    *for_source = range_node;
    return true;
  }

  // 73. <for limit> -> ε
  return true;
}

static bool for_step(ast_node_t* range_node) {
  // 75. <for step> -> T_ID="by" <expression>
  if (CURR_TYPE == T_ID && strcmp(parser.token.value.string_value, "by") == 0) {
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_do_eol);
    range_node->data.range.step = expression;
    next_token();

    return true;
  }

  // 74. <for step> -> ε
  return true;
}

static bool after_for_do(ast_node_t* parent_block) {
  // 76. <after for do> -> T_EOL <block>
  if (CURR_TYPE == T_EOL) {
    next_token();
    return block(parent_block);
  }

  // 77. <after for do> -> <line in block>
  if (is_statement_start()) {
    return line_in_block(parent_block);
  }

  return false;
}

static bool for_guard(ast_node_t** guard) {
  // 79. <for guard> -> T_KW_IF <expression> T_EOL <for guard>
  if (CURR_TYPE == T_KW_IF) {
    next_token();

    push_read_token(parser.token);
    ast_node_t* expression = parse_expression(expr_end_at_eol);

    if (*guard == NULL) {
      *guard = expression;
    } else {
      ast_node_t* and_node = ast_bin_op(AST_OP_AND, *guard, expression);
      if (and_node == NULL) error_exit(ERR_INTERNAL, AST_NODE_ERR_MSG);
      *guard = and_node;
    }

    next_token();

    if (CURR_TYPE != T_EOL) return false;
    next_token();

    return for_guard(guard);
  }

  // 78. <for guard> -> ε
  return true;
}
