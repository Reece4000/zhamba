// Written by art/zhamba/code.js from art/zhamba/layout.js. Don't change it here.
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
const Point kInputs[4] = {{17.f, 30.5f}, {109.f, 30.5f}, {201.f, 30.5f}, {293.f, 30.5f}};
const Point kSourceJacks[2] = {{388.f, 30.5f}, {456.f, 30.5f}}; // X and Y
const Point kTransport[3] = {{529.f, 30.5f}, {585.7f, 30.5f}, {642.4f, 30.5f}}; // clock, run, reset
const Key kKeyOrder[8] = {KEY_SHIFT, KEY_OPTION, KEY_EDIT, KEY_PLAY, KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN}; // from left to right
const Rect kKeyCaps[8] = {{8.f, 338.f, 37.5f, 24.f}, {48.5f, 338.f, 37.5f, 24.f}, {100.f, 338.f, 37.5f, 24.f}, {140.5f, 338.f, 37.5f, 24.f}, {192.f, 338.f, 37.5f, 24.f}, {232.5f, 338.f, 37.5f, 24.f}, {284.f, 338.f, 37.5f, 24.f}, {324.5f, 338.f, 37.5f, 24.f}};
const Point kKeyJacks[8] = {{26.75f, 320.f}, {67.25f, 320.f}, {118.75f, 320.f}, {159.25f, 320.f}, {210.75f, 320.f}, {251.25f, 320.f}, {302.75f, 320.f}, {343.25f, 320.f}};
const Rect kKeysArea = {6.f, 336.f, 358.f, 28.f};
const Point kOutputs[12] = {{757.f, 70.f}, {757.f, 95.f}, {757.f, 120.f}, {757.f, 145.f}, {757.f, 170.f}, {757.f, 195.f}, {757.f, 220.f}, {757.f, 245.f}, {757.f, 270.f}, {757.f, 295.f}, {757.f, 320.f}, {757.f, 345.f}};
const Point kSplitIn = {23.f, 345.f};
const Point kSplitOut[8] = {{23.f, 70.f}, {23.f, 103.3333f}, {23.f, 136.6667f}, {23.f, 170.f}, {23.f, 203.3333f}, {23.f, 236.6667f}, {23.f, 270.f}, {23.f, 303.3333f}};
constexpr Rect kSplitWindow = {6.f, 16.f, 63.f, 29.f};
// ---- The logic centre: the two knobs, a lamp for each place on their dials and one beside each jack, and the jacks: the voltages, then the gates.
const Point kKnobs[2] = {{408.f, 80.5f}, {476.f, 80.5f}};
const float kKnob = 16.2f, kLampRing = 20.5f, kDial = 32.f; // the radius of a knob, of the lamps around it, and of all of a dial
const Point kLamps[32] = {{408.f, 60.f}, {418.25f, 62.7465f}, {425.7535f, 70.25f}, {428.5f, 80.5f}, {425.7535f, 90.75f}, {418.25f, 98.2535f}, {408.f, 101.f}, {397.75f, 98.2535f}, {390.2465f, 90.75f}, {387.5f, 80.5f}, {390.2465f, 70.25f}, {397.75f, 62.7465f}, {476.f, 60.f}, {486.25f, 62.7465f}, {493.7535f, 70.25f}, {496.5f, 80.5f}, {493.7535f, 90.75f}, {486.25f, 98.2535f}, {476.f, 101.f}, {465.75f, 98.2535f}, {458.2465f, 90.75f}, {455.5f, 80.5f}, {458.2465f, 70.25f}, {465.75f, 62.7465f}, {434.f, 270.f}, {434.f, 295.f}, {434.f, 320.f}, {434.f, 345.f}, {496.f, 270.f}, {496.f, 295.f}, {496.f, 320.f}, {496.f, 345.f}};
const Point kResultJacks[8] = {{394.f, 270.f}, {394.f, 295.f}, {394.f, 320.f}, {394.f, 345.f}, {456.f, 270.f}, {456.f, 295.f}, {456.f, 320.f}, {456.f, 345.f}};
constexpr float kInside = 4.f; // the dark margin inside a display

// ---- The displays: A to D, the tempo, the pattern, the instruments, and those of the logic centre: what X is, what Y is, and what comes of them.
enum { DISPLAY_TEMPO = 4, DISPLAY_PATTERN, DISPLAY_ROWS, DISPLAY_X, DISPLAY_Y, DISPLAY_LOGIC, kDisplays };
const Rect kDisplay[10] = {{33.f, 16.f, 55.f, 29.f}, {125.f, 16.f, 55.f, 29.f}, {217.f, 16.f, 55.f, 29.f}, {309.f, 16.f, 55.f, 29.f}, {685.f, 16.f, 89.f, 29.f}, {6.f, 51.f, 358.f, 248.f}, {513.f, 51.f, 221.f, 313.f}, {404.f, 16.f, 35.f, 29.f}, {472.f, 16.f, 35.f, 29.f}, {377.f, 116.f, 130.f, 129.f}};
enum { SX = 10, SY = 20, SW = 760, SH = 340 }; // the picture that covers them all
const Area kViews[10] = {{27, 0, 47, 21}, {119, 0, 47, 21}, {211, 0, 47, 21}, {303, 0, 47, 21}, {679, 0, 81, 21}, {0, 35, 350, 240}, {507, 35, 213, 305}, {398, 0, 27, 21}, {466, 0, 27, 21}, {371, 100, 122, 121}};

// ---- Inside the pattern and the instruments' rows.
enum { BAND = 27, HEAD = 29, STEP = 12, UP = 2, FIRST = 37, LAST = 229, SAYS = 232, END = 346, PLAYS = 13, HOLDS = 20 };
enum { CX = 4, C1 = 27, C2 = 60, C3 = 86, K1 = 119, K2 = 211, K3 = 303 };
enum { ROW = 25, PAD = 2, PAST = 168, NAMES = 172 };

} // namespace layout
} // namespace zhamba
