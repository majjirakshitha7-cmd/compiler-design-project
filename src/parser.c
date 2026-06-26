#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/parser.h"

// -----------------------------------------------
// parser.c - builds the AST from token stream
// we use recursive descent parsing
// that means each grammar rule is one function
// -----------------------------------------------

// move to next token
static void advance(Parser *p) {
    p->cur = lexer_next(p->lx);
    // skip newlines between statements
    while (p->cur.type == TOK_NEWLINE)
        p->cur = lexer_next(p->lx);
}

// check if current token matches type
static int check(Parser *p, TokenType t) {
    return p->cur.type == t;
}

// expect a token - if wrong type print error and stop
static Token expect(Parser *p, TokenType t) {
    if (p->cur.type != t) {
        fprintf(stderr, "Error on line %d: expected '%s' but found '%s'\n",
                p->cur.line, token_name(t), p->cur.value);
        exit(1);
    }
    Token tok = p->cur;
    advance(p);
    return tok;
}

// helper to add child node to a block/call
static void add_child(ASTNode *parent, ASTNode *child) {
    parent->children = realloc(parent->children,
                               sizeof(ASTNode*) * (parent->child_count + 1));
    parent->children[parent->child_count++] = child;
}

// forward declarations because functions call each other
static ASTNode *parse_expr(Parser *p);
static ASTNode *parse_stmt(Parser *p);
static ASTNode *parse_block(Parser *p);

// ---- expression parsing ----
// we go from lowest to highest priority
// lowest: comparison  (==, !=, <, > etc)
// medium: add/sub     (+, -)
// high:   mul/div     (*, /, %)
// highest: primary    (numbers, variables, calls)

static ASTNode *parse_primary(Parser *p) {
    int line = p->cur.line;

    // number like 42 or 3.14
    if (check(p, TOK_NUMBER)) {
        ASTNode *n = ast_make(NODE_NUMBER, line);
        n->num = atof(p->cur.value);
        advance(p);
        return n;
    }

    // string like "hello"
    if (check(p, TOK_STRING)) {
        ASTNode *n = ast_make(NODE_STRING, line);
        strncpy(n->str, p->cur.value, 511);
        advance(p);
        return n;
    }

    // yes / no boolean
    if (check(p, TOK_YES)) {
        ASTNode *n = ast_make(NODE_BOOL, line);
        n->bval = 1;
        advance(p);
        return n;
    }
    if (check(p, TOK_NO)) {
        ASTNode *n = ast_make(NODE_BOOL, line);
        n->bval = 0;
        advance(p);
        return n;
    }

    // variable or function call or array access or member access
    if (check(p, TOK_IDENT)) {
        char name[256];
        strncpy(name, p->cur.value, 255);
        advance(p);

        // if next token is ( then it's a function call
        if (check(p, TOK_LPAREN)) {
            advance(p);
            ASTNode *call = ast_make(NODE_CALL, line);
            strncpy(call->str, name, 255);
            // parse arguments
            while (!check(p, TOK_RPAREN) && !check(p, TOK_EOF)) {
                add_child(call, parse_expr(p));
                if (check(p, TOK_COMMA)) advance(p);
            }
            expect(p, TOK_RPAREN);
            return call;
        }

        // if next token is [ then it's an array access
        if (check(p, TOK_LBRACKET)) {
            advance(p);
            ASTNode *n = ast_make(NODE_ARRAY_ACCESS, line);
            strncpy(n->str, name, 255);
            n->left = parse_expr(p);
            expect(p, TOK_RBRACKET);
            return n;
        }

        // if next token is . then it's a member access
        if (check(p, TOK_DOT)) {
            advance(p);
            ASTNode *n = ast_make(NODE_MEMBER_ACCESS, line);
            // left side is the identifier (the object)
            ASTNode *obj = ast_make(NODE_IDENT, line);
            strncpy(obj->str, name, 255);
            n->left = obj;
            // right side is the member name
            Token member = expect(p, TOK_IDENT);
            ASTNode *m = ast_make(NODE_IDENT, line);
            strncpy(m->str, member.value, 255);
            n->right = m;
            return n;
        }

        // just a variable name
        ASTNode *n = ast_make(NODE_IDENT, line);
        strncpy(n->str, name, 255);
        return n;
    }

    // dereference *p
    if (check(p, TOK_STAR)) {
        advance(p);
        ASTNode *n = ast_make(NODE_DEREF, line);
        n->left = parse_primary(p);
        return n;
    }

    // address of &x
    if (check(p, TOK_AMPERSAND)) {
        advance(p);
        Token name = expect(p, TOK_IDENT);
        ASTNode *n = ast_make(NODE_ADDR_OF, line);
        strncpy(n->str, name.value, 255);
        return n;
    }

    // negative number like -5
    if (check(p, TOK_MINUS)) {
        advance(p);
        ASTNode *n  = ast_make(NODE_UNARY, line);
        strncpy(n->op, "-", 3);
        n->left = parse_primary(p);
        return n;
    }

    // typeof(x)  - returns "number", "string", or "boolean"
    if (check(p, TOK_TYPEOF)) {
        advance(p);
        expect(p, TOK_LPAREN);
        ASTNode *n = ast_make(NODE_TYPEOF, line);
        Token var = expect(p, TOK_IDENT);
        strncpy(n->str, var.value, 255);
        expect(p, TOK_RPAREN);
        return n;
    }

    // grouped expression like (a + b)
    if (check(p, TOK_LPAREN)) {
        advance(p);
        ASTNode *n = parse_expr(p);
        expect(p, TOK_RPAREN);
        return n;
    }

    fprintf(stderr, "Error line %d: unexpected token '%s'\n",
            p->cur.line, p->cur.value);
    exit(1);
}

