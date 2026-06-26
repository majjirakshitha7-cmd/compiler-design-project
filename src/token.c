#include "../include/token.h"

// -----------------------------------------------
// token.c - helper to get token type as string
// useful for printing error messages
// -----------------------------------------------

const char *token_name(TokenType t) {
    switch (t) {
        case TOK_NUMBER:    return "NUMBER";
        case TOK_STRING:    return "STRING";
        case TOK_IDENT:     return "IDENT";
        case TOK_DEF:       return "def";
        case TOK_SHOW:      return "show";
        case TOK_ASK:       return "ask";
        case TOK_WHEN:      return "when";
        case TOK_OTHERWISE: return "otherwise";
        case TOK_LOOP:      return "loop";
        case TOK_FROM:      return "from";
        case TOK_TO:        return "to";
        case TOK_WHILE:     return "while";
        case TOK_TASK:      return "task";
        case TOK_STRUCT:    return "struct";
        case TOK_GIVEBACK:  return "give back";
        case TOK_STOP:      return "stop";
        case TOK_SKIP:      return "skip";
        case TOK_YES:       return "yes";
        case TOK_NO:        return "no";
        case TOK_TYPEOF:    return "typeof";
        case TOK_PLUS:      return "+";
        case TOK_MINUS:     return "-";
        case TOK_STAR:      return "*";
        case TOK_SLASH:     return "/";
        case TOK_MOD:       return "%";
        case TOK_AMPERSAND: return "&";
        case TOK_EQ:        return "==";
        case TOK_NEQ:       return "!=";
        case TOK_LT:        return "<";
        case TOK_GT:        return ">";
        case TOK_LTE:       return "<=";
        case TOK_GTE:       return ">=";
        case TOK_ASSIGN:    return "=";
        case TOK_AND:       return "&&";
        case TOK_OR:        return "||";
        case TOK_LPAREN:    return "(";
        case TOK_RPAREN:    return ")";
        case TOK_LBRACE:    return "{";
        case TOK_RBRACE:    return "}";
        case TOK_LBRACKET:  return "[";
        case TOK_RBRACKET:  return "]";
        case TOK_COMMA:     return ",";
        case TOK_SEMICOLON: return ";";
        case TOK_DOT:       return ".";
        case TOK_NEWLINE:   return "NEWLINE";
        case TOK_EOF:       return "EOF";
        default:            return "UNKNOWN";
    }
}
