// Plays a sample: up to sixteen notes, and one more for the PLAY key and clicks on the display. It knows nothing of Rack.
//
// Nothing in here may click, whatever is moved while it plays. There are four ways of seeing to that:
//  - Where the sound has to jump (a new note on one that still sounds, the end of a loop, another sample) the old place plays on
//    and fades away under the new one. That is a Tail.
//  - Where it only turns round (ping-pong, REVERSE) it slows down, stops and comes back, as a record does.
//  - It is faded out before the end of its part, however that end is moved, and in where a part doesn't begin in silence.
//  - Levels, pan, sustain and shape go to a new value smoothly.
// START and END can therefore be moved at any time and by any voltage: a note that plays follows the END at once, and the START
// when it comes round to it again.
#pragma once
#include "Envelope.hpp"
#include "Handoff.hpp"
#include "Sample.hpp"
#include <atomic>

namespace antioch {

enum { kVoices = 16, PREVIEW = kVoices, kAllVoices };
enum Direction { FORWARD, REVERSE, PINGPONG, kDirections };

// The cuts that AUTO found, for one sample.
struct Cuts {
	std::shared_ptr<const Sample> of; // kept, so that no other sample can come to lie in the same place in memory
	std::vector<int> at; // the first frame of each slice and the end of the last
};

struct Settings { // for all voices
	bool loop = false, slicing = false, oneShot = false;
	bool legato = false; // a note that comes while the one before still sounds only changes its pitch. Slices are always struck
	Direction direction = FORWARD;
	int slices = 0; // 0 for those that AUTO found
	bool mono = false; // both channels into the left output
};

struct Knobs { // for one voice, with what is patched into them
	float tune = 0.f; // semitones: TUNE and FINE
	float note = 0.f; // semitones: V/OCT
	float glide = 0.f; // seconds
	float start = 0.f, end = 1.f; // of the sample, or of the slice
	Envelope::Times envelope = {0.f, .5f, 1.f, .5f};
	float shape = 0.f; // -10 to 10
	float level = 1.f; // a factor, 0 to 2
	float pan = 0.f; // -1 to 1
	float slice = -1.f; // 0 to 1 over all slices; below 0 if nothing is patched, and then V/OCT chooses
};

// Goes to where it is told without a step and without a corner.
class Smooth {
public:
	void rate(float sampleTime) { by = 1.f - std::exp(-sampleTime / .003f); }
	void snap(float v) { a = b = v; }
	float next(float to) {
		a += (to - a) * by;
		b += (a - b) * by;
		return b;
	}
	float now() const { return b; }

private:
	float by = 1.f, a = 0.f, b = 0.f;
};

class Voice {
public:
	void setRate(float sampleRate);
	void strike(const Sample& s, int from, int to, int slice, bool pitched, const Settings& set, const Knobs& k, float velocity);
	void tie() { envelope.onAgain(); } // the note goes on: its pitch follows by itself
	void letGo(const Knobs& k);
	void cutOff(); // what sounds becomes a tail
	void next(const Settings& set, const Knobs& k, float& left, float& right);

	bool playing() const { return sample; }
	bool released() const { return envelope.at() == Envelope::RELEASE; }
	bool sounding() const;
	bool uses(const Sample* s) const;
	float envelopeOut() const { return shownLevel; } // 0 to 1, and it never steps
	float place() const { return sample ? (float) (at / sample->frames()) : -1.f; }
	int slice() const { return sample ? sliceNumber : -1; }
	const Envelope& env() const { return envelope; }

private:
	struct Tail {
		const Sample* sample = nullptr;
		double at = 0., step = 0.;
		float fade = 0.f, by = 0.f, gain = 0.f;
		bool follows = false; // the same note plays on, so its envelope still counts
		float left = 0.f, right = 0.f; // the last that was heard of it
	};
	enum { kTails = 4 };

	float rate = 48000.f, sampleTime = 1.f / 48000.f;
	// the note
	const Sample* sample = nullptr;
	int from = 0, to = 0, sliceNumber = -1; // its part of the sample: a slice, or all of it
	bool pitched = true;
	float velocity = 1.f;
	double at = 0.;
	int going = 1; // forward or back
	float way = 1.f, turning = 1.f; // the same, but it takes its time; and how quickly it turns
	float fade = 1.f, rise = 1.f; // over the end of its part, and from one end of a loop to the other
	float swell = 1.f, swellBy = 1.f; // from where it was put down in the middle of a sound
	struct Part { // from START to END
		int low = 0, high = 0;
		bool fits = false; // as a loop it needs no join
		const Sample* of = nullptr;
	} part;
	Envelope envelope;
	Curve curve;
	float curveOf = 99.f;
	Smooth sustain, shape, level, pan;
	bool settled = false; // level and pan stand where the controls are
	// its pitch
	float pitch = 0.f, pitchTo = 0.f, pitchBy = 0.f; // semitones
	float stepOf = 1e9f;
	double step = 1.;
	const Sample* stepFor = nullptr;

	Tail tails[kTails];
	float restLeft = 0.f, restRight = 0.f, restBy = 1.f; // of a tail that had to make room
	float shownLevel = 0.f;

	void tail(float gain, bool follows, float frames);
	void glide(const Knobs& k);
	void findPart(const Knobs& k);
	void move(const Settings& set);
	void wrap(float join);
	void jump(int to);
	void turnRound(const Settings& set);
	float heard() const { return velocity * ease(fade) * ease(swell); }
	void setStep();
	static float ease(float t) { return t * t * (3.f - 2.f * t); } // two that cross always add up to 1
};

class Player {
public:
	struct Out {
		float left, right;
	};

	// ---- Any thread.
	Handoff<Sample> samples;
	Handoff<Cuts> cuts;
	struct Shown { // for the display
		std::atomic<float> place{-1.f}, level{0.f}, done{0.f};
		std::atomic<int> slice{-1}, stage{0};
	} shown[kAllVoices];
	std::atomic<int> latest{-1}; // the voice that was struck last
	std::atomic<int> slicesNow{0}; // how many there are, or 0 if it plays as a whole
	std::atomic<int> previewSlice{-1}; // the one that was clicked; -1 if V/OCT or SLICE choose

	// ---- The audio thread.
	Player() { setRate(48000.f); }
	void setRate(float sampleRate);
	void setFirstNote(int semitones) { firstNote = semitones; } // the note of the first slice, from C4
	// Once a sample: first this, then every voice there is, then `out`.
	void begin(const Settings& s);
	void play(int voice, bool gate, float velocity, const Knobs& k);
	Out out(); // all of them together
	Out out(int voice) const { return heard[voice]; }
	// The voices from 0 on that still have something to say: so many channels does a cable need.
	int channels() const;
	float envelopeOut(int voice) const { return voices[voice].envelopeOut(); }
	bool shownNow(int voice) const { return voices[voice].playing(); }

private:
	Voice voices[kAllVoices];
	struct Gate {
		bool was = false;
		int wait = 0;
	} gates[kAllVoices];
	const Sample *now = nullptr, *before = nullptr;
	int hand = 0; // the one that holds `now`
	Settings set;
	int count = 0, firstNote = 0, ticks = 0, patience = 4;
	Out heard[kAllVoices] = {};
	Smooth mono;

	void change();
	void countSlices();
	void strike(int voice, float velocity, const Knobs& k);
	void tell();
};

} // namespace antioch