// multiplication, division, modulo  (* / %)
static ASTNode *parse_muldiv(Parser *p) {
    ASTNode *left = parse_primary(p);
    while (check(p, TOK_STAR) || check(p, TOK_SLASH) || check(p, TOK_MOD)) {
        int line = p->cur.line;
        char op[4];
        strncpy(op, p->cur.value, 3);
        advance(p);
        ASTNode *node = ast_make(NODE_BINOP, line);
        strncpy(node->op, op, 3);
        node->left  = left;
        node->right = parse_primary(p);
        left = node;
    }
    return left;
}

// addition and subtraction  (+ -)
static ASTNode *parse_addsub(Parser *p) {
    ASTNode *left = parse_muldiv(p);
    while (check(p, TOK_PLUS) || check(p, TOK_MINUS)) {
        int line = p->cur.line;
        char op[4];
        strncpy(op, p->cur.value, 3);
        advance(p);
        ASTNode *node = ast_make(NODE_BINOP, line);
        strncpy(node->op, op, 3);
        node->left  = left;
        node->right = parse_muldiv(p);
        left = node;
    }
    return left;
}

// comparison operators  (== != < > <= >=)
static ASTNode *parse_expr(Parser *p) {
    ASTNode *left = parse_addsub(p);
    while (check(p, TOK_EQ)  || check(p, TOK_NEQ) ||
           check(p, TOK_LT)  || check(p, TOK_GT)  ||
           check(p, TOK_LTE) || check(p, TOK_GTE) ||
           check(p, TOK_AND) || check(p, TOK_OR)) {
        int line = p->cur.line;
        char op[4];
        strncpy(op, p->cur.value, 3);
        advance(p);
        ASTNode *node = ast_make(NODE_BINOP, line);
        strncpy(node->op, op, 3);
        node->left  = left;
        node->right = parse_addsub(p);
        left = node;
    }
    return left;
}

// parse a block of statements between { }
static ASTNode *parse_block(Parser *p) {
    int line = p->cur.line;
    expect(p, TOK_LBRACE);
    ASTNode *block = ast_make(NODE_BLOCK, line);
    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
        ASTNode *s = parse_stmt(p);
        if (s) add_child(block, s);
    }
    expect(p, TOK_RBRACE);
    return block;
}

// ---- statement parsing ----
// each statement type has its own section

