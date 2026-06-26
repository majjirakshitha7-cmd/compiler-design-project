# Makefile - CodeOn Compiler (6 Phase)

CC    = gcc
FLAGS = -Wall -g

SRCS = main.c \
       src/token.c \
       src/lexer.c \
       src/ast.c \
       src/parser.c \
       src/semantic.c \
       src/intermediate.c \
       src/optimizer.c \
       src/codegen.c

all: codeon

codeon: $(SRCS)
	$(CC) $(FLAGS) $(SRCS) -o codeon

clean:
	rm -f codeon output.c out
