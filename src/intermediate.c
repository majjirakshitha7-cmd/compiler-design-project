#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/intermediate.h"
#include "../include/ast.h"

// -----------------------------------------------
// intermediate.c - generates 3-address code (TAC)
// Phase 4 of the CodeOn compiler
//
// We walk the AST and produce a flat list of
// simple instructions. Each instruction does
// at most one operation.
//
// This makes optimization and code generation
// much easier because each step is simple.
// -----------------------------------------------

void tac_init(TACList *tl) {
    tl->head        = NULL;
    tl->tail        = NULL;
    tl->tmp_count   = 0;
    tl->label_count = 0;
}

// create a new temp variable name like t0, t1, t2
static void new_temp(TACList *tl, char *out) {
    sprintf(out, "t%d", tl->tmp_count++);
}

// create a new label name like L0, L1, L2
static void new_label(TACList *tl, char *out) {
    sprintf(out, "L%d", tl->label_count++);
}

// add one instruction to the end of the list
static TACInstr *emit(TACList *tl, TACType type,
                      char *result, char *arg1, char *arg2) {
    TACInstr *instr = (TACInstr *)calloc(1, sizeof(TACInstr));
    instr->type = type;
    if (result) strncpy(instr->result, result, 63);
    if (arg1)   strncpy(instr->arg1,   arg1,   63);
    if (arg2)   strncpy(instr->arg2,   arg2,   63);
    instr->next = NULL;

    if (tl->tail == NULL) {
        tl->head = tl->tail = instr;
    } else {
        tl->tail->next = instr;
        tl->tail = instr;
    }
    return instr;
}

// forward declaration
static void gen_expr_tac(TACList *tl, ASTNode *node, char *result_out);
static void gen_stmt_tac(TACList *tl, ASTNode *node);

// generate TAC for an expression
// result_out gets the name of the variable holding the result
static void gen_expr_tac(TACList *tl, ASTNode *node, char *result_out) {
    if (node == NULL) return;

    char tmp[64];

    switch (node->type) {

        case NODE_NUMBER:
            // constant number - just store the value string
            sprintf(result_out, "%g", node->num);
            break;

        case NODE_STRING:
            sprintf(result_out, "\"%s\"", node->str);
            break;

        case NODE_BOOL:
            sprintf(result_out, "%d", node->bval);
            break;

        case NODE_IDENT:
            // variable - result is just the variable name
            strncpy(result_out, node->str, 63);
            break;

        case NODE_ARRAY_ACCESS: {
            char index[64];
            gen_expr_tac(tl, node->left, index);
            new_temp(tl, tmp);
            strncpy(result_out, tmp, 63);
            emit(tl, TAC_LOAD_INDEXED, tmp, node->str, index);
            break;
        }

        case NODE_DEREF: {
            char ptr[64];
            gen_expr_tac(tl, node->left, ptr);
            new_temp(tl, tmp);
            strncpy(result_out, tmp, 63);
            emit(tl, TAC_LOAD_PTR, tmp, ptr, NULL);
            break;
        }

        case NODE_ADDR_OF: {
            new_temp(tl, tmp);
            strncpy(result_out, tmp, 63);
            emit(tl, TAC_GET_ADDR, tmp, node->str, NULL);
            break;
        }

        case NODE_MEMBER_ACCESS: {
            char obj[64];
            gen_expr_tac(tl, node->left, obj);
            new_temp(tl, tmp);
            strncpy(result_out, tmp, 63);
            // node->right->str is the member name
            emit(tl, TAC_MEMBER_PTR, tmp, obj, node->right->str);
            break;
        }

        case NODE_BINOP: {
            // compute left and right into temps, then combine
            char left[64], right[64];
            gen_expr_tac(tl, node->left,  left);
            gen_expr_tac(tl, node->right, right);

            new_temp(tl, tmp);
            strncpy(result_out, tmp, 63);

            // pick the right TAC type based on operator
            TACType t = TAC_ADD;
            if      (strcmp(node->op, "+")  == 0) t = TAC_ADD;
            else if (strcmp(node->op, "-")  == 0) t = TAC_SUB;
            else if (strcmp(node->op, "*")  == 0) t = TAC_MUL;
            else if (strcmp(node->op, "/")  == 0) t = TAC_DIV;
            else if (strcmp(node->op, "%")  == 0) t = TAC_MOD;
            else if (strcmp(node->op, "<")  == 0) t = TAC_LT;
            else if (strcmp(node->op, ">")  == 0) t = TAC_GT;
            else if (strcmp(node->op, "==") == 0) t = TAC_EQ;
            else if (strcmp(node->op, "!=") == 0) t = TAC_NEQ;
            else if (strcmp(node->op, "<=") == 0) t = TAC_LTE;
            else if (strcmp(node->op, ">=") == 0) t = TAC_GTE;
            else if (strcmp(node->op, "&&") == 0) t = TAC_AND;
            else if (strcmp(node->op, "||") == 0) t = TAC_OR;

            emit(tl, t, tmp, left, right);
            break;
        }

        case NODE_UNARY: {
            char operand[64];
            gen_expr_tac(tl, node->left, operand);
            new_temp(tl, tmp);
            strncpy(result_out, tmp, 63);
            emit(tl, TAC_NEG, tmp, operand, NULL);
            break;
        }

        case NODE_CALL: {
            // push each argument with PARAM instruction
            for (int i = 0; i < node->child_count; i++) {
                char arg[64];
                gen_expr_tac(tl, node->children[i], arg);
                emit(tl, TAC_PARAM, NULL, arg, NULL);
            }
            // call the function
            new_temp(tl, tmp);
            strncpy(result_out, tmp, 63);
            char nargs[8];
            sprintf(nargs, "%d", node->child_count);
            emit(tl, TAC_CALL, tmp, node->str, nargs);
            break;
        }

        case NODE_TYPEOF:
            // typeof is resolved at compile time in codegen;
            // for TAC we just emit a placeholder string literal
            snprintf(result_out, 63, "typeof(%s)", node->str);
            break;

        default:
            strcpy(result_out, "?");
            break;
    }
}