static ASTNode *parse_stmt(Parser *p) {
    int line = p->cur.line;

    // def x = expr  (variable declaration)
    // or def arr[10] (array declaration)
    if (check(p, TOK_DEF)) {
        advance(p);
        Token name = expect(p, TOK_IDENT);
        
        // array declaration: def arr[10]
        if (check(p, TOK_LBRACKET)) {
            advance(p);
            Token size = expect(p, TOK_NUMBER);
            expect(p, TOK_RBRACKET);
            ASTNode *n = ast_make(NODE_ARRAY_DECL, line);
            strncpy(n->str, name.value, 255);
            n->num = atof(size.value);
            return n;
        }

        expect(p, TOK_ASSIGN);
        ASTNode *n = ast_make(NODE_ASSIGN, line);
        strncpy(n->str, name.value, 255);
        n->left = parse_expr(p);
        return n;
    }

    // struct S { member1, member2 }
    if (check(p, TOK_STRUCT)) {
        advance(p);
        Token name = expect(p, TOK_IDENT);
        expect(p, TOK_LBRACE);
        ASTNode *n = ast_make(NODE_STRUCT_DECL, line);
        strncpy(n->str, name.value, 255);
        while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
            Token member = expect(p, TOK_IDENT);
            ASTNode *m = ast_make(NODE_IDENT, line);
            strncpy(m->str, member.value, 255);
            add_child(n, m);
            if (check(p, TOK_COMMA)) advance(p);
        }
        expect(p, TOK_RBRACE);
        return n;
    }

    // show expr  (print)
    if (check(p, TOK_SHOW)) {
        advance(p);
        ASTNode *n = ast_make(NODE_SHOW, line);
        n->left = parse_expr(p);
        return n;
    }

    // identifier-based statement (assignment, call, etc)
    if (check(p, TOK_IDENT)) {
        // we need to peek ahead to see if it's x = ... or arr[i] = ...
        // but recursive descent makes this hard without backtrack
        // let's simplify: parse_expr, and if it's followed by =, it's a reassignment
        ASTNode *lhs = parse_expr(p);
        if (check(p, TOK_ASSIGN)) {
            advance(p);
            ASTNode *n = ast_make(NODE_REASSIGN, line);
            // for simple x = expr, store x in str
            if (lhs->type == NODE_IDENT) strncpy(n->str, lhs->str, 255);
            // for arr[i] = expr, store arr name in str and index in left
            if (lhs->type == NODE_ARRAY_ACCESS) {
                strncpy(n->str, lhs->str, 255);
                n->left = lhs->left; // index
            }
            // for *p = expr, store p name in str and set a flag or type
            if (lhs->type == NODE_DEREF) {
                strncpy(n->str, lhs->left->str, 255); // p name
                n->type = NODE_DEREF; // change type to signal deref assignment
            }
            // store the expression on the right
            n->right = parse_expr(p);
            return n;
        }
        return lhs; // just an expression (like a function call)
    }

    // ask x  (read input)
    if (check(p, TOK_ASK)) {
        advance(p);
        Token name = expect(p, TOK_IDENT);
        ASTNode *n = ast_make(NODE_ASK, line);
        strncpy(n->str, name.value, 255);
        return n;
    }

    // when (cond) { } otherwise { }
    if (check(p, TOK_WHEN)) {
        advance(p);
        expect(p, TOK_LPAREN);
        ASTNode *n = ast_make(NODE_WHEN, line);
        n->cond = parse_expr(p);
        expect(p, TOK_RPAREN);
        n->body = parse_block(p);
        if (check(p, TOK_OTHERWISE)) {
            advance(p);
            n->elsebody = parse_block(p);
        }
        return n;
    }

    // loop i from 1 to 10 { }
    if (check(p, TOK_LOOP)) {
        advance(p);
        Token var = expect(p, TOK_IDENT);
        expect(p, TOK_FROM);
        ASTNode *n = ast_make(NODE_LOOP, line);
        strncpy(n->loop_var, var.value, 255);
        n->left  = parse_expr(p);   // start value
        expect(p, TOK_TO);
        n->right = parse_expr(p);   // end value
        n->body  = parse_block(p);
        return n;
    }

    // while (cond) { }
    if (check(p, TOK_WHILE)) {
        advance(p);
        expect(p, TOK_LPAREN);
        ASTNode *n = ast_make(NODE_WHILE, line);
        n->cond = parse_expr(p);
        expect(p, TOK_RPAREN);
        n->body = parse_block(p);
        return n;
    }

    // task name(params) { }  (function)
    if (check(p, TOK_TASK)) {
        advance(p);
        Token name = expect(p, TOK_IDENT);
        expect(p, TOK_LPAREN);
        ASTNode *n = ast_make(NODE_TASK, line);
        strncpy(n->str, name.value, 255);
        // collect parameter names
        while (!check(p, TOK_RPAREN) && !check(p, TOK_EOF)) {
            Token param = expect(p, TOK_IDENT);
            strncpy(n->params[n->param_count++], param.value, 255);
            if (check(p, TOK_COMMA)) advance(p);
        }
        expect(p, TOK_RPAREN);
        n->body = parse_block(p);
        return n;
    }

    // give back expr  (return)
    if (check(p, TOK_GIVEBACK)) {
        advance(p);
        ASTNode *n = ast_make(NODE_GIVEBACK, line);
        n->left = parse_expr(p);
        return n;
    }

    // stop (break)
    if (check(p, TOK_STOP)) {
        advance(p);
        return ast_make(NODE_STOP, line);
    }

    // skip (continue)
    if (check(p, TOK_SKIP)) {
        advance(p);
        return ast_make(NODE_SKIP, line);
    }

    // variable reassignment  x = expr
    // also handles x++ and x--
    if (check(p, TOK_IDENT)) {
        char name[256];
        strncpy(name, p->cur.value, 255);
        advance(p);

        // i++  -->  i = i + 1
        if (check(p, TOK_INC)) {
            advance(p);
            ASTNode *n = ast_make(NODE_REASSIGN, line);
            strncpy(n->str, name, 255);
            // build: name + 1
            ASTNode *add = ast_make(NODE_BINOP, line);
            strncpy(add->op, "+", 3);
            ASTNode *id = ast_make(NODE_IDENT, line);
            strncpy(id->str, name, 255);
            ASTNode *one = ast_make(NODE_NUMBER, line);
            one->num = 1;
            add->left  = id;
            add->right = one;
            n->right = add;  // value goes in right
            return n;
        }

        // i--  -->  i = i - 1
        if (check(p, TOK_DEC)) {
            advance(p);
            ASTNode *n = ast_make(NODE_REASSIGN, line);
            strncpy(n->str, name, 255);
            // build: name - 1
            ASTNode *sub = ast_make(NODE_BINOP, line);
            strncpy(sub->op, "-", 3);
            ASTNode *id = ast_make(NODE_IDENT, line);
            strncpy(id->str, name, 255);
            ASTNode *one = ast_make(NODE_NUMBER, line);
            one->num = 1;
            sub->left  = id;
            sub->right = one;
            n->right = sub;  // value goes in right
            return n;
        }

        if (check(p, TOK_ASSIGN)) {
            advance(p);
            ASTNode *n = ast_make(NODE_REASSIGN, line);
            strncpy(n->str, name, 255);
            n->right = parse_expr(p);  // value goes in right
            return n;
        }
        // function call as a statement
        if (check(p, TOK_LPAREN)) {
            advance(p);
            ASTNode *call = ast_make(NODE_CALL, line);
            strncpy(call->str, name, 255);
            while (!check(p, TOK_RPAREN) && !check(p, TOK_EOF)) {
                add_child(call, parse_expr(p));
                if (check(p, TOK_COMMA)) advance(p);
            }
            expect(p, TOK_RPAREN);
            return call;
        }
    }

    // unknown - skip with warning
    if (!check(p, TOK_EOF) && !check(p, TOK_RBRACE)) {
        fprintf(stderr, "Warning line %d: skipping unknown token '%s'\n",
                line, p->cur.value);
        advance(p);
    }
    return NULL;
}

// setup parser and get first token
void parser_init(Parser *p, Lexer *lx) {
    p->lx  = lx;
    p->cur = lexer_next(lx);
    while (p->cur.type == TOK_NEWLINE)
        p->cur = lexer_next(lx);
}

// parse the whole program - returns root node
ASTNode *parser_run(Parser *p) {
    ASTNode *program = ast_make(NODE_BLOCK, 1);
    while (!check(p, TOK_EOF)) {
        ASTNode *s = parse_stmt(p);
        if (s) add_child(program, s);
    }
    return program;
}
