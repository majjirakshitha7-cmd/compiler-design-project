# CodeOn Compiler

CodeOn is a custom programming language and compiler that we built from
scratch as part of our Compiler Design project. The compiler is written
in C and follows all 6 standard phases of a compiler.

The most unique feature of CodeOn is that it uses the $ symbol for comments.
No other popular language uses $ as a comment — this makes CodeOn original.

---

## Sample CodeOn Program

```
$ This is a comment in CodeOn  ($ is our comment symbol)
$ We designed this language ourselves

def x = 10
def y = 20

show "Sum is:"
show x + y

task multiply(a, b) {
    give back a * b
}

show multiply(4, 5)
```

Output:
```
Sum is:
30
20
```

---

## CodeOn Language Keywords

| CodeOn              | Meaning                  | Same as in C / Python        |
|---------------------|--------------------------|------------------------------|
| $ comment           | single line comment       | // in C,  # in Python        |
| def x = 5           | declare variable          | int x = 5  or  x = 5        |
| def arr[10]         | declare array of 10 nums  | double arr[10] = {0}         |
| struct S { m1, m2 } | declare a struct type     | struct S { double m1, m2; }  |
| show x              | print to screen           | printf  or  print            |
| show "x = {x}"      | print with interpolation  | printf("x = %g\n", x)        |
| ask x               | read from keyboard        | scanf  or  input()           |
| when (x > 5)        | if condition              | if (x > 5)                   |
| otherwise           | else branch               | else                         |
| loop i from 1 to 10 | for loop                  | for(i=1; i<=10; i++)         |
| while (x > 0)       | while loop                | while (x > 0)                |
| task name(a,b)      | define function           | double name(double a, ...)   |
| give back x         | return value              | return x                     |
| ask x               | keyboard input            | scanf / fgets                |
| stop                | break from loop           | break                        |
| skip                | continue loop             | continue                     |
| yes                 | boolean true              | 1  or  true                  |
| no                  | boolean false             | 0  or  false                 |
| i++                 | increment by 1            | i++  or  i += 1              |
| i--                 | decrement by 1            | i--  or  i -= 1              |
| *p                  | dereference pointer       | *p                           |
| &x                  | address of variable       | &x                           |
| s.member            | struct member access      | s.member                     |

---

## Project File Structure

```
codeon/
│
├── main.c                    ← compiler driver, runs all 6 phases
│
├── include/                  ← all header files (.h)
│   ├── token.h               ← token type definitions
│   ├── lexer.h               ← lexer struct and function
│   ├── ast.h                 ← AST node types and struct
│   ├── parser.h              ← parser struct and function
│   ├── semantic.h            ← semantic checker struct
│   ├── intermediate.h        ← 3-address code struct
│   ├── optimizer.h           ← optimizer function
│   └── codegen.h             ← code generator struct
│
├── src/                      ← all source files (.c)
│   ├── token.c               ← Phase 1 helper: token names
│   ├── lexer.c               ← Phase 1: Lexical Analysis
│   ├── ast.c                 ← Phase 2 helper: AST node builder
│   ├── parser.c              ← Phase 2: Syntax Analysis
│   ├── semantic.c            ← Phase 3: Semantic Analysis
│   ├── intermediate.c        ← Phase 4: Intermediate Code Generation
│   ├── optimizer.c           ← Phase 5: Code Optimization
│   └── codegen.c             ← Phase 6: Code Generation
│
├── examples/                 ← sample CodeOn programs
│   ├── hello.co              ← Hello World
│   ├── fibonacci.co          ← Fibonacci using recursion
│   ├── calculator.co         ← Simple calculator using tasks
│   ├── loops.co              ← FizzBuzz, while loop
│   └── input_demo.co         ← Reading input from user
│
├── Makefile                  ← type "make" to build
└── README.md                 ← this file
```

---

## The 6 Phases of Our Compiler

A standard compiler has 6 phases. We have implemented all 6 in CodeOn.
Each phase has its own separate source file.

