#pragma once
#include "Editor.hpp"

namespace zhamba {

// Arrows repeat while they are held. Of several, the one pressed last does, and when it is let go, the one before it that is still held.
class Repeat {
public:
	void press(Key k, double now) {
		if (k > KEY_RIGHT)
			return;
		remove(k);
		held[count++] = k;
		at = now + kPause;
	}
	void release(Key k, double now) {
		const bool last = count && held[count - 1] == k;
		remove(k);
		if (last)
			at = now + kPause; // the whole pause again, so that letting go of both takes no step more
	}
	// Is it time for an arrow to count again? Its number, or -1.
	int due(double now) {
		if (!count || now < at)
			return -1;
		at = now + kEvery;
		return held[count - 1];
	}

private:
	static constexpr double kPause = .27, kEvery = .052; // seconds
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
