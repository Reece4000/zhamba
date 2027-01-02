#pragma once
#include <rack.hpp>
#include "zhamba/engine/Repeat.hpp"

using namespace rack;

extern Plugin* pluginInstance;
extern Model* modelZhamba;
extern Model* modelZhambaSplit;
extern Model* modelAntioch;

extern zhamba::RepeatTimes repeatTimes; // set in the tracker's menu, kept in Rack's settings

// The colours of the tracker that this module is, or -1.
int zhambaTheme(engine::Module* module);
