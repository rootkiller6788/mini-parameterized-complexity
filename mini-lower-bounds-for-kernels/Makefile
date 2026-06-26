CC = gcc
CFLAGS = -Wall -Wextra -O2 -I./include -std=c11
AR = ar
SRC = $(wildcard src/*.c)
OBJ = $(patsubst src/%.c,build/%.o,$(SRC))
LIB = build/liblbk.a
EXAMPLES_SRC = $(wildcard examples/*.c)
EXAMPLES_BIN = $(patsubst examples/%.c,build/example_%,$(EXAMPLES_SRC))

all: $(LIB) tests/run_tests examples

$(LIB): $(OBJ)
	@mkdir -p build
	$(AR) rcs $@ $^

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

tests/run_tests: tests/test_kernel_lower_bounds.c $(LIB)
	$(CC) $(CFLAGS) -o $@ $< -Lbuild -llbk -lm

test: tests/run_tests
	./tests/run_tests

examples: $(EXAMPLES_BIN)
build/example_%: examples/%.c $(LIB)
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ $< -Lbuild -llbk -lm

clean:
	rm -rf build/ tests/run_tests

.PHONY: all test clean examples