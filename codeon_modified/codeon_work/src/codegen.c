#include <stdio.h>
#include <string.h>
#include "../include/codegen.h"

// -----------------------------------------------
// codegen.c - generates C code from the AST
// we walk the AST and write C for each node
// the output is saved to output.c
// then gcc compiles that to an executable
// -----------------------------------------------


// -----------------------------------------------
// type table: remember if each variable is a
// string (TYPE_STR) or number (TYPE_NUM)
// this is needed so show and ask work correctly
// -----------------------------------------------

#define TYPE_NUM  0
#define TYPE_STR  1
#define TYPE_BOOL 2
#define MAX_VARS 256

static struct { char name[256]; int type; } _vars[MAX_VARS];
static int _var_count = 0;

static void type_set(const char *name, int t) {
    for (int i = 0; i < _var_count; i++) {
        if (strcmp(_vars[i].name, name) == 0) { _vars[i].type = t; return; }
    }
    if (_var_count < MAX_VARS) {
        strncpy(_vars[_var_count].name, name, 255);
        _vars[_var_count].type = t;
        _var_count++;
    }
}

static int type_get(const char *name) {
    for (int i = 0; i < _var_count; i++)
        if (strcmp(_vars[i].name, name) == 0) return _vars[i].type;
    return TYPE_NUM;
}

void codegen_init(CodeGen *cg, FILE *output) {
    cg->out       = output;
    cg->indent    = 0;
    cg->tmp_count = 0;
    _var_count    = 0;  // reset type table
}

// print indentation spaces
static void pad(CodeGen *cg) {
    for (int i = 0; i < cg->indent; i++)
        fprintf(cg->out, "    ");
}

// forward declarations
static void gen_expr(CodeGen *cg, ASTNode *node);
static void gen_stmt(CodeGen *cg, ASTNode *node);
static void gen_block(CodeGen *cg, ASTNode *node);

// generate code for an expression
static void gen_expr(CodeGen *cg, ASTNode *node) {
    if (node == NULL) return;

    switch (node->type) {

        case NODE_NUMBER:
            fprintf(cg->out, "%g", node->num);
            break;

        case NODE_STRING:
            fprintf(cg->out, "\"%s\"", node->str);
            break;

        case NODE_BOOL:
            fprintf(cg->out, "%d", node->bval);
            break;

        case NODE_IDENT:
            fprintf(cg->out, "%s", node->str);
            break;

        case NODE_ARRAY_ACCESS:
            fprintf(cg->out, "%s[(int)(", node->str);
            gen_expr(cg, node->left);
            fprintf(cg->out, ")]");
            break;

        case NODE_DEREF:
            fprintf(cg->out, "(*%s)", node->str);
            break;

        case NODE_ADDR_OF:
            fprintf(cg->out, "(&%s)", node->str);
            break;

        case NODE_MEMBER_ACCESS:
            gen_expr(cg, node->left);
            fprintf(cg->out, ".%s", node->right->str);
            break;

        // binary op like a + b or a == b
        case NODE_BINOP:
            fprintf(cg->out, "(");
            // % operator needs fmod() in C because we use double
            // fmod is like modulo but works with decimal numbers
            if (strcmp(node->op, "%") == 0) {
                fprintf(cg->out, "fmod(");
                gen_expr(cg, node->left);
                fprintf(cg->out, ", ");
                gen_expr(cg, node->right);
                fprintf(cg->out, ")");
            } else {
                gen_expr(cg, node->left);
                fprintf(cg->out, " %s ", node->op);
                gen_expr(cg, node->right);
            }
            fprintf(cg->out, ")");
            break;

        case NODE_UNARY:
            fprintf(cg->out, "(%s", node->op);
            gen_expr(cg, node->left);
            fprintf(cg->out, ")");
            break;

        // function call
        case NODE_CALL:
            fprintf(cg->out, "%s(", node->str);
            for (int i = 0; i < node->child_count; i++) {
                if (i > 0) fprintf(cg->out, ", ");
                gen_expr(cg, node->children[i]);
            }
            fprintf(cg->out, ")");
            break;

        // typeof(x) - returns "number", "string", or "boolean"
        case NODE_TYPEOF: {
            int t = type_get(node->str);
            if (t == TYPE_STR)       fprintf(cg->out, "\"string\"");
            else if (t == TYPE_BOOL) fprintf(cg->out, "\"boolean\"");
            else                     fprintf(cg->out, "\"number\"");
            break;
        }

        default:
            fprintf(cg->out, "/* unknown expr */");
    }
}


