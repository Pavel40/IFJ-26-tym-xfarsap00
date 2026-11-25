#include <criterion/criterion.h>
#include <sanitizer/lsan_interface.h>
#include <string.h>

#include "ast.h"
#include "error.h"

#define SUITE_NAME ast

// I consulted an AI agent on the AST test cases. The agent drafted the descriptions and the initial implementation.
// Prompt: "Review src/ast.c, src/ast.h, and my handwritten tests in tests/unit/test_hashtable.c. Suggest AST unit
// test cases in tests/unit/test_ast.c. Use the same style as test_hashtable.c for the test case descriptions.
// Use simple, readable C expressions in cr_assert, as in test_hashtable.c and test_symtable.c. I will review
// the proposed cases."
// Model used: GPT-6.2-Sol medium, Codex agent

// Creates Int, Double, Bool and Unit literals, checks their types and values.
Test(SUITE_NAME, literals) {
  ast_node_t* integer = ast_lit_int(INT32_MIN);
  ast_node_t* decimal = ast_lit_dbl(-2.5);
  ast_node_t* boolean = ast_lit_bool(true);
  ast_node_t* unit = ast_lit_unit();
  cr_assert(integer != NULL);
  cr_assert(decimal != NULL);
  cr_assert(boolean != NULL);
  cr_assert(unit != NULL);

  cr_assert(integer->node_type == AST_LIT);
  cr_assert(integer->data_type == INT);
  cr_assert(integer->data.lit.int_val == INT32_MIN);
  cr_assert(decimal->node_type == AST_LIT);
  cr_assert(decimal->data_type == DOUBLE);
  cr_assert(decimal->data.lit.double_val == -2.5);
  cr_assert(boolean->node_type == AST_LIT);
  cr_assert(boolean->data_type == BOOL);
  cr_assert(boolean->data.lit.bool_val == true);
  cr_assert(unit->node_type == AST_LIT);
  cr_assert(unit->data_type == UNIT);

  ast_free(integer);
  ast_free(decimal);
  ast_free(boolean);
  ast_free(unit);
}

// Changes the original string after creating a literal, checks the stored copy.
Test(SUITE_NAME, string_literal_copy) {
  char str[] = "Lorem ipsum.";
  ast_node_t* node = ast_lit_str(str);
  cr_assert(node != NULL);
  cr_assert(node->node_type == AST_LIT);
  cr_assert(node->data_type == STRING);
  cr_assert(node->data.lit.str_val != NULL);
  cr_assert(node->data.lit.str_val != str);

  str[0] = 'l';
  cr_assert(strcmp(node->data.lit.str_val, "Lorem ipsum.") == 0);

  ast_free(node);
}

// Creates a literal from an empty string.
Test(SUITE_NAME, string_literal_empty) {
  ast_node_t* node = ast_lit_str("");
  cr_assert(node != NULL);
  cr_assert(node->node_type == AST_LIT);
  cr_assert(node->data_type == STRING);
  cr_assert(node->data.lit.str_val != NULL);
  cr_assert(node->data.lit.str_val[0] == '\0');
  ast_free(node);
}

// Provides NULL as the string arg to ast_lit_str.
Test(SUITE_NAME, string_literal_null_arg, .exit_code = ERR_INTERNAL) { ast_lit_str(NULL); }

// Creates a variable definition, a variable reference and an assignment using the same symbol.
Test(SUITE_NAME, variable_nodes) {
  symbol_t symbol = {.kind = VARIABLE, .type = INT, .is_mutable = true};
  ast_node_t* initializer = ast_lit_int(1);
  cr_assert(initializer != NULL);
  ast_node_t* def = ast_def_var(&symbol, initializer);
  ast_node_t* var = ast_var(&symbol);
  cr_assert(def != NULL);
  cr_assert(var != NULL);
  cr_assert(def->node_type == AST_DEF_VAR);
  cr_assert(def->data.def.symbol == &symbol);
  cr_assert(def->data.def.init == initializer);
  cr_assert(var->node_type == AST_VAR);
  cr_assert(var->data.var.symbol == &symbol);
  cr_assert(var->data_type == TYPE_UNKNOWN);

  ast_node_t* assign = ast_assign(&symbol, var);
  cr_assert(assign != NULL);
  cr_assert(assign->node_type == AST_ASSIGN);
  cr_assert(assign->data.assign.symbol == &symbol);
  cr_assert(assign->data.assign.expr == var);

  ast_free(def);
  ast_free(assign);
}

