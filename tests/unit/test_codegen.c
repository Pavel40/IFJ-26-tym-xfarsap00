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

// Test(SUITE_NAME, test_name) {
//   // for copying...
// }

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

Test(SUITE_NAME, var_negative_scope) {
  cg_var(FRAME_T, "neg", -1);
  cr_assert_stdout_eq_str("TF@neg$-1");
}

Test(SUITE_NAME, var_null, .exit_code = ERR_INTERNAL) { cg_var(FRAME_G, NULL, 0); }

Test(SUITE_NAME, var_empty, .exit_code = ERR_INTERNAL) { cg_var(FRAME_G, "", 0); }

Test(SUITE_NAME, var_wrong_enum_val, .exit_code = ERR_INTERNAL) { cg_var(420, "wat_is_enum", 0); }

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
