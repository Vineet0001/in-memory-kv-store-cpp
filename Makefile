CXX ?= g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic -O2 -Iinclude
HEADERS = $(wildcard include/*.hpp)

all: kvstore_demo kvstore_tests kvstore_bench

kvstore_demo: src/main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $< -o $@

kvstore_tests: tests/test_kv_store.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $< -o $@

kvstore_bench: bench/benchmark.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $< -o $@

run: kvstore_demo
	./kvstore_demo

test: kvstore_tests
	./kvstore_tests

bench: kvstore_bench
	./kvstore_bench

clean:
	rm -f kvstore_demo kvstore_tests kvstore_bench *.exe

.PHONY: all run test bench clean
