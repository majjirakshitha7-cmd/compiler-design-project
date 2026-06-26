#ifndef LEXER_H   //"if not defined yet, proceed."
#define LEXER_H

// -----------------------------------------------
// lexer.h - lexer for CodeOn
// reads source code and gives us tokens one by one
// $ symbol starts a comment in CodeOn
// -----------------------------------------------

#include "token.h"

typedef struct {
    char *src;     // source code string
    int   pos;     // current position
    int   line;    // current line number
} Lexer;

void  lexer_init(Lexer *lx, char *source);
Token lexer_next(Lexer *lx);
void  lexer_print_all(Lexer *lx);   // ← add this line
#endif
