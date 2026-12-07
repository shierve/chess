CXX = g++
CXXFLAGS = -std=c++20 -pthread -O3 #-finline-functions -fstrict-aliasing -ftree-vectorize -funroll-loops

# For building UCI version
OUTPUT_DIR = bin
UCI_SRC = src/uci/main-uci.cpp
NAME ?= uci

# For test
TEST_DIR = test
TEST_SRC = test/test.cpp
TEST_NAME ?= test

# For benchmark
BENCHMARK_DIR = test
BENCHMARK_SRC = test/benchmark.cpp
BENCHMARK_NAME ?= benchmark

# For main
MAIN_SRC = main.cpp
MAIN_NAME ?= chess

SOURCES := $(wildcard src/*.cpp) $(wildcard src/*/*.cpp) $(wildcard src/*/*/*.cpp)

all: uci test benchmark main

test: $(TEST_DIR)/$(TEST_NAME)
	./$<

# Tests under AddressSanitizer/UBSan: catches out-of-bounds reads that pass silently otherwise
test-asan: $(TEST_SRC) $(SOURCES)
	$(CXX) -std=c++20 -pthread -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer $< -o $(TEST_DIR)/$(TEST_NAME)-asan
	./$(TEST_DIR)/$(TEST_NAME)-asan

benchmark: $(BENCHMARK_DIR)/$(BENCHMARK_NAME)
	./$<

uci: $(OUTPUT_DIR)/$(NAME)

main: $(MAIN_NAME)

$(TEST_DIR)/$(TEST_NAME): $(TEST_SRC) $(SOURCES)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BENCHMARK_DIR)/$(BENCHMARK_NAME): $(BENCHMARK_SRC) $(SOURCES)
	$(CXX) $(CXXFLAGS) $< -o $@

$(OUTPUT_DIR)/$(NAME): $(UCI_SRC) $(SOURCES)
	@mkdir -p $(OUTPUT_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@

$(MAIN_NAME): $(MAIN_SRC) $(SOURCES)
	$(CXX) $(CXXFLAGS) $< -o $@

.PHONY: all test test-asan benchmark uci main