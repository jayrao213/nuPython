/*execute.c*/

/**
  * @brief Executes nuPython program, given as a Program Graph.
  *
  * This file implements the ability to execute each line of code
  * from a nuPython file that is an assignment, function, or pass.
  * It makes the main execute function which works by looping
  * through the entire programgraph, and calling the correct helper function
  * (execute_function_call, execute_statement, no function for pass).
  *
  * @note Jay Rao
  * @note Northwestern University
  */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>  // true, false
#include <string.h>
#include <assert.h>
#include <math.h>

#include "programgraph.h"
#include "ram.h"
#include "execute.h"

//
// Private functions:
//

/**
  * @brief executes a print function
  *
  * @param stmt pointer to a function call's stmt in program graph
  * @param memory pointer to memory unit
  * @return true if function is succesful, false otherwise
  */
bool execute_print(struct STMT* stmt, struct RAM* memory) {
  if (stmt->types.function_call->parameter) {
    int element_type = stmt->types.function_call->parameter->element_type;
    char* element_value = stmt->types.function_call->parameter->element_value;
    if (element_type == ELEMENT_STR_LITERAL) {
      printf("%s", element_value);
    }
    else if (element_type == ELEMENT_INT_LITERAL) {
      printf("%d", atoi(element_value));
    }
    else if (element_type == ELEMENT_REAL_LITERAL) {
      printf("%lf", atof(element_value));
    }
    else if (element_type == ELEMENT_TRUE || element_type == ELEMENT_FALSE) {
      printf("%s", element_value);
    }
    else {
      struct RAM_VALUE* variable = ram_read_cell_by_name(memory, element_value);
      if (variable == NULL) {
        printf("**SEMANTIC ERROR: name '%s' is not defined (line %d)\n", element_value, stmt->line);
        return false;
      }
      else if (variable->value_type == RAM_TYPE_STR) {
        printf("%s", variable->types.s);
      }
      else if (variable->value_type == RAM_TYPE_INT) {
        printf("%d", variable->types.i);
      }
      else if (variable->value_type == RAM_TYPE_REAL) {
        printf("%lf", variable->types.d);
      }
      else if (variable->value_type == RAM_TYPE_BOOLEAN) {
        if (variable->types.i == 1) {
          printf("True");
        }
        else if (variable->types.i == 0) {
          printf("False");
        }
      }
      ram_free_value(variable);
    }
  }

  printf("\n");
  return true;  
}

/**
  * @brief executes an input function
  *
  * @param stmt pointer to a function call's stmt in program graph
  * @param memory pointer to memory unit
  * @return true if function is succesful, false otherwise
  */
bool execute_input(struct STMT* stmt, struct RAM* memory, int* ptrval) {
  if (stmt->types.assignment->rhs->types.function_call->parameter) {
    printf("%s", stmt->types.assignment->rhs->types.function_call->parameter->element_value);
  }

  char line[512];
  fgets(line, sizeof(line), stdin);
  line[strcspn(line, "\r\n")] = '\0';

  char* res = malloc(strlen(line) + 1);
  if (res == NULL) {
    return false;
  }
  strcpy(res, line);

  struct RAM_VALUE value;
  value.value_type = RAM_TYPE_STR;
  value.types.s = res;

  if (*ptrval == -1) {
    return ram_write_cell_by_name(memory, value, stmt->types.assignment->var_name);
  }
  else {
    return ram_write_cell_by_addr(memory, value, *ptrval);
  }
}

/**
  * @brief executes an int() function
  *
  * @param stmt pointer to a function call's stmt in program graph
  * @param memory pointer to memory unit
  * @return true if function is succesful, false otherwise
  */
bool execute_int_function(struct STMT* stmt, struct RAM* memory, int* ptrval) {
  struct RAM_VALUE* variable = ram_read_cell_by_name(memory, stmt->types.assignment->rhs->types.function_call->parameter->element_value);
  if (variable == NULL) {
    printf("**SEMANTIC ERROR: name '%s' is not defined (line %d)\n", stmt->types.assignment->rhs->types.function_call->parameter->element_value, stmt->line);
    return false;
  }

  int res = atoi(variable->types.s);

  if (res == 0 && variable->types.s[0] != '0') {
    printf("**SEMANTIC ERROR: conversion failed for int() (line %d)\n", stmt->line); 
    return false;
  }

  struct RAM_VALUE value;
  value.value_type = RAM_TYPE_INT;
  value.types.i = res;

  if (*ptrval == -1) {
    return ram_write_cell_by_name(memory, value, stmt->types.assignment->var_name);
  }
  else {
    return ram_write_cell_by_addr(memory, value, *ptrval);
  }
}

