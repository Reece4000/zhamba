// What the display shows: pixels, one to one of Rack's. Like the engine it knows nothing of Rack.
#pragma once
#include "../engine/Player.hpp"
#include "Layout.hpp"
#include <cstdint>

namespace antioch {

typedef uint32_t Colour; // red in the lowest byte, then green, blue and an opaque alpha

enum { kThemes = 6 }; // Zhamba's
extern const char* const kThemeNames[kThemes];
struct Palette {
	Colour bg, bg2, band, ink, mid, dim, sel, mark, rec, num, hue[12];
};
Palette palette(int theme);

struct View {
	int theme = 0;
	std::shared_ptr<const Sample> sample;
	std::string name, error; // of the file that was asked for
	bool busy = false;
	std::vector<int> cuts; // the slices that V/OCT or SLICE choose from: the first frame of each and the end of the last. Empty if it plays as a whole
	float start = 0.f, end = 1.f;
	int held = 0; // START (1) or END (2) is under the pointer

	struct Note { // one for every voice that sounds
		float place, level; // place: 0 to 1, of the sample
		int slice, voice;
		Envelope::Stage stage;
		float done; // as Envelope::done()
	};
	std::vector<Note> notes; // the one that was struck last is the last
	Envelope::Times envelope = {0.f, .5f, 1.f, .5f};
	float shape = 0.f;
	bool bending = false; // one of its controls is being moved: the wave steps back

	// What the small displays say. The inputs: a text is empty while nothing comes in.
	std::string note, velocity;
	enum { LOW = 1, HIGH = 2, kTrace = 30 };
	bool gated = false;
	uint8_t gate[kTrace] = {}; // the newest is the last: where the gate has been, LOW, HIGH or both
	int slice = -1, slices = 0; // the one that was struck last, and whether it still sounds
	bool sounds = false;
	struct Zhamba {
		bool patched = false;
		int number = -1; // of the instrument, if the cable comes from one
		std::string name;
		float volts[5] = {}; // MOD and CC1 to CC4
		bool both[5] = {}, used[5] = {}; // below 0 V too; chosen for a control
	} zhamba;
	struct Control {
		std::string value, unit, from, amount; // from: what moves it, if anything does, and by how much
		bool touched = false; // it is being turned, or the pointer is on it
		bool pointed = false; // the pointer is on its amount
	} controls[layout::kControls];
};

// Everything that the displays show, in one picture as large as the panel between the rails. Between the displays it is black.
class Screen {
public:
	Screen() : w(layout::SW * layout::SH) {}
	void draw(const View& view);
	const Colour* pixels() const { return &w[0]; }
	const Palette& colours() const { return p; }

	// What is at a pixel of the wave.
	struct Hit {
		enum Kind { NOTHING, START, END, SLICE, SOUND } kind;
		int slice;
		float place; // in the sample, 0 to 1
	};
	static Hit hit(const View& v, float x, float y);
	Colour colourOf(const View::Note& n) const { return hue(n.slice >= 0 ? n.slice : n.voice); } // its slice's, or its own if there are no slices
	enum { kColumns = layout::WAVE_W }; // Sample::draw() is to work out so many

private:
	std::vector<Colour> w;
	Palette p = palette(0);
	Colour hue(int slice) const { return p.hue[(slice * 5 + 5) % 12]; } // in an order in which no slice looks like the next
	void drawHead(const View& v);
	void drawWave(const View& v);
	void drawEnvelope(const View& v);
	void drawInputs(const View& v);
	void drawControl(int k, const View::Control& c);
};

} // namespace antioch
