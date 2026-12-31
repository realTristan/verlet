# On Windows (MinGW) this uses the SFML files in this repository. Everywhere else it uses
# the installed SFML 2.6, e.g. from "apt install libsfml-dev"
CXXFLAGS ?= -O2 -Wall -Wextra
LDLIBS = -lsfml-graphics -lsfml-window -lsfml-system

ifeq ($(OS),Windows_NT)
SFML_INCLUDE = -I"SFML/include"
SFML_LIB = -L"SFML/lib"
endif

# The demo to run, e.g. "make DEMO=fluid"
DEMO ?=

.PHONY: all compile link execute test benchmark

all: compile link execute

compile:
	$(CXX) -std=c++20 $(CXXFLAGS) $(SFML_INCLUDE) -I"src" -c src/main.cpp -o build/main.o

link:
	$(CXX) build/main.o -o build/main $(SFML_LIB) $(LDLIBS)

execute:
	./build/main $(DEMO)

test:
	$(CXX) -std=c++20 $(CXXFLAGS) $(SFML_INCLUDE) -I"src" tests/test.cpp -o build/test $(SFML_LIB) $(LDLIBS)
	./build/test

benchmark:
	$(CXX) -std=c++20 $(CXXFLAGS) $(SFML_INCLUDE) -I"src" tests/benchmark.cpp -o build/benchmark $(SFML_LIB) $(LDLIBS)
	./build/benchmark
