#ifndef AST_H
#define AST_H

// -----------------------------------------------
// ast.h - Abstract Syntax Tree for CodeOn
// after parsing we build a tree of nodes
// each node represents one part of the program
// -----------------------------------------------

// all the different types of nodes in our tree
typedef enum {
    NODE_NUMBER,
    NODE_STRING,
    NODE_BOOL,
    NODE_IDENT,       // variable name
    NODE_BINOP,       // a + b, a == b, etc
    NODE_UNARY,       // -x or !x
    NODE_ASSIGN,      // def x = expr
    NODE_REASSIGN,    // x = expr
    NODE_SHOW,        // show expr
    NODE_ASK,         // ask x
    NODE_WHEN,        // when / otherwise
    NODE_LOOP,        // loop i from x to y
    NODE_WHILE,       // while (cond)
    NODE_TASK,        // task definition
    NODE_CALL,        // function call
    NODE_GIVEBACK,    // give back
    NODE_STOP,        // stop (break)
    NODE_SKIP,        // skip (continue)
    NODE_BLOCK,       // { list of statements }
    NODE_ARRAY_ACCESS, // arr[i]
    NODE_ARRAY_DECL,   // def arr[10]
    NODE_DEREF,        // *p
    NODE_ADDR_OF,      // &x
    NODE_MEMBER_ACCESS, // s.member
    NODE_STRUCT_DECL,  // struct S { ... }
    NODE_TYPEOF        // typeof(x) - returns type as string
} NodeType;

// forward declare so we can use ASTNode inside ASTNode
typedef struct ASTNode ASTNode;

struct ASTNode {
    NodeType type;
    int      line;

    // number value
    double num;

    // string value (also used for ident names)
    char str[512];

    // boolean
    int bval;

    // operator string like "+", "==", etc
    char op[4];

    // child nodes - most nodes have left/right or a list
    ASTNode *left;
    ASTNode *right;
    ASTNode *cond;       // condition for when/while
    ASTNode *body;       // body block
    ASTNode *elsebody;   // otherwise block

    // for blocks and function calls - list of children
    ASTNode **children;
    int       child_count;

    // for task/loop - parameter names
    char params[8][256];
    int  param_count;

    // loop variable name
    char loop_var[256];
};

ASTNode *ast_make(NodeType type, int line);
void     ast_free(ASTNode *node);
void     ast_print(ASTNode *node, int depth);

#endif
