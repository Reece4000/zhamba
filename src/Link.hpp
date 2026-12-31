// What a splitter gets from a logic jack besides the one voltage in its cable. The jacks have a single channel, because a cable
// with more would make several voices of a VCO that it is patched to. The gate that belongs to a pitch goes this way instead.
// The trackers write and the splitters read in the audio threads, and neither waits.
#pragma once
#include "plugin.hpp"
#include <atomic>

struct Link {
	enum { LINKS = 64, PAST = 4 };
	static Link all[LINKS];

	std::atomic<int64_t> tracker{-1}; // the module that writes here
	std::atomic<int64_t> frame{-1};   // the last one it has written
	std::atomic<float> gates[PAST][zhamba::kResults];

	static int find(int64_t tracker); // its place in the list, or -1
	static int take(int64_t tracker);
	void leave() {
		frame = -1;
		tracker = -1;
	}
	void write(int64_t now, int result, float gate) { gates[now & (PAST - 1)][result].store(gate, std::memory_order_relaxed); }
	void written(int64_t now) { frame.store(now, std::memory_order_release); }
	// A cable brings what was there one frame ago, so the gate that goes with it is that old too. A tracker that is
	// bypassed or gone has none.
	float read(int64_t now, int result) const { return frame.load(std::memory_order_acquire) < now - 1 ? 0.f : gates[(now - 1) & (PAST - 1)][result].load(std::memory_order_relaxed); }
};

// The jacks of the logic centre, from the first after the instruments' on: four voltages, four gates.
enum { kLogicJacks = 2 * zhamba::kResults };
extern const char* const kLogicNames[kLogicJacks];