/**
  * @brief executes a float() function
  *
  * @param stmt pointer to a function call's stmt in program graph
  * @param memory pointer to memory unit
  * @return true if function is succesful, false otherwise
  */
bool execute_float_function(struct STMT* stmt, struct RAM* memory, int* ptrval) {
  struct RAM_VALUE* variable = ram_read_cell_by_name(memory, stmt->types.assignment->rhs->types.function_call->parameter->element_value);
  if (variable == NULL) {
    printf("**SEMANTIC ERROR: name '%s' is not defined (line %d)\n", stmt->types.assignment->rhs->types.function_call->parameter->element_value, stmt->line);
    return false;
  }

  float res = atof(variable->types.s);

  if (res == 0 && variable->types.s[0] != '0') {
    printf("**SEMANTIC ERROR: conversion failed for float() (line %d)\n", stmt->line); 
    return false;
  }

  struct RAM_VALUE value;
  value.value_type = RAM_TYPE_REAL;
  value.types.d = res;

  if (*ptrval == -1) {
    return ram_write_cell_by_name(memory, value, stmt->types.assignment->var_name);
  }
  else {
    return ram_write_cell_by_addr(memory, value, *ptrval);
  }
}

/**
  * @brief executes a function call
  * 
  * Given a function call statement, this helper function executes
  * the statement if it is a valid function type (print, input, int, float). 
  * Otherwise,it prints an error. Then, it returns a boolean to indicate
  * whether the function was called succesfully or not.
  *
  * @param stmt pointer to a function call's stmt in program graph
  * @param memory pointer to memory unit
  * @return true if function is succesful, false otherwise
  */
static bool execute_function_call(struct STMT* stmt, struct RAM* memory)
{
  if (strcmp(stmt->types.function_call->function_name,"print") == 0) {
    return execute_print(stmt, memory);
  }
  else{
    printf("**SEMANTIC ERROR: unknown function (line %d)\n", stmt->line);
    return false;
  }
}

/**
  * @brief helper function for retriving integer lhs and rhs values
  *
  * @param s pointer to lhs or rhs
  * @param memory pointer to memory unit
  * @return lhs or rhs value
  */
int retrieve_value_int(struct UNARY_EXPR* s, struct RAM* memory, bool* check) {
  if (s->element->element_type == ELEMENT_INT_LITERAL) {
    return atoi(s->element->element_value);
  }
  else {
    struct RAM_VALUE* variable = ram_read_cell_by_name(memory, s->element->element_value); 
    if (variable == NULL) {
      *check = true;
      return 0;
    }
    else {
    return variable->types.i;
    }
  }  
}

/**
  * @brief helper function for retriving real lhs and rhs values
  *
  * @param s pointer to lhs or rhs
  * @param memory pointer to memory unit
  * @return lhs or rhs value
  */
double retrieve_value_real(struct UNARY_EXPR* s, struct RAM* memory, bool* check) {
  if (s->element->element_type == ELEMENT_REAL_LITERAL) {
    return atof(s->element->element_value);
  }
  else {
    struct RAM_VALUE* variable = ram_read_cell_by_name(memory, s->element->element_value); 
    if (variable == NULL) {
      *check = true;
      return 0;
    }
    else {
    return variable->types.d;
    }
  }  
}

/**
  * @brief helper function for retriving string lhs and rhs values
  *
  * @param s pointer to lhs or rhs
  * @param memory pointer to memory unit
  * @return lhs or rhs value
  */
char* retrieve_value_string(struct UNARY_EXPR* s, struct RAM* memory, bool* check) {
  if (s->element->element_type == ELEMENT_STR_LITERAL) {
    return s->element->element_value;
  }
  else {
    struct RAM_VALUE* variable = ram_read_cell_by_name(memory, s->element->element_value); 
    if (variable == NULL) {
      *check = true;
      return "";
    }
    else {
    return variable->types.s;
    }
  }  
}

/**
  * @brief helper function for executing integer expressions
  *
  * @param expr pointer to statement expression
  * @param lhs pointer to lhs
  * @param rhs pointer to rhs
  * @param result pointer to result
  * @param line pointer to line number
  * @return True or False if executed or not
  */
