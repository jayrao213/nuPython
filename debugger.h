/*debugger.h*/

/**
  * @brief simplified version of gdb for nuPython
  *
  * Debugger for nuPython, C++ edition! Provides a simple gdb-like
  * interface, with support for step-by-step execution of nuPython.
  * Uses nuPython interpreter as execution engine.
  *
  * @note Jay Rao
  *
  * @note original version by Ata Guvendi
  * @note turned into assignment by Prof. Hummel
  * @note Northwestern University
  */

#pragma once

#include "programgraph.h"
#include "debugger_execute.h"
#include <vector>

using namespace std;


class Debugger
{
private:
  struct STMT* program;
  struct STMT* current;
  struct STMT* next;
  struct STMT* loop_body;
  struct STMT* true_path;
  struct STMT* false_path;
  struct RAM* memory;
  bool execution_failed;
  vector<int> history;

  /**
    * @brief helper function to unlink the current stmt of the program graph with the next stmt
    *
    * @return nothing
    */
  void unlink_pg(struct STMT*& cur, struct STMT*& next, struct STMT*& loop_body, struct STMT*& true_path, struct STMT*& false_path);

  /**
    * @brief helper function to relink the current stmt of the program graph with the next stmt
    *
    * @return nothing
    */
  void relink_pg(struct STMT*& cur, struct STMT*& next, struct STMT*& loop_body, struct STMT*& true_path, struct STMT*& false_path);

  /**
    * @brief helper function to print a variable's type and value if it exists
    *
    * @return nothing
    */
  void print_variable(struct RAM* memory);

  /**
    * @brief helper function to change a variable's value if it exists
    *
    * @return nothing
    */
  void change_value(struct RAM* memory);

public:
  /**
    * @brief constructor
    *
    * @param program Pointer to first stmt in the program graph
    */
  Debugger(struct STMT* program);

  /**
    * @brief destructor
    */
  ~Debugger();
  
  /**
    * @brief called to run one session of the debugger
    *
    * Run the debugger for one execution run of the given program.
    *
    * @return nothing
    */
  void run();
};
