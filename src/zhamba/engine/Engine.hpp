// The sequencer: eight tracks play a song on twelve instruments, one sample at a time.
// It runs in the audio thread. It never allocates, locks or waits, and it only reads the song.
#pragma once
#include "Song.hpp"
#include <algorithm>
#include <cmath>

namespace zhamba {

// What is at the inputs in this sample.
struct Inputs {
	float in[4] = {};         // A to D, volts
	bool patched[4] = {};
	float clock = 0.f, run = 0.f, reset = 0.f;
	bool clockPatched = false; // the song keeps its own tempo when nothing is patched
	uint8_t x = kFirstX, y = kFirstY; // the sources that the logic centre compares: a track or an input
};

enum Channel { CH_PITCH, CH_GATE, CH_VEL, CH_MOD, CH_CC1, CH_CC2, CH_CC3, CH_CC4, kChannels };
enum PlayMode : uint8_t { PLAY_SONG, PLAY_CHAIN, PLAY_PHRASE };

// What a step came to when it was played, for the screen.
struct StepShown {
	uint8_t track, phrase, row;
	uint8_t cut;     // the column of a command that failed, counted from 1, or 0
	uint8_t touched; // bits 0 to 2: that column's value was changed by another command
	uint8_t note, vel, inst; // kNone where the step's own value stands
	uint8_t value[kColumns];
};
// A note from the inputs, to be written into the song.
struct Recorded {
	uint8_t phrase, row, note, vel, inst;
};
// The outputs' recent past, half a tick at a time, for the screen.
struct LaneRow {
	struct Note {
		float level, pitch;
		uint8_t trig;
		bool gate;
	} notes[kInstruments][kVoices];
	struct Compared {
		float note;
		bool counts; // a track while it sounds, and an input always
		uint8_t strikes, source, inst;
	} compared[2]; // X and Y
	uint8_t strikes[kResults];
	bool on[kResults];
};
// Where the engine's news goes.
struct Listener {
	virtual ~Listener() {}
	virtual void onStep(const StepShown&) {}
	virtual void onRecorded(const Recorded&) {}
	virtual void onLane(const LaneRow&) {}
};

// Turns a voltage into edges: high from 1 V, low again from 0.1 V.
struct Schmitt {
	bool high = false;
	bool rise(float v) {
		if (high) {
			if (v <= .1f)
				high = false;
		}
		else if (v >= 1.f)
			return high = true;
		return false;
	}
};

class Engine {
public:
	// A source that a command listens to, or none.
	struct Listen {
		int source = -1;
		bool inverted = false;
		uint8_t written = 0; // the value of the command it turns, for INP
	};
	struct Track {
		bool on;
		int song, chain, chainRow, phrase, row;
		int chainTsp, tsp;
		int wait; // ticks until the next step
		bool fresh;
		int groove;
		int ticks; // that this step lasts
		int inst; // the one its steps have named last, or kNone
		int note, vel;
		int root; // the note that was written for the chord that sounds, transposed
		int delay;
		int skip;       // a row that was just played by hand while recording, or -1
		Listen hold, reverse; // HLD and REV
		uint8_t back[kSteps][kColumns]; // how often each HOP has hopped back
		struct { bool on; uint8_t cmd, value, add, source; } rep[kColumns]; // source: the first digit as it was written
		struct { uint8_t cmd, value, source; } last[kColumns];
	};
	// What there is to read of a track, an input or a result.
	struct Heard {
		float note = kMiddleC;  // in semitones: the note that sounds, or the last one. Commands and gates go by it
		float pitch = kMiddleC; // the same with slides, vibrato and modulators, as it is at the outputs
		float level = 0.f;      // 0 to 1: a track's velocity while it sounds, or where an input stands in its range
		bool on = false;        // it sounds, or it is high
		bool isInput = false;
		bool transposed = false; // the project's transposition is in it
		uint8_t strikes = 0;     // counts the notes that were struck
		bool counts() const { return on || isInput; }
	};
	struct ModState {
		double t, rel; // ticks since the trigger, and since the release (-1 before it)
		float level;   // at the release
		double phase;
		float random, value;
	};
	struct Voice {
		float base, from; // semitones
		bool follows;     // there is a note before it, which a slide can come from
		int root;         // the note that was played, before a table's NTE
		double slide;
		int slideLen;
		bool gate, high;
		int gap;          // samples for which a retriggered gate stays low
		int vel;
		float velMul;
		float cc[kCcs];   // volts
		int gateLen, gateLeft; // the instrument's GATE in ticks, or 0, and what is left of it
		int kill;              // ticks until KIL ends the note, or 0
		bool rolls;            // RET strikes the note again and again. The gate may close in between
		bool retOnce;          // or only once, RET x0
		int retEvery, retCount, retVel;
		bool due;              // it is struck again in this tick, if no new note comes first
		int velWas;            // before that
		int arpX, arpY, arpStep, arpCount;
		int vibSpeed, vibDepth;
		double vibPhase;
		Listen live[3];   // inputs that go on turning ARP, VIB and RET until the note is over
		int owner; // the track, or -1
		int part, above;   // which of its chord's notes it is, from the lowest on, and how far above the written one: 0 and 0 for a single note
		bool shares;       // it is one of several, which draw the same random numbers
		uint32_t seed;     // from here
		int64_t struck; // when
		int table, tableRow, tableShown, tableWait, tableTsp, tableCmdTsp;
		bool tableFresh;
		Listen tableHold, tableReverse;
		uint8_t hops[kSteps][kColumns];
		uint8_t trig; // counts triggers
		ModState mod[kMods];
		float out[kChannels];
		float level;
		bool sounds() const { return gate || rolls; }
	};