// Provides NULL as the symbol arg to ast_var.
Test(SUITE_NAME, var_null_symbol, .exit_code = ERR_INTERNAL) { ast_var(NULL); }

// Creates a unary operation inside a binary operation, checks the operators and operands.
Test(SUITE_NAME, operations) {
  ast_node_t* operand = ast_lit_int(5);
  cr_assert(operand != NULL);
  ast_node_t* left = ast_unary_op(AST_OP_U_NEG, operand);
  ast_node_t* right = ast_lit_int(2);
  cr_assert(left != NULL);
  cr_assert(right != NULL);
  ast_node_t* binary = ast_bin_op(AST_OP_SUB, left, right);
  cr_assert(binary != NULL);
  cr_assert(left->node_type == AST_UNARY_OP);
  cr_assert(left->data.unary_op.op == AST_OP_U_NEG);
  cr_assert(left->data.unary_op.operand == operand);
  cr_assert(binary->node_type == AST_BIN_OP);
  cr_assert(binary->data.bin_op.op == AST_OP_SUB);
  cr_assert(binary->data.bin_op.left_operand == left);
  cr_assert(binary->data.bin_op.right_operand == right);

  ast_free(binary);
}

// Provides NULL as the right operand to ast_bin_op.
Test(SUITE_NAME, bin_op_null_right_operand, .exit_code = ERR_INTERNAL) {
  ast_node_t left = {.node_type = AST_LIT, .data_type = INT};
  ast_bin_op(AST_OP_ADD, &left, NULL);
}

// Creates a block, appends two statements, checks their order.
Test(SUITE_NAME, block_append_stmts) {
  symtable_node_t scope = {0};
  ast_node_t* block = ast_block(&scope);
  cr_assert(block != NULL);
  cr_assert(block->node_type == AST_BLOCK);
  cr_assert(block->data.block.scope == &scope);
  cr_assert(block->data.block.first == NULL);
  cr_assert(block->data.block.last == NULL);

  ast_node_t* expr = ast_lit_int(42);
  cr_assert(expr != NULL);
  ast_node_t* first = ast_expr_stmt(expr);
  ast_node_t* last = ast_return(NULL);
  cr_assert(first != NULL);
  cr_assert(first->node_type == AST_EXPR_STMT);
  cr_assert(first->data.expr_stmt.expr == expr);
  cr_assert(last != NULL);
  cr_assert(last->node_type == AST_RETURN);
  cr_assert(last->data.return_stmt.value == NULL);

  cr_assert(ast_block_append_stmt(block, first));
  cr_assert(block->data.block.first == first);
  cr_assert(block->data.block.last == first);
  cr_assert(first->next == NULL);

  cr_assert(ast_block_append_stmt(block, last));
  cr_assert(block->data.block.first == first);
  cr_assert(block->data.block.last == last);
  cr_assert(first->next == last);
  cr_assert(last->next == NULL);

  ast_free(block);
}

// Creates an empty program, appends two functions, checks their order.
Test(SUITE_NAME, program_append_fns) {
  symtable_node_t global_scope = {0};
  symtable_node_t body_scope = {.parent = &global_scope};
  symbol_t first_symbol = {.kind = FUNCTION};
  symbol_t last_symbol = {.kind = FUNCTION};
  ast_node_t* program = ast_program(&global_scope);
  cr_assert(program != NULL);
  cr_assert(program->node_type == AST_PROGRAM);
  cr_assert(program->data.program.scope == &global_scope);
  cr_assert(program->data.program.first == NULL);
  cr_assert(program->data.program.last == NULL);

  ast_node_t* body = ast_block(&body_scope);
  cr_assert(body != NULL);
  ast_node_t* first = ast_def_func(&first_symbol, body);
  ast_node_t* last = ast_def_func(&last_symbol, ast_block(&body_scope));
  cr_assert(first != NULL);
  cr_assert(last != NULL);
  cr_assert(first->node_type == AST_FUNC);
  cr_assert(first->data.func.symbol == &first_symbol);
  cr_assert(first->data.func.body == body);
  cr_assert(first->data.func.analysis_state == FN_UNVISITED);
  cr_assert(first->data.func.has_explicit_return_type == false);

  cr_assert(ast_program_append_fn(program, first));
  cr_assert(program->data.program.first == first);
  cr_assert(program->data.program.last == first);
  cr_assert(first->next == NULL);

  cr_assert(ast_program_append_fn(program, last));
  cr_assert(program->data.program.first == first);
  cr_assert(program->data.program.last == last);
  cr_assert(first->next == last);
  cr_assert(last->next == NULL);

  ast_free(program);
}

