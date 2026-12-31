// A queue between two threads: one puts in, the other takes out. No locks, no allocation, no waiting.
#pragma once
#include <atomic>
#include <cstddef>

namespace zhamba {

template <typename T, size_t N>
class Queue {
	static_assert((N & (N - 1)) == 0, "the size is a power of two");

public:
	bool push(const T& item) {
		const size_t h = head.load(std::memory_order_relaxed);
		if (h - tailSeen == N) {
			tailSeen = tail.load(std::memory_order_acquire);
			if (h - tailSeen == N)
				return false;
		}
		items[h & (N - 1)] = item;
		head.store(h + 1, std::memory_order_release);
		return true;
	}
	bool pop(T& item) {
		const size_t t = tail.load(std::memory_order_relaxed);
		if (t == headSeen) {
			headSeen = head.load(std::memory_order_acquire);
			if (t == headSeen)
				return false;
		}
		item = items[t & (N - 1)];
		tail.store(t + 1, std::memory_order_release);
		return true;
	}

private:
	// each side's own fields at least a cache line apart. Not alignas(64): in C++11, new doesn't keep to more than 16.
	std::atomic<size_t> head{0};
	size_t tailSeen = 0;
	char apart1[64];
	std::atomic<size_t> tail{0};
	size_t headSeen = 0;
	char apart2[64];
	T items[N];
};

// The latest of something, from one thread to another. The writer never waits and the reader never sees half of one.
template <typename T>
class Latest {
public:
	T& writing() { return slots[back]; }
	void publish() { back = middle.exchange(back | kNew, std::memory_order_acq_rel) & 3; }
	const T& read() {
		if (middle.load(std::memory_order_relaxed) & kNew)
			front = middle.exchange(front, std::memory_order_acq_rel) & 3;
		return slots[front];
	}

private:
	enum { kNew = 4 };
	T slots[3];
	int back = 0;
	char apart1[64];
	std::atomic<int> middle{1};
	char apart2[64];
	int front = 2;
};

} // namespace zhamba
