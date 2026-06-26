CC = gcc
CFLAGS = -Wall -Wextra -O2 -I./include -std=gnu11
AR = ar
SRC = $(wildcard src/*.c)
OBJ = $(patsubst src/%.c,build/%.o,$(SRC))
LIB = build/libmso.a
EXAMPLES_SRC = $(wildcard examples/*.c)
EXAMPLES_BIN = $(patsubst examples/%.c,build/example_%,$(EXAMPLES_SRC))

all: $(LIB) tests/run_tests examples

$(LIB): $(OBJ)
	@mkdir -p build
	$(AR) rcs $@ $^

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

tests/run_tests: tests/test_mso.c $(LIB)
	$(CC) $(CFLAGS) -o $@ $< -Lbuild -lmso -lm

test: tests/run_tests
	cd tests && ./run_tests

examples: $(EXAMPLES_BIN)

build/example_%: examples/%.c $(LIB)
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ $< -Lbuild -lmso -lm

clean:
	rm -rf build/ tests/run_tests

.PHONY: all test clean examples