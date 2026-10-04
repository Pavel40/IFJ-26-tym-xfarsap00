// IFJ26 compiler
/**
 * @file error.c
 * @brief Module for error-handling functions.
 * @author Jindřich Šmíd (xsmidji00)
 */

/* NOTE: This is a modified version of `error.c`
 * from Jindřich Šmíd's first IJC project (2026). */

#include "error.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

void warning(const char *fmt, ...) {
  // Collect all arguments so they can be passed to vfprintf.
  va_list args;

  /* Print the given formatted message.
   * Use the arguments from the `args` variable. */
  va_start(args, fmt);
  fprintf(stderr, "Warning: ");
  vfprintf(stderr, fmt, args);
  fprintf(stderr, "\n");
  va_end(args);
}

void error_exit(error_code error_type, const char *fmt, ...) {
  va_list args;

  va_start(args, fmt);
  fprintf(stderr, "Error: ");
  vfprintf(stderr, fmt, args);
  fprintf(stderr, "\n");
  va_end(args);

  exit(error_type);  // exits the program with the given code
}

