// Written by art/code.js from art/layout.js. Don't change it here.
#pragma once
#include "../engine/Editor.hpp"

namespace zhamba {
namespace layout {

struct Rect {
	float x, y, w, h;
};
struct Point {
	float x, y;
};
struct Area { // a display's part of the picture that covers them all
	int x, y, w, h;
};

// ---- The panels, in Rack's pixels: 15 to an HP, 380 high. The splitter's places count from its own left edge.
enum { kWidth = 780, kSplitWidth = 75, kHeight = 380 };
const float kJack = 11.f; // the radius of a jack's ring
const Point kInputs[4] = {{17.f, 20.5f}, {109.f, 20.5f}, {201.f, 20.5f}, {293.f, 20.5f}};
const Point kTransport[3] = {{529.f, 20.5f}, {585.7f, 20.5f}, {642.4f, 20.5f}}; // clock, run, reset
const Key kKeyOrder[8] = {KEY_SHIFT, KEY_OPTION, KEY_EDIT, KEY_PLAY, KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN}; // from left to right
const Rect kKeyCaps[8] = {{8.f, 347.f, 37.5f, 25.f}, {48.5f, 347.f, 37.5f, 25.f}, {100.f, 347.f, 37.5f, 25.f}, {140.5f, 347.f, 37.5f, 25.f}, {192.f, 347.f, 37.5f, 25.f}, {232.5f, 347.f, 37.5f, 25.f}, {284.f, 347.f, 37.5f, 25.f}, {324.5f, 347.f, 37.5f, 25.f}};
const Point kKeyJacks[8] = {{26.75f, 329.f}, {67.25f, 329.f}, {118.75f, 329.f}, {159.25f, 329.f}, {210.75f, 329.f}, {251.25f, 329.f}, {302.75f, 329.f}, {343.25f, 329.f}};
const Rect kKeysArea = {6.f, 345.f, 358.f, 29.f};
const Point kOutputs[12] = {{757.f, 59.f}, {757.f, 86.f}, {757.f, 113.f}, {757.f, 140.f}, {757.f, 167.f}, {757.f, 194.f}, {757.f, 221.f}, {757.f, 248.f}, {757.f, 275.f}, {757.f, 302.f}, {757.f, 329.f}, {757.f, 356.f}};
const Point kSplitIn = {23.f, 356.f};
const Point kSplitOut[8] = {{23.f, 59.f}, {23.f, 95.f}, {23.f, 131.f}, {23.f, 167.f}, {23.f, 203.f}, {23.f, 239.f}, {23.f, 275.f}, {23.f, 311.f}};
const Rect kSplitWindow = {6.f, 6.f, 63.f, 29.f};
// ---- The logic centre: the two knobs, a lamp for each place on their dials and one beside each jack, and the jacks: the voltages, then the gates.
const Point kKnobs[2] = {{410.25f, 71.5f}, {474.75f, 71.5f}};
const float kKnob = 16.2f, kLampRing = 20.5f, kDial = 32.f; // the radius of a knob, of the lamps around it, and of all of a dial
const Point kLamps[32] = {{410.25f, 51.f}, {420.5f, 53.7465f}, {428.0035f, 61.25f}, {430.75f, 71.5f}, {428.0035f, 81.75f}, {420.5f, 89.2535f}, {410.25f, 92.f}, {400.f, 89.2535f}, {392.4965f, 81.75f}, {389.75f, 71.5f}, {392.4965f, 61.25f}, {400.f, 53.7465f}, {474.75f, 51.f}, {485.f, 53.7465f}, {492.5035f, 61.25f}, {495.25f, 71.5f}, {492.5035f, 81.75f}, {485.f, 89.2535f}, {474.75f, 92.f}, {464.5f, 89.2535f}, {456.9965f, 81.75f}, {454.25f, 71.5f}, {456.9965f, 61.25f}, {464.5f, 53.7465f}, {435.f, 275.f}, {435.f, 302.f}, {435.f, 329.f}, {435.f, 356.f}, {497.f, 275.f}, {497.f, 302.f}, {497.f, 329.f}, {497.f, 356.f}};
const Point kResultJacks[8] = {{395.f, 275.f}, {395.f, 302.f}, {395.f, 329.f}, {395.f, 356.f}, {457.f, 275.f}, {457.f, 302.f}, {457.f, 329.f}, {457.f, 356.f}};
const float kInside = 4.f; // the dark margin inside a display

// ---- The displays: A to D, the tempo, the pattern, the instruments, and the two of the logic centre: what X and Y are, and what comes of them.
enum { DISPLAY_TEMPO = 4, DISPLAY_PATTERN, DISPLAY_ROWS, DISPLAY_SOURCES, DISPLAY_LOGIC, kDisplays };
const Rect kDisplay[9] = {{33.f, 6.f, 55.f, 29.f}, {125.f, 6.f, 55.f, 29.f}, {217.f, 6.f, 55.f, 29.f}, {309.f, 6.f, 55.f, 29.f}, {685.f, 6.f, 49.f, 29.f}, {6.f, 41.f, 358.f, 265.f}, {513.f, 41.f, 221.f, 333.f}, {378.f, 6.f, 129.f, 29.f}, {378.f, 108.f, 129.f, 143.f}};
enum { SX = 10, SY = 10, SW = 720, SH = 360 }; // the picture that covers them all
const Area kViews[9] = {{27, 0, 47, 21}, {119, 0, 47, 21}, {211, 0, 47, 21}, {303, 0, 47, 21}, {679, 0, 41, 21}, {0, 35, 350, 257}, {507, 35, 213, 325}, {372, 0, 121, 21}, {372, 102, 121, 135}};

// ---- Inside the pattern and the instruments' rows.
enum { BAND = 27, HEAD = 29, STEP = 13, UP = 2, FIRST = 37, LAST = 245, SAYS = 248, END = 346, PLAYS = 13, HOLDS = 20 };
enum { CX = 4, C1 = 27, C2 = 60, C3 = 86, K1 = 119, K2 = 211, K3 = 303 };
enum { ROW = 27, PAST = 168, NAMES = 172 };

} // namespace layout
} // namespace zhamba
