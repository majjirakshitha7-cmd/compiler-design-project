#ifndef PARSER_H
#define PARSER_H

// -----------------------------------------------
// parser.h - parser for CodeOn
// takes tokens from lexer and builds the AST
// uses recursive descent parsing method
// -----------------------------------------------

#include "lexer.h"
#include "ast.h"

typedef struct {
    Lexer *lx;
    Token  cur;   // current token we are looking at
} Parser;

void     parser_init(Parser *p, Lexer *lx);
ASTNode *parser_run(Parser *p);

#endif
