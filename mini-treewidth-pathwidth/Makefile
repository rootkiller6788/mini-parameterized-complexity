CC = gcc
CFLAGS = -Wall -Wextra -O2 -I./include -std=c11 -fPIC
AR = ar
SRC = $(wildcard src/*.c)
OBJ = $(patsubst src/%.c,build/%.o,$(SRC))
LIB = build/libtw.a
TEST_SRC = tests/test_tw.c
TEST_BIN = tests/run_tests
EXAMPLES_SRC = $(wildcard examples/*.c)
EXAMPLES_BIN = $(patsubst examples/%.c,build/example_%,$(EXAMPLES_SRC))

all: $(LIB) $(TEST_BIN) examples

$(LIB): $(OBJ)
	@mkdir -p build
	$(AR) rcs $@ $^

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_BIN): $(TEST_SRC) $(LIB)
	@mkdir -p tests
	$(CC) $(CFLAGS) -o $@ $< -Lbuild -ltw -lm

test: $(TEST_BIN)
	./$(TEST_BIN)

examples: $(EXAMPLES_BIN)
build/example_%: examples/%.c $(LIB)
	@mkdir -p build
	$(CC) $(CFLAGS) -o $@ $< -Lbuild -ltw -lm

clean:
	rm -rf build/ tests/run_tests test.log

.PHONY: all test clean examples