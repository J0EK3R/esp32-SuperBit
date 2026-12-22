# Host unit tests of the esp32-SuperBit library: `make -C test` builds and runs them with g++.
# No Arduino core is needed: test/stubs provides the tiny fake Arduino/Wire API.
# *_esp32.cpp files (RMT writer) call real core functions and are not part of the host build.

CXX      ?= g++
SRC_DIR  := ../src
SRCS     := $(filter-out %_esp32.cpp,$(wildcard $(SRC_DIR)/*.cpp))
TESTS    := $(filter-out test_main.cpp,$(wildcard test_*.cpp))
STUBS    := stubs/stubs.cpp test_main.cpp
BUILD    := build
CXXFLAGS := -std=c++11 -DARDUINO=10800 -g -O0 -Wall -Wextra -Werror -Istubs -I$(SRC_DIR)

all: run

$(BUILD)/run_tests: $(SRCS) $(TESTS) $(STUBS) $(wildcard $(SRC_DIR)/*.h) test_main.h stubs/Arduino.h stubs/Wire.h
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(SRCS) $(TESTS) $(STUBS) -o $@

run: $(BUILD)/run_tests
	./$(BUILD)/run_tests

clean:
	rm -rf $(BUILD)

.PHONY: all run clean
