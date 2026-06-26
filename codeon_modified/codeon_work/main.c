#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "include/token.h"
#include "include/lexer.h"
#include "include/ast.h"
#include "include/parser.h"
#include "include/semantic.h"
#include "include/intermediate.h"
#include "include/optimizer.h"
#include "include/codegen.h"

// -----------------------------------------------
// main.c - CodeOn Compiler entry point
//
// A compiler has 6 standard phases:
//   Phase 1: Lexical Analysis   (lexer.c)
//   Phase 2: Syntax Analysis    (parser.c)
//   Phase 3: Semantic Analysis  (semantic.c)
//   Phase 4: Intermediate Code  (intermediate.c)
//   Phase 5: Optimization       (optimizer.c)
//   Phase 6: Code Generation    (codegen.c)
//
// Usage:
//   ./codeon hello.co           (compile)
//   ./codeon hello.co -o prog   (name output)
//   ./codeon hello.co --ast     (show AST tree)
//   ./codeon hello.co --tac     (show intermediate code)
// -----------------------------------------------

int main(int argc, char *argv[]) {

    if (argc < 2) {
        printf("CodeOn Compiler - 6 Phase Compiler\n");
        printf("Usage:\n");
        printf("  ./codeon <file.co>           compile\n");
        printf("  ./codeon <file.co> -o <name> set output name\n");
        printf("  ./codeon <file.co> --ast     show AST\n");
        printf("  ./codeon <file.co> --tac     show intermediate code\n");
        return 1;
    }

    // read flags
    int show_ast    = 0;
    int show_tac    = 0;
    int show_tokens = 0;
    char outname[256] = "out";

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--ast") == 0) show_ast = 1;
        if (strcmp(argv[i], "--tac") == 0) show_tac = 1;
        if (strcmp(argv[i], "--tokens") == 0) show_tokens = 1;
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
            strncpy(outname, argv[++i], 255);
    }

    // read source file
    FILE *fp = fopen(argv[1], "r");
    if (!fp) {
        printf("Error: cannot open '%s'\n", argv[1]);
        return 1;
    }
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);
    char *source = malloc(size + 1);
    fread(source, 1, size, fp);
    source[size] = '\0';
    fclose(fp);

    printf("[CodeOn] Compiling: %s\n\n", argv[1]);

    // =============================================
    // PHASE 1: Lexical Analysis
    // reads source code and produces token stream
    // handles $ comment symbol
    // =============================================
    Lexer lx;
    lexer_init(&lx, source);
    printf("[CodeOn] Phase 1: Lexical Analysis  ... OK\n");

    if (show_tokens) {
    Lexer lx2;
    lexer_init(&lx2, source);   // fresh lexer on same source
    lexer_print_all(&lx2);      // print all tokens
    }

    
    // =============================================
    // PHASE 2: Syntax Analysis (Parsing)
    // reads tokens and builds Abstract Syntax Tree
    // uses recursive descent parsing
    // =============================================
    Parser p;
    parser_init(&p, &lx);
    ASTNode *tree = parser_run(&p);
    printf("[CodeOn] Phase 2: Syntax Analysis   ... OK\n");

    if (show_ast) {
        printf("\n--- Abstract Syntax Tree ---\n");
        ast_print(tree, 0);
        printf("----------------------------\n\n");
    }

    // =============================================
    // PHASE 3: Semantic Analysis
    // checks for logical errors in the AST
    // undeclared vars, stop/skip outside loops etc
    // =============================================
    SemanticChecker sc;
    semantic_init(&sc);
    int ok = semantic_check(&sc, tree);
    if (!ok) {
        printf("[CodeOn] Phase 3: Semantic Analysis ... FAILED\n");
        printf("[CodeOn] Fix the errors above and try again.\n");
        ast_free(tree);
        free(source);
        return 1;
    }
    printf("[CodeOn] Phase 3: Semantic Analysis ... OK\n");

    // =============================================
    // PHASE 4: Intermediate Code Generation
    // converts AST to 3-address code (TAC)
    // makes optimization easier
    // =============================================
    TACList tac;
    tac_init(&tac);
    tac_generate(&tac, tree);
    printf("[CodeOn] Phase 4: Intermediate Code ... OK\n");

    if (show_tac) {
        tac_print(&tac);
    }

    // =============================================
    // PHASE 5: Code Optimization
    // constant folding: 3 + 5 becomes 8
    // dead code elimination: unused temps removed
    // =============================================
    optimizer_run(&tac);

    // =============================================
    // PHASE 6: Code Generation
    // converts AST to C source code (output.c)
    // which is then compiled by GCC
    // =============================================
    FILE *out = fopen("output.c", "w");
    if (!out) {
        printf("Error: cannot create output.c\n");
        return 1;
    }
    CodeGen cg;
    codegen_init(&cg, out);
    codegen_run(&cg, tree);
    fclose(out);
    printf("[CodeOn] Phase 6: Code Generation   ... OK\n");

    printf("\n[CodeOn] Generated: output.c\n");

    // compile with GCC (backend)
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "gcc output.c -o %s -lm 2>&1", outname);
    int ret = system(cmd);
    if (ret != 0) {
        printf("[CodeOn] GCC compilation failed.\n");
        ast_free(tree);
        free(source);
        return 1;
    }

    printf("[CodeOn] Binary:    ./%s\n", outname);
    printf("[CodeOn] Run with:  ./%s\n\n", outname);

    ast_free(tree);
    free(source);
    return 0;
}
