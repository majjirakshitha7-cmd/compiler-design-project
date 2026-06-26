#ifndef CODEGEN_H
#define CODEGEN_H

// -----------------------------------------------
// codegen.h - code generator for CodeOn
// takes the AST and writes C code to a file
// that C code is then compiled by gcc
// -----------------------------------------------

#include "ast.h"
#include <stdio.h>

typedef struct {
    FILE *out;       // output file
    int   indent;    // current indent level
    int   tmp_count; // for making unique temp variable names
} CodeGen;

void codegen_init(CodeGen *cg, FILE *output);
void codegen_run(CodeGen *cg, ASTNode *root);

#endif
