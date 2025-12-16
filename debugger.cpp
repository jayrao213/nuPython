/*debugger.cpp*/

/**
  * @brief simplified version of gdb for nuPython
  *
  * Debugger for nuPython, C++ edition! Provides a simple gdb-like
  * interface, with support for step-by-step execution of nuPython.
  * Uses nuPython interpreter as execution engine.
  *
  * @note Jay Rao
  * @note Northwestern University
  */

#include <iostream>

#include "debugger.h"
#include <string>
#include <cctype>

using namespace std;


/**
  * @brief helper function to unlink the current stmt of the program graph with the next stmt
  *
  * @return nothing
  */
void Debugger::unlink_pg(struct STMT*& cur, struct STMT*& next, struct STMT*& loop_body, struct STMT*& true_path, struct STMT*& false_path)
{
  if (cur->stmt_type == STMT_ASSIGNMENT) {
    next = cur->types.assignment->next_stmt;
    cur->types.assignment->next_stmt = nullptr;
  } 
  else if (cur->stmt_type == STMT_FUNCTION_CALL) {
    next = cur->types.function_call->next_stmt;
    cur->types.function_call->next_stmt = nullptr;
  } 
  else if (cur->stmt_type == STMT_PASS) {
    next = cur->types.pass->next_stmt;
    cur->types.pass->next_stmt = nullptr;
  } 
  else if (cur->stmt_type == STMT_WHILE_LOOP) {
    next = cur->types.while_loop->next_stmt;
    loop_body = cur->types.while_loop->loop_body;
    cur->types.while_loop->next_stmt = nullptr;
    cur->types.while_loop->loop_body = nullptr;
  } 
  else if (cur->stmt_type == STMT_IF_THEN_ELSE) {
    next = cur->types.if_then_else->next_stmt;
    true_path = cur->types.if_then_else->true_path;
    false_path = cur->types.if_then_else->false_path;
    cur->types.if_then_else->next_stmt = nullptr;
    cur->types.if_then_else->true_path = nullptr;
    cur->types.if_then_else->false_path = nullptr;
  } 
  return;
}

/**
  * @brief helper function to relink the current stmt of the program graph with the next stmt
  *
  * @return nothing
  */
void Debugger::relink_pg(struct STMT*& cur, struct STMT*& next, struct STMT*& loop_body, struct STMT*& true_path, struct STMT*& false_path)
{
  if (cur->stmt_type == STMT_ASSIGNMENT) {
    cur->types.assignment->next_stmt = next;
  } 
  else if (cur->stmt_type == STMT_FUNCTION_CALL) {
    cur->types.function_call->next_stmt = next;
  } 
  else if (cur->stmt_type == STMT_PASS) {
    cur->types.pass->next_stmt = next;
  } 
  else if (cur->stmt_type == STMT_WHILE_LOOP) {
    cur->types.while_loop->next_stmt = next;
    cur->types.while_loop->loop_body = loop_body;
  } 
  else if (cur->stmt_type == STMT_IF_THEN_ELSE) {
    cur->types.if_then_else->next_stmt = next;
    cur->types.if_then_else->true_path = true_path;
    cur->types.if_then_else->false_path = false_path;
  } 
  return;
}

  /**
    * @brief helper function to print a variable's type and value if it exists
    *
    * @return nothing
    */
void Debugger::print_variable(struct RAM* memory) 
{
  string varname;
  cin >> varname;
  const char* name = varname.c_str();
  struct RAM_VALUE* value = ram_read_cell_by_name(memory, (char*) name);

  if (value == NULL) {
    cout << "no such variable" << endl;
    return;
  }

  if (value->value_type == RAM_TYPE_INT) {
    string type = "int";
    int value_output = value->types.i;
    cout << varname << " (" << type << "): " << value_output << endl;
  }
  else if (value->value_type == RAM_TYPE_REAL) {
    string type = "real";
    double value_output = value->types.d;
    cout << varname << " (" << type << "): " << value_output << endl;
  }
  else if (value->value_type == RAM_TYPE_STR) {
    string type = "str";
    char* value_output = value->types.s;
    cout << varname << " (" << type << "): " << value_output << endl;
  }
  else if (value->value_type == RAM_TYPE_PTR) {
    string type = "ptr";
    int value_output = value->types.i;
    cout << varname << " (" << type << "): " << value_output << endl;
  }
  else if (value->value_type == RAM_TYPE_BOOLEAN) {
    string type = "bool";
    bool value_output = value->types.i;
    cout << varname << " (" << type << "): " << value_output << endl;
  }
  else if (value->value_type == RAM_TYPE_NONE) {
    string type = "none";
    string value_output = "None";
    cout << varname << " (" << type << "): " << value_output << endl;
  }

  ram_free_value(value);
  return;
}

  /**
    * @brief helper function to change a variable's value if it exists
    *
    * @return nothing
    */
