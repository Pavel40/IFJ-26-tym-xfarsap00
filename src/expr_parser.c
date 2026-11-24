// IFJ26 compiler
/**
 * @file expr_parser.c
 * @brief Implementation of precedential analysis for expressions
 * @author Dominik Vattai (xvattad00)
 */

#include "expr_parser.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "error.h"
#include "lexer.h"
#include "parser.h"
#include "stack.h"
#include "symtable.h"

/**
 * @brief Enum for types of symbols in precedence table and items to be pushed to PA stack
 */
typedef enum {
  PLUS,  //  TERMINALS  ↓
  MINUS,
  MULTIPLY,
  DIVIDE,
  LT,
  LTE,
  GT,
  GTE,
  EQ,
  NEQ,
  UN_MINUS,
  L_PAREN,
  R_PAREN,
  ID,
  NOT,
  AND,
  OR,
  DOT,
  PLUS_PLUS,
  TO,
  UNTIL,
  BY,
  ENDING_SYM,    //____________ ↑
  NON_TERMINAL,  // 'E'
  HANDLE_MARKER  // '<'
} pa_item_type_t;

/**
 * Handle symbols type
 */
typedef enum {
  HANDLE_START,  //  '<'
  HANDLE_END,    //  '>'
  HANDLE_EQUAL,  //  '='
  EMPTY          //  ' ' Empty cell in table, error in syntax
} pa_handle_type_t;

//______________________________________________________________________
// PRECEDENTIAL ANALYSIS TABLE
//______________________________________________________________________

#define S HANDLE_START
#define E HANDLE_END
#define Q HANDLE_EQUAL
#define X EMPTY

static const pa_handle_type_t table[ENDING_SYM + 1][ENDING_SYM + 1] = {
    /*          +  -  *  /  <  <= >  >= == != U- (  )  id !  && || .  ++ to un by $  */
    /* +    */ {E, E, S, S, E, E, E, E, E, E, S, S, E, S, S, E, E, S, E, E, E, E, E},
    /* -    */ {E, E, S, S, E, E, E, E, E, E, S, S, E, S, S, E, E, S, E, E, E, E, E},
    /* *    */ {E, E, E, E, E, E, E, E, E, E, S, S, E, S, S, E, E, S, E, E, E, E, E},
    /* /    */ {E, E, E, E, E, E, E, E, E, E, S, S, E, S, S, E, E, S, E, E, E, E, E},
    /* <    */ {S, S, S, S, X, X, X, X, E, E, S, S, E, S, S, E, E, S, S, E, E, E, E},
    /* <=   */ {S, S, S, S, X, X, X, X, E, E, S, S, E, S, S, E, E, S, S, E, E, E, E},
    /* >    */ {S, S, S, S, X, X, X, X, E, E, S, S, E, S, S, E, E, S, S, E, E, E, E},
    /* >=   */ {S, S, S, S, X, X, X, X, E, E, S, S, E, S, S, E, E, S, S, E, E, E, E},
    /* ==   */ {S, S, S, S, S, S, S, S, X, X, S, S, E, S, S, E, E, S, S, E, E, E, E},
    /* !=   */ {S, S, S, S, S, S, S, S, X, X, S, S, E, S, S, E, E, S, S, E, E, E, E},
    /* UN-  */ {E, E, E, E, E, E, E, E, E, E, S, S, E, S, S, E, E, S, E, E, E, E, E},
    /* (    */ {S, S, S, S, S, S, S, S, S, S, S, S, Q, S, S, S, S, S, S, S, S, S, X},
    /* )    */ {E, E, E, E, E, E, E, E, E, E, X, X, E, X, X, E, E, E, E, E, E, E, E},
    /* id   */ {E, E, E, E, E, E, E, E, E, E, X, X, E, X, X, E, E, E, E, E, E, E, E},
    /* !    */ {E, E, E, E, E, E, E, E, E, E, S, S, E, S, S, E, E, S, E, E, E, E, E},
    /* &&   */ {S, S, S, S, S, S, S, S, S, S, S, S, E, S, S, E, E, S, S, E, E, E, E},
    /* ||   */ {S, S, S, S, S, S, S, S, S, S, S, S, E, S, S, S, E, S, S, E, E, E, E},
    /* .    */ {E, E, E, E, E, E, E, E, E, E, E, X, E, S, E, E, E, E, E, E, E, E, E},
    /* ++   */ {E, E, S, S, E, E, E, E, E, E, S, S, E, S, S, E, E, S, E, E, E, E, E},
    /* to   */ {S, S, S, S, S, S, S, S, S, S, S, S, E, S, S, S, S, S, S, X, X, E, E},
    /* until*/ {S, S, S, S, S, S, S, S, S, S, S, S, E, S, S, S, S, S, S, X, X, X, E},
    /* by   */ {S, S, S, S, S, S, S, S, S, S, S, S, E, S, S, S, S, S, S, X, X, X, E},
    /* $    */ {S, S, S, S, S, S, S, S, S, S, S, S, X, S, S, S, S, S, S, S, S, S, X},
};