// Creates a function call without arguments, then adds two arguments.
Test(SUITE_NAME, fn_call_add_args) {
  symbol_t symbol = {.kind = FUNCTION};
  ast_node_t* call = ast_fn_call(&symbol);
  cr_assert(call != NULL);
  cr_assert(call->node_type == AST_CALL);
  cr_assert(call->data.call.symbol == &symbol);
  cr_assert(call->data.call.first_arg == NULL);
  cr_assert(call->data.call.last_arg == NULL);

  ast_node_t* first = ast_lit_int(1);
  ast_node_t* last = ast_lit_int(2);
  cr_assert(ast_fn_call_add_arg(call, first));
  cr_assert(call->data.call.first_arg == first);
  cr_assert(call->data.call.last_arg == first);
  cr_assert(first->next == NULL);

  cr_assert(ast_fn_call_add_arg(call, last));
  cr_assert(call->data.call.first_arg == first);
  cr_assert(call->data.call.last_arg == last);
  cr_assert(first->next == last);
  cr_assert(last->next == NULL);

  ast_free(call);
}

// Provides NULL and wrong node types to the append functions, checks that the lists stay empty.
Test(SUITE_NAME, append_invalid_args) {
  symtable_node_t scope = {0};
  symbol_t symbol = {.kind = FUNCTION};
  ast_node_t* program = ast_program(&scope);
  ast_node_t* block = ast_block(&scope);
  ast_node_t* call = ast_fn_call(&symbol);
  ast_node_t* member = ast_member(ast_lit_str("abc"), AST_MEMBER_LENGTH);
  ast_node_t* list = ast_list();
  ast_node_t* function = ast_def_func(&symbol, ast_block(&scope));
  ast_node_t* value = ast_lit_int(1);
  cr_assert(program != NULL);
  cr_assert(block != NULL);
  cr_assert(call != NULL);
  cr_assert(member != NULL);
  cr_assert(list != NULL);
  cr_assert(function != NULL);
  cr_assert(value != NULL);

  cr_assert(!ast_program_append_fn(NULL, function));
  cr_assert(!ast_program_append_fn(block, function));
  cr_assert(!ast_program_append_fn(program, NULL));
  cr_assert(!ast_program_append_fn(program, value));
  cr_assert(program->data.program.first == NULL);
  cr_assert(program->data.program.last == NULL);

  cr_assert(!ast_block_append_stmt(NULL, value));
  cr_assert(!ast_block_append_stmt(call, value));
  cr_assert(!ast_block_append_stmt(block, NULL));
  cr_assert(block->data.block.first == NULL);
  cr_assert(block->data.block.last == NULL);

  cr_assert(!ast_fn_call_add_arg(NULL, value));
  cr_assert(!ast_fn_call_add_arg(block, value));
  cr_assert(!ast_fn_call_add_arg(call, NULL));
  cr_assert(call->data.call.first_arg == NULL);
  cr_assert(call->data.call.last_arg == NULL);

  cr_assert(!ast_member_append_arg(NULL, value));
  cr_assert(!ast_member_append_arg(block, value));
  cr_assert(!ast_member_append_arg(member, NULL));
  cr_assert(member->data.member.arguments == NULL);
  cr_assert(member->data.member.last_argument == NULL);
  cr_assert(member->data.member.argument_count == 0);

  cr_assert(!ast_list_append_item(NULL, value));
  cr_assert(!ast_list_append_item(block, value));
  cr_assert(!ast_list_append_item(list, NULL));
  cr_assert(list->data.list.first == NULL);
  cr_assert(list->data.list.last == NULL);
  cr_assert(list->data.list.item_count == 0);

  ast_free(program);
  ast_free(block);
  ast_free(call);
  ast_free(member);
  ast_free(list);
  ast_free(function);
  ast_free(value);
}

