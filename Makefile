# Builds the plugin. RACK_DIR is where the Rack 2 SDK was unpacked.
RACK_DIR ?= ../Rack-SDK

FLAGS += -Wall -Wextra -Wno-unused-parameter
SOURCES += $(wildcard src/*.cpp) $(wildcard src/ui/*.cpp) $(wildcard src/engine/*.cpp)
DISTRIBUTABLES += res LICENSE

include $(RACK_DIR)/plugin.mk