```
Source Code (.co file)
        |
        v
[ Phase 1: Lexical Analysis   ]  -->  token stream
        |
        v
[ Phase 2: Syntax Analysis    ]  -->  Abstract Syntax Tree (AST)
        |
        v
[ Phase 3: Semantic Analysis  ]  -->  validated AST
        |
        v
[ Phase 4: Intermediate Code  ]  -->  3-address code (TAC)
        |
        v
[ Phase 5: Optimization       ]  -->  optimized TAC
        |
        v
[ Phase 6: Code Generation    ]  -->  C source code  -->  Binary
```

---

### Phase 1: Lexical Analysis  (src/lexer.c)

The lexer is the first phase. It reads the source code file character
by character and converts it into a list of tokens.

A token is the smallest meaningful unit in the program.
For example the line:

```
def x = 42
```

Becomes these 4 tokens:

```
TOK_DEF    "def"
TOK_IDENT  "x"
TOK_ASSIGN "="
TOK_NUMBER "42"
```

The most important job of our lexer is handling the $ comment symbol.
When the lexer sees $, it skips every character until it reaches the
end of that line. This is done in lexer.c around line 40.

```c
if (s[lx->pos] == '$') {
    while (s[lx->pos] != '\n' && s[lx->pos] != '\0') {
        lx->pos++;
    }
}
```

The lexer also handles the two-word keyword "give back" as a single
token TOK_GIVEBACK by looking ahead when it reads the word "give".

The lexer also recognises the following extended tokens:

| Token         | Symbol | Description               |
|---------------|--------|---------------------------|
| TOK_INC       | ++     | increment operator        |
| TOK_DEC       | --     | decrement operator        |
| TOK_AMPERSAND | &      | address-of operator       |
| TOK_STAR      | *      | dereference / multiply    |
| TOK_DOT       | .      | struct member access      |
| TOK_LBRACKET  | [      | array index open          |
| TOK_RBRACKET  | ]      | array index close         |

---

### Phase 2: Syntax Analysis / Parsing  (src/parser.c + src/ast.c)

The parser reads the token stream from the lexer and builds the
Abstract Syntax Tree (AST).

The AST is a tree data structure that represents the structure of
the program in memory. Each node in the tree is one part of the code.

Example: the expression  5 + 3 * 2  becomes this tree:

```
    BINOP (+)
   /         \
NUMBER(5)   BINOP (*)
            /       \
        NUMBER(3)  NUMBER(2)
```

We use a technique called Recursive Descent Parsing. Each grammar
rule has its own function. For example:

- parse_primary()    handles numbers, variables, function calls, arrays, structs
- parse_muldiv()     handles  *  /  %
- parse_addsub()     handles  +  -
- parse_expr()       handles  == != < > <= >= && ||
- parse_stmt()       handles one full statement
- parse_block()      handles { ... } blocks

We have 24 different AST node types defined in ast.h including:
NODE_NUMBER, NODE_STRING, NODE_BOOL, NODE_IDENT, NODE_BINOP, NODE_UNARY,
NODE_ASSIGN, NODE_REASSIGN, NODE_SHOW, NODE_ASK, NODE_WHEN,
NODE_LOOP, NODE_WHILE, NODE_TASK, NODE_CALL, NODE_GIVEBACK,
NODE_STOP, NODE_SKIP, NODE_BLOCK,
NODE_ARRAY_DECL, NODE_ARRAY_ACCESS, NODE_STRUCT_DECL,
NODE_DEREF, NODE_ADDR_OF, NODE_MEMBER_ACCESS

To see the AST for any program:
```bash
./codeon examples/fibonacci.co --ast
```

**Bug fix:** Variable reassignment (`x = expr`, `i++`, `i--`) now correctly
stores the new value in `node->right` instead of `node->left`. This fixed
a bug where reassignments were silently ignored during code generation.

---