// Inserts a conversion around a standalone Int literal.
Test(SUITE_NAME, conversion_no_last) {
  ast_node_t* original = ast_lit_int(42);
  cr_assert(original != NULL);
  ast_node_t* operand = original;
  cr_assert(ast_insert_conversion(&operand, NULL));
  cr_assert(operand != NULL);
  cr_assert(operand->node_type == AST_CONVERSION);
  cr_assert(operand->data_type == DOUBLE);
  cr_assert(operand->data.conversion.operand == original);
  cr_assert(original->data_type == INT);
  cr_assert(operand->next == NULL);

  ast_free(operand);
}

// Converts the first and last call arguments, then appends another argument.
Test(SUITE_NAME, conversion_call_args) {
  symbol_t symbol = {.kind = FUNCTION};
  ast_node_t* call = ast_fn_call(&symbol);
  ast_node_t* first = ast_lit_int(1);
  ast_node_t* last = ast_lit_int(2);
  cr_assert(ast_fn_call_add_arg(call, first));
  cr_assert(ast_fn_call_add_arg(call, last));

  cr_assert(ast_insert_conversion(&call->data.call.first_arg, &call->data.call.last_arg));
  ast_node_t* first_conversion = call->data.call.first_arg;
  cr_assert(first_conversion != NULL);
  cr_assert(first_conversion->node_type == AST_CONVERSION);
  cr_assert(first_conversion->data_type == DOUBLE);
  cr_assert(first_conversion->data.conversion.operand == first);
  cr_assert(first_conversion->next == last);
  cr_assert(first->next == NULL);
  cr_assert(call->data.call.last_arg == last);

  cr_assert(ast_insert_conversion(&first_conversion->next, &call->data.call.last_arg));
  ast_node_t* last_conversion = first_conversion->next;
  cr_assert(last_conversion != NULL);
  cr_assert(last_conversion->node_type == AST_CONVERSION);
  cr_assert(last_conversion->data_type == DOUBLE);
  cr_assert(last_conversion->data.conversion.operand == last);
  cr_assert(call->data.call.last_arg == last_conversion);
  cr_assert(last_conversion->next == NULL);
  cr_assert(last->next == NULL);

  ast_node_t* extra = ast_lit_int(3);
  cr_assert(ast_fn_call_add_arg(call, extra));
  cr_assert(last_conversion->next == extra);
  cr_assert(call->data.call.last_arg == extra);
  cr_assert(extra->next == NULL);

  ast_free(call);
}

// Provides NULL as the operand address to ast_insert_conversion.
Test(SUITE_NAME, conversion_null_operand_address, .exit_code = ERR_INTERNAL) { ast_insert_conversion(NULL, NULL); }

// Provides the address of a NULL operand to ast_insert_conversion.
Test(SUITE_NAME, conversion_null_operand, .exit_code = ERR_INTERNAL) {
  ast_node_t* operand = NULL;
  ast_insert_conversion(&operand, NULL);
}

// Creates an if with an else if, the second if has no else branch.
Test(SUITE_NAME, if_else_if) {
  symtable_node_t scope = {0};
  ast_node_t* first_cond = ast_lit_bool(false);
  ast_node_t* second_cond = ast_lit_bool(true);
  ast_node_t* first_block = ast_block(&scope);
  ast_node_t* second_block = ast_block(&scope);
  ast_node_t* else_if = ast_if(second_cond, second_block, NULL);
  cr_assert(else_if != NULL);
  ast_node_t* node = ast_if(first_cond, first_block, else_if);
  cr_assert(node != NULL);
  cr_assert(node->node_type == AST_IF);
  cr_assert(node->data.if_stmt.cond == first_cond);
  cr_assert(node->data.if_stmt.then_branch == first_block);
  cr_assert(node->data.if_stmt.else_branch == else_if);
  cr_assert(else_if->node_type == AST_IF);
  cr_assert(else_if->data.if_stmt.cond == second_cond);
  cr_assert(else_if->data.if_stmt.then_branch == second_block);
  cr_assert(else_if->data.if_stmt.else_branch == NULL);

  ast_free(node);
}

