#ifndef INTERMEDIATE_H
#define INTERMEDIATE_H

#include "ast.h"

// -----------------------------------------------
// intermediate.h - Intermediate Code Generation
// Phase 4 of our compiler
//
// We generate 3-address code (TAC)
// 3-address code looks like:
//   t1 = 5 + 3
//   t2 = t1 * 2
//   x  = t2
//
// Each instruction has at most:
//   result = operand1  operator  operand2
// -----------------------------------------------

// types of TAC instructions
typedef enum {
    TAC_ASSIGN,    // x = y
    TAC_ADD,       // x = y + z
    TAC_SUB,       // x = y - z
    TAC_MUL,       // x = y * z
    TAC_DIV,       // x = y / z
    TAC_MOD,       // x = y % z
    TAC_LT,        // x = y < z
    TAC_GT,        // x = y > z
    TAC_EQ,        // x = y == z
    TAC_NEQ,       // x = y != z
    TAC_LTE,       // x = y <= z
    TAC_GTE,       // x = y >= z
    TAC_AND,       // x = y && z
    TAC_OR,        // x = y || z
    TAC_NEG,       // x = -y
    TAC_LABEL,     // label:
    TAC_GOTO,      // goto label
    TAC_IF_FALSE,  // if !x goto label
    TAC_CALL,      // x = call func n  (n = arg count)
    TAC_PARAM,     // param x  (push argument)
    TAC_RETURN,    // return x
    TAC_FUNC_BEGIN,// function start
    TAC_FUNC_END,  // function end
    TAC_PRINT,     // print x
    TAC_READ,      // read x

    // Memory / Pointer / Array operations
    TAC_LOAD_INDEXED,  // x = arr[i]
    TAC_STORE_INDEXED, // arr[i] = x
    TAC_GET_ADDR,      // x = &y
    TAC_LOAD_PTR,      // x = *y
    TAC_STORE_PTR,     // *y = x
    TAC_MEMBER_PTR,    // x = &struct->member
} TACType;

// one TAC instruction
typedef struct TACInstr {
    TACType type;
    char    result[64];   // where to store result
    char    arg1[64];     // first operand
    char    arg2[64];     // second operand
    struct TACInstr *next;// linked list
} TACInstr;

// the full list of TAC instructions
typedef struct {
    TACInstr *head;
    TACInstr *tail;
    int       tmp_count;    // for naming temp variables t0, t1, t2...
    int       label_count;  // for naming labels L0, L1, L2...
} TACList;

void     tac_init(TACList *tl);
void     tac_generate(TACList *tl, ASTNode *root);
void     tac_print(TACList *tl);

#endif
