# 13SQL Makefile
# Default: build the CLI executable. Run `make help` for targets.

# =============================================================================
# Configuration
# =============================================================================

SRC_DIR     := src
BUILD_DIR   := build
BIN_DIR     := bin
INCLUDE_DIR := include

# C (static library)
CC      := clang
CFLAGS  := -Wall -Wextra -Werror -std=c17 -O2
INCLUDE := -I$(INCLUDE_DIR)

# C++ (CLI tools)
CXX        := clang++
CXXFLAGS   := -Wall -Wextra -Werror -std=c++17 -O2
CXXINCLUDE := -I$(INCLUDE_DIR) -I$(SRC_DIR)

LIB := lib13sql.a

C_SRCS := $(shell find $(SRC_DIR) -name '*.c')
C_OBJS := $(C_SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

FORMAT_FILES := $(shell find $(SRC_DIR) \( -name '*.c' -o -name '*.h' -o -name '*.cpp' \))

all: 13sql

lib: $(LIB)

$(LIB): $(C_OBJS)
	@mkdir -p $(dir $@)
	ar rcs $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDE) -c $< -o $@

13sql: src/main.cpp src/parser/parser.cpp include/13sql.h 
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(CXXINCLUDE) src/main.cpp src/parser/parser.cpp -o $(BIN_DIR)/13sql

parser: src/parser/parser.cpp src/parser/simple_parser_main.cpp src/parser/parser.h include/13sql.h ## Build parser CLI (bin/simple_parser)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(CXXINCLUDE) src/parser/parser.cpp src/parser/simple_parser_main.cpp -o $(BIN_DIR)/simple_parser

format:
	clang-format -i $(FORMAT_FILES)

norm:
	clang-format --dry-run --Werror $(FORMAT_FILES)

memcheck: 13sql
	@echo "CREATE TABLE t; SELECT * FROM t;" | valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 $(BIN_DIR)/13sql

clean:
	rm -rf $(BUILD_DIR) $(LIB) $(BIN_DIR)

test: ## Run tests (placeholder)
	@echo "No tests wired yet. Add test runner here."

.PHONY: all lib clean format norm memcheck test help 13sql parser