	Engine();
	void setSampleRate(float rate);
	void setListener(Listener* l) { listener = l; }

	// The song must stay where it is until the next call. Who has counted its voices already can pass them on.
	void setSong(const Song* s, const uint8_t* voices = nullptr);

	void play(PlayMode mode, int track, int songRow, int chain, int at); // at: the phrase, or the row of the chain to begin at; the song begins at that row of the track's chain
	void stop(); // keeps the place, for run()
	void run();  // goes on from there
	void rewind(); // back to where it was started
	// While the song plays, tracks can be sent to another row of it, each by itself or several together, or stopped: then the row is
	// CUE_STOP, and so it is for one that has no chain there. They go when their chain has ended, or what LIVE QUANTIZE says, and a
	// second time means at the end of the phrase. Those that don't play wait for the others. If nothing plays, they start alone.
	enum { CUE_NONE = -2, CUE_STOP = -1 };
	void cue(int trackBits, int row, bool atOnce = false);
	void setLive(bool on) { live = on; } // in live mode every track has a place of its own, which a reset keeps
	int cued(int track) const { return cues[track].row; }
	void setMute(int trackBits);
	void setArmed(int track, int inst); // the track that records, or -1, and the instrument its notes get
	void preview(int inst, int note, int vel);
	void previewStep(int phrase, int row, int inst); // the instrument, if no step up to there names one
	void previewOff();

	void process(const Inputs& in);