// -----------------------------------------------
// string interpolation helper
// when show "x = {x} and y = {y}" is used
// we scan the string for { } and emit printf
// for each part separately
// example: "hello {name}!" becomes:
//   printf("hello ");
//   printf("%g", name);  or printf("%s", name)
//   printf("!");
//   printf("\n");
// -----------------------------------------------
static int has_interpolation(const char *s) {
    while (*s) {
        // {{ means escaped brace - not interpolation
        if (*s == '{' && *(s+1) == '{') { s += 2; continue; }
        if (*s == '{') return 1;
        s++;
    }
    return 0;
}

// check if string has {{ or }} escape sequences
static int has_escaped_braces(const char *s) {
    while (*s) {
        if ((*s == '{' && *(s+1) == '{') ||
            (*s == '}' && *(s+1) == '}')) return 1;
        s++;
    }
    return 0;
}

static void gen_interpolated_show(CodeGen *cg, const char *s) {
    // walk through the string
    // print text parts with printf("...")
    // print {expr} parts by evaluating the expression
    int i = 0;
    int len = (int)strlen(s);

    while (i < len) {
        // {{ means print a real { character
        if (s[i] == '{' && i+1 < len && s[i+1] == '{') {
            fprintf(cg->out, "putchar('{');\n");
            pad(cg);
            i += 2;
            continue;
        }
        // }} means print a real } character
        if (s[i] == '}' && i+1 < len && s[i+1] == '}') {
            fprintf(cg->out, "putchar('}');\n");
            pad(cg);
            i += 2;
            continue;
        }
        if (s[i] == '{') {
            // find the closing }
            int j = i + 1;
            while (j < len && s[j] != '}') j++;

            // extract the expression inside { }
            char expr[256];
            int elen = j - i - 1;
            if (elen <= 0 || elen >= 256) { i = j + 1; continue; }
            strncpy(expr, s + i + 1, elen);
            expr[elen] = '\0';

            // trim spaces from expr
            char trimmed[256];
            int t = 0;
            for (int k = 0; k < (int)strlen(expr); k++)
                if (expr[k] != ' ') trimmed[t++] = expr[k];
            trimmed[t] = '\0';

            // emit: printf("%g", (double)(expr))
            // check if it looks like a string variable
            if (type_get(trimmed) == TYPE_STR) {
                fprintf(cg->out, "printf(\"%%s\", %s);\n", trimmed);
            } else {
                fprintf(cg->out, "printf(\"%%g\", (double)(%s));\n", trimmed);
            }
            pad(cg);
            i = j + 1;
        } else {
            // collect plain text until next { or }} or end
            char buf[512];
            int b = 0;
            while (i < len && b < 510) {
                // stop at { (interpolation start)
                if (s[i] == '{') break;
                // stop at }} (escaped close brace - handle in next iteration)
                if (s[i] == '}' && i+1 < len && s[i+1] == '}') break;
                // escape special chars for printf
                if (s[i] == '"')       { buf[b++] = '\\'; buf[b++] = '"'; }
                else if (s[i] == '\\') { buf[b++] = '\\'; buf[b++] = '\\'; }
                else if (s[i] == '%')   { buf[b++] = '%'; buf[b++] = '%'; }
                else                   { buf[b++] = s[i]; }
                i++;
            }
            buf[b] = '\0';
            if (b > 0) {
                fprintf(cg->out, "printf(\"%s\");\n", buf);
                pad(cg);
            }
        }
    }
    // final newline
    fprintf(cg->out, "printf(\"\\n\");\n");
}

// generate a { block } of statements
static void gen_block(CodeGen *cg, ASTNode *node) {
    if (node == NULL) return;
    fprintf(cg->out, "{\n");
    cg->indent++;
    for (int i = 0; i < node->child_count; i++) {
        gen_stmt(cg, node->children[i]);
    }
    cg->indent--;
    pad(cg);
    fprintf(cg->out, "}");
}

