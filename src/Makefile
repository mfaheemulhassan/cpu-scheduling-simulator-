# Makefile for P19 CPU Scheduling Simulator (CS 216L)
# Usage: make | make tests | make sanitize | make clean

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Iinclude

LIB_SRCS := $(filter-out src/main.cpp,$(wildcard src/*.cpp))
ALL_SRCS := $(wildcard src/*.cpp)
TESTS    := test_structures test_schedulers test_partb

all: scheduler generate_dataset

scheduler: $(ALL_SRCS)
	$(CXX) $(CXXFLAGS) $(ALL_SRCS) -o $@

generate_dataset: data/generate_dataset.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

test_%: src/tests/test_%.cpp $(LIB_SRCS)
	$(CXX) $(CXXFLAGS) $< $(LIB_SRCS) -o $@

tests: $(TESTS)
	./test_structures
	./test_schedulers
	./test_partb

test_%_san: src/tests/test_%.cpp $(LIB_SRCS)
	$(CXX) $(CXXFLAGS) -g -fsanitize=address,undefined $< $(LIB_SRCS) -o $@

sanitize: test_structures_san test_schedulers_san test_partb_san
	./test_structures_san
	./test_schedulers_san
	./test_partb_san

clean:
	rm -f scheduler generate_dataset $(TESTS) test_*_san *.o *.exe

.PHONY: all tests sanitize clean
