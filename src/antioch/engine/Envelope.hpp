// Lodo's envelope (InstrumentAdsr): one shape bends every stage, and a stage takes as long as it says whatever its shape is.
// From -10 (slow, then quick) over 0 (a straight line) to 10 (quick, then a long tail).
// What differs is that a stage's level is worked out from where it is and not from what has been added up, so that the shape and
// the sustain can be moved while it runs.
#pragma once
#include <algorithm>
#include <cmath>

namespace antioch {

const float kNone = 1e-6f; // seconds: a stage of less isn't there
const float kShortest = .002f; // and one that has begun is never over sooner: a control turned down to 0 would make a step

struct Curve {
	float bend = 0.f, scale = 1.f;
	void set(float shape) { // -10 to 10
		bend = std::max(-10.f, std::min(10.f, shape)) * .6f;
		scale = std::fabs(bend) < 1e-3f ? 1.f : 1.f / (1.f - std::exp(-bend));
	}
	float at(float p) const { // how much of a stage's way is done at p of its time
		p = std::max(0.f, std::min(1.f, p));
		return std::fabs(bend) < 1e-3f ? p : std::max(0.f, std::min(1.f, (1.f - std::exp(-bend * p)) * scale));
	}
};

class Envelope {
public:
	enum Stage { IDLE, ATTACK, DECAY, SUSTAIN, RELEASE };
	struct Times { // seconds, and the level of the sustain
		float attack, decay, sustain, release;
	};

	void on(const Times& t) {
		stage = ATTACK;
		progress = 0.;
		now = from = 0.f;
		if (t.attack <= kNone) {
			stage = t.decay <= kNone ? SUSTAIN : DECAY;
			now = stage == SUSTAIN ? t.sustain : 1.f;
		}
	}
	// Up again from where it is, if it was on its way out.
	void onAgain() {
		if (stage != RELEASE)
			return;
		stage = ATTACK;
		progress = 0.;
		from = now;
	}
	void off() {
		if (stage == IDLE || stage == RELEASE)
			return;
		stage = RELEASE;
		progress = 0.;
		from = now;
	}
	void stop() {
		stage = IDLE;
		now = 0.f;
	}
	// The next sample's level.
	float next(const Times& t, const Curve& c, float sampleTime) {
		switch (stage) {
			case IDLE: break;
			case ATTACK:
				if (step(t.attack, sampleTime))
					enter(DECAY, 1.f);
				else
					now = from + (1.f - from) * c.at((float) progress);
				break;
			case DECAY:
				if (step(t.decay, sampleTime))
					enter(SUSTAIN, t.sustain);
				else
					now = 1.f - (1.f - t.sustain) * c.at((float) progress);
				break;
			case SUSTAIN:
				now = t.sustain;
				progress += sampleTime;
				break;
			case RELEASE:
				if (step(t.release, sampleTime))
					stop();
				else
					now = from * (1.f - c.at((float) progress));
		}
		return now;
	}
	Stage at() const { return stage; }
	float level() const { return now; }
	float done() const { return (float) progress; } // of the stage, 0 to 1; for how many seconds it has been held, if it is the sustain

private:
	Stage stage = IDLE;
	double progress = 0.;
	float now = 0.f, from = 0.f; // from: where the attack or the release began

	bool step(float seconds, float sampleTime) {
		progress = std::min(1., progress + sampleTime / std::max(seconds, kShortest));
		return progress >= 1.;
	}
	void enter(Stage s, float level) {
		stage = s;
		progress = 0.;
		now = level;
	}
};

} // namespace antioch
