# Tests hote : `make test`
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra

run_tests: tarot_core.cpp test_tarot.cpp tarot_core.hpp card.hpp
	$(CXX) $(CXXFLAGS) tarot_core.cpp test_tarot.cpp -o run_tests

.PHONY: test clean
test: run_tests
	./run_tests

clean:
	rm -f run_tests