#undef S
#undef E
#undef Q
#undef X

/**
 * Precedential analysis stack item structure
 */
typedef struct {
  pa_item_type_t type;            // Type of the item
  ast_node_t* node;               // Pointer to item's node , if item is a Nonterminal(E)
  ast_member_type_t member_type;  // Member type if item was following after DOT operator
  bool is_index;                  // In case dot '.' is index
} pa_stack_item_t;

static pa_item_type_t translate_token(pa_item_type_t previous, token_t current) {
  switch (current.type) {
    case T_PLUS: {
      return PLUS;
    }
    case T_MINUS: {
      if (previous == ID || previous == R_PAREN) {
        return MINUS;
      }
      return UN_MINUS;
    }
    case T_MUL: {
      return MULTIPLY;
    }
    case T_DIV: {
      return DIVIDE;
    }
    case T_LT: {
      return LT;
    }
    case T_LTE: {
      return LTE;
    }
    case T_GT: {
      return GT;
    }
    case T_GTE: {
      return GTE;
    }
    case T_EQ: {
      return EQ;
    }
    case T_NEQ: {
      return NEQ;
    }
    case T_LPAREN: {
      return L_PAREN;
    }
    case T_RPAREN: {
      return R_PAREN;
    }
    case T_NOT: {
      return NOT;
    }
    case T_AND: {
      return AND;
    }
    case T_OR: {
      return OR;
    }
    case T_DOT: {
      return DOT;
    }
    case T_PLUS_PLUS: {
      return PLUS_PLUS;
    }

    case T_INT_LIT:
    case T_DOUBLE_LIT:
    case T_STRING_LIT:
    case T_KW_TRUE:
    case T_KW_FALSE:
    case T_KW_IF:
    case T_KW_LIST: {
      return ID;
    }

    case T_ID: {
      // check for 'to', 'until', 'by'

      // Previous needs to be processed operand
      if ((previous == ID || previous == R_PAREN)) {
        if (strcmp(current.value.string_value, "to") == 0) {
          free(current.value.string_value);
          return TO;
        }
        if (strcmp(current.value.string_value, "until") == 0) {
          free(current.value.string_value);
          return UNTIL;
        }

        if (strcmp(current.value.string_value, "by") == 0) {
          free(current.value.string_value);
          return BY;
        }
      }

      // If not, return basic ID
      return ID;
    }

    default: {
      error_exit(ERR_SYNTAX, "Invalid token found in PA");
      return ENDING_SYM;  // just to satisfy -Wreturn-type
    }
  }
}

// Translates PA operator symbol to AST binary operator type
static ast_operator_t translate_operator(pa_item_type_t type) {
  switch (type) {
    case PLUS:
      return AST_OP_ADD;
    case MINUS:
      return AST_OP_SUB;
    case MULTIPLY:
      return AST_OP_MUL;
    case DIVIDE:
      return AST_OP_DIV;
    case LT:
      return AST_OP_LT;
    case LTE:
      return AST_OP_LTE;
    case GT:
      return AST_OP_GT;
    case GTE:
      return AST_OP_GTE;
    case EQ:
      return AST_OP_EQ;
    case NEQ:
      return AST_OP_NEQ;
    case AND:
      return AST_OP_AND;
    case OR:
      return AST_OP_OR;
    case PLUS_PLUS:
      return AST_OP_LIST_CONCAT;
    default:
      error_exit(ERR_SYNTAX, "Syntax error: invalid binary operator in expression");
      return AST_OP_ADD;  // Error exit never returns anything, just to satisfy -Wreturn-type
  }
}

// Pushes item to the pa_stack, allocates memory for item
static bool pa_stack_push_item(stack_t* stack, pa_item_type_t type, ast_node_t* node) {
  pa_stack_item_t* item = malloc(sizeof(pa_stack_item_t));

  if (item == NULL) {
    return false;
  }

  item->type = type;
  item->node = node;
  item->member_type = 0;
  item->is_index = false;

  if (!stack_push(stack, item)) {
    free(item);
    return false;
  }
  return true;
}

// callback function passed to stack_init
static void pa_stack_free_item(void* param) {
  if (param == NULL) {
    return;
  }

  pa_stack_item_t* item = (pa_stack_item_t*)param;

  ast_free(item->node);
  free(item);
}

// Searches for top-most terminal, skips E or Handle signs
static pa_stack_item_t* find_latest_terminal(stack_t* stack) {
  // get top from PA stack
  stack_item_t* current = stack->top;

  while (current != NULL) {
    // change type to PA stack item
    pa_stack_item_t* item = (pa_stack_item_t*)current->data;

    // check for terminal
    if (item->type <= ENDING_SYM) {
      return item;
    }

    // if no terminal, check next item down in stack
    current = current->next;
  }

  error_exit(ERR_INTERNAL, "PA stack does not include any terminals, something's wrong");
  return NULL;  // Error exit never returns anything, just to satisfy -Wreturn-type
}

