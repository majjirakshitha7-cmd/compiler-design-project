@echo off
echo Building CodeOn Compiler...
gcc -Wall -g main.c src/token.c src/lexer.c src/ast.c src/parser.c src/semantic.c src/intermediate.c src/optimizer.c src/codegen.c -o codeon
echo.
echo Done! Compiler is ready.
echo.
echo Usage:
echo   ./codeon examples/hello.co
echo   ./out
