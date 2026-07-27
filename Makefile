# Tests hote des moteurs embarques : `make test`
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
CORE = components/tarot_core
AI   = components/tarot_ai
.PHONY: test clean
test:
	$(CXX) $(CXXFLAGS) -I$(CORE) $(CORE)/tarot_core.cpp $(CORE)/test_tarot.cpp -o run_core && ./run_core
	$(CXX) $(CXXFLAGS) -I$(CORE) -I$(AI) $(CORE)/tarot_core.cpp $(AI)/tarot_ai.cpp $(AI)/test_ai.cpp -o run_ai && ./run_ai
clean:
	rm -f run_core run_ai