// generate code for one statement
static void gen_stmt(CodeGen *cg, ASTNode *node) {
    if (node == NULL) return;
    pad(cg);

    switch (node->type) {

        // def x = expr
        // string uses char[256] so ask/fgets can write into it
        case NODE_ASSIGN:
            if (node->left && node->left->type == NODE_STRING) {
                type_set(node->str, TYPE_STR);
                fprintf(cg->out, "char %s[256] = ", node->str);
                gen_expr(cg, node->left);
                fprintf(cg->out, ";\n");
            } else if (node->left && node->left->type == NODE_BOOL) {
                type_set(node->str, TYPE_BOOL);
                fprintf(cg->out, "double %s = ", node->str);
                gen_expr(cg, node->left);
                fprintf(cg->out, ";\n");
            } else {
                type_set(node->str, TYPE_NUM);
                fprintf(cg->out, "double %s = ", node->str);
                gen_expr(cg, node->left);
                fprintf(cg->out, ";\n");
            }
            break;

        // x = expr or *p = expr
        case NODE_REASSIGN:
        case NODE_DEREF: // if type was changed to NODE_DEREF for *p = expr
            if (node->type == NODE_DEREF) {
                fprintf(cg->out, "*%s = ", node->str);
                gen_expr(cg, node->right);
            } else if (node->left) {
                // it's an array assignment: arr[i] = expr
                fprintf(cg->out, "%s[(int)(", node->str);
                gen_expr(cg, node->left);
                fprintf(cg->out, ")] = ");
                gen_expr(cg, node->right);
            } else {
                // simple reassignment: x = expr
                fprintf(cg->out, "%s = ", node->str);
                gen_expr(cg, node->right);
            }
            fprintf(cg->out, ";\n");
            break;

        // def arr[10]
        case NODE_ARRAY_DECL:
            fprintf(cg->out, "double %s[%d] = {0};\n", node->str, (int)node->num);
            break;

        // struct S { m1, m2 }
        case NODE_STRUCT_DECL:
            fprintf(cg->out, "struct %s {\n", node->str);
            cg->indent++;
            for (int i = 0; i < node->child_count; i++) {
                pad(cg);
                fprintf(cg->out, "double %s;\n", node->children[i]->str);
            }
            cg->indent--;
            pad(cg);
            fprintf(cg->out, "};\n");
            break;

        // show expr  -->  printf
        // supports string interpolation: show "x = {x} and y = {y}"
        case NODE_SHOW:
            if (node->left && node->left->type == NODE_TYPEOF) {
                // typeof(x) returns a string - use %s
                fprintf(cg->out, "printf(\"%%s\\n\", ");
                gen_expr(cg, node->left);
                fprintf(cg->out, ");\n");
            } else if (node->left && node->left->type == NODE_STRING
                && (has_interpolation(node->left->str)
                    || has_escaped_braces(node->left->str))) {
                // string with {expr} or {{ }} inside
                gen_interpolated_show(cg, node->left->str);
            } else if (node->left && node->left->type == NODE_STRING) {
                // plain string - use %s
                fprintf(cg->out, "printf(\"%%s\\n\", ");
                gen_expr(cg, node->left);
                fprintf(cg->out, ");\n");
            } else if (node->left && node->left->type == NODE_IDENT
                       && type_get(node->left->str) == TYPE_STR) {
                // string variable - use %s
                fprintf(cg->out, "printf(\"%%s\\n\", %s);\n",
                        node->left->str);
            } else if (node->left && node->left->type == NODE_IDENT) {
                // number variable - use %g
                fprintf(cg->out, "printf(\"%%g\\n\", (double)%s);\n",
                        node->left->str);
            } else {
                // expression result - always a number
                fprintf(cg->out, "printf(\"%%g\\n\", (double)(");
                gen_expr(cg, node->left);
                fprintf(cg->out, "));\n");
            }
            break;

        // ask x  -->  read from keyboard
        // if x is a string variable we read a string (fgets + strip newline)
        // if x is a number variable we use fgets + sscanf for the number
        // if user types letters instead of a number we print an error
        case NODE_ASK:
            if (type_get(node->str) == TYPE_STR) {
                // string input - just read the line
                fprintf(cg->out, "{\n");
                cg->indent++;
                pad(cg); fprintf(cg->out, "fgets(%s, 256, stdin);\n", node->str);
                pad(cg); fprintf(cg->out, "%s[strcspn(%s, \"\\n\")] = 0;\n",
                                 node->str, node->str);
                cg->indent--;
                pad(cg); fprintf(cg->out, "}\n");
            } else {
                // number input - strict validation
                // we use %lf%c to also capture any char AFTER the number
                // if anything other than whitespace/newline comes after -> error
                // this catches: "4f", "12x", "abc", "3.14xyz" etc.
                fprintf(cg->out, "{\n");
                cg->indent++;
                pad(cg); fprintf(cg->out, "char _buf%d[256];\n", cg->tmp_count);
                pad(cg); fprintf(cg->out, "char _extra%d;\n", cg->tmp_count);
                pad(cg); fprintf(cg->out, "fgets(_buf%d, 256, stdin);\n", cg->tmp_count);
                // sscanf with %%lf%%c reads number AND one extra char after it
                // if that extra char exists and is not whitespace = invalid input
                pad(cg); fprintf(cg->out,
                    "{ int _r%d = sscanf(_buf%d, \"%%lf %%c\", &%s, &_extra%d);\n",
                    cg->tmp_count, cg->tmp_count, node->str, cg->tmp_count);
                cg->indent++;
                // _r = 1 means only number read (good)
                // _r = 2 means number + extra char (bad - like "4f")
                // _r = 0 means nothing read (bad - like "abc")
                pad(cg); fprintf(cg->out,
                    "if (_r%d != 1) {\n", cg->tmp_count);
                cg->indent++;
                pad(cg); fprintf(cg->out,
                    "printf(\"[CodeOn Error] Invalid input '%%s': expected a number\\n\", _buf%d);\n",
                    cg->tmp_count);
                pad(cg); fprintf(cg->out, "exit(1);\n");
                cg->indent--;
                pad(cg); fprintf(cg->out, "} }\n");
                cg->tmp_count++;
                cg->indent--;
                pad(cg); fprintf(cg->out, "}\n");
            }
            break;

        // when (cond) { } otherwise { }  -->  if else
        case NODE_WHEN:
            fprintf(cg->out, "if (");
            gen_expr(cg, node->cond);
            fprintf(cg->out, ") ");
            gen_block(cg, node->body);
            if (node->elsebody) {
                fprintf(cg->out, " else ");
                gen_block(cg, node->elsebody);
            }
            fprintf(cg->out, "\n");
            break;

        // loop i from 1 to 10  -->  for loop
        case NODE_LOOP:
            fprintf(cg->out, "for (int %s = (int)(", node->loop_var);
            gen_expr(cg, node->left);
            fprintf(cg->out, "); %s <= (int)(", node->loop_var);
            gen_expr(cg, node->right);
            fprintf(cg->out, "); %s++) ", node->loop_var);
            gen_block(cg, node->body);
            fprintf(cg->out, "\n");
            break;

        // while (cond) { }
        case NODE_WHILE:
            fprintf(cg->out, "while (");
            gen_expr(cg, node->cond);
            fprintf(cg->out, ") ");
            gen_block(cg, node->body);
            fprintf(cg->out, "\n");
            break;

        // task name(a, b) { }  -->  double function
        case NODE_TASK:
            fprintf(cg->out, "double %s(", node->str);
            for (int i = 0; i < node->param_count; i++) {
                if (i > 0) fprintf(cg->out, ", ");
                fprintf(cg->out, "double %s", node->params[i]);
            }
            fprintf(cg->out, ") ");
            gen_block(cg, node->body);
            fprintf(cg->out, "\n");
            break;

        // give back expr  -->  return expr;
        case NODE_GIVEBACK:
            fprintf(cg->out, "return ");
            gen_expr(cg, node->left);
            fprintf(cg->out, ";\n");
            break;

        // stop --> break
        case NODE_STOP:
            fprintf(cg->out, "break;\n");
            break;

        // skip --> continue
        case NODE_SKIP:
            fprintf(cg->out, "continue;\n");
            break;

        // function call as a statement
        case NODE_CALL:
            gen_expr(cg, node);
            fprintf(cg->out, ";\n");
            break;

        default:
            fprintf(cg->out, "/* skipped unknown node */\n");
    }
}