bool execute_int(struct EXPR* expr, int* lhs, int* rhs, int* result, int* line) {
  if (expr->operator_type == OPERATOR_PLUS) {
    *result = *lhs + *rhs;
  }
  else if (expr->operator_type == OPERATOR_MINUS) {
    *result = *lhs - *rhs;
  }
  else if (expr->operator_type == OPERATOR_ASTERISK) {
    *result = *lhs * *rhs;
  }
  else if (expr->operator_type == OPERATOR_DIV) {
    if (*rhs != 0) {
      *result = *lhs / *rhs;
    }
    else {
      printf("**SEMANTIC ERROR: division by 0 (line %d)\n", *line);
      return false;
    }
  }
  else if (expr->operator_type == OPERATOR_MOD) {
    if (*rhs != 0) {
      *result = *lhs % *rhs;
    }
    else {
      printf("**SEMANTIC ERROR: modulus by 0 (line %d)\n", *line);
      return false;
    }
  }
  else if (expr->operator_type == OPERATOR_POWER) {
    *result = pow(*lhs, *rhs);
  }  
  return true;
}

/**
  * @brief helper function for executing real expressions
  *
  * @param expr pointer to statement expression
  * @param lhs pointer to lhs
  * @param rhs pointer to rhs
  * @param result pointer to result
  * @param line pointer to line number
  * @return True or False if executed or not
  */
bool execute_real(struct EXPR* expr, double* lhs, double* rhs, double* result, int* line) {
  if (expr->operator_type == OPERATOR_PLUS) {
    *result = *lhs + *rhs;
  }
  else if (expr->operator_type == OPERATOR_MINUS) {
    *result = *lhs - *rhs;
  }
  else if (expr->operator_type == OPERATOR_ASTERISK) {
    *result = *lhs * *rhs;
  }
  else if (expr->operator_type == OPERATOR_DIV) {
    if (*rhs != 0) {
      *result = *lhs / *rhs;
    }
    else {
      printf("**SEMANTIC ERROR: division by 0 (line %d)\n", *line);
      return false;
    }
  }
  else if (expr->operator_type == OPERATOR_MOD) {
    if (*rhs != 0) {
      *result = fmod(*lhs, *rhs);
    }
    else {
      printf("**SEMANTIC ERROR: modulus by 0 (line %d)\n", *line);
      return false;
    }
  }
  else if (expr->operator_type == OPERATOR_POWER) {
    *result = pow(*lhs, *rhs);
  }  
  return true;
}

/**
  * @brief helper function for executing integer expressions
  *
  * @param expr pointer to statement expression
  * @param lhs pointer to lhs
  * @param rhs pointer to rhs
  * @param result pointer to result
  * @param line pointer to line number
  * @return True or False if executed or not
  */
bool execute_string(struct EXPR* expr, char** lhs, char** rhs, char** result, int* line) {
  if (expr->operator_type != OPERATOR_PLUS) {
    printf("**SEMANTIC ERROR: invalid operand types (line %d)\n", *line);
    return false;
  }

  size_t len1 = strlen(*lhs);
  size_t len2 = strlen(*rhs);
  *result = malloc(len1 + len2 + 1);
  if (*result == NULL) {
    printf("**SEMANTIC ERROR: out of memory (line %d)\n", *line);  
    return false;
  }

  strcpy(*result, *lhs);
  strcat(*result, *rhs);

  return true;
}

/**
  * @brief helper function for executing real/int boolean expressions
  *
  * @param expr pointer to statement expression
  * @param lhs pointer to lhs
  * @param rhs pointer to rhs
  * @param result pointer to result
  * @param line pointer to line number
  * @return True or False if executed or not
  */
bool execute_real_cmp(struct EXPR* expr, double* lhs, double* rhs, int* result, int* line) {
  if (expr->operator_type == OPERATOR_EQUAL) {
    *result = *lhs == *rhs;
    return true;
  }
  else if (expr->operator_type == OPERATOR_NOT_EQUAL) {
    *result = *lhs != *rhs;
    return true;
  }
  else if (expr->operator_type == OPERATOR_LT) {
    *result = *lhs < *rhs;
    return true;
  }
  else if (expr->operator_type == OPERATOR_LTE) {
    *result = *lhs <= *rhs;
    return true;
  }  
  else if (expr->operator_type == OPERATOR_GT) {
    *result = *lhs > *rhs;
    return true;
  }
  else if (expr->operator_type == OPERATOR_GTE) {
    *result = *lhs >= *rhs;
    return true;
  }
  else {
    printf("**SEMANTIC ERROR: invalid operand types (line %d)\n", *line);
    return false;  
  }
}

/**
  * @brief helper function for executing string boolean expressions
  *
  * @param expr pointer to statement expression
  * @param lhs pointer to lhs
  * @param rhs pointer to rhs
  * @param result pointer to result
  * @param line pointer to line number
  * @return True or False if executed or not
  */