	bool isPlaying() const { return playing; }
	PlayMode playMode() const { return mode; }
	float shownTempo() const { return (float) (sampleRate * 60. / (tickLength() * 24.)); }
	const Track& track(int t) const { return tracks[t]; }
	// An instrument plays one note, or a few at once, for several tracks or for a chord that one of them plays. V/OCT, GATE and VEL belong to a note; MOD and the CCs
	// to the instrument. The cable has one channel for each signal, so the newest note is the one in it,
	// and of a chord the lowest.
	const Voice& voice(int i) const { return voices[i * kVoices + cables[i].voice]; }
	const Voice& voice(int i, int k) const { return voices[i * kVoices + k]; }
	int voicesOf(int i) const { return cables[i].voices; }
	float out(int inst, int channel) const { return channel == CH_GATE && cables[inst].low ? 0.f : voice(inst).out[channel]; }
	int takeRead(); // which sources were read by a command since the last call, a bit each
	// The logic centre: V/OCT, or volts, and gates.
	float resultVolts(int result) const { return logic.volts[result]; }
	float resultGate(int result) const { return logic.gate[result]; }
	uint8_t resultRises(int result) const { return logic.rises[result]; } // counts how often the gate has gone high
	// The gate that belongs to a voltage, for a splitter: MIN sounds while both play, MAX and DIFF while either does, S&H with Y.
	float voltsGate(int result) const { return result == RESULT_MIN ? logic.gate[RESULT_MIN] : result == RESULT_HELD ? logic.heldGate : logic.gate[RESULT_MAX]; }
	void hearAll(); // brings heardNow() up to date for every track and input
	const Heard& heardNow(int source) const { return isTrack(source) ? heard[source] : isInput(source) ? inputs[source - SOURCE_A] : logic.result[resultOf(source)]; }
	uint8_t resultStrikes(int result) const { return logic.strikes[result]; }

private:
	struct Row { // a step or table row with its commands worked out
		uint8_t cmd[kColumns], value[kColumns];
		int cut, touched;
		Listen live[kColumns]; // the source that turns this column's command
		float srcVel;  // from INP in the first column, or -1
		int srcRandom; // from RND in the first column
		int note, vel, inst;
		int row, phrase;
	};
	// How far a track has got on its way to its next step.
	struct Walk {
		enum { LEAVE, MOVE, ARRIVE } at = LEAVE;
		int moves = 0;
		bool jumped = false;
	};
	struct Logic {
		int from[2] = {-1, -1}; // the sources that X and Y are
		Heard was[2];           // and what they were a moment ago
		Heard result[kResults];
		uint8_t strikes[kResults] = {};
		int gap[kResults] = {}; // samples for which a gate that is struck again stays low
		float volts[kResults] = {}, gate[kResults] = {};
		uint8_t rises[kResults] = {};
		float heldGate = 0.f; // Y's own, for S&H
		int heldGap = 0;
	};
	struct Cue {
		int row = CUE_NONE;
		bool together = false; // with other tracks: they wait for the longest chain
		bool soon = false;     // for the end of a phrase
		bool isOn() const { return row != CUE_NONE; }
	} cues[kTracks];
	bool live = false, left = false; // whether a cue has stopped a track in this tick
	int leader = -1;                 // the track that those wait for which don't wait for their own chain
	enum { ENDS_PHRASE = 1, ENDS_CHAIN = 2 };
	int leaderEnds = 0;   // in this step
	int ahead = -1;       // the track whose step is found before the others', and heard in its turn
	bool hasStep = false; // and it has one
	Row step;
	struct Start {
		PlayMode mode;
		int track, songRow, chain, at;
	};

	const Song* song;
	Listener* listener = nullptr;
	Inputs in;
	double sampleRate = 44100.;
	uint32_t seed = 0x1234567;
	uint32_t* dice = &seed; // where random() gets its numbers
	bool playing = false;
	PlayMode mode = PLAY_SONG;
	Start start = {PLAY_SONG, 0, 0, 0, 0};
	double phase = 0.;     // samples until the next tick
	double lanePhase = 0.;
	int bpm = 120;
	unsigned songTicks = 0; // since the start
	Schmitt clockIn, runIn, resetIn;
	double sinceClock = 1e9, clockPeriod = 0.; // samples
	bool measureClock = false;
	int ignoreClock = 0;    // samples for which a clock doesn't count, after a reset
	bool pulseNow = false;  // a start that counts as a clock
	int muted = 0, armed = -1, recInst = 0, reads = 0;
	bool runHeld = false;
	Schmitt recIn;
	int recPhrase = -1, recRow = 0; // the note that is being held
	Track tracks[kTracks];
	Row pending[kTracks];
	Voice voices[kInstruments * kVoices];
	struct Cable {
		int voices = 1, voice = 0; // how many, and the one that was struck last
		int gap = 0;               // samples for which its gate stays low, because another voice has the newest note
		bool low = false;
		int64_t reset = -1;        // when a note set MOD and the CCs back
	} cables[kInstruments];
	Heard heard[kTracks], inputs[4];
	uint8_t strikes[kTracks] = {};
	int64_t samples = 0, struckAt[SOURCE_A + 4]; // when each track and input began its last note
	bool inputHigh[4] = {};
	Heard sources[kSources]; // as they were at the last look: this is what commands read
	Logic logic;
	uint8_t seenCc[kInstruments][kCcs][2];
	int seenTempo = 120;

