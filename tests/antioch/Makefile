# The tests of Antioch, apart from what belongs to Rack: reading files, slicing, playing and the screen. They need a C++11 compiler and
# nothing else.
#   make -j            builds them and runs them, in six parts at once
#   make ONLY=loop     those with this in their name
#   make SAN=address,undefined    the same, with sanitizers (or SAN=thread)
CXX ?= c++
SAN ?=
comma := ,
BUILD := build/$(if $(SAN),$(subst $(comma),-,$(SAN)),plain)
CXXFLAGS += -std=c++11 -O2 -g -Wall -Wextra -Wpedantic -pthread $(if $(SAN),-fsanitize=$(SAN) -fno-sanitize-recover=all)
LDFLAGS += -pthread $(if $(SAN),-fsanitize=$(SAN))
SOURCES := $(wildcard *.cpp) $(wildcard ../../src/antioch/engine/*.cpp) $(wildcard ../../src/antioch/ui/*.cpp)
OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(notdir $(SOURCES)))
VPATH := .:../../src/antioch/engine:../../src/antioch/ui

run: $(BUILD)/tests
	@pids=; for i in 1 2 3 4 5 6; do $(BUILD)/tests $$i/6 $(ONLY) & pids="$$pids $$!"; done; \
	bad=0; for p in $$pids; do wait $$p || bad=1; done; exit $$bad

$(BUILD)/tests: $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ -o $@

$(BUILD)/%.o: %.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -rf build

.PHONY: run clean
-include $(OBJECTS:.o=.d)
