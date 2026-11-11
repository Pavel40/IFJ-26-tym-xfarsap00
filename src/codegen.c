// IFJ26 compiler
/**
 * @file codegen.c
 * @brief Module for code generator.
 * @author Jindřich Šmíd (xsmidji00)
 */

#include "codegen.h"
#include "error.h"

#include <stdbool.h>
#include <stdio.h>

void cg_intro(void) { printf(".IFJcode26\n\n"); }

void cg_const_bool(bool value) {
  if(value) {
    printf("bool@true");
  } else {
    printf("bool@false");
  }
}

void cg_const_double(double value) {
  printf("float@%a", value);
}

void cg_const_int(long long value) {
  printf("int@%lld", value);
}

void cg_const_string(const char* string) {
  // Exit with error if string is NULL
  if(string == NULL) {
    error_exit(ERR_INTERNAL, "cg_const_string: argument must not be NULL.");
  }

  printf("string@");

  // Apply special rules for some characters
  for(int i = 0; string[i] != '\0'; i++) {
    unsigned char c = (unsigned char)string[i];
    if(c <= 32 || c == 35 || c == 92) {
      // Escape sequence made of exactly three digits
      printf("\\%03d", c);
    } else {
      // Normal character
      printf("%c", c);
    }
  }
}

void cg_const_unit(void) {
  printf("nil@nil");
}
