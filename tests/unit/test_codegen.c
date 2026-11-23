// IFJ26 compiler
/**
 * @file test_codegen.c
 * @brief Tests for code generation.
 * @author Jindřich Šmíd (xsmidji00)
 */

#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "../../src/codegen.h"
#include "../../src/error.h"

#define SUITE_NAME codegen

// Capture stdout for every test
TestSuite(SUITE_NAME, .init = cr_redirect_stdout);

// ---------
// VARIABLES
// ---------

// [FN]cg_var

Test(SUITE_NAME, var_gf) {
  cg_var(FRAME_G, "globf", 0);
  cr_assert_stdout_eq_str("GF@globf$0");
}

Test(SUITE_NAME, var_tf) {
  cg_var(FRAME_T, "tempf", 1);
  cr_assert_stdout_eq_str("TF@tempf$1");
}

Test(SUITE_NAME, var_lf) {
  cg_var(FRAME_L, "locf", 2);
  cr_assert_stdout_eq_str("LF@locf$2");
}

Test(SUITE_NAME, var_null, .exit_code = ERR_INTERNAL) { cg_var(FRAME_G, NULL, 0); }

Test(SUITE_NAME, var_empty, .exit_code = ERR_INTERNAL) { cg_var(FRAME_G, "", 0); }

Test(SUITE_NAME, var_wrong_enum_val, .exit_code = ERR_INTERNAL) { cg_var(420, "wat_is_enum", 0); }

// ---------------
// INTERNAL LABELS
// ---------------

// [FN]cg_def_internal_label

Test(SUITE_NAME, def_internal_label_format) {
  cg_def_internal_label(LABEL_OR_END, 32);
  cr_assert_stdout_eq_str("LABEL or_end$32\n");
}

// [FN]cg_internal_label

Test(SUITE_NAME, internal_label_if_else) {
  cg_internal_label(LABEL_IF_ELSE, 4);
  cr_assert_stdout_eq_str("if_else$4");
}

Test(SUITE_NAME, internal_label_if_end) {
  cg_internal_label(LABEL_IF_END, 5);
  cr_assert_stdout_eq_str("if_end$5");
}

Test(SUITE_NAME, internal_label_while_start) {
  cg_internal_label(LABEL_WHILE_START, 6);
  cr_assert_stdout_eq_str("while_start$6");
}

Test(SUITE_NAME, internal_label_while_end) {
  cg_internal_label(LABEL_WHILE_END, 7);
  cr_assert_stdout_eq_str("while_end$7");
}

Test(SUITE_NAME, internal_label_for_step_check) {
  cg_internal_label(LABEL_FOR_STEP_CHECK, 12);
  cr_assert_stdout_eq_str("for_step_check$12");
}

Test(SUITE_NAME, internal_label_for_neg_step_check) {
  cg_internal_label(LABEL_FOR_NEG_STEP_CHECK, 13);
  cr_assert_stdout_eq_str("for_neg_step_check$13");
}

Test(SUITE_NAME, internal_label_for_check_done) {
  cg_internal_label(LABEL_FOR_CHECK_DONE, 14);
  cr_assert_stdout_eq_str("for_check_done$14");
}

Test(SUITE_NAME, internal_label_for_next) {
  cg_internal_label(LABEL_FOR_NEXT, 15);
  cr_assert_stdout_eq_str("for_next$15");
}

Test(SUITE_NAME, internal_label_for_end) {
  cg_internal_label(LABEL_FOR_END, 16);
  cr_assert_stdout_eq_str("for_end$16");
}

Test(SUITE_NAME, internal_label_and_end) {
  cg_internal_label(LABEL_AND_END, 2);
  cr_assert_stdout_eq_str("and_end$2");
}

Test(SUITE_NAME, internal_label_and_false) {
  cg_internal_label(LABEL_AND_FALSE, 3);
  cr_assert_stdout_eq_str("and_false$3");
}

Test(SUITE_NAME, internal_label_or_end) {
  cg_internal_label(LABEL_OR_END, 0);
  cr_assert_stdout_eq_str("or_end$0");
}

Test(SUITE_NAME, internal_label_or_true) {
  cg_internal_label(LABEL_OR_TRUE, 1);
  cr_assert_stdout_eq_str("or_true$1");
}

Test(SUITE_NAME, internal_label_readnum_ok) {
  cg_internal_label(LABEL_READNUM_OK, 8);
  cr_assert_stdout_eq_str("readnum_ok$8");
}

Test(SUITE_NAME, internal_label_tostr_end) {
  cg_internal_label(LABEL_TOSTR_END, 9);
  cr_assert_stdout_eq_str("tostr_end$9");
}

Test(SUITE_NAME, internal_label_tostr_true) {
  cg_internal_label(LABEL_TOSTR_TRUE, 10);
  cr_assert_stdout_eq_str("tostr_true$10");
}

Test(SUITE_NAME, internal_label_floor_end) {
  cg_internal_label(LABEL_FLOOR_END, 11);
  cr_assert_stdout_eq_str("floor_end$11");
}

Test(SUITE_NAME, internal_label_lists_idx_err) {
  cg_internal_label(LABEL_LIST_IDX_ERR, 17);
  cr_assert_stdout_eq_str("list_index_err$17");
}