// main entry point for code generation
void codegen_run(CodeGen *cg, ASTNode *root) {

    // write C file header
    fprintf(cg->out, "#include <stdio.h>\n");
    fprintf(cg->out, "#include <stdlib.h>\n");
    fprintf(cg->out, "#include <math.h>\n");
    fprintf(cg->out, "#include <string.h>\n\n");

    // first write all task (function) definitions
    // they need to be before main()
    for (int i = 0; i < root->child_count; i++) {
        if (root->children[i]->type == NODE_TASK) {
            // write forward declaration first
            ASTNode *t = root->children[i];
            fprintf(cg->out, "double %s(", t->str);
            for (int j = 0; j < t->param_count; j++) {
                if (j > 0) fprintf(cg->out, ", ");
                fprintf(cg->out, "double %s", t->params[j]);
            }
            fprintf(cg->out, ");\n");
        }
    }
    fprintf(cg->out, "\n");

    // write task bodies
    for (int i = 0; i < root->child_count; i++) {
        if (root->children[i]->type == NODE_TASK) {
            gen_stmt(cg, root->children[i]);
        }
    }

    // write main() with the rest of the code
    fprintf(cg->out, "int main() {\n");
    cg->indent = 1;
    for (int i = 0; i < root->child_count; i++) {
        if (root->children[i]->type != NODE_TASK) {
            gen_stmt(cg, root->children[i]);
        }
    }
    fprintf(cg->out, "    return 0;\n");
    fprintf(cg->out, "}\n");
}
