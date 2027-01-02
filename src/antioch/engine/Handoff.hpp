// Gives the audio thread something new to read while it may still be reading the old, without a lock and without ever freeing
// memory there. What was given stays alive until nobody reads it: the audio thread says what it holds, and the others clear up.
#pragma once
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

namespace antioch {

template <class T>
class Handoff {
public:
	enum { kHands = 2 };
	Handoff() {
		for (std::atomic<const T*>& h : held)
			h = nullptr;
	}

	// ---- Any other thread.
	void give(std::shared_ptr<const T> t) {
		std::lock_guard<std::mutex> lock(mutex);
		const T* p = t.get();
		latest = t;
		if (t)
			kept.push_back(std::move(t));
		next.store(p);
		clear();
	}
	std::shared_ptr<const T> last() const {
		std::lock_guard<std::mutex> lock(mutex);
		return latest;
	}
	void tidy() {
		std::lock_guard<std::mutex> lock(mutex);
		clear();
	}
	size_t alive() const {
		std::lock_guard<std::mutex> lock(mutex);
		return kept.size();
	}

	// ---- The audio thread. What it takes is safe until it takes something else with the same hand, or opens it.
	const T* look() const { return next.load(std::memory_order_relaxed); } // only to compare
	const T* take(int hand) {
		const T* p;
		do {
			p = next.load();
			held[hand].store(p);
		} while (p != next.load());
		return p;
	}
	void open(int hand) { held[hand].store(nullptr, std::memory_order_release); }

private:
	mutable std::mutex mutex;
	std::vector<std::shared_ptr<const T>> kept;
	std::shared_ptr<const T> latest;
	std::atomic<const T*> next{nullptr}, held[kHands];

	void clear() {
		for (size_t i = kept.size(); i--;) {
			const T* p = kept[i].get();
			if (p != next.load() && p != held[0].load() && p != held[1].load())
				kept.erase(kept.begin() + (std::ptrdiff_t) i);
		}
	}
};

} // namespace antioch