### Phase 3: Semantic Analysis  (src/semantic.c)

The semantic analyser checks the AST for logical errors that the
parser cannot catch. The parser only checks the grammar (structure)
but the semantic analyser checks the meaning.

We use a simple symbol table (an array of variable/array/struct names) to
keep track of which variables have been declared, along with their type
(scalar, array, or struct).

Errors we detect:

1. Using a variable before declaring it
```
show z         (z was never declared with def)
Error: variable 'z' not declared
```

2. Reassigning to undeclared variable
```
x = 10         (x was never declared with def)
Error: variable 'x' not declared. Use 'def' first.
```

3. Using stop outside a loop
```
stop           (not inside any loop)
Error: 'stop' used outside a loop
```

4. Using skip outside a loop
```
skip           (not inside any loop)
Error: 'skip' used outside a loop
```

5. Using give back outside a task
```
give back 5    (not inside any task)
Error: 'give back' used outside a task
```

6. Using ask on undeclared variable
```
ask y          (y was never declared)
Error: ask 'y' - variable not declared. Use 'def y = 0' first.
```

7. Using an undeclared array
```
show arr[0]    (arr was never declared with def arr[N])
Error: array 'arr' not declared
```

8. Taking the address of an undeclared variable
```
def p = &z     (z was never declared)
Error: cannot take address of undeclared 'z'
```

**Bug fix:** Semantic analysis of `NODE_REASSIGN` now correctly checks
`node->right` for the assigned expression (matching the parser fix),
so undeclared variable errors are reported correctly.

---

### Phase 4: Intermediate Code Generation  (src/intermediate.c)

After semantic analysis, we convert the AST into an intermediate
representation called Three Address Code (TAC).

Three Address Code is a simple flat list of instructions.
Each instruction does at most one operation and has the form:

```
result = operand1  operator  operand2
```

We use temporary variables t0, t1, t2 ... to store intermediate results.
We use labels L0, L1, L2 ... for jumps and branches.

Example — CodeOn source:
```
task add(a, b) {
    give back a + b
}
show add(5, 3)
```

Three Address Code (TAC):
```
  0: func add:
  1:     t0 = a + b
  2:     return t0
  3: end add
  4:     param 5
  5:     param 3
  6:     t1 = call add 2
  7:     print t1
```

The TAC instruction types we support:

| TAC Instruction      | Meaning                          |
|----------------------|----------------------------------|
| result = a + b       | addition                         |
| result = a - b       | subtraction                      |
| result = a * b       | multiplication                   |
| result = a / b       | division                         |
| result = a % b       | modulo                           |
| result = a == b      | equality check                   |
| result = a != b      | not-equal check                  |
| result = a < b       | less than check                  |
| result = a > b       | greater than check               |
| result = a <= b      | less-than-or-equal check         |
| result = a >= b      | greater-than-or-equal check      |
| result = a && b      | logical AND                      |
| result = a \|\| b    | logical OR                       |
| result = -a          | unary negation                   |
| result = arr[index]  | indexed array load               |
| arr[index] = val     | indexed array store              |
| result = &x          | address-of                       |
| result = *p          | pointer dereference load         |
| result = &s.member   | struct member pointer            |
| if_false x L1        | jump to L1 if x is false         |
| goto L1              | unconditional jump               |
| L1:                  | label (jump destination)         |
| param x              | push argument before call        |
| t = call f n         | call function f with n args      |
| return x             | return value from task           |
| print x              | output a value                   |
| read x               | input a value                    |
| func name:           | start of function definition     |
| end name             | end of function definition       |

To see the three address code for any program:
```bash
./codeon examples/calculator.co --tac
```

---

### Phase 5: Code Optimization  (src/optimizer.c)

We apply two optimizations to the three address code.

**Optimization 1: Constant Folding**

If both operands in an expression are constant numbers,
we calculate the result at compile time instead of at runtime.
This means the program runs faster because it does less work.

Before optimization:
```
t1 = 3 + 5
t2 = t1 * 2
```