static bool insert_handle_start(stack_t* stack) {
  pa_stack_item_t* top_item = (pa_stack_item_t*)stack_top(stack);
  pa_stack_item_t* popped_item_data = NULL;

  if (top_item->type > ENDING_SYM) {
    // pops top item in stack
    popped_item_data = stack_pop(stack);
  }

  if (!pa_stack_push_item(stack, HANDLE_MARKER, NULL)) {
    error_exit(ERR_INTERNAL, "Allocation failure in stack");
  }

  if (popped_item_data != NULL) {
    if (!stack_push(stack, popped_item_data)) {
      error_exit(ERR_INTERNAL, "Allocation failure in stack");
    }
  }
  return true;
}

static token_t pa_get_next_token(stack_t* token_stack, lexer_t* lexer) {
  if (stack_top(token_stack) != NULL) {
    token_t* input_pointer = stack_pop(token_stack);
    // creating copy
    token_t input = *input_pointer;
    free(input_pointer);
    return input;
  }

  token_t input = get_next_token(lexer);
  return input;
}

static void reduce(stack_t* stack) {
  pa_stack_item_t* reduction_arr[] = {NULL, NULL, NULL};
  pa_stack_item_t* item;
  int items_popped;

  // SCAN items
  for (items_popped = 0; items_popped <= 3; items_popped++) {
    item = stack_pop(stack);
    if (item->type == HANDLE_MARKER) {
      free(item);
      break;
    }

    // If 4th item is not handle mark -> Syntax error

    if (items_popped == 3) {
      error_exit(ERR_SYNTAX, "Syntax error: Not a valid expression");
    }
    reduction_arr[items_popped] = item;
  }

  //_________________________________________________________________
  // RULE CHECKS
  //_________________________________________________________________

  // E -> id
  if (items_popped == 1 && reduction_arr[0]->type == ID) {
    reduction_arr[0]->type = NON_TERMINAL;
    if (!stack_push(stack, reduction_arr[0])) {
      error_exit(ERR_INTERNAL, "Stack push allocation fail");
    }
  }

  //  E -> UN-E or E -> !E
  else if (items_popped == 2 && (reduction_arr[1]->type == UN_MINUS || reduction_arr[1]->type == NOT) &&
           reduction_arr[0]->type == NON_TERMINAL) {
    // creating unary operation node
    ast_node_t* node = NULL;
    if (reduction_arr[1]->type == UN_MINUS) {
      node = ast_unary_op(AST_OP_U_NEG, reduction_arr[0]->node);
    } else {
      node = ast_unary_op(AST_OP_U_NOT, reduction_arr[0]->node);
    }

    if (node == NULL) {
      error_exit(ERR_INTERNAL, "Node allocation in PA failed");
    }

    reduction_arr[0]->node = node;

    if (!stack_push(stack, reduction_arr[0])) {
      error_exit(ERR_INTERNAL, "Stack push allocation fail");
    }

    free(reduction_arr[1]);

  }

  // E -> ()
  else if (items_popped == 2 && reduction_arr[1]->type == L_PAREN && reduction_arr[0]->type == R_PAREN) {
    ast_node_t* node = ast_lit_unit();
    if (node == NULL) {
      error_exit(ERR_INTERNAL, "Node allocation in PA failed");
    }
    reduction_arr[0]->node = node;
    reduction_arr[0]->type = NON_TERMINAL;

    if (!stack_push(stack, reduction_arr[0])) {
      error_exit(ERR_INTERNAL, "Stack push allocation fail");
    }

    free(reduction_arr[1]);

  }

  else if (items_popped == 3) {
    //   E -> (E)
    if (reduction_arr[2]->type == L_PAREN && reduction_arr[1]->type == NON_TERMINAL &&
        reduction_arr[0]->type == R_PAREN) {
      // push E back, free others
      if (!stack_push(stack, reduction_arr[1])) {
        error_exit(ERR_INTERNAL, "Stack push allocation fail");
      }

      free(reduction_arr[0]);
      free(reduction_arr[2]);
    }
    // E -> E.E
    else if (reduction_arr[2]->type == NON_TERMINAL && reduction_arr[1]->type == DOT &&
             reduction_arr[0]->type == NON_TERMINAL) {
      // E.E, when '.' is index not a dot member
      if (reduction_arr[0]->is_index) {
        ast_node_t* node = ast_list_index(reduction_arr[2]->node, reduction_arr[0]->node);
        if (node == NULL) {
          error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
        }
        reduction_arr[0]->node = node;
        reduction_arr[0]->is_index = false;
      }

      // Basic member without any arguments such as .toStr , ...
      else if (reduction_arr[0]->node == NULL) {
        ast_node_t* node = ast_member(reduction_arr[2]->node, reduction_arr[0]->member_type);
        if (node == NULL) {
          error_exit(ERR_INTERNAL, "Node allocation in PA failed");
        }

        reduction_arr[0]->node = node;
      }

      else {
        // free temporary ast node
        ast_free(reduction_arr[0]->node->data.member.expr);

        // rewrite node with actual member
        reduction_arr[0]->node->data.member.expr = reduction_arr[2]->node;
      }

      if (!stack_push(stack, reduction_arr[0])) {
        error_exit(ERR_INTERNAL, "Stack push allocation fail");
      }
      free(reduction_arr[2]);
      free(reduction_arr[1]);

    }
    // E -> E (binary operator) E
    else if (reduction_arr[2]->type == NON_TERMINAL && reduction_arr[0]->type == NON_TERMINAL) {
      ast_node_t* node = NULL;

      // If to or until operator, create ast_range node
      if (reduction_arr[1]->type == TO || reduction_arr[1]->type == UNTIL) {
        node = ast_range(reduction_arr[2]->node, reduction_arr[0]->node, NULL, reduction_arr[1]->type == TO);
      }

      // E 'by' E
      else if (reduction_arr[1]->type == BY) {
        ast_node_t* range_node = reduction_arr[2]->node;

        if (range_node->node_type != AST_RANGE || !range_node->data.range.include_end ||
            range_node->data.range.step != NULL) {
          error_exit(ERR_SYNTAX, "Syntax error: 'by' can only follow in range");
        }
        range_node->data.range.step = reduction_arr[0]->node;
        node = range_node;
      }

      // binary operators such as +, -, etc...
      else {
        ast_operator_t operator = translate_operator(reduction_arr[1]->type);

        node = ast_bin_op(operator, reduction_arr[2]->node, reduction_arr[0]->node);
      }

      if (node == NULL) {
        error_exit(ERR_INTERNAL, "Node allocation in PA failed");
      }

      reduction_arr[0]->node = node;

      if (!stack_push(stack, reduction_arr[0])) {
        error_exit(ERR_INTERNAL, "Stack push allocation fail");
      }

      free(reduction_arr[1]);
      free(reduction_arr[2]);
    } else {
      error_exit(ERR_SYNTAX, "Syntax error: PA did not find any rule to reduce expression with");
    }

  } else {
    error_exit(ERR_SYNTAX, "Syntax error: PA did not find any rule to reduce expression with");
  }
}