void Debugger::change_value(struct RAM* memory) 
{
  string varname;
  cin >> varname;
  const char* name = varname.c_str();
  string newValue;
  getline(cin, newValue);

  for (size_t i = 0; i < newValue.size(); i++) {
    if (newValue[i] != ' ') {
      newValue.erase(0, i);
      break;
    }
  }

  struct RAM_VALUE* value = ram_read_cell_by_name(memory, (char*) name);

  if (value == NULL) {
    cout << "no such variable" << endl;
    return;
  }

  ram_free_value(value);
  struct RAM_VALUE newVariable;

  if (newValue == "True") {
    newVariable.value_type = RAM_TYPE_BOOLEAN;
    newVariable.types.i = 1;
  }
  else if (newValue == "False") {
    newVariable.value_type = RAM_TYPE_BOOLEAN;
    newVariable.types.i = 0;
  }
  else if (newValue[0] == '"' || newValue[0] == '\'') {
    newVariable.value_type = RAM_TYPE_STR;
    newVariable.types.s = (char*) newValue.c_str();
    }
  else if (isdigit(newValue[0])) {
    if (newValue.find(".") == string::npos) {
      newVariable.value_type = RAM_TYPE_INT;
      newVariable.types.i = stoi(newValue);
    }
    else {
      newVariable.value_type = RAM_TYPE_REAL;
      newVariable.types.d = stod(newValue);
    }
  }
  else {
      newVariable.value_type = RAM_TYPE_STR;
      newVariable.types.s = (char*) newValue.c_str();
  }

  ram_write_cell_by_name(memory, newVariable, (char*) name);
  return;
}

/**
  * @brief constructor
  *
  * @param program Pointer to first stmt in the program graph
  */
Debugger::Debugger(struct STMT* program)
{
  this->program = program;
  this->current = program;
  unlink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
  this->memory = ram_init();
  this->execution_failed = false;
}


/**
  * @brief destructor
  */
Debugger::~Debugger()
{
  ram_destroy(this->memory); 
}


/**
  * @brief called to run one session of the debugger
  *
  * Run the debugger for one execution run of the given program.
  *
  * @return nothing
  */
void Debugger::run()
{
  string cmd;
   
  //
  // command loop until quit is entered:
  //
  while (true) {
    
    cout << endl;
    cout << "Enter a command, h for help > " << endl;
    cin >> cmd;
    
    if (cmd == "q") {
      break;
    }
    else if (cmd == "h") {
      cout << "Available commands:" << endl
        << "s -> Step to next stmt by executing current stmt" << endl
        << "p varname -> Print variable" << endl
        << "c varname newvalue -> Change variable to new value" << endl
        << "sm -> Show memory contents" << endl
        << "e -> Exection history" << endl
        << "w -> What line are we about to execute?" << endl
        << "pg -> Print program graph" << endl
        << "q -> Quit the debugger" << endl;   
    }
    else if(cmd == "s") {
      if (this->current == nullptr) {
        cout << "execution complete" << endl;
      }
      else if (this->execution_failed) {
        cout << "execution failed" << endl;
      }
      else {
        string ignore_str_var;
        getline(cin, ignore_str_var);

        if (this->current->stmt_type == STMT_WHILE_LOOP) {
          struct RAM_VALUE* result = execute_expr(this->current, this->memory, this->current->types.while_loop->condition);
          this->history.push_back(this->current->line);
          
          if (result == nullptr) {
            this->execution_failed = true;
          }
          else if (result->types.i == 0) {
            relink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
            this->current = this->next;
            if (this->current) {
              unlink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
            }
          }
          else {
            relink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
            this->current = this->loop_body;
            if (this->current) {
              unlink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
            }            
          }
          ram_free_value(result);
        }
        else if (this->current->stmt_type == STMT_IF_THEN_ELSE) {
          struct RAM_VALUE* result = execute_expr(this->current, this->memory, this->current->types.if_then_else->condition);
          this->history.push_back(this->current->line);

          if (result == nullptr) {
            this->execution_failed = true;
          }
          else if (result->types.i == 0) {
            relink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
            this->current = this->false_path;
            if (this->current) {
              unlink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
            }
          }
          else {
            relink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
            this->current = this->true_path;
            if (this->current) {
              unlink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
            }
          }
          ram_free_value(result);
        }
        else {
          ExecuteResult result = execute(this->current, this->memory);
          this->history.push_back(this->current->line);

          if (result.Success) {
            relink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
            this->current = this->next;
            if (this->current) {
              unlink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
            }
          }
          else {
            this->execution_failed = true;
          }
        }
      }
    }
    else if (cmd == "w") {
      if (this->current) {
        programgraph_print(this->current);
      } 
      else {
        cout << "execution complete" << endl;
      }
    }
    else if (cmd == "sm") {
      ram_print(this->memory);
    }
    else if (cmd == "e") {
      cout << "Execution History:" << endl;
      for (int& line : this->history) {
        cout << line << " ";
      }
      cout << endl;
    }
    else if (cmd == "pg") {
      if (this->current) {
        relink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
        programgraph_print(this->program);
        unlink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
      }
      else {
        programgraph_print(this->program);
      }
    
    }
    else if (cmd == "p") {
      print_variable(this->memory);
    }
    else if (cmd == "c") {
      change_value(this->memory);
    }
    else {
      cout << "unknown command" << endl;
    }
    
  }//while
  
  if (this->current) {
    relink_pg(this->current, this->next, this->loop_body, this->true_path, this->false_path);
  }

  return;
}