After constant folding:
```
t1 = 8
t2 = 8 * 2   (t2 becomes 16 in next pass)
```

**Optimization 2: Dead Code Elimination**

If a temporary variable is assigned a value but never used
anywhere after that, the assignment instruction is removed.
This reduces the number of instructions the program executes.

Before:
```
t3 = 10       (t3 is never used again)
print x
```

After dead code elimination:
```
print x       (t3 = 10 removed)
```

The optimizer prints how many instructions it removed:
```
[CodeOn] Optimizer: constant folding removed 3 computations
[CodeOn] Optimizer: dead code eliminated 2 unused temps
```

---

### Phase 6: Code Generation  (src/codegen.c)

The final phase walks the AST and writes valid C code to a file
called output.c. We then use GCC to compile that C code into
a native binary executable.

We chose C as our target language because:
- Every system has GCC available
- C is close to machine code so it runs fast
- We can generate readable, understandable output

Key code generation decisions:

1. All numeric variables are stored as `double`
   because CodeOn does not have separate int/float types.

2. String variables are stored as `char[256]` so that
   `ask` (fgets) can write into them safely.

3. For the % operator we emit `fmod()` instead of `%` because
   C's `%` operator does not work with double values.

4. For the `ask` statement we emit `fgets + sscanf` instead of
   `scanf` because fgets handles newlines correctly when
   reading multiple inputs. Invalid non-numeric input causes
   a runtime error message instead of silent corruption.

5. Task definitions are written before `main()` with forward
   declarations so recursive functions work correctly.

6. String interpolation in `show` — when the string contains `{expr}`
   the code generator emits separate `printf` calls for each text
   segment and each expression, choosing `%g` for numbers and `%s`
   for string variables automatically.

7. Arrays are declared as `double name[N] = {0}` and accessed
   with `name[(int)(index)]`.

8. Struct types are written as C `struct` definitions before `main()`.
   Member access uses the `.` operator.

9. Pointer support: `&x` emits `(&x)`, `*p` emits `(*p)`, and
   assignments to `*p` emit `*p = expr`.

**Bug fix:** Variable reassignment now reads the new value from
`node->right` (matching the parser fix), so `x = expr` and `i++`/`i--`
generate correct C code.

Example — CodeOn:
```
loop i from 1 to 3 {
    show i
}
```

Generated C code (output.c):
```c
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

int main() {
    for (int i = 1; i <= 3; i++) {
        printf("%g\n", (double)i);
    }
    return 0;
}
```

---

## New Language Features (v2)

The following features were added in the current version of the compiler.

### Arrays

Declare a fixed-size array and access elements by index:

```
def scores[5]
scores[0] = 95
scores[1] = 87
show scores[0]
```

### Structs

Group related variables into a named structure:

```
struct Point { x, y }
def p
p.x = 3
p.y = 4
show p.x
```

### String Interpolation

Embed expressions directly inside a string using `{ }`:

```
def name = "Alice"
def score = 42
show "Hello {name}, your score is {score}!"
```

Output:
```
Hello Alice, your score is 42!
```

Use `{{` and `}}` to print a literal brace character.

### Increment and Decrement

```
def i = 0
i++       $ i becomes 1
i++       $ i becomes 2
i--       $ i becomes 1
show i
```

### Boolean Values

```
def flag = yes
when (flag == yes) {
    show "it is true"
}
```

### Logical Operators

```
def a = 5
def b = 10
when (a > 0 && b > 0) {
    show "both positive"
}
```

### Pointer Operations

```
def x = 42
def p = &x
show *p        $ prints 42
*p = 99
show x         $ prints 99
```

### typeof

`typeof(x)` inspects the type of a variable and returns one of three string values:

| Variable type        | typeof returns |
|----------------------|----------------|
| numeric (`def x = 5`) | `"number"`    |
| string (`def x = "hi"`) | `"string"` |
| boolean (`def x = yes`) | `"boolean"` |

