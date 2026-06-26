CC = gcc
CFLAGS = -Wall -Wextra -O2 -I./include -std=c11
AR = ar
SRC = $(wildcard src/*.c)
OBJ = $(patsubst src/%.c,build/%.o,$(SRC))
LIB = build/libbidim.a
EXAMPLES_SRC = $(wildcard examples/*.c)
EXAMPLES_BIN = $(patsubst examples/%.c,build/example_%,$(EXAMPLES_SRC))

all: $(LIB) tests/run_tests examples

$(LIB): $(OBJ)
	@mkdir -p build
	$(AR) rcs $@ $^

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

tests/run_tests: tests/test_bidim.c $(LIB)
	$(CC) $(CFLAGS) -o $@ $< -Lbuild -lbidim -lm

test: tests/run_tests
	cd tests && ./run_tests

examples: $(EXAMPLES_BIN)

build/example_%: examples/%.c $(LIB)
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ $< -Lbuild -lbidim -lm

clean:
	rm -rf build/ tests/run_tests

.PHONY: all test clean examples