static ast_node_t* node_from_token(token_t token, symtable_node_t* symtable) {
  switch (token.type) {
    case T_INT_LIT: {
      ast_node_t* node = ast_lit_int(token.value.int_value);
      if (node == NULL) {
        error_exit(ERR_INTERNAL, "Allocation of node in PA failed");
      }
      return node;
    }
    case T_DOUBLE_LIT: {
      ast_node_t* node = ast_lit_dbl(token.value.double_value);
      if (node == NULL) {
        error_exit(ERR_INTERNAL, "Allocation of node in PA failed");
      }
      return node;
    }
    case T_STRING_LIT: {
      ast_node_t* node = ast_lit_str(token.value.string_value);
      free(token.value.string_value);
      if (node == NULL) {
        error_exit(ERR_INTERNAL, "Allocation of node in PA failed");
      }

      return node;
    }

    case T_KW_TRUE: {
      ast_node_t* node = ast_lit_bool(true);
      if (node == NULL) {
        error_exit(ERR_INTERNAL, "Allocation of node in PA failed");
      }
      return node;
    }

    case T_KW_FALSE: {
      ast_node_t* node = ast_lit_bool(false);
      if (node == NULL) {
        error_exit(ERR_INTERNAL, "Allocation of node in PA failed");
      }
      return node;
    }

    case T_ID: {
      symbol_t* symbol = symbol_find_traverse_parents(symtable, token.value.string_value);
      free(token.value.string_value);

      // IF symbol is not found or it is a function without parenthesis 'val x =foo'
      if (symbol == NULL || symbol->kind == FUNCTION) {
        error_exit(ERR_SEM_NDEF, "Variable not found, or function was used without call");
      }

      ast_node_t* node = ast_var(symbol);
      if (node == NULL) {
        error_exit(ERR_INTERNAL, "Allocation of node in PA failed");
      }
      return node;
    }
    default:  // TODO Interpolated strings
    {
      error_exit(ERR_INTERNAL, "Unexpected token type in PA when creating AST operand node");
      return NULL;  // to satisfy -Wreturn-type
    }
  }
}

static bool is_end_arg_token(token_t token) {
  if (token.type == T_COMMA || token.type == T_RPAREN) {
    return true;
  }
  return false;
}

