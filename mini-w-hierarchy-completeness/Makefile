CC = gcc
CFLAGS = -Wall -Wextra -O2 -I./include -std=c11
AR = ar
SRC = $(wildcard src/*.c)
OBJ = $(patsubst src/%.c,build/%.o,$(SRC))
LIB = build/libwh.a
EXAMPLES_SRC = $(wildcard examples/*.c)
EXAMPLES_BIN = $(patsubst examples/%.c,build/example_%,$(EXAMPLES_SRC))

all: $(LIB) tests/run_tests examples

$(LIB): $(OBJ)
	@mkdir -p build
	$(AR) rcs $@ $^

build/%.o: src/%.c include/*.h
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

tests/run_tests: tests/test_wh.c $(LIB)
	$(CC) $(CFLAGS) -o $@ $< -Lbuild -lwh -lm

test: tests/run_tests
	./tests/run_tests

examples: $(EXAMPLES_BIN)

build/example_%: examples/%.c $(LIB)
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ $< -Lbuild -lwh -lm

clean:
	rm -rf build/ tests/run_tests

.PHONY: all test clean examples