	const uint8_t* b() const { return song->b; }
	unsigned quantum() const;
	double tickLength() const;
	int ticksPerPulse() const;
	double random();
	const Heard& read(int source);
	bool isHigh(const Listen& l);
	float amount(const Listen& l);
	int scaled(int cmd, int written, float amount) const;
	void loadDefaults();
	void clearTrack(Track& t);
	void beginChain(Track& t, int row);
	void resetTracks(const int* rows = nullptr);
	void take(int track);
	int takeCues(Walk* walks);
	void toSong(int row = -1);
	void enterChain(Track& t, int chain, int row = 0);
	void nextInSong(Track& t);
	void setPhrase(Track& t);
	void nextPhrase(Track& t, int row);
	void advance(Track& t);
	Row resolve(int off, Track* t, bool byHand = false);
	static bool readsSong(const Listen& l) { return l.source >= 0 && !isInput(l.source); }
	bool readsSong(const Track& t) const;
	bool trackStep(int n, Walk& w, bool afterOthers);
	struct Struck { // what a step's commands make of its note
		int note, vel, inst, slide;
		bool trig;
	};
	Struck strike(Track& t, Row& r, bool byHand);
	void runRow(int n, Row& r);
	int transposed(const Track& t, int note) const;
	Voice* voiceOf(int inst, int owner); // of a chord, the lowest note's
	const Voice* voiceOf(int inst, int owner) const { return const_cast<Engine*>(this)->voiceOf(inst, owner); }
	bool isOf(const Voice& v, int owner) const { return v.owner == owner && (owner >= 0 || v.struck == samples); } // by hand, only what was struck just now
	void findVoices(int inst, int owner, int size, Voice** to);
	Voice& play(int inst, int owner, int note, int vel, int slide, int size = 0, const int* above = nullptr);
	int chordNote(int root, int above) const;
	void reshape(int track, int size, const int* above, int slide);
	void execAll(const Row& r, int j, Voice& v, int owner);
	void setCc(int inst, int c, float volts);
	void countVoices(const uint8_t* of);
	void trigger(Voice& v, int owner, int part, int note, int vel, int slide);
	void pitchTo(Voice& v, float note, int slide);
	float slid(const Voice& v) const;
	int arpeggio(const Voice& v) const;
	void fire(Voice& v);
	void silence();
	void closeGate(Voice& v);
	void gateOff(Voice& v);
	void stopRoll(Voice& v);
	void strikeAgain(const bool* waits);
	void endNote(int track);
	void exec(Voice& v, int cmd, int value, bool own, const Listen& live);
	void startTable(Voice& v);
	int tableRow(Voice& v);
	void stepTable(Voice& v);
	void soundNow(Voice& v);
	void follow(Voice& v);
	void hearTrack(int n);
	void hearInput(int k);
	void results(const Heard& x, const Heard& y, Heard* to) const;
	void look();
	int gapLength() const { return std::max(1, (int) std::lround(sampleRate * .001)); } // of a gate that is struck again
	void chooseSources();
	void compare();
	void outputResults();
	void tick();
	void transport();
	void record();
	float modulator(ModState& s, const uint8_t* m, double dt);
	void render(Voice& v, double dt);
	int index(const Voice& v) const { return (int) (&v - voices) / kVoices; } // its instrument
};

} // namespace zhamba