static token_t* pa_token_peek(stack_t* token_stack, lexer_t* lexer) {
  if (stack_top(token_stack) == NULL) {
    token_t token_peeked = get_next_token(lexer);
    token_t* token = malloc(sizeof(token_t));
    if (token == NULL) {
      error_exit(ERR_INTERNAL, "PA failed to allocate token");
    }

    *token = token_peeked;
    if (!stack_push(token_stack, token)) {
      error_exit(ERR_INTERNAL, "PA failed to push token to the token_stack");
    }
  }
  return stack_top(token_stack);
}

static void parse_args(lexer_t* lexer, symtable_node_t* symtable, stack_t* token_stack, ast_node_t* node,
                       bool (*add_arg)(ast_node_t*, ast_node_t*)) {
  token_t* token_peeked = pa_token_peek(token_stack, lexer);

  // If empty call f()
  if (token_peeked->type == T_RPAREN) {
    free(stack_pop(token_stack));
    return;
  }

  // recursive parsing of arguments
  while (true) {
    ast_node_t* argument = parse_expr(lexer, symtable, token_stack, is_end_arg_token);
    if (!add_arg(node, argument)) {
      error_exit(ERR_INTERNAL, "PA failed to add arguments into AST");
    }

    token_t* another_token_ptr = (token_t*)stack_pop(token_stack);

    // IF ',' , parse another argument
    if (another_token_ptr->type == T_COMMA) {
      free(another_token_ptr);

      // f(a,\n) is allowed
      token_peeked = pa_token_peek(token_stack, lexer);
      if (token_peeked->type == T_RPAREN && token_peeked->newline_before == true) {
        free(stack_pop(token_stack));
        return;
      }

      continue;
    } else if (another_token_ptr->type == T_RPAREN) {
      free(another_token_ptr);
      return;
    } else {
      error_exit(ERR_SYNTAX, "PA found invalid syntax in argument list");
    }
  }
}

static ast_node_t* parse_fn_call(lexer_t* lexer, symtable_node_t* symtable, stack_t* token_stack, token_t token) {
  // pointer used for getting to global scope
  symtable_node_t* global_scope = symtable;

  // reaching global scope
  while (global_scope->parent != NULL) {
    global_scope = global_scope->parent;
  }

  // check if symbol already exists
  symbol_t* defined = symbol_find_local(global_scope, token.value.string_value);

  symbol_t* function = symbol_lookup_add(global_scope, token.value.string_value);
  if (function == NULL) {
    error_exit(ERR_INTERNAL, "Symtable failed to lookup_add symbol in PA");
  }

  if (defined == NULL) {
    function->is_function_defined = false;
    function->kind = FUNCTION;
  }
  free(token.value.string_value);

  // ARGUMENTS PARSING
  ast_node_t* node = ast_fn_call(function);
  if (node == NULL) {
    error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
  }

  parse_args(lexer, symtable, token_stack, node, ast_fn_call_add_arg);
  return node;
}

static bool callback_then(token_t token) { return token.type == T_KW_THEN; }
static bool callback_else(token_t token) { return (token.type == T_KW_ELSE || token.type == T_EOL); }

