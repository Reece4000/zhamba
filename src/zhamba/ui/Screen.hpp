// What the displays show: one picture of whole pixels that covers all nine of them. It knows nothing of Rack or of how the
// picture gets onto the panel.
#pragma once
#include "../engine/Editor.hpp"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace zhamba {

typedef uint32_t Colour; // red in the lowest byte, then green, blue and an opaque alpha

struct Palette {
	// ground, lighter ground, lightest ground, writing, quieter writing, quietest writing, chosen, marked, recording, playing
	Colour bg, bg2, band, ink, mid, dim, sel, mark, rec, play;
	Colour inst[kInstruments];
	Colour num, faint; // worked out from the others
};
Palette palette(int theme);
int smallWidth(const std::string& s);
void drawSmall(Colour* pixels, int width, int height, const std::string& s, int x, int y, Colour c); // onto any picture

class Screen {
public:
	Screen();
	const Colour* pixels() const { return &b[0]; }
	const Palette& colours() const { return p; }

	// What the engine has told since the last time.
	void step(const StepShown& s);
	void lane(const LaneRow& l);
	void trace(const View& v); // seventy-five times a second: the inputs' past

	// The time is in milliseconds, from any start.
	void draw(const Editor& editor, const View& view, double now);

	// Where a click goes.
	struct Hit {
		enum Kind { NOTHING, CELL, SCREEN, INSTRUMENT, PICK };
		Kind kind;
		int x, y, w, h, a, b;
	};
	Hit hitAt(int x, int y) const;

private:
	struct Bounds {
		int x, y, w, h;
	};
	struct Playing {
		int track;
		const View::TrackView* at;
	};
	std::vector<Colour> b;
	std::vector<Hit> hits;
	Palette p;
	int theme = -1;
	Bounds v; // the display that is being drawn
	const Editor* ed = nullptr;
	const View* st = nullptr;
	const uint8_t* m = nullptr; // the song
	double t = 0., lastT = 0.;

	// the cursor glides to where it goes
	Colour rest = 0, far = 0, farMuted = 0; // the grounds of a cell that plays in the song: how far its chain has got, and the rest
	bool hasTarget = false, gliding = false;
	int glideScreen = 0;
	double cx = 0., cy = 0., cw = 0., ch = 0.;
	bool hasSelection = false;
	Bounds selected; // x and y of both corners
	int rowLength = 0;

	// the past
	enum { kLanes = 240, kTrace = 150, kStepsShown = kPhrases * kSteps };
	std::vector<LaneRow> lanes; // a ring
	int laneCount = 0;
	std::vector<StepShown> shown; // the last playing of every step
	std::vector<bool> wasShown;
	float traces[4][kTrace];
	int traceCount[4] = {};
	uint8_t readCount[kSources] = {};
	double readAt[kSources];
	double lowest = 48., highest = 60.; // what the lines of X and Y lie between
	bool riding = false;
	double ride[2] = {}; // their letters, on the way to where the lines are
	bool hasMiddle[kInstruments] = {};
	double middle[kInstruments] = {};
	std::unordered_map<uint64_t, Colour> tones; // worked out once

	void setView(int display);
	void rect(int x, int y, int w, int h, Colour c);
	void big(const std::string& s, int x, int y, Colour c);
	int small(const std::string& s, int x, int y, Colour c);
	void smallRight(const std::string& s, int x, int y, Colour c) { small(s, x - smallWidth(s), y, c); }
	void hit(int x, int y, int w, int h, Hit::Kind kind, int a, int b);
	bool held(Key k) const { return ed->isHeld(k); }
	bool anyHeld() const;
	bool isMuted(int track) const { return ed->muted >> track & 1; }

	void cursor(int x, int y, int w, int h);
	void drawCursor();
	void invert(int x, int y, int w, int h, Colour c, const Bounds* except);
	void drawSelection();

	void input(int k);
	void tempo();
	void header();
	struct Head {
		const char* text;
		int x;
	};
	void heads(const std::vector<Head>& l);
	static int rowY(int r);
	void rowGround(int r, bool on, Colour c, int y);
	bool isSelected(int r, int c) const;
	void cellBox(int r, int c, int x, int w, int shownRow = -1);
	std::vector<Playing> playing() const;
	void playhead(int x, int y, bool isMuted);
	int chainLength(int chain) const;
	void song();
	void chain();
	void phrase();
	void commands(int off, int y, int r, int firstColumn, const StepShown* live);
	void table();
	void groove();
	int field(const Editor::Field& f, int r, int c, int x, int y, Colour col);
	void instrument();
	void mods();
	void project();
	void picker();
	void status();
	bool keysDo();
	Colour tone(Colour ground, Colour c, double level, double all);
	void instruments();
	std::string nameOf(int i) const;
	bool isMutedInstrument(int i) const;
	int laneColumns() const;
	const LaneRow* laneAt(int x) const;
	Colour colourOf(int source, int inst) const;
	void source(int i);
	void logic();
};

// The lamps of the logic centre: a light from 0 to 1 and its colour for each of layout::kLamps. The ones around a knob show
// what each source does, and the one that X or Y is stays on: with a CV that isn't where the knob stands.
class Lamps {
public:
	struct Lamp {
		float light;
		Colour colour;
	};
	enum { DIALS = 2, PLACES = 12, VOLTS = DIALS * PLACES, GATES = VOLTS + kResults, kLamps = GATES + kResults };
	const Lamp& operator[](int i) const { return lamps[i]; }
	void update(const Editor& editor, const View& view, double now); // milliseconds
	static int sourceAt(int place) { return isTrack(place) ? place : place - kTracks + SOURCE_A; } // around a dial: 0 to 7, A to D

private:
	Lamp lamps[kLamps] = {};
	float glow[kLamps] = {};
	uint8_t strikes[kSources] = {};
	bool on[kSources] = {};
	float shown[kResults] = {}; // volts
	uint8_t rises[kResults] = {};
	double last = -1e9;
};

} // namespace zhamba
