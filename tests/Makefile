# The engine's tests. They need a C++11 compiler and nothing else.
#   make            builds and runs them
#   make SAN=address,undefined    the same, with sanitizers (or SAN=thread)
CXX ?= c++
SAN ?=
BUILD := build/$(if $(SAN),$(subst $(comma),-,$(SAN)),plain)
comma := ,
CXXFLAGS += -std=c++11 -O2 -g -Wall -Wextra -Wpedantic -pthread $(if $(SAN),-fsanitize=$(SAN) -fno-sanitize-recover=all)
LDFLAGS += -pthread $(if $(SAN),-fsanitize=$(SAN))
SOURCES := $(wildcard *.cpp) $(wildcard ../src/engine/*.cpp)
OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(notdir $(SOURCES)))
VPATH := .:../src/engine

run: $(BUILD)/tests
	$(BUILD)/tests $(ONLY)

$(BUILD)/tests: $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ -o $@

$(BUILD)/%.o: %.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -rf build

.PHONY: run clean
-include $(OBJECTS:.o=.d)