bool execute_string_cmp(struct EXPR* expr, char** lhs, char** rhs, int* result, int* line) {
  if (expr->operator_type == OPERATOR_EQUAL) {
    if (strcmp(*lhs, *rhs) == 0){
      *result =  1;
    }
    else {
      *result =  0;
    }
    return true;
  }
  else if (expr->operator_type == OPERATOR_NOT_EQUAL) {
    if (strcmp(*lhs, *rhs) != 0){
      *result = 1;
    }
    else {
      *result = 0;
    }
    return true;
  }
  else if (expr->operator_type == OPERATOR_LT) {
    if (strcmp(*lhs, *rhs) < 0){
      *result = 1;
    }
    else {
      *result = 0;
    }
    return true;
  }
  else if (expr->operator_type == OPERATOR_LTE) {
    if (strcmp(*lhs, *rhs) <= 0){
      *result = 1;
    }
    else {
      *result = 0;
    }
    return true;
  }  
  else if (expr->operator_type == OPERATOR_GT) {
    if (strcmp(*lhs, *rhs) > 0){
      *result = 1;
    }
    else {
      *result = 0;
    }
    return true;
  }
  else if (expr->operator_type == OPERATOR_GTE) {
    if (strcmp(*lhs, *rhs) >= 0){
      *result = 1;
    }
    else {
      *result = 0;
    }
    return true;
  }
  else {
    printf("**SEMANTIC ERROR: invalid operand types (line %d)\n", *line);
    return false;  
  }
}

/**
  * @brief helper function for retrieving value and type from expression operand
  * 
  * Retrieves the value and type of the left-hand side expression operand.
  * Sets the appropriate type indicator and value pointer based on whether
  * the operand is a literal or variable.
  *
  * @param expr Pointer to expression
  * @param memory Pointer to RAM memory
  * @param type Pointer to type indicator (0=int, 1=real, 2=string)
  * @param int_val Pointer to integer value
  * @param real_val Pointer to real value
  * @param string_val Pointer to string value
  * @param check Pointer to check flag
  * @param line Pointer to line number
  * @return true if successful, false if invalid operand type
  */
bool get_value_and_type(struct EXPR* expr, struct RAM* memory, int* type, int* int_val, double* real_val, char** string_val, bool* check, int* line) {
  if (expr->lhs->element->element_type == ELEMENT_INT_LITERAL) {
    *type = 0;
    *int_val = retrieve_value_int(expr->lhs, memory, check);  
  }
  else if (expr->lhs->element->element_type == ELEMENT_REAL_LITERAL) {
    *type = 1;
    *real_val = retrieve_value_real(expr->lhs, memory, check);
  }
  else if (expr->lhs->element->element_type == ELEMENT_STR_LITERAL) {
    *type = 2;
    *string_val = retrieve_value_string(expr->lhs, memory, check);
  }
  else {
    struct RAM_VALUE* variable = ram_read_cell_by_name(memory, expr->lhs->element->element_value);

    if (variable == NULL) {
      *check = true; 
      return false;
    }

    if (variable->value_type == RAM_TYPE_INT) {
      *type = 0;
      *int_val = retrieve_value_int(expr->lhs, memory, check);  
    }
    else if (variable->value_type == RAM_TYPE_REAL) {
      *type = 1;
      *real_val = retrieve_value_real(expr->lhs, memory, check);
    }
    else if (variable->value_type == RAM_TYPE_STR) {
      *type = 2;
      *string_val = retrieve_value_string(expr->lhs, memory, check); 
    }
    else {
      printf("**SEMANTIC ERROR: invalid operand types (line %d)\n", *line);
      return false;  
    }
  } 

  return true; 
}

/**
  * @brief helper function for executing operations based on operand types
  * 
  * Executes an expression operation based on the operand types (int, real, or string).
  * Performs type coercion as needed and delegates to the appropriate execution function.
  * Handles both arithmetic operations and comparison operations.
  *
  * @param stmt Pointer to statement
  * @param expr Pointer to expression
  * @param memory Pointer to RAM memory
  * @param lhs_type Pointer to left-hand side type
  * @param rhs_type Pointer to right-hand side type
  * @param lhs_int Pointer to left-hand side integer value
  * @param rhs_int Pointer to right-hand side integer value
  * @param lhs_real Pointer to left-hand side real value
  * @param rhs_real Pointer to right-hand side real value
  * @param lhs_string Pointer to left-hand side string value
  * @param rhs_string Pointer to right-hand side string value
  * @param result_type Pointer to result type
  * @param result_int Pointer to result integer value
  * @param result_real Pointer to result real value
  * @param result_string Pointer to result string value
  * @param result_cmp Pointer to comparison result
  * @param check Pointer to check flag
  * @param line Pointer to line number
  * @return true if successful, false if invalid operand types
  */
