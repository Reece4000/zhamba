// An engine with a song written as text, and a record of what it did.
#pragma once
#include "../../src/zhamba/engine/Engine.hpp"
#include "test.hpp"
#include <functional>

using namespace zhamba;
typedef std::vector<long> Times;

struct Rig : Listener {
	Song song;
	Engine engine;
	Inputs in;
	long now = 0;
	std::function<void(long)> before; // sets the inputs for the sample
	struct Hit {
		long at;
		int inst;
		float volts, vel;
	};
	std::vector<Hit> hits; // every trigger
	Times rises[kInstruments], falls[kInstruments];
	std::vector<StepShown> steps;
	std::vector<long> stepTimes;
	std::vector<Recorded> recorded;

	// 120 BPM at 48 kHz: 1,000 samples a tick, 6,000 a step
	explicit Rig(std::vector<std::string> lines, float rate = 48000.f) {
		lines.insert(lines.begin(), "ZHAMBA 1");
		if (!song.load(lines))
			failed(__FILE__, __LINE__, "the test's song doesn't load");
		engine.setListener(this);
		engine.setSampleRate(rate);
		engine.setSong(&song);
	}
	Rig& phrase(int n = 0, int track = 0) {
		engine.play(PLAY_PHRASE, track, 0, 0, n);
		return *this;
	}
	Rig& playSong(int row = 0) {
		engine.play(PLAY_SONG, 0, row, 0, 0);
		return *this;
	}
	Rig& run(long samples) {
		for (long end = now + samples; now < end; now++) {
			uint8_t trig[kInstruments];
			bool high[kInstruments];
			for (int i = 0; i < kInstruments; i++) {
				trig[i] = engine.voice(i).trig;
				high[i] = engine.out(i, CH_GATE) > 0.f;
			}
			if (before)
				before(now);
			engine.process(in);
			for (int i = 0; i < kInstruments; i++) {
				const bool up = engine.out(i, CH_GATE) > 0.f;
				if (engine.voice(i).trig != trig[i])
					hits.push_back({now, i, engine.out(i, CH_PITCH), engine.out(i, CH_VEL)});
				if (up && !high[i])
					rises[i].push_back(now);
				if (!up && high[i])
					falls[i].push_back(now);
			}
		}
		return *this;
	}
	Times at(int inst = 0) const {
		Times t;
		for (const Hit& h : hits)
			if (h.inst == inst)
				t.push_back(h.at);
		return t;
	}
	std::vector<int> rows() const {
		std::vector<int> r;
		for (const StepShown& s : steps)
			r.push_back(s.row);
		return r;
	}
	// the notes that were played, in semitones from C-4
	std::vector<int> notes(int inst = 0) const {
		std::vector<int> n;
		for (const Hit& h : hits)
			if (h.inst == inst)
				n.push_back((int) std::lround(h.volts * 12.f));
		return n;
	}
	float out(int channel, int inst = 0) const { return engine.out(inst, channel); }

	void onStep(const StepShown& s) override {
		steps.push_back(s);
		stepTimes.push_back(now);
	}
	void onRecorded(const Recorded& r) override { recorded.push_back(r); }
};
