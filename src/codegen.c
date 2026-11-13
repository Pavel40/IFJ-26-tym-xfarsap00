// IFJ26 compiler
/**
 * @file codegen.c
 * @brief Module for code generator.
 * @author Jindřich Šmíd (xsmidji00)
 */

#include "codegen.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "error.h"

void cg_intro(void) { printf(".IFJcode26\n\n"); }

void cg_var(frame_type frame, const char* var_name, unsigned long scope) {
  // Exit with error if var_name is NULL or empty
  if (var_name == NULL || !strcmp(var_name, "")) {
    error_exit(ERR_INTERNAL, "cg_var: var_name cannot be NULL or empty.");
  }

  switch (frame) {
    case FRAME_G:
      printf("GF");
      break;
    case FRAME_T:
      printf("TF");
      break;
    case FRAME_L:
      printf("LF");
      break;
    // Exit with error in case of wrong enum value
    default:
      error_exit(ERR_INTERNAL, "cg_var: invalid enum value for frame argument.");
      break;
  }

  printf("@%s$%lu", var_name, scope);
}

void cg_const_bool(bool value) {
  if (value) {
    printf("bool@true");
  } else {
    printf("bool@false");
  }
}

void cg_const_double(double value) { printf("float@%a", value); }

void cg_const_int(long long value) { printf("int@%lld", value); }

void cg_const_string(const char* string) {
  // Exit with error if string is NULL
  if (string == NULL) {
    error_exit(ERR_INTERNAL, "cg_const_string: argument cannot be NULL.");
  }

  printf("string@");

  // Apply special rules for some characters
  for (int i = 0; string[i] != '\0'; i++) {
    unsigned char c = (unsigned char)string[i];
    if (c <= 32 || c == 35 || c == 92) {
      // Escape sequence made of exactly three digits
      printf("\\%03d", c);
    } else {
      // Normal character
      printf("%c", c);
    }
  }
}

void cg_const_unit(void) { printf("nil@nil"); }
