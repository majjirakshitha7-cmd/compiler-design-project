#ifndef SEMANTIC_H
#define SEMANTIC_H

// -----------------------------------------------
// semantic.h - semantic analysis for CodeOn
// checks things like:
//   - variable used before declaring
//   - stop/skip used outside loops
//   - give back used outside task
// -----------------------------------------------

#include "ast.h"

// Types of symbols in CodeOn
typedef enum {
    VAR_SCALAR,
    VAR_ARRAY,
    VAR_POINTER,
    VAR_STRUCT
} VarType;

// a single symbol (variable)
typedef struct {
    char    name[256];
    VarType type;
    int     size;         // for arrays
    char    struct_name[256]; // for struct variables
} Symbol;

// a struct definition
typedef struct {
    char   name[256];
    Symbol members[16];
    int    count;
} StructDef;

// we use a simple array to track variable names
// (symbol table)
typedef struct {
    Symbol    symbols[256];  // variable names
    int       count;         // how many variables
    StructDef structs[32];   // struct definitions
    int       struct_count;
    int       in_loop;       // are we inside a loop?
    int       in_task;       // are we inside a task?
    int       errors;        // error count
} SemanticChecker;

void semantic_init(SemanticChecker *sc);
int  semantic_check(SemanticChecker *sc, ASTNode *node);

#endif