bool execute_by_type(struct STMT* stmt, struct EXPR* expr, struct RAM* memory, int* lhs_type, int* rhs_type, int* lhs_int, int*rhs_int, double* lhs_real, double* rhs_real, char** lhs_string, char** rhs_string, int* result_type, int* result_int, double* result_real, char** result_string, int* result_cmp, bool* check, int* line){
  if (*lhs_type == 0 && *rhs_type == 0) {
    if (expr->operator_type == OPERATOR_EQUAL || expr->operator_type == OPERATOR_NOT_EQUAL || expr->operator_type == OPERATOR_LT || expr->operator_type == OPERATOR_LTE || expr->operator_type == OPERATOR_GT || expr->operator_type == OPERATOR_GTE) {
      *lhs_real = (double)*lhs_int;
      *rhs_real = (double)*rhs_int;
      *result_type = 3;
      return execute_real_cmp(expr, lhs_real, rhs_real, result_cmp, line);
    }
    *result_type = 0;
    return execute_int(expr, lhs_int, rhs_int, result_int, line);  
  }
  else if (*lhs_type == 0 && *rhs_type == 1) {
    *lhs_real = (double)*lhs_int;
    if (expr->operator_type == OPERATOR_EQUAL || expr->operator_type == OPERATOR_NOT_EQUAL || expr->operator_type == OPERATOR_LT || expr->operator_type == OPERATOR_LTE || expr->operator_type == OPERATOR_GT || expr->operator_type == OPERATOR_GTE) {
      *result_type = 3;
      return execute_real_cmp(expr, lhs_real, rhs_real, result_cmp, line);
    }
    *result_type = 1;
    return execute_real(expr, lhs_real, rhs_real, result_real, line);
  }
  else if (*lhs_type == 1 && *rhs_type == 0) {
    *rhs_real = (double)*rhs_int;
    if (expr->operator_type == OPERATOR_EQUAL || expr->operator_type == OPERATOR_NOT_EQUAL || expr->operator_type == OPERATOR_LT || expr->operator_type == OPERATOR_LTE || expr->operator_type == OPERATOR_GT || expr->operator_type == OPERATOR_GTE) {
      *result_type = 3;
      return execute_real_cmp(expr, lhs_real, rhs_real, result_cmp, line);
    }
    *result_type = 1;
    return execute_real(expr, lhs_real, rhs_real, result_real, line);
  }
  else if (*lhs_type == 1 && *rhs_type == 1) {
    if (expr->operator_type == OPERATOR_EQUAL || expr->operator_type == OPERATOR_NOT_EQUAL || expr->operator_type == OPERATOR_LT || expr->operator_type == OPERATOR_LTE || expr->operator_type == OPERATOR_GT || expr->operator_type == OPERATOR_GTE) {
      *result_type = 3;
      return execute_real_cmp(expr, lhs_real, rhs_real, result_cmp, line);
    }
    *result_type = 1;
    return execute_real(expr, lhs_real, rhs_real, result_real, line);
  }
  else if (*lhs_type == 2 && *rhs_type == 2) {
    if (expr->operator_type == OPERATOR_EQUAL || expr->operator_type == OPERATOR_NOT_EQUAL || expr->operator_type == OPERATOR_LT || expr->operator_type == OPERATOR_LTE || expr->operator_type == OPERATOR_GT || expr->operator_type == OPERATOR_GTE) {
      *result_type = 3;
      return execute_string_cmp(expr, lhs_string, rhs_string, result_cmp, line);
    }
    *result_type = 2;
    return execute_string(expr, lhs_string, rhs_string, result_string, line);
  }
  else {
    printf("**SEMANTIC ERROR: invalid operand types (line %d)\n", *line);
    return false;
  }
}

/**
  * @brief helper function for assignment execution
  * 
  * Given an assignment statement, this helper function executes
  * when the rhs is a binary expression ( ? = ? ). It calculates
  * the value on the rhs, and passes it back to execute_assignment.
  *
  * @param expr pointer to right hand side of the original expression
  * @param result_int pointer to a result variable that stores the integer result
  * @param result_real pointer to a result variable that stores the real result
  * @param result_string pointer to a result variable that stores the string result
  * @param result_type -1 is initial/error, 0 is int, 1 is real, 2 is string
  * @param memory pointer to memory unit
  * @param line stmt line number
  * @return true if expression is succesful, false otherwise
  */