// generate TAC for a statement
static void gen_stmt_tac(TACList *tl, ASTNode *node) {
    if (node == NULL) return;

    char tmp[64];

    switch (node->type) {

        // def x = expr  or  x = expr
        case NODE_ASSIGN:
        case NODE_REASSIGN: {
            ASTNode *val_node = (node->type == NODE_REASSIGN)
                                ? (node->right ? node->right : node->left)
                                : node->left;
            char val[64];
            gen_expr_tac(tl, val_node, val);

            if (node->left && node->type == NODE_REASSIGN) {
                // it's an array assignment: arr[i] = expr
                char index[64];
                gen_expr_tac(tl, node->left, index);
                emit(tl, TAC_STORE_INDEXED, node->str, index, val);
            } else {
                emit(tl, TAC_ASSIGN, node->str, val, NULL);
            }
            break;
        }

        case NODE_ARRAY_DECL: {
            char size[64];
            sprintf(size, "%g", node->num);
            emit(tl, TAC_ASSIGN, node->str, "ARRAY_DECL", size);
            break;
        }

        case NODE_STRUCT_DECL: {
            emit(tl, TAC_ASSIGN, node->str, "STRUCT_DECL", NULL);
            break;
        }

        // show expr
        case NODE_SHOW: {
            char val[64];
            gen_expr_tac(tl, node->left, val);
            emit(tl, TAC_PRINT, NULL, val, NULL);
            break;
        }

        // ask x
        case NODE_ASK:
            emit(tl, TAC_READ, NULL, node->str, NULL);
            break;

        // when (cond) { then } otherwise { else }
        case NODE_WHEN: {
            char cond[64];
            gen_expr_tac(tl, node->cond, cond);

            char else_label[64], end_label[64];
            new_label(tl, else_label);
            new_label(tl, end_label);

            // if condition is false jump to else
            emit(tl, TAC_IF_FALSE, NULL, cond, else_label);

            // then block
            for (int i = 0; i < node->body->child_count; i++)
                gen_stmt_tac(tl, node->body->children[i]);

            emit(tl, TAC_GOTO, NULL, end_label, NULL);

            // else block
            emit(tl, TAC_LABEL, else_label, NULL, NULL);
            if (node->elsebody) {
                for (int i = 0; i < node->elsebody->child_count; i++)
                    gen_stmt_tac(tl, node->elsebody->children[i]);
            }

            emit(tl, TAC_LABEL, end_label, NULL, NULL);
            break;
        }

        // loop i from start to end { body }
        case NODE_LOOP: {
            char start[64], end_val[64];
            gen_expr_tac(tl, node->left,  start);
            gen_expr_tac(tl, node->right, end_val);

            // init loop var
            emit(tl, TAC_ASSIGN, node->loop_var, start, NULL);

            char loop_label[64], end_label[64], cond_tmp[64];
            new_label(tl, loop_label);
            new_label(tl, end_label);

            emit(tl, TAC_LABEL, loop_label, NULL, NULL);

            // check condition: loop_var <= end
            new_temp(tl, cond_tmp);
            emit(tl, TAC_LTE, cond_tmp, node->loop_var, end_val);
            emit(tl, TAC_IF_FALSE, NULL, cond_tmp, end_label);

            // body
            for (int i = 0; i < node->body->child_count; i++)
                gen_stmt_tac(tl, node->body->children[i]);

            // increment loop_var
            new_temp(tl, tmp);
            emit(tl, TAC_ADD, tmp, node->loop_var, "1");
            emit(tl, TAC_ASSIGN, node->loop_var, tmp, NULL);
            emit(tl, TAC_GOTO, NULL, loop_label, NULL);

            emit(tl, TAC_LABEL, end_label, NULL, NULL);
            break;
        }

        // while (cond) { body }
        case NODE_WHILE: {
            char loop_label[64], end_label[64], cond_tmp[64];
            new_label(tl, loop_label);
            new_label(tl, end_label);

            emit(tl, TAC_LABEL, loop_label, NULL, NULL);
            gen_expr_tac(tl, node->cond, cond_tmp);
            emit(tl, TAC_IF_FALSE, NULL, cond_tmp, end_label);

            for (int i = 0; i < node->body->child_count; i++)
                gen_stmt_tac(tl, node->body->children[i]);

            emit(tl, TAC_GOTO, NULL, loop_label, NULL);
            emit(tl, TAC_LABEL, end_label, NULL, NULL);
            break;
        }

        // task definition
        case NODE_TASK: {
            emit(tl, TAC_FUNC_BEGIN, node->str, NULL, NULL);
            for (int i = 0; i < node->body->child_count; i++)
                gen_stmt_tac(tl, node->body->children[i]);
            emit(tl, TAC_FUNC_END, node->str, NULL, NULL);
            break;
        }

        // give back
        case NODE_GIVEBACK: {
            char val[64];
            gen_expr_tac(tl, node->left, val);
            emit(tl, TAC_RETURN, NULL, val, NULL);
            break;
        }

        // stop = break, skip = continue
        // (simplified - just emit a comment in TAC)
        case NODE_STOP:
            emit(tl, TAC_GOTO, NULL, "BREAK", NULL);
            break;
        case NODE_SKIP:
            emit(tl, TAC_GOTO, NULL, "CONTINUE", NULL);
            break;

        // block of statements
        case NODE_BLOCK:
            for (int i = 0; i < node->child_count; i++)
                gen_stmt_tac(tl, node->children[i]);
            break;

        // standalone function call
        case NODE_CALL: {
            char result[64];
            gen_expr_tac(tl, node, result);
            break;
        }

        default:
            break;
    }
}

