# Builds the plugin. RACK_DIR is where the Rack 2 SDK was unpacked.
RACK_DIR ?= ../Rack-SDK

FLAGS += -Wall -Wextra -Wno-unused-parameter
SOURCES += $(wildcard src/*.cpp src/*/*.cpp src/*/engine/*.cpp src/*/ui/*.cpp)
DISTRIBUTABLES += res LICENSE THIRD_PARTY_NOTICES.md

include $(RACK_DIR)/plugin.mk