static ast_node_t* parse_if(lexer_t* lexer, symtable_node_t* symtable, stack_t* token_stack,
                            bool (*is_ending_token)(token_t)) {
  token_t* token_peeked;
  // IF:
  ast_node_t* condition_node = parse_expr(lexer, symtable, token_stack, callback_then);

  // skip 'then' token
  free(stack_pop(token_stack));

  // THEN:
  ast_node_t* then_block_node = NULL;
  token_peeked = pa_token_peek(token_stack, lexer);
  symtable_node_t* then_block_scope = symtable_node_init(symtable);
  if (then_block_scope == NULL) {
    error_exit(ERR_INTERNAL, "PA failed to initialize symtable node");
  }

  // block then
  if (token_peeked->type == T_EOL) {
    // Call LL parser
    then_block_node = parse_block(lexer, then_block_scope, token_stack);

  }

  // inline then expression
  else {
    ast_node_t* then_expr_node = parse_expr(lexer, then_block_scope, token_stack, callback_else);

    then_block_node = ast_block(then_block_scope);
    if (then_block_node == NULL) {
      error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
    }

    ast_node_t* then_stmt_node = ast_expr_stmt(then_expr_node);
    if (then_stmt_node == NULL) {
      error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
    }

    if (!ast_block_append_stmt(then_block_node, then_stmt_node)) {
      error_exit(ERR_INTERNAL, "PA failed to append statement to AST block");
    }
  }

  // In case stack is empty, insert next value
  pa_token_peek(token_stack, lexer);

  // If another token is 'else', free it and continue
  if (((token_t*)stack_top(token_stack))->type == T_KW_ELSE) {
    free(stack_pop(token_stack));
  }

  // If another token is T_EOL: if following token is else , then free and continue
  else if (((token_t*)stack_top(token_stack))->type == T_EOL) {
    free(stack_pop(token_stack));

    // Compare another token
    token_peeked = pa_token_peek(token_stack, lexer);

    // if following token is 'else'
    if (token_peeked->type == T_KW_ELSE) {
      free(stack_pop(token_stack));
    } else {
      error_exit(ERR_SYNTAX, "PA: If expression without else");
    }
  } else {
    error_exit(ERR_SYNTAX, "Syntax error: If expression without else statement");
  }

  // ELSE:
  ast_node_t* else_block_node = NULL;
  token_peeked = pa_token_peek(token_stack, lexer);
  symtable_node_t* else_block_scope = symtable_node_init(symtable);
  if (else_block_scope == NULL) {
    error_exit(ERR_INTERNAL, "PA failed to initialize symtable node");
  }

  // block else
  if (token_peeked->type == T_EOL) {
    // Call LL parser function
    else_block_node = parse_block(lexer, else_block_scope, token_stack);

    token_peeked = pa_token_peek(token_stack, lexer);

    if (!is_ending_token(*token_peeked)) {
      // Fake EOL because parse_block is hungry :P (parse_expr needs it to recognize end of expression)
      token_t* token_eol = malloc(sizeof(token_t));
      if (token_eol == NULL) {
        error_exit(ERR_INTERNAL, "PA failed to allocate token");
      }

      token_eol->type = T_EOL;

      if (!stack_push(token_stack, token_eol)) {
        error_exit(ERR_INTERNAL, "PA failed to push fake EOL to token stack");
      }
    }
  }

  // inline else expression
  else {
    ast_node_t* else_expr_node = parse_expr(lexer, else_block_scope, token_stack, is_ending_token);

    else_block_node = ast_block(else_block_scope);
    if (else_block_node == NULL) {
      error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
    }

    ast_node_t* else_stmt_node = ast_expr_stmt(else_expr_node);
    if (else_stmt_node == NULL) {
      error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
    }

    if (!ast_block_append_stmt(else_block_node, else_stmt_node)) {
      error_exit(ERR_INTERNAL, "PA failed to append statement to AST block");
    }
  }

  // build the if statement node
  ast_node_t* if_node = ast_if(condition_node, then_block_node, else_block_node);
  if (if_node == NULL) {
    error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
  }
  return if_node;
}

static ast_node_t* parse_index(lexer_t* lexer, symtable_node_t* symtable, stack_t* token_stack, ast_node_t* operand) {
  // free '('
  free(stack_pop(token_stack));

  ast_node_t* index_node = parse_expr(lexer, symtable, token_stack, is_end_arg_token);

  token_t* ending_token = stack_pop(token_stack);

  if (ending_token->type == T_RPAREN) {
    free(ending_token);
    ast_node_t* node = ast_list_index(operand, index_node);
    if (node == NULL) {
      error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
    }
    return node;
  } else {
    error_exit(ERR_SYNTAX, "Syntax error: Wrong index parsing ");
    return NULL;  // just to satify -Wreturn-type
  }
}

//_____________________________________________________________________________________
// PARSE EXPRESSION SHARED FUNCTION
//_____________________________________________________________________________________

