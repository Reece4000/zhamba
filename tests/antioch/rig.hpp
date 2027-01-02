// An engine with its knobs, and what comes out of it.
#pragma once
#include "../../src/antioch/engine/Player.hpp"
#include "test.hpp"
#include <functional>
#include <random>

using namespace antioch;

const double kPi = 3.14159265358979323846;

inline std::shared_ptr<Sample> sound(int frames, std::function<double(int)> left, std::function<double(int)> right = nullptr, double rate = 48000.) {
	std::shared_ptr<Sample> s = std::make_shared<Sample>();
	s->rate = rate;
	for (int i = 0; i < frames; i++) {
		s->left.push_back((float) left(i));
		if (right)
			s->right.push_back((float) right(i));
	}
	return s;
}
inline std::shared_ptr<Sample> sine(int frames, double hz, double level = .8, double phase = 0.) {
	return sound(frames, [=](int i) { return level * std::sin(2. * kPi * hz * i / 48000. + phase); });
}
inline std::shared_ptr<Sample> flat(int frames, double level = .8) {
	return sound(frames, [=](int) { return level; });
}
inline std::shared_ptr<Sample> ramp(int frames) { // tells where it is being read: one thousandth for every frame
	return sound(frames, [=](int i) { return i * .001; });
}

struct Rig {
	Player e;
	Settings set;
	Knobs k;
	bool gate[kAllVoices] = {};
	float velocity = 1.f;
	std::vector<float> left, right, env;

	explicit Rig(std::shared_ptr<Sample> s = nullptr) {
		k.envelope.release = 0.f;
		if (s)
			e.samples.give(s);
		run(8);
		clear();
	}
	void clear() {
		left.clear();
		right.clear();
		env.clear();
	}
	void tick() {
		e.begin(set);
		for (int v = 0; v < kAllVoices; v++)
			e.play(v, gate[v], velocity, k);
		const Player::Out o = e.out();
		left.push_back(o.left);
		right.push_back(o.right);
		env.push_back(e.envelopeOut(0));
	}
	void run(int samples) {
		for (int i = 0; i < samples; i++)
			tick();
	}
	void note(int on, int off) {
		gate[0] = true;
		run(on);
		gate[0] = false;
		run(off);
	}
	// until the note that begins now is heard: a gate waits that long
	int strike() {
		gate[0] = true;
		for (int i = 1; i < 100; i++) {
			tick();
			if (e.shownNow(0))
				return i;
		}
		return -1;
	}
	// the biggest step between two samples next to each other
	static float step(const std::vector<float>& x) {
		float most = 0.f;
		for (size_t i = 1; i < x.size(); i++)
			most = std::max(most, std::fabs(x[i] - x[i - 1]));
		return most;
	}
	float step() const { return std::max(step(left), step(right)); }
	static float peak(const std::vector<float>& x, size_t from = 0, size_t to = (size_t) -1) {
		float most = 0.f;
		for (size_t i = from; i < x.size() && i < to; i++)
			most = std::max(most, std::fabs(x[i]));
		return most;
	}
};
