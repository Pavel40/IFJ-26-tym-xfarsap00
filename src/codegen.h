// IFJ26 compiler
/**
 * @file codegen.h
 * @brief Header for code generator.
 * @author Jindřich Šmíd (xsmidji00)
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>

/**
 * @brief Frame types.
 */
typedef enum {
  FRAME_G,  ///< Global frame value.
  FRAME_T,  ///< Temporary frame value.
  FRAME_L   ///< Local frame value.
} frame_type;

/**
 * @brief Prints the introductory line.
 */
void cg_intro(void);

/**
 * @brief Prints variable as `FRAME@name$scope`.
 * @param frame frame type of the variable
 * @param var_name variable name, cannot be NULL or empty
 * @param scope unique scope ID of the variable
 */
void cg_var(frame_type frame, const char* var_name, unsigned long scope);

/**
 * @brief Prints boolean constant as `bool@bool_value`.
 * @param value value to be printed
 */
void cg_const_bool(bool value);

/**
 * @brief Prints double constant as `float@double_value`.
 *
 * The formatting is `float@x` instead of `double@x` because IFJ26's double is IFJcode26's float.
 * The value after @ is formatted with printf's `%a`.
 * @param value value to be printed
 */
void cg_const_double(double value);

/**
 * @brief Prints int constant as `int@int_value`.
 * @param value value to be printed
 */
void cg_const_int(long long value);

/**
 * @brief Prints string constant as `string@given_string`.
 *
 * Special conversion is applied for values 0-32, 35 and 92.
 * The target format is `\xyz`, where `xyz` is a decimal code of exactly three digits ranging from 000 to 255.
 * @param string string to be printed, cannot be NULL
 */
void cg_const_string(const char* string);

/**
 * @brief Prints unit constant as `nil@nil`.
 */
void cg_const_unit(void);

#endif
