CXX      ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -Wpedantic
LIB      := $(wildcard dsa/*.cpp) $(wildcard sim/*.cpp)

all: build/trafficmind

build/trafficmind: main.cpp demo/Demonstrations.cpp $(LIB)
	@mkdir -p build output
	$(CXX) $(CXXFLAGS) $^ -o $@

build/trafficmind-tests: $(wildcard tests/*.cpp) $(LIB)
	@mkdir -p build output
	$(CXX) $(CXXFLAGS) -DTRAFFICMIND_ALL_TESTS $^ -o $@

run: build/trafficmind
	./build/trafficmind
scenarios: build/trafficmind
	./build/trafficmind --scenarios
test: build/trafficmind-tests
	./build/trafficmind-tests
clean:
	rm -rf build
.PHONY: all run scenarios test clean
