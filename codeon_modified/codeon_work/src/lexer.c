#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "../include/lexer.h"

// -----------------------------------------------
// lexer.c - breaks source code into tokens
// the most important thing here:
//   $ starts a comment, we skip till end of line
// -----------------------------------------------

void lexer_init(Lexer *lx, char *source) {
    lx->src  = source;
    lx->pos  = 0;
    lx->line = 1;
}

// small helper to build a token
static Token make_token(TokenType type, char *val, int line) {
    Token t;
    t.type = type;
    t.line = line;
    strncpy(t.value, val, 255);
    t.value[255] = '\0';
    return t;
}

// check if a word is one of our keywords
static TokenType find_keyword(char *word) {
    if (strcmp(word, "def")       == 0) return TOK_DEF;
    if (strcmp(word, "show")      == 0) return TOK_SHOW;
    if (strcmp(word, "ask")       == 0) return TOK_ASK;
    if (strcmp(word, "when")      == 0) return TOK_WHEN;
    if (strcmp(word, "otherwise") == 0) return TOK_OTHERWISE;
    if (strcmp(word, "loop")      == 0) return TOK_LOOP;
    if (strcmp(word, "from")      == 0) return TOK_FROM;
    if (strcmp(word, "to")        == 0) return TOK_TO;
    if (strcmp(word, "while")     == 0) return TOK_WHILE;
    if (strcmp(word, "task")      == 0) return TOK_TASK;
    if (strcmp(word, "struct")    == 0) return TOK_STRUCT;
    if (strcmp(word, "yes")       == 0) return TOK_YES;
    if (strcmp(word, "no")        == 0) return TOK_NO;
    if (strcmp(word, "stop")      == 0) return TOK_STOP;
    if (strcmp(word, "skip")      == 0) return TOK_SKIP;
    if (strcmp(word, "typeof")    == 0) return TOK_TYPEOF;
    return TOK_IDENT;  // not a keyword, so it's a variable/function name
}

