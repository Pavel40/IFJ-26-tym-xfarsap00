// IFJ26 compiler
/**
 * @file error.h
 * @brief Header for error-handling functions.
 * @author Jindřich Šmíd (xsmidji00)
 */

// NOTE: This is a modified version of `error.h`
// from Jindřich Šmíd's first IJC project (2026).

#ifndef ERROR_H
#define ERROR_H

/**
 * @brief Error codes of the program.
 */
typedef enum {
  ERR_LEX = 1,           ///< Lexical analysis error.
  ERR_SYNTAX = 2,        ///< Syntax analysis error.
  ERR_SEM_NDEF = 3,      ///< Semantic: undefined function, variable or type.
  ERR_SEM_REDEF = 4,     ///< Semantic: forbidden redefinition.
  ERR_SEM_FN_ARG = 5,    ///< Semantic: wrong function arguments.
  ERR_SEM_TYPE = 6,      ///< Semantic: type compatibility error.
  ERR_SEM_WRITE = 7,     ///< Semantic: write to a non-modifiable variable.
  ERR_SEM_OTHER = 10,    ///< Semantic: other errors.
  ERR_SEM_RUNTIME = 40,  ///< Semantic: runtime error.
  ERR_INTERNAL = 99      ///< Internal error that wasn't caused by input.
} error_code;

/**
 * @brief Prints a warning message to `stderr`.
 * @param fmt printf-style formatted string
 * @param ... arguments for the format string
 */
void warning(const char* fmt, ...);

/**
 * @brief Prints an error message to `stderr` and exits the program.
 * @param error_type error code to exit with
 * @param fmt printf-style formatted string
 * @param ... arguments for the format string
 */
void error_exit(error_code error_type, const char* fmt, ...);

#endif
