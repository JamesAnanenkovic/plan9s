CC = gcc
CFLAGS = -Wall -Wextra -std=c99
SRC = src/main.c src/lexer.c src/parser.c src/ast.c src/codegen.c
OUT = plan8s

all: $(OUT)

$(OUT): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(OUT)

test: $(OUT)
	./$(OUT) examples/hello.p8

.PHONY: all clean test
