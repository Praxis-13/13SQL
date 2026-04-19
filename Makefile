CXX         := g++
CC          := gcc
SRC_DIR     := src
BUILD_DIR   := build
BIN_DIR     := bin
INCLUDE_DIR := include
TARGET      := 13sql

PREFIX      ?= /usr/local
BIN_INSTALL := $(PREFIX)/bin
INC_INSTALL := $(PREFIX)/include
INSTALL_HEADERS      := $(INCLUDE_DIR)/13sql.h
INSTALL_PARSER_HEADERS := $(SRC_DIR)/parser/sql_grammar.h $(SRC_DIR)/parser/sql_syntax.h $(SRC_DIR)/parser/parser.h $(SRC_DIR)/parser/tokenizer.h

CXXFLAGS  := -Wall -Wextra -Werror -pedantic -std=c++17
CFLAGS    := -Wall -Wextra -Werror -pedantic -std=c17
INCLUDES  := -I$(INCLUDE_DIR) -I$(SRC_DIR)

RELEASE_FLAGS := -O2 -DNDEBUG
DEBUG_FLAGS   := -g -O0 \
                 -fsanitize=address -fsanitize=undefined \
                 -fno-omit-frame-pointer
DEBUG_LDFLAGS := -fsanitize=address -fsanitize=undefined


LIB_SRCS := $(shell find $(SRC_DIR) -name '*.cpp' \
               ! -name 'main.cpp' ! -name 'simple_parser_main.cpp')
C_SRCS   := $(shell find $(SRC_DIR) -name '*.c')

MAIN_SRCS     := $(SRC_DIR)/main.cpp $(LIB_SRCS)
RELEASE_OBJS  := $(MAIN_SRCS:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/release/%.o) $(C_SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/release/%.o)
DEBUG_OBJS    := $(MAIN_SRCS:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/debug/%.o) $(C_SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/debug/%.o)
ALL_DEPS      := $(RELEASE_OBJS:.o=.d) $(DEBUG_OBJS:.o=.d)

FORMAT_FILES := $(shell find $(SRC_DIR) $(INCLUDE_DIR) \
                   \( -name '*.cpp' -o -name '*.h' -o -name '*.c' \))
TIDY_SRCS    := $(shell find $(SRC_DIR) -name '*.cpp')

all: $(BIN_DIR)/$(TARGET)
	@echo "[release] Build complete: $(BIN_DIR)/$(TARGET)"

$(BIN_DIR)/$(TARGET): $(RELEASE_OBJS)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(RELEASE_FLAGS) $^ -o $@

debug: $(BIN_DIR)/$(TARGET)-debug
	@echo "[debug] Build complete (ASan + UBSan): $(BIN_DIR)/$(TARGET)-debug"

$(BIN_DIR)/$(TARGET)-debug: $(DEBUG_OBJS)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(DEBUG_FLAGS) $(DEBUG_LDFLAGS) $^ -o $@

$(BUILD_DIR)/release/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(RELEASE_FLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

$(BUILD_DIR)/debug/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEBUG_FLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

$(BUILD_DIR)/release/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(RELEASE_FLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

$(BUILD_DIR)/debug/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEBUG_FLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

-include $(ALL_DEPS)

run: all
	@./$(BIN_DIR)/$(TARGET) $(ARGS)

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)

install: all
	@mkdir -p $(BIN_INSTALL) $(INC_INSTALL)/parser
	install -m 755 $(BIN_DIR)/$(TARGET) $(BIN_INSTALL)/
	install -m 644 $(INSTALL_HEADERS) $(INC_INSTALL)/
	install -m 644 $(INSTALL_PARSER_HEADERS) $(INC_INSTALL)/parser/
	@echo "Installed $(TARGET) to $(BIN_INSTALL); headers to $(INC_INSTALL)"

uninstall:
	rm -f $(BIN_INSTALL)/$(TARGET)
	rm -f $(INC_INSTALL)/13sql.h
	rm -f $(INC_INSTALL)/parser/sql_grammar.h $(INC_INSTALL)/parser/sql_syntax.h $(INC_INSTALL)/parser/parser.h $(INC_INSTALL)/parser/tokenizer.h
	@echo "Uninstalled $(TARGET) and headers from $(PREFIX)"

format:
	clang-format -i $(FORMAT_FILES)

tidy:
	@if command -v clang-tidy >/dev/null 2>&1; then \
		clang-tidy $(TIDY_SRCS) -- $(CXXFLAGS) $(INCLUDES); \
	else \
		echo "clang-tidy not found; install it (e.g. apt install clang-tidy) to run static analysis."; \
	fi

help:
	@echo "Targets:"
	@echo "  make                    Build release (default)"
	@echo "  make debug              Build with ASan + UBSan sanitizers"
	@echo "  make run                Build release and execute (ARGS=file.sql)"
	@echo "  make test               Build release and run all tests"
	@echo "  make test_beffer_pool   Build and run BuuferPool test"
	@echo "  make clean              Remove all generated files"
	@echo "  make format             Run clang-format on all source files"
	@echo "  make tidy               Run clang-tidy static analysis"
	@echo "  make install            Install binary and headers (PREFIX=$(PREFIX)) and don't forget sudo\n"

	@echo "  make uninstall          Remove installed files"
	@echo "  make help               Show this message"

.PHONY: all debug run clean install uninstall format tidy help

# ==============================
# Test section
# ==============================


TEST_DIR := tests

TEST_BUFFER_POOL_SRC := $(TEST_DIR)/test_buffer_pool.cpp
TEST_BUFFER_POOL_BIN := $(BIN_DIR)/test_buffer_pool

test-buffer-pool: $(TEST_BUFFER_POOL_BIN)
	@./$(TEST_BUFFER_POOL_BIN)

$(TEST_BUFFER_POOL_BIN): $(TEST_BUFFER_POOL_SRC) $(SRC_DIR)/storage_engine/buffer_pool.cpp
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(DEBUG_FLAGS) $(DEBUG_LDFLAGS) $(INCLUDES) \
		$(TEST_BUFFER_POOL_SRC) $(SRC_DIR)/storage_engine/buffer_pool.cpp \
		-o $(TEST_BUFFER_POOL_BIN)

test: test-buffer-pool

.PHONY: all debug run clean install uninstall format tidy help test test-buffer-pool