// Creates a while loop with a return value in its body.
Test(SUITE_NAME, while_with_return) {
  symtable_node_t scope = {0};
  ast_node_t* condition = ast_lit_bool(true);
  ast_node_t* body = ast_block(&scope);
  ast_node_t* value = ast_lit_int(42);
  cr_assert(value != NULL);
  ast_node_t* ret = ast_return(value);
  cr_assert(ast_block_append_stmt(body, ret));
  cr_assert(ret->node_type == AST_RETURN);
  cr_assert(ret->data.return_stmt.value == value);

  ast_node_t* loop = ast_while(condition, body);
  cr_assert(loop != NULL);
  cr_assert(loop->node_type == AST_WHILE);
  cr_assert(loop->data.while_stmt.cond == condition);
  cr_assert(loop->data.while_stmt.body == body);

  ast_free(loop);
}

// Creates an inclusive range with a step and an exclusive range without a step.
Test(SUITE_NAME, ranges) {
  ast_node_t* from = ast_lit_int(1);
  ast_node_t* to = ast_lit_int(10);
  ast_node_t* step = ast_lit_int(2);
  cr_assert(step != NULL);
  ast_node_t* inclusive = ast_range(from, to, step, true);
  cr_assert(inclusive != NULL);
  cr_assert(inclusive->node_type == AST_RANGE);
  cr_assert(inclusive->data.range.from == from);
  cr_assert(inclusive->data.range.to == to);
  cr_assert(inclusive->data.range.step == step);
  cr_assert(inclusive->data.range.include_end == true);

  ast_node_t* exclusive = ast_range(ast_lit_int(1), ast_lit_int(10), NULL, false);
  cr_assert(exclusive != NULL);
  cr_assert(exclusive->node_type == AST_RANGE);
  cr_assert(exclusive->data.range.step == NULL);
  cr_assert(exclusive->data.range.include_end == false);

  ast_free(inclusive);
  ast_free(exclusive);
}

// Creates a for loop over a range with a guard and a for loop over a list without a guard.
Test(SUITE_NAME, for_loops) {
  symtable_node_t scope = {0};
  symtable_node_t body_scope = {.parent = &scope};
  symbol_t symbol = {.kind = VARIABLE, .type = INT};
  ast_node_t* range = ast_range(ast_lit_int(1), ast_lit_int(10), NULL, true);
  ast_node_t* guard = ast_lit_bool(true);
  ast_node_t* body = ast_block(&body_scope);
  cr_assert(guard != NULL);
  ast_node_t* guarded = ast_for(&symbol, range, guard, body, &scope);
  cr_assert(guarded != NULL);
  cr_assert(guarded->node_type == AST_FOR);
  cr_assert(guarded->data.for_stmt.symbol == &symbol);
  cr_assert(guarded->data.for_stmt.source == range);
  cr_assert(guarded->data.for_stmt.guard == guard);
  cr_assert(guarded->data.for_stmt.body == body);
  cr_assert(guarded->data.for_stmt.scope == &scope);

  ast_node_t* list = ast_list();
  ast_node_t* unguarded = ast_for(&symbol, list, NULL, ast_block(&body_scope), &scope);
  cr_assert(unguarded != NULL);
  cr_assert(unguarded->node_type == AST_FOR);
  cr_assert(unguarded->data.for_stmt.source == list);
  cr_assert(unguarded->data.for_stmt.guard == NULL);

  ast_free(guarded);
  ast_free(unguarded);
}