ast_node_t* parse_expr(lexer_t* lexer, symtable_node_t* symtable, stack_t* token_stack,
                       bool (*is_ending_token)(token_t)) {
  // Create PA stack and push $ symbol
  stack_t* pa_stack = stack_init(pa_stack_free_item);
  if (pa_stack == NULL) {
    error_exit(ERR_INTERNAL, "PA stack failed to initialize");
  }
  if (!pa_stack_push_item(pa_stack, ENDING_SYM, NULL)) {
    error_exit(ERR_INTERNAL, "PA stack failed to allocate");
  }

  bool reducing = false;
  bool analyzing = true;
  int parenthesis_depth = 0;
  pa_item_type_t input_type;
  token_t token;
  bool after_dot = false;
  bool index_pending = false;

  // sets previous token to be $, in case of unary minus
  pa_item_type_t previous = ENDING_SYM;

  while (analyzing) {
    // if HANDLE_END began reducing, next token should not be read until all of the reductions that are possible happen.
    if (!reducing) {
      token = pa_get_next_token(token_stack, lexer);

      // check if current token is not supposed to end the expression
      // ending symbols are not to be checked in nested expressions
      // ')' when depth is 0 means ')' is not owned by parse_expr(), should be managed elsewhere
      if ((is_ending_token(token) || token.type == T_RPAREN) && parenthesis_depth == 0) {
        input_type = ENDING_SYM;

      } else {
        input_type = translate_token(previous, token);
      }

      // Check for '.' or ')' that is part of indexing
      if (input_type == L_PAREN && (previous == ID || previous == R_PAREN)) {
        input_type = DOT;
        index_pending = true;
      }

      // Controlling depth of nested expression
      if (input_type == L_PAREN) {
        parenthesis_depth++;
      } else if (input_type == R_PAREN) {
        parenthesis_depth--;
      }

      // check if current token is coming after operator '.'
      after_dot = (previous == DOT);

      // sets current token as previous for another repeat
      previous = input_type;
    }

    pa_item_type_t terminal = find_latest_terminal(pa_stack)->type;

    switch (table[terminal][input_type]) {
      // '<'
      case HANDLE_START: {
        ast_node_t* node = NULL;
        ast_member_type_t type = 0;

        if (!after_dot) {
          if (input_type == ID) {
            // is it fn call or just id?

            if (token.type == T_ID) {
              token_t* next_token = pa_token_peek(token_stack, lexer);

              symbol_t* symbol = symbol_find_traverse_parents(symtable, token.value.string_value);
              // function only when symbol does not exists or it is not a variable
              if (next_token->type == T_LPAREN && (symbol == NULL || symbol->kind != VARIABLE)) {
                // Pop '(' and continue with function call
                free(stack_pop(token_stack));
                node = parse_fn_call(lexer, symtable, token_stack, token);
              }

              // when not a function call, only create node
              else {
                node = node_from_token(token, symtable);
              }
            }

            // Is token if ?
            else if (token.type == T_KW_IF) {
              node = parse_if(lexer, symtable, token_stack, is_ending_token);
            }

            // Is token List ?
            else if (token.type == T_KW_LIST) {
              // List(...
              if (pa_token_peek(token_stack, lexer)->type == T_LPAREN) {
                free(stack_pop(token_stack));
                node = ast_list();
                if (node == NULL) {
                  error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
                }
                parse_args(lexer, symtable, token_stack, node, ast_list_append_item);

              }

              // List.range
              else if (pa_token_peek(token_stack, lexer)->type == T_DOT) {
                // free '.'
                free(stack_pop(token_stack));
                // check if following token is 'range'
                token_t* token_peeked = pa_token_peek(token_stack, lexer);

                // must be ID to be range
                if (token_peeked->type != T_ID) {
                  error_exit(ERR_SYNTAX, "Syntax error: Invalid List syntax");
                }

                if (strcmp(token_peeked->value.string_value, "range") != 0) {
                  error_exit(ERR_SYNTAX, "Syntax error: Invalid List syntax");
                }
                free(token_peeked->value.string_value);
                free(stack_pop(token_stack));

                // range'('
                if (pa_token_peek(token_stack, lexer)->type == T_LPAREN) {
                  free(stack_pop(token_stack));
                } else {
                  error_exit(ERR_SYNTAX, "Syntax error: Invalid range syntax");
                }

                // 'start'
                ast_node_t* start = parse_expr(lexer, symtable, token_stack, is_end_arg_token);
                token_t* ending_token = stack_pop(token_stack);
                if (ending_token->type == T_COMMA) {
                  free(ending_token);
                } else {
                  error_exit(ERR_SYNTAX, "Syntax error in 'start' in range arguments");
                }

                // 'end'
                ast_node_t* end = parse_expr(lexer, symtable, token_stack, is_end_arg_token);
                ast_node_t* step = NULL;
                ending_token = stack_pop(token_stack);

                // step is not mandatory, can be present only if next token is ','
                if (ending_token->type == T_COMMA) {
                  free(ending_token);

                  // if comma is at the end (x,x,')'
                  token_peeked = pa_token_peek(token_stack, lexer);
                  if (token_peeked->type == T_RPAREN && token_peeked->newline_before == true) {
                    free(stack_pop(token_stack));
                  }

                  // 'step'
                  else {
                    step = parse_expr(lexer, symtable, token_stack, is_end_arg_token);
                    // ending token is either ')'  or ','
                    ending_token = stack_pop(token_stack);

                    // if ending token is another comma (x,x,x','
                    if (ending_token->type == T_COMMA) {
                      error_exit(ERR_SYNTAX, "Syntax error: fourth argument entered in range");
                    }
                    free(ending_token);
                  }

                }

                // step ommited, ')' present:
                else if (ending_token->type == T_RPAREN) {
                  free(ending_token);
                } else {
                  error_exit(ERR_SYNTAX, "Syntax error in 'end' in range arguments");
                }

                ast_node_t* range = ast_range(start, end, step, false);
                if (range == NULL) {
                  error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
                }
                node = ast_member(range, AST_MEMBER_TO_LIST);
                if (node == NULL) {
                  error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
                }
              }

              else {
                error_exit(ERR_SYNTAX, "Syntax error: Invalid List syntax");
              }

            }

            // If token is literal, create node
            else {
              node = node_from_token(token, symtable);
            }

            // loop for indexing
            while (pa_token_peek(token_stack, lexer)->type == T_LPAREN) {
              node = parse_index(lexer, symtable, token_stack, node);
            }
          }

        } else if (after_dot) {
          if (token.type != T_ID) {
            error_exit(ERR_SYNTAX, "Syntax error");
          }

          // compare strings to VALMEM and LISTS defined functions
          if (strcmp(token.value.string_value, "toString") == 0) {
            type = AST_MEMBER_TO_STR;
          } else if (strcmp(token.value.string_value, "toInt") == 0) {
            type = AST_MEMBER_TO_INT;
          } else if (strcmp(token.value.string_value, "floor") == 0) {
            type = AST_MEMBER_FLOOR;
          } else if (strcmp(token.value.string_value, "length") == 0) {
            type = AST_MEMBER_LENGTH;
          } else if (strcmp(token.value.string_value, "head") == 0) {
            type = AST_MEMBER_HEAD;
          } else if (strcmp(token.value.string_value, "tail") == 0) {
            type = AST_MEMBER_TAIL;
          } else if (strcmp(token.value.string_value, "drop") == 0) {
            type = AST_MEMBER_DROP;
          } else if (strcmp(token.value.string_value, "take") == 0) {
            type = AST_MEMBER_TAKE;
          } else if (strcmp(token.value.string_value, "slice") == 0) {
            type = AST_MEMBER_SLICE;
          } else if (strcmp(token.value.string_value, "toList") == 0) {
            type = AST_MEMBER_TO_LIST;
          } else {
            error_exit(ERR_SYNTAX, "Syntax error: Not a valid member after '.' operator ");
          }

          // Freeing token value after using it
          free(token.value.string_value);

          // Special '.' members with arguments
          if (type == AST_MEMBER_DROP || type == AST_MEMBER_TAKE || type == AST_MEMBER_SLICE) {
            if (pa_token_peek(token_stack, lexer)->type != T_LPAREN) {
              error_exit(ERR_SYNTAX, "Syntax error in member arguments");
            }

            // free '('
            free(stack_pop(token_stack));

            // temporary ast node:
            ast_node_t* temp_node = ast_lit_unit();
            if (temp_node == NULL) {
              error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
            }

            node = ast_member(temp_node, type);
            if (node == NULL) {
              error_exit(ERR_INTERNAL, "PA failed to allocate AST node");
            }
            parse_args(lexer, symtable, token_stack, node, ast_member_append_arg);
          }
        }

        // Insert '<'
        insert_handle_start(pa_stack);
        if (!pa_stack_push_item(pa_stack, input_type, node)) {
          error_exit(ERR_INTERNAL, "PA stack failed to allocate");
        }

        pa_stack_item_t* top_item = (pa_stack_item_t*)stack_top(pa_stack);
        top_item->member_type = type;

        if (index_pending) {
          // create node for index item
          ast_node_t* index_node = parse_expr(lexer, symtable, token_stack, is_end_arg_token);

          // check if ending token is ')'
          token_t* ending_token = stack_pop(token_stack);
          if (ending_token->type != T_RPAREN) {
            error_exit(ERR_SYNTAX, "Syntax error in indexing");
          }
          free(ending_token);

          // indexing starts another handle expression, insert HANDLE_START:
          insert_handle_start(pa_stack);

          // push index item directly to PA stack
          if (!pa_stack_push_item(pa_stack, ID, index_node)) {
            error_exit(ERR_INTERNAL, "PA stack failed to allocate item");
          }

          top_item = (pa_stack_item_t*)stack_top(pa_stack);
          top_item->is_index = true;
          index_pending = false;
          previous = ID;
        }

        reducing = false;
        break;
      }

      // '='
      case HANDLE_EQUAL: {
        if (!pa_stack_push_item(pa_stack, input_type, NULL)) {
          error_exit(ERR_INTERNAL, "PA stack failed to allocate");
        }
        reducing = false;
        break;
      }

      // '>'
      case HANDLE_END: {
        reduce(pa_stack);
        reducing = true;
        break;
      }

      // ' '
      case EMPTY: {
        // analysis was a success
        if (input_type == ENDING_SYM && terminal == ENDING_SYM) {
          analyzing = false;
          break;
        }
        error_exit(ERR_SYNTAX, "Syntax error in expression");
      }
    }
  }

  // return final 'E' node
  if (((pa_stack_item_t*)stack_top(pa_stack))->type != NON_TERMINAL) {
    error_exit(ERR_SYNTAX, "Syntax error in expression");
  }

  pa_stack_item_t* popped_E = (pa_stack_item_t*)stack_pop(pa_stack);
  ast_node_t* node = popped_E->node;
  free(popped_E);

  token_t* token_return = malloc(sizeof(token_t));

  if (token_return == NULL) {
    error_exit(ERR_INTERNAL, "Allocation of token copy to forward to parser failed");
  }

  *token_return = token;

  if (!stack_push(token_stack, token_return)) {
    free(token_return);
    error_exit(ERR_INTERNAL, "Returning token to parser failed to allocate on stack");
  }
  stack_free(pa_stack);
  return (node);
}
