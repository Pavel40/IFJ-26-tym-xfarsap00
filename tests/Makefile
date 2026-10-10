# IFJ26 Compiler
# tests/Makefile
# Authors:
#	- Pavel Farsa (xfarsap00)

# Compiler options
CC = gcc
CFLAGS = -Wall -Wextra -g -fsanitize=address
LDLIBS = -lcriterion
CRITERION_LIB_DIR ?= /usr/local/lib

TEST_SOURCES = $(wildcard unit/*.c)
SRC_SOURCES = $(filter-out ../src/main.c,$(wildcard ../src/*.c))

.PHONY: test clean

# Default target, compiles and runs all tests
test: build/tests
	./build/tests

# Compiles all unit tests into a single executable
build/tests: $(TEST_SOURCES) $(SRC_SOURCES) $(wildcard ../src/*.h) Makefile
	mkdir -p build
	$(CC) $(CFLAGS) -I../src $(TEST_SOURCES) $(SRC_SOURCES) -o $@ $(LDFLAGS) \
		-L$(CRITERION_LIB_DIR) -Wl,-rpath,$(CRITERION_LIB_DIR) $(LDLIBS)

clean:
	rm -rf build

