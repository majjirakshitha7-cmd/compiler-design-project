#ifndef TOKEN_H  //if not defined yet
#define TOKEN_H

// -----------------------------------------------
// token.h - all token types for CodeOn language
// CodeOn uses $ symbol for comments (our idea)
// -----------------------------------------------

typedef enum {

    // basic value types
    TOK_NUMBER,
    TOK_STRING,
    TOK_IDENT,

    // our keywords
    TOK_DEF,         // def x = 5
    TOK_SHOW,        // show x  (print)
    TOK_ASK,         // ask x   (input)
    TOK_WHEN,        // when    (if)
    TOK_OTHERWISE,   // otherwise (else)
    TOK_LOOP,        // loop i from 1 to 10
    TOK_FROM,        // from
    TOK_TO,          // to
    TOK_WHILE,       // while loop
    TOK_TASK,        // task = function
    TOK_STRUCT,      // struct
    TOK_GIVEBACK,    // give back = return
    TOK_STOP,        // stop = break
    TOK_SKIP,        // skip = continue
    TOK_YES,         // yes = true
    TOK_NO,          // no = false
    TOK_TYPEOF,      // typeof(x) = type of variable

    // math operators
    TOK_PLUS,
    TOK_MINUS,
    TOK_STAR,
    TOK_SLASH,
    TOK_MOD,
    TOK_AMPERSAND,  // &

    // comparison operators
    TOK_EQ,      // ==
    TOK_NEQ,     // !=
    TOK_LT,      // <
    TOK_GT,      // >
    TOK_LTE,     // <=
    TOK_GTE,     // >=
    TOK_ASSIGN,  // =

    // logical
    TOK_AND,     // &&
    TOK_OR,      // ||

    // brackets and punctuation
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_LBRACKET,   // [
    TOK_RBRACKET,   // ]
    TOK_COMMA,
    TOK_SEMICOLON,
    TOK_DOT,        // .
    TOK_INC,        // ++
    TOK_DEC,        // --

    // special
    TOK_NEWLINE,
    TOK_EOF,
    TOK_UNKNOWN

} TokenType;

// a single token has a type, value string, and line number
typedef struct {
    TokenType type;
    char      value[256];
    int       line;
} Token;

// helper to get name of token as string (for debugging)
const char *token_name(TokenType t);

#endif
