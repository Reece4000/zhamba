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
enum { kWidth = 750, kSplitWidth = 75, kHeight = 380 };
const float kJack = 11.f; // the radius of a jack's ring
const Point kInputs[4] = {{17.f, 30.5f}, {110.f, 30.5f}, {203.f, 30.5f}, {296.f, 30.5f}};
const Point kSourceJacks[2] = {{393.f, 30.5f}, {461.f, 30.5f}}; // X and Y
const Point kTransport[3] = {{534.f, 30.5f}, {588.2f, 30.5f}, {642.4f, 30.5f}}; // clock, run, reset
const Key kKeyOrder[8] = {KEY_SHIFT, KEY_OPTION, KEY_EDIT, KEY_PLAY, KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN}; // from left to right
const Rect kKeyCaps[8] = {{8.f, 338.f, 38.f, 24.f}, {49.f, 338.f, 38.f, 24.f}, {101.f, 338.f, 38.f, 24.f}, {142.f, 338.f, 38.f, 24.f}, {194.f, 338.f, 38.f, 24.f}, {235.f, 338.f, 38.f, 24.f}, {287.f, 338.f, 38.f, 24.f}, {328.f, 338.f, 38.f, 24.f}};
const Point kKeyJacks[8] = {{27.f, 320.f}, {68.f, 320.f}, {120.f, 320.f}, {161.f, 320.f}, {213.f, 320.f}, {254.f, 320.f}, {306.f, 320.f}, {347.f, 320.f}};
const Rect kKeysArea = {6.f, 336.f, 362.f, 28.f};
const Point kOutputs[12] = {{727.f, 70.f}, {727.f, 95.f}, {727.f, 120.f}, {727.f, 145.f}, {727.f, 170.f}, {727.f, 195.f}, {727.f, 220.f}, {727.f, 245.f}, {727.f, 270.f}, {727.f, 295.f}, {727.f, 320.f}, {727.f, 345.f}};
const Point kSplitIn = {23.f, 345.f};
const Point kSplitOut[8] = {{23.f, 70.f}, {23.f, 103.3333f}, {23.f, 136.6667f}, {23.f, 170.f}, {23.f, 203.3333f}, {23.f, 236.6667f}, {23.f, 270.f}, {23.f, 303.3333f}};
constexpr Rect kSplitWindow = {6.f, 16.f, 63.f, 29.f};
// ---- The logic centre: the two knobs, a lamp for each place on their dials and one beside each jack, and the jacks: the voltages, then the gates.
const Point kKnobs[2] = {{413.f, 80.5f}, {481.f, 80.5f}};
const float kKnob = 16.2f, kLampRing = 20.5f, kDial = 32.f; // the radius of a knob, of the lamps around it, and of all of a dial
const Point kLamps[32] = {{413.f, 60.f}, {423.25f, 62.7465f}, {430.7535f, 70.25f}, {433.5f, 80.5f}, {430.7535f, 90.75f}, {423.25f, 98.2535f}, {413.f, 101.f}, {402.75f, 98.2535f}, {395.2465f, 90.75f}, {392.5f, 80.5f}, {395.2465f, 70.25f}, {402.75f, 62.7465f}, {481.f, 60.f}, {491.25f, 62.7465f}, {498.7535f, 70.25f}, {501.5f, 80.5f}, {498.7535f, 90.75f}, {491.25f, 98.2535f}, {481.f, 101.f}, {470.75f, 98.2535f}, {463.2465f, 90.75f}, {460.5f, 80.5f}, {463.2465f, 70.25f}, {470.75f, 62.7465f}, {439.f, 270.f}, {439.f, 295.f}, {439.f, 320.f}, {439.f, 345.f}, {501.f, 270.f}, {501.f, 295.f}, {501.f, 320.f}, {501.f, 345.f}};
const Point kResultJacks[8] = {{399.f, 270.f}, {399.f, 295.f}, {399.f, 320.f}, {399.f, 345.f}, {461.f, 270.f}, {461.f, 295.f}, {461.f, 320.f}, {461.f, 345.f}};
constexpr float kInside = 4.f; // the dark margin inside a display

// ---- The displays: A to D, the tempo, the pattern, the instruments, and those of the logic centre: what X is, what Y is, and what comes of them.
enum { DISPLAY_TEMPO = 4, DISPLAY_PATTERN, DISPLAY_ROWS, DISPLAY_X, DISPLAY_Y, DISPLAY_LOGIC, kDisplays };
const Rect kDisplay[10] = {{33.f, 16.f, 56.f, 29.f}, {126.f, 16.f, 56.f, 29.f}, {219.f, 16.f, 56.f, 29.f}, {312.f, 16.f, 56.f, 29.f}, {685.f, 16.f, 59.f, 29.f}, {6.f, 51.f, 362.f, 248.f}, {518.f, 51.f, 186.f, 313.f}, {409.f, 16.f, 35.f, 29.f}, {477.f, 16.f, 35.f, 29.f}, {382.f, 116.f, 130.f, 129.f}};
enum { SX = 10, SY = 20, SW = 730, SH = 340 }; // the picture that covers them all
const Area kViews[10] = {{27, 0, 48, 21}, {120, 0, 48, 21}, {213, 0, 48, 21}, {306, 0, 48, 21}, {679, 0, 51, 21}, {0, 35, 354, 240}, {512, 35, 178, 305}, {403, 0, 27, 21}, {471, 0, 27, 21}, {376, 100, 122, 121}};

// ---- Inside the pattern and the instruments' rows.
enum { BAND = 27, HEAD = 29, STEP = 12, UP = 2, FIRST = 37, LAST = 229, SAYS = 232, END = 350, PLAYS = 13, HOLDS = 20 };
enum { CX = 4, C1 = 27, C2 = 60, C3 = 86, K1 = 120, K2 = 213, K3 = 306 };
enum { ROW = 25, PAD = 2, PAST = 133, NAMES = 137 };

} // namespace layout
} // namespace zhamba
