CXX = g++
CXXFLAGS = -std=c++20 -O3 -finline-functions -fstrict-aliasing -ftree-vectorize -funroll-loops
OUTPUT_DIR = bin

# For building UCI version
UCI_SRC = src/uci/main-uci.cpp
NAME ?= test

# For testing version
TEST_SRC = main.cpp
TEST_NAME ?= chess

SOURCES := $(wildcard *.cpp) $($wildcard */*.cpp) $(wildcard */*/*.cpp)

all: uci test

uci: $(OUTPUT_DIR)/$(NAME)

test: $(TEST_NAME)

$(OUTPUT_DIR)/$(NAME): $(UCI_SRC) $(SOURCES)
	@mkdir -p $(OUTPUT_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@

$(TEST_NAME): $(TEST_SRC) $(SOURCES)
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -rf $(OUTPUT_DIR) $(TEST_NAME)

.PHONY: all uci test clean