// main lexer function - called once per token
Token lexer_next(Lexer *lx) {
    char *s    = lx->src;
    int   line = lx->line;

    // skip spaces, tabs and carriage returns (\r from Windows CRLF)
    while (s[lx->pos] == ' ' || s[lx->pos] == '\t' || s[lx->pos] == '\r') {
        lx->pos++;
    }

    // $ is our comment character - skip the whole line
    while (s[lx->pos] == '$') {
        while (s[lx->pos] != '\n' && s[lx->pos] != '\0') {
            lx->pos++;
        }
        // skip spaces after comment ends
        while (s[lx->pos] == ' ' || s[lx->pos] == '\t') {
            lx->pos++;
        }
    }

    line = lx->line;

    // end of file
    if (s[lx->pos] == '\0') {
        return make_token(TOK_EOF, "", line);
    }

    // newline - we use this as statement separator
    if (s[lx->pos] == '\n') {
        lx->pos++;
        lx->line++;
        return make_token(TOK_NEWLINE, "newline", line);
    }

    // string like "hello world"
    if (s[lx->pos] == '"') {
        lx->pos++;  // skip opening "
        char buf[512];
        int i = 0;
        while (s[lx->pos] != '"' && s[lx->pos] != '\0' && i < 510) {
            // handle escape sequences
            if (s[lx->pos] == '\\' && s[lx->pos+1] == 'n') {
                buf[i++] = '\n';
                lx->pos += 2;
            } else {
                buf[i++] = s[lx->pos++];
            }
        }
        buf[i] = '\0';
        if (s[lx->pos] == '"') lx->pos++;  // skip closing "
        return make_token(TOK_STRING, buf, line);
    }

    // number like 42 or 3.14
    if (isdigit(s[lx->pos])) {
        char buf[64];
        int i = 0;
        while ((isdigit(s[lx->pos]) || s[lx->pos] == '.') && s[lx->pos] != '\r' && i < 62) {
            buf[i++] = s[lx->pos++];
        }
        buf[i] = '\0';
        return make_token(TOK_NUMBER, buf, line);
    }

    // identifier or keyword
    if (isalpha(s[lx->pos]) || s[lx->pos] == '_') {
        char buf[256];
        int i = 0;
        while ((isalnum(s[lx->pos]) || s[lx->pos] == '_') && s[lx->pos] != '\r' && i < 254) {
            buf[i++] = s[lx->pos++];
        }
        buf[i] = '\0';

        // special case: "give back" is two words = one token
        if (strcmp(buf, "give") == 0) {
            int old_pos  = lx->pos;
            int old_line = lx->line;
            // skip spaces
            while (s[lx->pos] == ' ') lx->pos++;
            // check next word is "back"
            if (strncmp(&s[lx->pos], "back", 4) == 0 &&
                !isalnum(s[lx->pos + 4])) {
                lx->pos += 4;
                return make_token(TOK_GIVEBACK, "give back", line);
            }
            // not "give back" - restore position
            lx->pos  = old_pos;
            lx->line = old_line;
        }

        TokenType kw = find_keyword(buf);
        return make_token(kw, buf, line);
    }

    // operators and symbols
    char c    = s[lx->pos++];
    char next = s[lx->pos];

    if (c == '+') {
        if (next == '+') { lx->pos++; return make_token(TOK_INC, "++", line); }
        return make_token(TOK_PLUS, "+", line);
    }
    if (c == '-') {
        if (next == '-') { lx->pos++; return make_token(TOK_DEC, "--", line); }
        return make_token(TOK_MINUS, "-", line);
    }
    if (c == '*') return make_token(TOK_STAR,     "*",  line);
    if (c == '/') return make_token(TOK_SLASH,    "/",  line);
    if (c == '%') return make_token(TOK_MOD,      "%",  line);
    if (c == '(') return make_token(TOK_LPAREN,   "(",  line);
    if (c == ')') return make_token(TOK_RPAREN,   ")",  line);
    if (c == '{') return make_token(TOK_LBRACE,   "{",  line);
    if (c == '}') return make_token(TOK_RBRACE,   "}",  line);
    if (c == '[') return make_token(TOK_LBRACKET, "[",  line);
    if (c == ']') return make_token(TOK_RBRACKET, "]",  line);
    if (c == ',') return make_token(TOK_COMMA,    ",",  line);
    if (c == ';') return make_token(TOK_SEMICOLON,";",  line);
    if (c == '.') return make_token(TOK_DOT,      ".",  line);

    if (c == '=') {
        if (next == '=') { lx->pos++; return make_token(TOK_EQ,  "==", line); }
        return make_token(TOK_ASSIGN, "=", line);
    }
    if (c == '!') {
        if (next == '=') { lx->pos++; return make_token(TOK_NEQ, "!=", line); }
    }
    if (c == '<') {
        if (next == '=') { lx->pos++; return make_token(TOK_LTE, "<=", line); }
        return make_token(TOK_LT, "<", line);
    }
    if (c == '>') {
        if (next == '=') { lx->pos++; return make_token(TOK_GTE, ">=", line); }
        return make_token(TOK_GT, ">", line);
    }
    if (c == '&') {
        if (next == '&') { lx->pos++; return make_token(TOK_AND, "&&", line); }
        return make_token(TOK_AMPERSAND, "&", line);
    }
    if (c == '|' && next == '|') { lx->pos++; return make_token(TOK_OR,  "||", line); }

    // unknown character
    char unk[2] = { c, '\0' };
    return make_token(TOK_UNKNOWN, unk, line);
}


// print every token in the file — for debugging
void lexer_print_all(Lexer *lx) {
    printf("\n--- Token Stream ---\n");
    int count = 0;
    while (1) {
        Token t = lexer_next(lx);
        if (t.type == TOK_NEWLINE) continue;  // skip newlines for cleaner output
        printf("%-4d  %-14s  '%s'\n", t.line, token_name(t.type), t.value);
        count++;
        if (t.type == TOK_EOF) break;
    }
    printf("--- Total: %d tokens ---\n\n", count);
}