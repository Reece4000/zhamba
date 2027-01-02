// Written by art/antioch/code.js from art/antioch/layout.js. Don't change it here.
#pragma once

namespace antioch {
namespace layout {

struct Rect {
	float x, y, w, h;
};
struct Point {
	float x, y;
};

// Rack's pixels: 15 to an HP, 380 high.
enum { kWidth = 450, kHeight = 380 };
const float kJack = 11.f; // the radius of a jack's ring
const float kKnob = 11.2f, kRing = 15.f, kOpen = 0.7778f; // a knob; the circle of lamps round it; how far they go to either side from the top, in half turns
enum { kControls = 14, kEntries = 5, kKeyCount = 9, kLights = 11 }; // kLights: the lamps round a knob
// in the order of the module's parameters
const char* const kNames[kControls] = {"TUNE", "FINE", "GLIDE", "START", "END", "SLICES", "SENS", "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "SHAPE", "LEVEL", "PAN"};
const Point kDials[14] = {{49.5f, 209.5f}, {49.5f, 244.5f}, {49.5f, 279.5f}, {49.5f, 314.5f}, {49.5f, 349.5f}, {347.5f, 209.5f}, {347.5f, 244.5f}, {198.5f, 209.5f}, {198.5f, 244.5f}, {198.5f, 279.5f}, {198.5f, 314.5f}, {198.5f, 349.5f}, {347.5f, 279.5f}, {347.5f, 314.5f}};
const Point kControlJacks[14] = {{17.f, 209.5f}, {17.f, 244.5f}, {17.f, 279.5f}, {17.f, 314.5f}, {17.f, 349.5f}, {315.f, 209.5f}, {315.f, 244.5f}, {166.f, 209.5f}, {166.f, 244.5f}, {166.f, 279.5f}, {166.f, 314.5f}, {166.f, 349.5f}, {315.f, 279.5f}, {315.f, 314.5f}};
const Point kInputs[5] = {{17.f, 174.5f}, {92.f, 174.5f}, {166.f, 174.5f}, {241.f, 174.5f}, {315.f, 174.5f}}; // V/OCT, GATE, VEL, SLICE, ZHAMBA
const Point kOutputs[3] = {{321.f, 349.5f}, {375.f, 349.5f}, {417.f, 349.5f}}; // ENV, L, R
const Rect kKeys[9] = {{8.f, 127.f, 45.5556f, 25.f}, {56.5556f, 127.f, 45.5556f, 25.f}, {105.1111f, 127.f, 45.5556f, 25.f}, {153.6667f, 127.f, 45.5556f, 25.f}, {202.2222f, 127.f, 45.5556f, 25.f}, {250.7778f, 127.f, 45.5556f, 25.f}, {299.3333f, 127.f, 45.5556f, 25.f}, {347.8889f, 127.f, 45.5556f, 25.f}, {396.4444f, 127.f, 45.5556f, 25.f}}; // LOAD, PLAY, forward, reverse, ping-pong, LOOP, SLICE, 1-SHOT, LEGATO
const Rect kBed = {6.f, 125.f, 438.f, 29.f};
const Point kLamps[7] = {{127.8889f, 133.6f}, {176.4444f, 133.6f}, {225.f, 133.6f}, {273.5556f, 133.6f}, {322.1111f, 133.6f}, {370.6667f, 133.6f}, {419.2222f, 133.6f}}; // on the keys from forward on

// The displays, and in them the pixels that the plugin draws, one to one of Rack's. They are all in one picture, SW to SH.
const float kInside = 4.f;
const Rect kWave = {6.f, 16.f, 438.f, 103.f};
const Rect kInputDisplays[5] = {{33.f, 160.f, 38.f, 29.f}, {108.f, 160.f, 38.f, 29.f}, {182.f, 160.f, 38.f, 29.f}, {257.f, 160.f, 38.f, 29.f}, {331.f, 160.f, 113.f, 29.f}};
const Rect kControlDisplays[14] = {{71.f, 195.f, 75.f, 29.f}, {71.f, 230.f, 75.f, 29.f}, {71.f, 265.f, 75.f, 29.f}, {71.f, 300.f, 75.f, 29.f}, {71.f, 335.f, 75.f, 29.f}, {369.f, 195.f, 75.f, 29.f}, {369.f, 230.f, 75.f, 29.f}, {220.f, 195.f, 75.f, 29.f}, {220.f, 230.f, 75.f, 29.f}, {220.f, 265.f, 75.f, 29.f}, {220.f, 300.f, 75.f, 29.f}, {220.f, 335.f, 75.f, 29.f}, {369.f, 265.f, 75.f, 29.f}, {369.f, 300.f, 75.f, 29.f}};
enum { SX = 6, SY = 16, SW = 438, SH = 348 };
enum { WAVE_X = 10, WAVE_Y = 20, WAVE_W = 430, WAVE_H = 95 };

} // namespace layout
} // namespace antioch