Test(SUITE_NAME, internal_label_lists_idx_ok) {
  cg_internal_label(LABEL_LIST_IDX_OK, 18);
  cr_assert_stdout_eq_str("list_index_ok$18");
}

Test(SUITE_NAME, internal_label_wrong_enum, .exit_code = ERR_INTERNAL) { cg_internal_label(420, 24); }

// ---------
// CONSTANTS
// ---------

// [FN]cg_const_bool

Test(SUITE_NAME, const_bool_true) {
  cg_const_bool(true);
  cr_assert_stdout_eq_str("bool@true");
}

Test(SUITE_NAME, const_bool_false) {
  cg_const_bool(false);
  cr_assert_stdout_eq_str("bool@false");
}

// [FN]cg_const_double

Test(SUITE_NAME, const_double_zero) {
  cg_const_double(0.0);
  cr_assert_stdout_eq_str("float@0x0p+0");
}

Test(SUITE_NAME, const_double_negative_zero) {
  cg_const_double(-0.0);
  cr_assert_stdout_eq_str("float@-0x0p+0");
}

Test(SUITE_NAME, const_double_positive) {
  cg_const_double(4.2);
  cr_assert_stdout_eq_str("float@0x1.0cccccccccccdp+2");
}

Test(SUITE_NAME, const_double_negative) {
  cg_const_double(-2.4);
  cr_assert_stdout_eq_str("float@-0x1.3333333333333p+1");
}

// [FN]cg_const_int

Test(SUITE_NAME, const_int_positive) {
  cg_const_int(420);
  cr_assert_stdout_eq_str("int@420");
}

Test(SUITE_NAME, const_int_zero) {
  cg_const_int(0);
  cr_assert_stdout_eq_str("int@0");
}

Test(SUITE_NAME, const_int_negative) {
  cg_const_int(-240);
  cr_assert_stdout_eq_str("int@-240");
}

Test(SUITE_NAME, const_int_max) {
  cg_const_int(INT64_MAX);
  cr_assert_stdout_eq_str("int@9223372036854775807");
}

Test(SUITE_NAME, const_int_min) {
  cg_const_int(INT64_MIN);
  cr_assert_stdout_eq_str("int@-9223372036854775808");
}

// [FN]cg_const_string

Test(SUITE_NAME, const_string_normal) {
  cg_const_string("formal");
  cr_assert_stdout_eq_str("string@formal");
}

Test(SUITE_NAME, const_string_combo) {
  cg_const_string("wombo\001combo");
  cr_assert_stdout_eq_str("string@wombo\\001combo");
}

Test(SUITE_NAME, const_string_spec_example) {
  cg_const_string("retezec s lomitkem \\ a\nnovym#radkem");
  cr_assert_stdout_eq_str("string@retezec\\032s\\032lomitkem\\032\\092\\032a\\010novym\\035radkem");
}

// [AI generated] Claude Opus 5.5
// Prompt: "Can you generate me a test string that will test all the special characters?"
// Every character IFJcode escapes: codes 1-32, 35 (#) and 92 (\)
// Code 0 cannot be tested, it ends a C string
Test(SUITE_NAME, const_string_all_escapes) {
  cg_const_string(
      "\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\x0c\x0d\x0e\x0f\x10"
      "\x11\x12\x13\x14\x15\x16\x17\x18\x19\x1a\x1b\x1c\x1d\x1e\x1f"
      " #\\");
  cr_assert_stdout_eq_str(
      "string@"
      "\\001\\002\\003\\004\\005\\006\\007\\008\\009\\010"
      "\\011\\012\\013\\014\\015\\016\\017\\018\\019\\020"
      "\\021\\022\\023\\024\\025\\026\\027\\028\\029\\030"
      "\\031\\032\\035\\092");
}

// [AI generated] same prompt as `const_string_all_escapes`
Test(SUITE_NAME, const_string_borders) {
  cg_const_string("!\"$[]");
  cr_assert_stdout_eq_str("string@!\"$[]");
}

Test(SUITE_NAME, const_string_empty) {
  cg_const_string("");
  cr_assert_stdout_eq_str("string@");
}

Test(SUITE_NAME, const_string_null, .exit_code = ERR_INTERNAL) { cg_const_string(NULL); }

// [FN]cg_const_unit

Test(SUITE_NAME, const_unit) {
  cg_const_unit();
  cr_assert_stdout_eq_str("nil@nil");
}

// ------------------
// BUILT-IN FUNCTIONS
// ------------------

// [FN]cg_builtin_toStr

Test(SUITE_NAME, builtin_tostr_int) {
  cg_builtin_toStr(INT);
  cr_assert_stdout_eq_str("INT2STRS\n");
}

Test(SUITE_NAME, builtin_tostr_double) {
  cg_builtin_toStr(DOUBLE);
  cr_assert_stdout_eq_str("FLOAT2STRS\n");
}

Test(SUITE_NAME, builtin_tostr_string) {
  cg_builtin_toStr(STRING);
  cr_assert_stdout_eq_str("");
}

Test(SUITE_NAME, builtin_tostr_unit) {
  cg_builtin_toStr(UNIT);
  cr_assert_stdout_eq_str("POPS GF@%tmp1\nPUSHS string@()\n");
}

Test(SUITE_NAME, builtin_tostr_wrong_type, .exit_code = ERR_INTERNAL) { cg_builtin_toStr(TYPE_UNKNOWN); }
