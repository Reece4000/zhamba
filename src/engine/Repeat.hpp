#pragma once
#include "Editor.hpp"
#include <algorithm>

namespace zhamba {

// How held arrows repeat, in seconds. The same for every module, because it belongs to the hand and not to the song.
struct RepeatTimes {
	float delay = .27f, interval = .06f;
	static float delayMin() { return .1f; }
	static float delayMax() { return 1.f; }
	static float intervalMin() { return .02f; }
	static float intervalMax() { return .3f; }
	void setDelay(float v) { delay = std::max(delayMin(), std::min(v, delayMax())); }
	void setInterval(float v) { interval = std::max(intervalMin(), std::min(v, intervalMax())); }
};

// Arrows repeat while they are held. Of several, the one pressed last does, and when it is let go, the one before it that is still held.
class Repeat {
public:
	explicit Repeat(const RepeatTimes& t) : times(t) {}
	void press(Key k, double now) {
		if (k > KEY_RIGHT)
			return;
		remove(k);
		held[count++] = k;
		at = now + times.delay;
	}
	void release(Key k, double now) {
		const bool last = count && held[count - 1] == k;
		remove(k);
		if (last)
			at = now + times.delay; // the whole delay again, so that letting go of both takes no step more
	}
	// Is it time for an arrow to count again? Its number, or -1.
	int due(double now) {
		if (!count || now < at)
			return -1;
		at = std::max(at + times.interval, now); // from when it was due, so that the pace doesn't depend on how often this is asked
		return held[count - 1];
	}

private:
	const RepeatTimes& times;
	Key held[4]; // in the order in which they were pressed
	int count = 0;
	double at = 0.;

	void remove(Key k) {
		int n = 0;
		for (int i = 0; i < count; i++)
			if (held[i] != k)
				held[n++] = held[i];
		count = n;
	}
};

} // namespace zhamba
