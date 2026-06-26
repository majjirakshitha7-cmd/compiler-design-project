#ifndef OPTIMIZER_H
#define OPTIMIZER_H

// -----------------------------------------------
// optimizer.h - Code Optimization
// Phase 5 of our compiler
//
// We apply two basic optimizations:
//
// 1. Constant Folding
//    If both operands are constants we compute
//    the result at compile time instead of runtime
//    Example:  t1 = 3 + 5   becomes   t1 = 8
//
// 2. Dead Code Elimination (basic)
//    If a temp variable is assigned but never
//    used again we remove that instruction
//    Example:  t1 = 8  (but t1 never used) → removed
//
// These are simple optimizations but they show
// we understand the concept
// -----------------------------------------------

#include "intermediate.h"

void optimizer_run(TACList *tl);

#endif