bool execute_binary_expression(struct STMT* stmt, struct EXPR* expr, int* result_int, double* result_real, char** result_string, int* result_cmp, int* result_type, struct RAM* memory, int line) {
  bool check = false;

  int lhs_type = -1;
  int lhs_int = 0;
  double lhs_real = 0;
  char* lhs_string = NULL;
  int rhs_type = -1;
  int rhs_int = 0;
  double rhs_real = 0;
  char* rhs_string = NULL;

  bool check2 = get_value_and_type(expr, memory, &lhs_type, &lhs_int, &lhs_real, &lhs_string, &check, &line);
  bool check3 = get_value_and_type(expr, memory, &rhs_type, &rhs_int, &rhs_real, &rhs_string, &check, &line);

  if (check2 == false || check3 == false) {
    return false;
  }

  if (check) {
    printf("**SEMANTIC ERROR: name '%s' is not defined (line %d)\n", expr->lhs->element->element_value, stmt->line);
    return false;
  }
  
  if (expr->rhs->element->element_type == ELEMENT_INT_LITERAL) {
    rhs_type = 0;
    rhs_int = retrieve_value_int(expr->rhs, memory, &check);  
  }
  else if (expr->rhs->element->element_type == ELEMENT_REAL_LITERAL) {
    rhs_type = 1;
    rhs_real = retrieve_value_real(expr->rhs, memory, &check);
  }
  else if (expr->rhs->element->element_type == ELEMENT_STR_LITERAL) {
    rhs_type = 2;
    rhs_string = retrieve_value_string(expr->rhs, memory, &check);
  }
  else {
    struct RAM_VALUE* variable = ram_read_cell_by_name(memory, expr->rhs->element->element_value);
    if (variable == NULL) {
        printf("**SEMANTIC ERROR: name '%s' is not defined (line %d)\n", expr->rhs->element->element_value, line);
        return false;
    }

    if (variable->value_type == RAM_TYPE_INT) {
      rhs_type = 0;
      rhs_int = retrieve_value_int(expr->rhs, memory, &check);  
    }
    else if (variable->value_type == RAM_TYPE_REAL) {
      rhs_type = 1;
      rhs_real = retrieve_value_real(expr->rhs, memory, &check);
    }
    else if (variable->value_type == RAM_TYPE_STR) {
      rhs_type = 2;
      rhs_string = retrieve_value_string(expr->rhs, memory, &check); 
    }
    else {
      printf("**SEMANTIC ERROR: invalid operand types (line %d)\n", line);
      return false;  
    }
  }

  if (check) {
    printf("**SEMANTIC ERROR: name '%s' is not defined (line %d)\n", expr->rhs->element->element_value, stmt->line);
    return false;
  }

  bool res = execute_by_type(stmt, expr, memory, &lhs_type, &rhs_type, &lhs_int, &rhs_int, &lhs_real, &rhs_real, &lhs_string, &rhs_string, result_type, result_int, result_real, result_string, result_cmp, &check, &line);
  return res;
}

/**
  * @brief executes an expression and returns the result
  * 
  * Given an expression (which can be either a unary or binary expression),
  * this helper function evaluates the expression and returns the result
  * as a RAM_VALUE. If the expression is a binary expression, it calls
  * execute_binary_expression to compute the result. If the expression is
  * a unary expression, it evaluates literals or looks up variables in memory.
  *
  * @param stmt pointer to a statement in program graph (for line number)
  * @param memory pointer to memory unit
  * @param expr pointer to expression to evaluate
  * @return pointer to RAM_VALUE containing result, or NULL if error occurs
  */
