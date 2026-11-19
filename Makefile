# IFJ26 Compiler
# Makefile
# Authors:
# 	- Jindřich Šmíd (xsmidji00)
#	- Pavel Farsa (xfarsap00)

# Compiler options
CC = gcc
CFLAGS = -Wall -Wextra -std=c17

ifdef DEBUG
CFLAGS += -g -fsanitize=address
endif

# Dir variables
BUILD_DIR = build
DOCS_DIR = docs
SRC_DIR = src

# File variables
EXE_FILE = compiler
DOC_FILE = dokumentace.pdf
DOC_CONF = build.yaml
ZIP_FILE = ifj26-project.zip
ZIP_FILES = $(wildcard $(SRC_DIR)/*.c $(SRC_DIR)/*.h) Makefile $(DOC_FILE) rozdeleni rozsireni

# Object files
OBJ_FILES = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(wildcard $(SRC_DIR)/*.c))

# Variable with all files that are possible to generate
TARGETS = $(EXE_FILE) $(DOC_FILE) $(ZIP_FILE) $(BUILD_DIR)

.PHONY: build doc zip clean format

# Default target that ONLY compiles the program from the source code
build: $(EXE_FILE)

# Program compilation
$(EXE_FILE): $(OBJ_FILES)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c $(wildcard $(SRC_DIR)/*.h)
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Generate documentation (requires `pandoc` installed)
doc: $(DOC_FILE)

$(DOC_FILE): $(DOCS_DIR)/$(DOC_CONF) $(DOCS_DIR)/metadata.yaml $(wildcard $(DOCS_DIR)/*.md)
	cd $(DOCS_DIR) && pandoc -d $(DOC_CONF)
	mv $(DOCS_DIR)/$(DOC_FILE) .

zip: doc $(ZIP_FILES)
	rm -f $(ZIP_FILE)
	# -9 = maximum compression
	zip -9 $(ZIP_FILE) $(ZIP_FILES)

# Format all source code files
format:
	find src tests -type f \( -name '*.c' -o -name '*.h' \) -exec clang-format -i {} +

# Remove ALL generated files
clean:
	rm -rf $(TARGETS)