// print TAC instruction type as readable string
static const char *tac_op_name(TACType t) {
    switch (t) {
        case TAC_ASSIGN:     return "=";
        case TAC_ADD:        return "+";
        case TAC_SUB:        return "-";
        case TAC_MUL:        return "*";
        case TAC_DIV:        return "/";
        case TAC_MOD:        return "%";
        case TAC_LT:         return "<";
        case TAC_GT:         return ">";
        case TAC_EQ:         return "==";
        case TAC_NEQ:        return "!=";
        case TAC_LTE:        return "<=";
        case TAC_GTE:        return ">=";
        case TAC_AND:        return "&&";
        case TAC_OR:         return "||";
        case TAC_NEG:        return "neg";
        case TAC_LABEL:      return "label";
        case TAC_GOTO:       return "goto";
        case TAC_IF_FALSE:   return "if_false";
        case TAC_CALL:       return "call";
        case TAC_PARAM:      return "param";
        case TAC_RETURN:     return "return";
        case TAC_FUNC_BEGIN: return "func_begin";
        case TAC_FUNC_END:   return "func_end";
        case TAC_PRINT:      return "print";
        case TAC_READ:       return "read";
        default:             return "?";
    }
}

// print all TAC instructions (for --tac flag)
void tac_print(TACList *tl) {
    printf("\n--- Three Address Code (Intermediate) ---\n");
    TACInstr *cur = tl->head;
    int i = 0;
    while (cur != NULL) {
        // skip no-op entries from dead code elimination
        if (cur->type == TAC_ASSIGN && strncmp(cur->result, "_nop_", 5) == 0) {
            cur = cur->next;
            i++;
            continue;
        }
        printf("%3d: ", i++);
        switch (cur->type) {
            case TAC_LABEL:
                printf("%s:", cur->result);
                break;
            case TAC_GOTO:
                printf("    goto %s", cur->arg1);
                break;
            case TAC_IF_FALSE:
                printf("    if_false %s goto %s", cur->arg1, cur->arg2);
                break;
            case TAC_ASSIGN:
                printf("    %s = %s", cur->result, cur->arg1);
                break;
            case TAC_PRINT:
                printf("    print %s", cur->arg1);
                break;
            case TAC_READ:
                printf("    read %s", cur->arg1);
                break;
            case TAC_LOAD_INDEXED:
                printf("    %s = %s[%s]", cur->result, cur->arg1, cur->arg2);
                break;
            case TAC_STORE_INDEXED:
                printf("    %s[%s] = %s", cur->result, cur->arg1, cur->arg2);
                break;
            case TAC_GET_ADDR:
                printf("    %s = &%s", cur->result, cur->arg1);
                break;
            case TAC_LOAD_PTR:
                printf("    %s = *%s", cur->result, cur->arg1);
                break;
            case TAC_STORE_PTR:
                printf("    *%s = %s", cur->result, cur->arg1);
                break;
            case TAC_MEMBER_PTR:
                printf("    %s = &%s.%s", cur->result, cur->arg1, cur->arg2);
                break;
            case TAC_PARAM:
                printf("    param %s", cur->arg1);
                break;
            case TAC_CALL:
                printf("    %s = call %s %s", cur->result, cur->arg1, cur->arg2);
                break;
            case TAC_RETURN:
                printf("    return %s", cur->arg1);
                break;
            case TAC_FUNC_BEGIN:
                printf("func %s:", cur->result);
                break;
            case TAC_FUNC_END:
                printf("end %s", cur->result);
                break;
            case TAC_NEG:
                printf("    %s = -%s", cur->result, cur->arg1);
                break;
            default:
                printf("    %s = %s %s %s",
                       cur->result, cur->arg1,
                       tac_op_name(cur->type), cur->arg2);
                break;
        }
        printf("\n");
        cur = cur->next;
    }
    printf("-----------------------------------------\n\n");
}

// main entry: generate TAC from AST root
void tac_generate(TACList *tl, ASTNode *root) {
    for (int i = 0; i < root->child_count; i++)
        gen_stmt_tac(tl, root->children[i]);
}