struct RAM_VALUE* execute_expr(struct STMT* stmt, struct RAM* memory, struct EXPR* expr)
{
  if (expr->isBinaryExpr) {
    int result_int = 0;
    double result_real = 0;
    char* result_string = NULL;
    int result_cmp = -1;
    int result_type = -1;
    
    bool success = execute_binary_expression(stmt, expr, &result_int, &result_real, &result_string, &result_cmp, &result_type, memory, stmt->line);
    
    if (!success) {
      return NULL;
    }
    
    struct RAM_VALUE* result = malloc(sizeof(struct RAM_VALUE));
    
    if (result_type == 0) {
      result->value_type = RAM_TYPE_INT;
      result->types.i = result_int;
    }
    else if (result_type == 1) {
      result->value_type = RAM_TYPE_REAL;
      result->types.d = result_real;
    }
    else if (result_type == 2) {
      result->value_type = RAM_TYPE_STR;
      result->types.s = result_string;
    }
    else if (result_type == 3) {
      result->value_type = RAM_TYPE_BOOLEAN;
      result->types.i = result_cmp;
    }
    
    return result;
  }
  else {
    struct UNARY_EXPR* lhs = expr->lhs;
    struct RAM_VALUE* result = malloc(sizeof(struct RAM_VALUE));
    
    if (lhs->element->element_type == ELEMENT_INT_LITERAL) {
      result->value_type = RAM_TYPE_INT;
      result->types.i = atoi(lhs->element->element_value);
      return result;
    }
    else if (lhs->element->element_type == ELEMENT_REAL_LITERAL) {
      result->value_type = RAM_TYPE_REAL;
      result->types.d = atof(lhs->element->element_value);
      return result;
    }
    else if (lhs->element->element_type == ELEMENT_STR_LITERAL) {
      result->value_type = RAM_TYPE_STR;
      result->types.s = lhs->element->element_value;
      return result;
    }
    else if (lhs->element->element_type == ELEMENT_TRUE) {
      result->value_type = RAM_TYPE_BOOLEAN;
      result->types.i = 1;
      return result;
    }
    else if (lhs->element->element_type == ELEMENT_FALSE) {
      result->value_type = RAM_TYPE_BOOLEAN;
      result->types.i = 0;
      return result;
    }
    else {
      ram_free_value(result);
      struct RAM_VALUE* variable = ram_read_cell_by_name(memory, lhs->element->element_value);
      if (variable == NULL) {
        printf("**SEMANTIC ERROR: name '%s' is not defined (line %d)\n", lhs->element->element_value, stmt->line);
        return NULL;
      }
      return variable;
    }
  }
}

/**
  * @brief executes an assignment
  * 
  * Given an assignment statement, this helper function executes
  * the statement if it is a valid assignment. Otherwise,
  * it prints an error. Then, it returns a boolean to indicate
  * whether the assignment was called succesfully or not.
  *
  * @param stmt pointer to a assignment's stmt in program graph
  * @param memory pointer to memory unit
  * @return true if assignment is succesful, false otherwise
  */
static bool execute_assignment(struct STMT* stmt, struct RAM* memory)
{
  int ptrval = -1;
  if (stmt->types.assignment->isPtrDeref) {
    if (ram_get_addr(memory, stmt->types.assignment->var_name) ==  -1) {
      printf("**SEMANTIC ERROR: name '%s' is not defined (line %d)\n", stmt->types.assignment->var_name, stmt->line);
      return false;
    }
    else if (ram_read_cell_by_name(memory, stmt->types.assignment->var_name)->value_type != RAM_TYPE_INT) {
      printf("**SEMANTIC ERROR: invalid address type for pointer assignment (line %d)\n", stmt->line);
      return false;
    }
    else if (ram_read_cell_by_name(memory, stmt->types.assignment->var_name)->types.i < 0 || ram_read_cell_by_name(memory, stmt->types.assignment->var_name)->types.i >= ram_size(memory)) {
      printf("**SEMANTIC ERROR: invalid memory address for pointer assignment (line %d)\n", stmt->line);
      return false;
    }
    else {
      ptrval = ram_read_cell_by_name(memory, stmt->types.assignment->var_name)->types.i;
    }
  }

  if (stmt->types.assignment->rhs->value_type == VALUE_FUNCTION_CALL) {
    struct FUNCTION_CALL* function = stmt->types.assignment->rhs->types.function_call;

    if (strcmp(function->function_name, "input") == 0) {
      if (stmt->types.assignment->rhs->types.function_call->parameter) {
        printf("%s", stmt->types.assignment->rhs->types.function_call->parameter->element_value);
      }

      char line[512];
      fgets(line, sizeof(line), stdin);
      line[strcspn(line, "\r\n")] = '\0';

      char* res = malloc(strlen(line) + 1);
      if (res == NULL) {
        return false;
      }
      strcpy(res, line);

      struct RAM_VALUE value;
      value.value_type = RAM_TYPE_STR;
      value.types.s = res;

      if (ptrval == -1) {
        return ram_write_cell_by_name(memory, value, stmt->types.assignment->var_name);
      }
      else {
        return ram_write_cell_by_addr(memory, value, ptrval);
      }
    }
    else if (strcmp(function->function_name, "int") == 0) {
      struct RAM_VALUE* variable = ram_read_cell_by_name(memory, stmt->types.assignment->rhs->types.function_call->parameter->element_value);
      if (variable == NULL) {
        printf("**SEMANTIC ERROR: name '%s' is not defined (line %d)\n", stmt->types.assignment->rhs->types.function_call->parameter->element_value, stmt->line);
        return false;
      }

      int res = atoi(variable->types.s);

      if (res == 0 && variable->types.s[0] != '0') {
        printf("**SEMANTIC ERROR: conversion failed for int() (line %d)\n", stmt->line); 
        return false;
      }

      struct RAM_VALUE value;
      value.value_type = RAM_TYPE_INT;
      value.types.i = res;

      if (ptrval == -1) {
        return ram_write_cell_by_name(memory, value, stmt->types.assignment->var_name);
      }
      else {
        return ram_write_cell_by_addr(memory, value, ptrval);
      }
    }
    else if (strcmp(function->function_name, "float") == 0) {
      struct RAM_VALUE* variable = ram_read_cell_by_name(memory, stmt->types.assignment->rhs->types.function_call->parameter->element_value);
      if (variable == NULL) {
        printf("**SEMANTIC ERROR: name '%s' is not defined (line %d)\n", stmt->types.assignment->rhs->types.function_call->parameter->element_value, stmt->line);
        return false;
      }

      float res = atof(variable->types.s);

      if (res == 0 && variable->types.s[0] != '0') {
        printf("**SEMANTIC ERROR: conversion failed for float() (line %d)\n", stmt->line); 
        return false;
      }

      struct RAM_VALUE value;
      value.value_type = RAM_TYPE_REAL;
      value.types.d = res;

      if (ptrval == -1) {
        return ram_write_cell_by_name(memory, value, stmt->types.assignment->var_name);
      }
      else {
        return ram_write_cell_by_addr(memory, value, ptrval);
      }
    }
  }

  if (stmt->types.assignment->rhs->value_type == VALUE_EXPR) {
    struct RAM_VALUE* result = execute_expr(stmt, memory, stmt->types.assignment->rhs->types.expr);
    
    if (result == NULL) {
      return false;
    }
    
    if (ptrval != -1) {
      ram_write_cell_by_addr(memory, *result, ptrval);
    }
    else {
      ram_write_cell_by_name(memory, *result, stmt->types.assignment->var_name);
    }
    
    return true;
  }

  return false;
}

