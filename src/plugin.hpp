#pragma once
#include <rack.hpp>

using namespace rack;

extern Plugin* pluginInstance;
extern Model* modelZhamba;
extern Model* modelZhambaSplit;

// For the splitter: the colours of the tracker that this module is, or -1.
int zhambaTheme(engine::Module* module);
