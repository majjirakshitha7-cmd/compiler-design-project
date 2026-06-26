#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../include/optimizer.h"

// -----------------------------------------------
// optimizer.c - Code Optimization (Phase 5)
//
// We implement two optimizations:
//
// 1. Constant Folding
//    Evaluate expressions with constant values
//    at compile time instead of runtime.
//    Example:  t1 = 3 + 5   =>   t1 = 8
//    Example:  t2 = 10 * 2  =>   t2 = 20
//
// 2. Dead Code Elimination
//    Remove assignments to temp variables that
//    are never used anywhere after assignment.
//    Example:  t3 = 8  (if t3 never used) => removed
//
// These two optimizations together can reduce the
// number of instructions significantly.
// -----------------------------------------------

// check if a string is a number constant
static int is_number(char *s) {
    if (s == NULL || s[0] == '\0') return 0;
    char *p = s;
    if (*p == '-') p++;
    if (*p == '\0') return 0;
    int has_dot = 0;
    while (*p) {
        if (*p == '.') { if (has_dot) return 0; has_dot = 1; }
        else if (!isdigit(*p)) return 0;
        p++;
    }
    return 1;
}

// OPTIMIZATION 1: Constant Folding
// if both operands are numbers, calculate now
static void constant_folding(TACList *tl) {
    TACInstr *cur = tl->head;
    int count = 0;

    while (cur != NULL) {
        // only arithmetic and comparison ops
        if (cur->type >= TAC_ADD && cur->type <= TAC_OR) {
            if (is_number(cur->arg1) && is_number(cur->arg2)) {
                double a = atof(cur->arg1);
                double b = atof(cur->arg2);
                double result = 0;

                switch (cur->type) {
                    case TAC_ADD: result = a + b; break;
                    case TAC_SUB: result = a - b; break;
                    case TAC_MUL: result = a * b; break;
                    case TAC_DIV:
                        if (b != 0) result = a / b;
                        else { cur = cur->next; continue; }
                        break;
                    case TAC_MOD:
                        result = (int)a % (int)b; break;
                    case TAC_LT:  result = (a <  b) ? 1 : 0; break;
                    case TAC_GT:  result = (a >  b) ? 1 : 0; break;
                    case TAC_EQ:  result = (a == b) ? 1 : 0; break;
                    case TAC_NEQ: result = (a != b) ? 1 : 0; break;
                    case TAC_LTE: result = (a <= b) ? 1 : 0; break;
                    case TAC_GTE: result = (a >= b) ? 1 : 0; break;
                    default: cur = cur->next; continue;
                }

                // replace instruction with simple assignment
                char val[64];
                if (result == (int)result)
                    sprintf(val, "%d", (int)result);
                else
                    sprintf(val, "%g", result);

                cur->type = TAC_ASSIGN;
                strncpy(cur->arg1, val, 63);
                cur->arg2[0] = '\0';
                count++;
            }
        }
        cur = cur->next;
    }

    if (count > 0)
        printf("[CodeOn] Optimizer: constant folding removed %d computations\n", count);
}

// OPTIMIZATION 2: Dead Code Elimination
// remove temp variable assignments that are never used
static void dead_code_elimination(TACList *tl) {
    int count = 0;
    TACInstr *cur = tl->head;

    while (cur != NULL) {
        // only look at assignments to temp variables (t0, t1, t2...)
        if (cur->type == TAC_ASSIGN &&
            cur->result[0] == 't' && isdigit(cur->result[1])) {

            // check if this temp is used anywhere after this point
            int used = 0;
            TACInstr *check = cur->next;
            while (check != NULL) {
                if (strcmp(check->arg1, cur->result) == 0 ||
                    strcmp(check->arg2, cur->result) == 0) {
                    used = 1;
                    break;
                }
                check = check->next;
            }

            // if never used, mark for removal by making it a no-op
            // We use TAC_ASSIGN with result="_nop_N" and empty args
            // (tac_print already skips printing these)
            if (!used) {
                cur->type = TAC_ASSIGN;
                sprintf(cur->result, "_nop_%d", count);
                cur->arg1[0] = '\0';
                cur->arg2[0] = '\0';
                count++;
            }
        }
        cur = cur->next;
    }

    if (count > 0)
        printf("[CodeOn] Optimizer: dead code eliminated %d unused temps\n", count);
}

// run all optimizations
void optimizer_run(TACList *tl) {
    printf("[CodeOn] Phase 5: Running optimizations...\n");
    constant_folding(tl);
    dead_code_elimination(tl);
    printf("[CodeOn] Phase 5: Optimization       ... OK\n");
}
