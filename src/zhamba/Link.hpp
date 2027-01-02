// What Zhamba Split and Antioch get besides what is in their cable. A logic jack has a single channel, because a cable with more would make several
// voices of a VCO that it is patched to: the gate that belongs to its pitch goes this way instead. And an instrument's cable has one
// note in it, the newest: where an instrument plays a few at once, V/OCT, GATE and VEL of them all go this way.
// The trackers write and the splitters read in the audio threads, and neither waits.
#pragma once
#include "../plugin.hpp"
#include <atomic>

struct Link {
	enum { LINKS = 64, PAST = 4 };
	static Link all[LINKS];

	std::atomic<int64_t> tracker{-1}; // the module that writes here
	std::atomic<const void*> rack{nullptr}; // and whose it is: a DAW runs several Racks at once, and copies of a patch have the same ids
	std::atomic<int64_t> frame{-1};   // the last one it has written
	std::atomic<float> gates[PAST][zhamba::kResults];
	enum { SIGNALS = zhamba::CH_VEL + 1 };
	std::atomic<int> voices[PAST][zhamba::kInstruments]; // 1: what is in the cable is all
	std::atomic<float> notes[PAST][zhamba::kInstruments][zhamba::kVoices][SIGNALS];

	static int find(int64_t tracker); // its place in the list, or -1
	static int take(int64_t tracker);
	void leave() {
		frame = -1;
		rack = nullptr;
		tracker = -1;
	}
	void write(int64_t now, int result, float gate) { gates[now & (PAST - 1)][result].store(gate, std::memory_order_relaxed); }
	void write(int64_t now, int inst, const zhamba::Player& player) {
		const int n = player.voicesOf(inst);
		voices[now & (PAST - 1)][inst].store(n, std::memory_order_relaxed);
		for (int k = 0; n > 1 && k < n; k++)
			for (int c = 0; c < SIGNALS; c++)
				notes[now & (PAST - 1)][inst][k][c].store(player.note(inst, k, c), std::memory_order_relaxed);
	}
	void written(int64_t now) { frame.store(now, std::memory_order_release); }
	// A cable brings what was there one frame ago, so the gate that goes with it is that old too. A tracker that is
	// bypassed or gone has none.
	bool isThere(int64_t now) const { return frame.load(std::memory_order_acquire) >= now - 1; }
	int voicesOf(int64_t now, int inst) const { return isThere(now) ? voices[(now - 1) & (PAST - 1)][inst].load(std::memory_order_relaxed) : 1; }
	float note(int64_t now, int inst, int voice, int channel) const { return notes[(now - 1) & (PAST - 1)][inst][voice][channel].load(std::memory_order_relaxed); }
	float gate(int64_t now, int result) const { return frame.load(std::memory_order_acquire) < now - 1 ? 0.f : gates[(now - 1) & (PAST - 1)][result].load(std::memory_order_relaxed); }
};

// The jacks of the logic centre, from the first after the instruments' on: four voltages, four gates.
enum { kLogicJacks = 2 * zhamba::kResults };
extern const char* const kLogicNames[kLogicJacks];

// Which of a tracker's jacks a cable comes from, if it is one. The window finds that out, and the patch keeps it: so it is also known
// where a patch plays without its window, as in a DAW.
class Tap {
public:
	// ---- The window's thread.
	void listenTo(app::PortWidget* in); // and to what is patched into it
	void onConnect() { link = Link::find(tracker); } // the patch is being opened, and all its modules are there
	void toJson(json_t* data) const;
	void fromJson(json_t* data);
	app::PortWidget* from() const { return out; } // the tracker's jack, until the next listenTo()

	// ---- The audio thread, and any other.
	int instrument() const { // or -1
		const int p = port.load(std::memory_order_relaxed);
		return p < zhamba::kInstruments ? p : -1;
	}
	int logicJack() const {
		const int p = port.load(std::memory_order_relaxed);
		return p < zhamba::kInstruments ? -1 : p - zhamba::kInstruments;
	}
	const Link* get() const { // or null
		const int k = link.load(std::memory_order_relaxed);
		return k < 0 ? nullptr : &Link::all[k];
	}
	int voices(int64_t now) const { // of the instrument: of 1, all is in the cable
		const Link* l = get();
		const int i = instrument();
		return l && i >= 0 ? l->voicesOf(now, i) : 1;
	}

private:
	int64_t tracker = -1;
	app::PortWidget* out = nullptr;
	std::atomic<int> port{-1}, link{-1};
	void set(int64_t module, int to);
};
