#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/ast.h"

// -----------------------------------------------
// ast.c - creating and printing AST nodes
// AST = Abstract Syntax Tree
// it is a tree structure representing the program
// -----------------------------------------------

// create a new empty node
ASTNode *ast_make(NodeType type, int line) {
    ASTNode *node = (ASTNode *)calloc(1, sizeof(ASTNode));
    if (node == NULL) {
        printf("Error: out of memory\n");
        exit(1);
    }
    node->type = type;
    node->line = line;
    return node;
}

// print spaces for indentation
static void print_spaces(int depth) {
    for (int i = 0; i < depth * 2; i++) printf(" ");
}

// print the AST - useful for debugging and showing professor
void ast_print(ASTNode *node, int depth) {
    if (node == NULL) return;

    print_spaces(depth);

    switch (node->type) {
        case NODE_NUMBER:
            printf("[NUMBER: %g]\n", node->num);
            break;
        case NODE_STRING:
            printf("[STRING: \"%s\"]\n", node->str);
            break;
        case NODE_BOOL:
            printf("[BOOL: %s]\n", node->bval ? "yes" : "no");
            break;
        case NODE_IDENT:
            printf("[IDENT: %s]\n", node->str);
            break;
        case NODE_BINOP:
            printf("[BINOP: %s]\n", node->op);
            ast_print(node->left,  depth + 1);
            ast_print(node->right, depth + 1);
            break;
        case NODE_ASSIGN:
            printf("[DEF: %s]\n", node->str);
            ast_print(node->left, depth + 1);
            break;
        case NODE_REASSIGN:
            printf("[ASSIGN: %s]\n", node->str);
            ast_print(node->left, depth + 1);
            break;
        case NODE_SHOW:
            printf("[SHOW]\n");
            ast_print(node->left, depth + 1);
            break;
        case NODE_TYPEOF:
            printf("[TYPEOF: %s]\n", node->str);
            break;
        case NODE_ASK:
            printf("[ASK: %s]\n", node->str);
            break;
        case NODE_WHEN:
            printf("[WHEN]\n");
            print_spaces(depth + 1); printf("condition:\n");
            ast_print(node->cond,     depth + 2);
            print_spaces(depth + 1); printf("then:\n");
            ast_print(node->body,     depth + 2);
            if (node->elsebody) {
                print_spaces(depth + 1); printf("otherwise:\n");
                ast_print(node->elsebody, depth + 2);
            }
            break;
        case NODE_LOOP:
            printf("[LOOP: %s]\n", node->loop_var);
            ast_print(node->left,  depth + 1);
            ast_print(node->right, depth + 1);
            ast_print(node->body,  depth + 1);
            break;
        case NODE_WHILE:
            printf("[WHILE]\n");
            ast_print(node->cond, depth + 1);
            ast_print(node->body, depth + 1);
            break;
        case NODE_TASK:
            printf("[TASK: %s, params=%d]\n", node->str, node->param_count);
            ast_print(node->body, depth + 1);
            break;
        case NODE_CALL:
            printf("[CALL: %s, args=%d]\n", node->str, node->child_count);
            for (int i = 0; i < node->child_count; i++)
                ast_print(node->children[i], depth + 1);
            break;
        case NODE_GIVEBACK:
            printf("[GIVE BACK]\n");
            ast_print(node->left, depth + 1);
            break;
        case NODE_STOP:
            printf("[STOP]\n");
            break;
        case NODE_SKIP:
            printf("[SKIP]\n");
            break;
        case NODE_BLOCK:
            printf("[BLOCK: %d statements]\n", node->child_count);
            for (int i = 0; i < node->child_count; i++)
                ast_print(node->children[i], depth + 1);
            break;
        default:
            printf("[UNKNOWN NODE]\n");
    }
}

// free all memory used by the AST
void ast_free(ASTNode *node) {
    if (node == NULL) return;
    ast_free(node->left);
    ast_free(node->right);
    ast_free(node->cond);
    ast_free(node->body);
    ast_free(node->elsebody);
    if (node->children) {
        for (int i = 0; i < node->child_count; i++)
            ast_free(node->children[i]);
        free(node->children);
    }
    free(node);
}