```
def age   = 25
def name  = "Alice"
def flag  = yes

show typeof(age)    $ prints: number
show typeof(name)   $ prints: string
show typeof(flag)   $ prints: boolean
```

`typeof(x)` can be used anywhere an expression is expected, including inside `show`, `when`, and variable assignment:

```
def t = typeof(age)
show t              $ prints: number

when (typeof(name) == "string") {
    show "name is a string"
}
```

---

## How to Build and Run

### Build the compiler
```bash
make
```

### Compile a CodeOn program
```bash
./codeon examples/hello.co
./out
```

### Give the output binary a name
```bash
./codeon examples/fibonacci.co -o fib
./fib
```

### Show the Tokens (Phase 1 output)
```bash
./codeon examples/fibonacci.co --tokens
```

### Show the Abstract Syntax Tree (Phase 2 output)
```bash
./codeon examples/fibonacci.co --ast
```

### Show the Three Address Code (Phase 4 output)
```bash
./codeon examples/calculator.co --tac
```

### Run all examples
```bash
./codeon examples/hello.co      && ./out
./codeon examples/fibonacci.co  && ./out
./codeon examples/calculator.co && ./out
./codeon examples/loops.co      && ./out
```

### Clean build files
```bash
make clean
```

---

## Compiler Output Example

When you compile any .co file you will see all 6 phases running:

```
[CodeOn] Compiling: examples/hello.co

[CodeOn] Phase 1: Lexical Analysis  ... OK
[CodeOn] Phase 2: Syntax Analysis   ... OK
[CodeOn] Phase 3: Semantic Analysis ... OK
[CodeOn] Phase 4: Intermediate Code ... OK
[CodeOn] Phase 5: Running optimizations...
[CodeOn] Phase 5: Optimization       ... OK
[CodeOn] Phase 6: Code Generation   ... OK

[CodeOn] Generated: output.c
[CodeOn] Binary:    ./out
[CodeOn] Run with:  ./out
```

---

## Error Messages

The compiler gives clear error messages with line numbers.

### Undeclared variable
```
show z
```
```
Error line 1: variable 'z' not declared
```

### stop outside loop
```
stop
```
```
Error line 1: 'stop' used outside a loop
```

### give back outside task
```
give back 5
```
```
Error line 1: 'give back' used outside a task
```

### ask on undeclared variable
```
ask x
```
```
Error line 1: ask 'x' - variable not declared. Use 'def x = 0' first.
```

### Undeclared array access
```
show arr[0]
```
```
Error line 1: array 'arr' not declared
```

### Invalid input at runtime (ask)
```
ask x   $ user types "abc"
```
```
[CodeOn Error] Invalid input 'abc': expected a number
```

---

## Bug Fixes in v2

The following bugs were fixed in the modified source files:

| File          | Bug | Fix |
|---------------|-----|-----|
| parser.c      | `i++`, `i--`, and `x = expr` stored the new value in `node->left` instead of `node->right`, causing silent wrong-value or no-op assignments | Changed all three cases to store in `node->right` |
| semantic.c    | `NODE_REASSIGN` checked `node->left` for the right-hand expression, missing the actual value node after the parser fix | Changed to check `node->right ? node->right : node->left` |
| codegen.c     | Simple reassignment `x = expr` read from `node->left` instead of `node->right`, emitting the wrong expression into output.c | Changed to read from `node->right` |

---

## Requirements

- GCC compiler (any version)
- Linux or macOS terminal
- make utility

---

## Notes

- All CodeOn source files use the .co extension
- The `$` symbol starts a comment — everything after `$` on that line is ignored
- All numbers are stored as `double` internally
- Tasks (functions) always return a `double` value
- String variables use `char[256]` internally
- Arrays hold `double` values with zero-based integer indexing
- The compiler creates `output.c` as the intermediate C file
- GCC compiles `output.c` into the final binary named `out` (or your chosen name)
