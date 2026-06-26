#include <stdio.h>
#include <string.h>
#include "../include/semantic.h"

// -----------------------------------------------
// semantic.c - checks the AST for logical errors
// things the parser cant catch:
//   - using a variable before declaring it
//   - using stop/skip outside a loop
//   - using give back outside a task
// -----------------------------------------------

void semantic_init(SemanticChecker *sc) {
    sc->count        = 0;
    sc->struct_count = 0;
    sc->in_loop      = 0;
    sc->in_task      = 0;
    sc->errors       = 0;
}

// check if variable is already declared
static int var_exists(SemanticChecker *sc, char *name) {
    for (int i = 0; i < sc->count; i++) {
        if (strcmp(sc->symbols[i].name, name) == 0) return 1;
    }
    return 0;
}

// add variable to our list
static void var_add(SemanticChecker *sc, char *name, VarType type, int size, char *struct_name) {
    if (sc->count < 256) {
        strncpy(sc->symbols[sc->count].name, name, 255);
        sc->symbols[sc->count].type = type;
        sc->symbols[sc->count].size = size;
        if (struct_name) strncpy(sc->symbols[sc->count].struct_name, struct_name, 255);
        sc->count++;
    }
}

// walk the AST and check each node
int semantic_check(SemanticChecker *sc, ASTNode *node) {
    if (node == NULL) return 1;

    switch (node->type) {

        // def x = expr  -- declare the variable
        case NODE_ASSIGN:
            semantic_check(sc, node->left);
            var_add(sc, node->str, VAR_SCALAR, 0, NULL);
            break;

        // def arr[10]
        case NODE_ARRAY_DECL:
            var_add(sc, node->str, VAR_ARRAY, (int)node->num, NULL);
            break;

        // struct definition
        case NODE_STRUCT_DECL:
            if (sc->struct_count < 32) {
                StructDef *sd = &sc->structs[sc->struct_count++];
                strncpy(sd->name, node->str, 255);
                sd->count = 0;
                // members are in children
                for (int i = 0; i < node->child_count; i++) {
                    ASTNode *m = node->children[i];
                    strncpy(sd->members[sd->count].name, m->str, 255);
                    sd->members[sd->count].type = VAR_SCALAR; // simple for now
                    sd->count++;
                }
            }
            break;

        // arr[i]
        case NODE_ARRAY_ACCESS:
            if (!var_exists(sc, node->str)) {
                fprintf(stderr, "Error line %d: array '%s' not declared\n", node->line, node->str);
                sc->errors++;
            }
            semantic_check(sc, node->left); // check index
            break;

        // s.member
        case NODE_MEMBER_ACCESS:
            semantic_check(sc, node->left); // check the struct object
            break;

        // *p
        case NODE_DEREF:
            semantic_check(sc, node->left);
            break;

        // &x
        case NODE_ADDR_OF:
            if (!var_exists(sc, node->str)) {
                fprintf(stderr, "Error line %d: cannot take address of undeclared '%s'\n", node->line, node->str);
                sc->errors++;
            }
            break;

        // x = expr  -- variable must already exist
        case NODE_REASSIGN:
            if (!var_exists(sc, node->str)) {
                fprintf(stderr, "Error line %d: variable '%s' not declared. Use 'def' first.\n",
                        node->line, node->str);
                sc->errors++;
            }
            semantic_check(sc, node->right ? node->right : node->left);
            break;

        // using a variable - must be declared
        case NODE_IDENT:
            if (!var_exists(sc, node->str)) {
                fprintf(stderr, "Error line %d: variable '%s' not declared\n",
                        node->line, node->str);
                sc->errors++;
            }
            break;

        // ask x  -- variable must be declared first
        case NODE_ASK:
            if (!var_exists(sc, node->str)) {
                fprintf(stderr, "Error line %d: 'ask %s' - variable not declared. Use 'def %s = 0' first.\n",
                        node->line, node->str, node->str);
                sc->errors++;
            }
            break;

        // show - check the expression inside
        case NODE_SHOW:
            semantic_check(sc, node->left);
            break;

        // typeof(x) - check that variable x is declared
        case NODE_TYPEOF:
            if (!var_exists(sc, node->str)) {
                fprintf(stderr, "Error line %d: variable '%s' not declared\n", node->line, node->str);
                sc->errors++;
            }
            break;

        // when / otherwise
        case NODE_WHEN:
            semantic_check(sc, node->cond);
            semantic_check(sc, node->body);
            if (node->elsebody)
                semantic_check(sc, node->elsebody);
            break;

        // loop - loop variable is auto declared
        case NODE_LOOP:
            var_add(sc, node->loop_var, VAR_SCALAR, 0, NULL);
            semantic_check(sc, node->left);
            semantic_check(sc, node->right);
            sc->in_loop++;
            semantic_check(sc, node->body);
            sc->in_loop--;
            break;

        // while loop
        case NODE_WHILE:
            semantic_check(sc, node->cond);
            sc->in_loop++;
            semantic_check(sc, node->body);
            sc->in_loop--;
            break;

        // task -- parameters are declared inside task scope
        case NODE_TASK:
            sc->in_task++;
            // save variable count so we can restore after task
            int saved = sc->count;
            // add parameters to variable list
            for (int i = 0; i < node->param_count; i++) {
                var_add(sc, node->params[i], VAR_SCALAR, 0, NULL);
            }
            semantic_check(sc, node->body);
            sc->count = saved;  // restore scope
            sc->in_task--;
            break;

        // give back -- must be inside a task
        case NODE_GIVEBACK:
            if (!sc->in_task) {
                fprintf(stderr, "Error line %d: 'give back' used outside a task\n",
                        node->line);
                sc->errors++;
            }
            semantic_check(sc, node->left);
            break;

        // stop -- must be inside a loop
        case NODE_STOP:
            if (!sc->in_loop) {
                fprintf(stderr, "Error line %d: 'stop' used outside a loop\n",
                        node->line);
                sc->errors++;
            }
            break;

        // skip -- must be inside a loop
        case NODE_SKIP:
            if (!sc->in_loop) {
                fprintf(stderr, "Error line %d: 'skip' used outside a loop\n",
                        node->line);
                sc->errors++;
            }
            break;

        // binary operation -- check both sides
        case NODE_BINOP:
            semantic_check(sc, node->left);
            semantic_check(sc, node->right);
            break;

        // block of statements -- check each one
        case NODE_BLOCK:
            for (int i = 0; i < node->child_count; i++)
                semantic_check(sc, node->children[i]);
            break;

        // function call -- check arguments
        case NODE_CALL:
            for (int i = 0; i < node->child_count; i++)
                semantic_check(sc, node->children[i]);
            break;

        default:
            break;
    }

    return sc->errors == 0;
}