//
// Public functions:
//

/**
  * @brief executes a nuPython program
  *
  * Given a nuPython program graph and a memory, 
  * executes the statements in the program graph.
  * If a semantic error occurs (e.g. type error),
  * an error message is output, execution stops,
  * and the function returns.
  *
  * @param program pointer to first stmt in program graph
  * @param memory pointer to memory unit
  * @return void
  */
void execute(struct STMT* program, struct RAM* memory)
{
  struct STMT* stmt = program;

  while (stmt != NULL) {
    if (stmt->stmt_type == STMT_ASSIGNMENT) {
      if (!execute_assignment(stmt, memory)) {
        return;
      }
      stmt = stmt->types.assignment->next_stmt;
    }
    else if (stmt->stmt_type == STMT_FUNCTION_CALL) {
      if (!execute_function_call(stmt, memory)) {
        return;
      }
      stmt = stmt->types.function_call->next_stmt;
    }
    else if (stmt->stmt_type == STMT_IF_THEN_ELSE) {
      struct RAM_VALUE* res = execute_expr(stmt, memory, stmt->types.if_then_else->condition);
      if (res == NULL) {
        return; 
      }

      if (res->value_type != RAM_TYPE_INT && res->value_type != RAM_TYPE_BOOLEAN) {
         printf("**SEMANTIC ERROR: invalid condition type (line %d)\n", stmt->line);
         ram_free_value(res);
         return;
      }

      int condition = res->types.i; 
      ram_free_value(res);

      if (condition != 0) {
        stmt = stmt->types.if_then_else->true_path;
      } 
      else {
        if (stmt->types.if_then_else->false_path != NULL) {
           stmt = stmt->types.if_then_else->false_path;
        } 
        else {
           stmt = stmt->types.if_then_else->next_stmt;
        }
      }
    }
    else if (stmt->stmt_type == STMT_WHILE_LOOP) {
       struct RAM_VALUE* res = execute_expr(stmt, memory, stmt->types.while_loop->condition);
       if (res == NULL) return;

       if (res->value_type != RAM_TYPE_INT && res->value_type != RAM_TYPE_BOOLEAN) {
         printf("**SEMANTIC ERROR: invalid condition type (line %d)\n", stmt->line);
         ram_free_value(res);
         return;
       }

       int condition = res->types.i;
       ram_free_value(res);

       if (condition != 0) {
         stmt = stmt->types.while_loop->loop_body;
       } 
       else {
         stmt = stmt->types.while_loop->next_stmt;
       }
    }
    else if (stmt->stmt_type == STMT_PASS) {
      stmt = stmt->types.pass->next_stmt;
    }
  }
}