// Adds two list items, checks their order and count, wraps the list in an index access.
Test(SUITE_NAME, list_append_and_index) {
  ast_node_t* list = ast_list();
  cr_assert(list != NULL);
  cr_assert(list->node_type == AST_LIST);
  cr_assert(list->data_type == LIST);
  cr_assert(list->list_type.depth == 1);
  cr_assert(list->list_type.type == TYPE_UNKNOWN);
  cr_assert(list->data.list.first == NULL);
  cr_assert(list->data.list.last == NULL);
  cr_assert(list->data.list.item_count == 0);

  ast_node_t* first = ast_lit_int(10);
  ast_node_t* last = ast_lit_int(20);
  cr_assert(ast_list_append_item(list, first));
  cr_assert(list->data.list.first == first);
  cr_assert(list->data.list.last == first);
  cr_assert(list->data.list.item_count == 1);
  cr_assert(first->next == NULL);

  cr_assert(ast_list_append_item(list, last));
  cr_assert(list->data.list.first == first);
  cr_assert(list->data.list.last == last);
  cr_assert(list->data.list.item_count == 2);
  cr_assert(first->next == last);
  cr_assert(last->next == NULL);

  ast_node_t* index = ast_lit_int(0);
  ast_node_t* access = ast_list_index(list, index);
  cr_assert(access != NULL);
  cr_assert(access->node_type == AST_LIST_INDEX);
  cr_assert(access->data.list_index.list == list);
  cr_assert(access->data.list_index.index == index);

  ast_free(access);
}

// Creates a slice member, appends two arguments, checks their order and count.
Test(SUITE_NAME, member_append_args) {
  ast_node_t* list = ast_list();
  ast_node_t* member = ast_member(list, AST_MEMBER_SLICE);
  cr_assert(member != NULL);
  cr_assert(member->node_type == AST_MEMBER);
  cr_assert(member->data.member.expr == list);
  cr_assert(member->data.member.member == AST_MEMBER_SLICE);
  cr_assert(member->data.member.arguments == NULL);
  cr_assert(member->data.member.last_argument == NULL);
  cr_assert(member->data.member.argument_count == 0);

  ast_node_t* first = ast_lit_int(0);
  ast_node_t* last = ast_lit_int(2);
  cr_assert(ast_member_append_arg(member, first));
  cr_assert(member->data.member.arguments == first);
  cr_assert(member->data.member.last_argument == first);
  cr_assert(member->data.member.argument_count == 1);
  cr_assert(first->next == NULL);

  cr_assert(ast_member_append_arg(member, last));
  cr_assert(member->data.member.arguments == first);
  cr_assert(member->data.member.last_argument == last);
  cr_assert(member->data.member.argument_count == 2);
  cr_assert(first->next == last);
  cr_assert(last->next == NULL);

  ast_free(member);
}

static void init_and_destroy_program(void) {
  symtable_node_t* scope = symtable_node_init(NULL);
  cr_assert(scope != NULL);
  symtable_node_t* body_scope = symtable_node_init(scope);
  cr_assert(body_scope != NULL);
  symbol_t* symbol = symbol_lookup_add(scope, "foo");
  cr_assert(symbol != NULL);
  symbol->kind = FUNCTION;

  ast_node_t* program = ast_program(scope);
  ast_node_t* body = ast_block(body_scope);
  ast_node_t* call = ast_fn_call(symbol);
  cr_assert(ast_fn_call_add_arg(call, ast_lit_str("Lorem ipsum.")));
  cr_assert(ast_fn_call_add_arg(call, ast_lit_int(42)));
  cr_assert(ast_block_append_stmt(body, ast_expr_stmt(call)));
  cr_assert(ast_block_append_stmt(body, ast_return(NULL)));
  cr_assert(ast_program_append_fn(program, ast_def_func(symbol, body)));

  ast_free(program);
  cr_assert(symbol_find_local(scope, "foo") == symbol);
  cr_assert(body_scope->parent == scope);
  symtable_tree_free(scope);
}

// Frees a program with nested nodes, checks the symtable and looks for leaks.
Test(SUITE_NAME, ast_free_test) {
  init_and_destroy_program();
  cr_assert(__lsan_do_recoverable_leak_check() == 0, "Memory leak found, ast_free doesn't work right.");
}

// Provides NULL as an arg to ast_free.
Test(SUITE_NAME, ast_free_null_arg) { ast_free(NULL); }
