CXX ?= g++
CPPFLAGS ?= -Isrc
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic

BUILD_DIR := build
MODEL := $(BUILD_DIR)/character_model
TEST := $(BUILD_DIR)/test_mesh
COMMON := src/mesh.cpp src/glb.cpp src/renderer.cpp
HEADERS := src/mesh.hpp src/renderer.hpp

.PHONY: all test run clean

all: $(MODEL)

$(MODEL): src/main.cpp $(COMMON) $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/main.cpp $(COMMON) -o $@

$(TEST): tests/test_mesh.cpp src/mesh.cpp src/glb.cpp src/mesh.hpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/test_mesh.cpp src/mesh.cpp src/glb.cpp -o $@

$(BUILD_DIR):
	mkdir -p $@

test: $(TEST)
	./$(TEST)

run: $(MODEL)
	./$(MODEL) output

clean:
	rm -rf $(BUILD_DIR) output
