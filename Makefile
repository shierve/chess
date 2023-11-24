CXX = g++
CXXFLAGS = -std=c++20 -O3 -finline-functions -finline-functions-called-once -fstrict-aliasing -ftree-vectorize -funroll-loops -march=native
OUTPUT_DIR = bin

# For building UCI version
UCI_SRC = src/uci/main-uci.cpp
NAME ?= test

# For testing version
TEST_SRC = main.cpp
TEST_NAME ?= chess

all: uci test

uci: $(OUTPUT_DIR)/$(NAME)

test: $(TEST_NAME)

$(OUTPUT_DIR)/$(NAME): $(UCI_SRC)
	@mkdir -p $(OUTPUT_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@

$(TEST_NAME): $(TEST_SRC)
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -rf $(OUTPUT_DIR) $(TEST_NAME)

.PHONY: all uci test clean