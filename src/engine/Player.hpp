// The border between the two threads. The screen's thread owns the song and changes it as it likes; the audio thread plays
// from copies that are handed over whole, so it never sees half an edit. Neither ever waits for the other.
#pragma once
#include "Engine.hpp"
#include "Queue.hpp"
#include <algorithm>

namespace zhamba {

struct Message {
	enum Type : uint8_t { PLAY, STOP, PREVIEW, PREVIEW_STEP, PREVIEW_OFF, MUTE, ARM };
	Type type;
	int16_t a, b, c, d, e;
};

// What the screen shows of the engine, some ninety times a second.
struct View {
	struct TrackView {
		bool on;
		uint8_t song, chain, chainRow, phrase, row;
		uint8_t inst; // the one it plays now, or kNone
	};
	struct ModView {
		float time, released, phase, value;
	};
	struct VoiceView {
		float out[kChannels];
		float level;
		bool gate;
		int8_t table, tableRow; // -1 when none runs
		uint8_t trig;
		ModView mod[kMods];
	};
	bool playing = false;
	PlayMode mode = PLAY_SONG;
	float tempo = 120.f;
	float in[4] = {};
	bool patched[4] = {};
	uint8_t readCount[kSources] = {}; // goes up while a command reads the source
	struct SourceView {
		float note, pitch, level;
		bool on;
		uint8_t strikes, inst; // the instrument that a track plays, or kNone
	} sources[kSources];
	float volts[kResults] = {}, gate[kResults] = {}; // what is at the logic centre's jacks
	uint8_t rises[kResults] = {};                    // and how often each gate has gone high
	TrackView tracks[kTracks] = {};
	VoiceView voices[kInstruments] = {};

	View() { // before the engine has run
		const SourceView silent = {kMiddleC, kMiddleC, 0.f, false, 0, kNone};
		std::fill(sources, sources + kSources, silent);
	}
};

class Player : Listener {
public:
	Player() {
		engine.setListener(this);
		engine.setSong(&songs.read());
	}
	Player(const Player&) = delete;
	Player& operator=(const Player&) = delete;

	// ---- The screen's thread.
	void setSong(const Song& song) {
		songs.writing() = song;
		songs.publish();
	}
	bool send(Message::Type type, int a = 0, int b = 0, int c = 0, int d = 0, int e = 0) {
		const Message m = {type, (int16_t) a, (int16_t) b, (int16_t) c, (int16_t) d, (int16_t) e};
		return messages.push(m);
	}
	const View& view() { return views.read(); }
	bool nextStep(StepShown& s) { return steps.pop(s); }
	bool nextRecorded(Recorded& r) { return recorded.pop(r); }
	bool nextLane(LaneRow& l) { return lanes.pop(l); }

	// ---- The audio thread.
	void setSampleRate(float rate) {
		engine.setSampleRate(rate);
		viewEvery = (int) (rate / 90.f);
	}
	void process(const Inputs& in);
	float out(int inst, int channel) const { return engine.out(inst, channel); }
	float resultVolts(int result) const { return engine.resultVolts(result); }
	float resultGate(int result) const { return engine.resultGate(result); }
	float voltsGate(int result) const { return engine.voltsGate(result); }
	bool isPlaying() const { return engine.isPlaying(); }

private:
	Engine engine;
	Latest<Song> songs;
	Latest<View> views;
	Queue<Message, 64> messages;
	Queue<StepShown, 256> steps;
	Queue<Recorded, 256> recorded;
	Queue<LaneRow, 512> lanes;
	const Song* playingFrom = nullptr;
	int viewEvery = 490, viewIn = 0;
	uint8_t readCount[kSources] = {};

	void takeSong();
	void writeView(const Inputs& in);
	// a full queue means that nobody is looking: then the news is dropped
	void onStep(const StepShown& s) override { steps.push(s); }
	void onRecorded(const Recorded& r) override { recorded.push(r); }
	void onLane(const LaneRow& l) override { lanes.push(l); }
};

} // namespace zhamba
