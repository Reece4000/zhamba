// Reads files and slices them in a thread of its own, so that neither the sound nor the picture waits for it.
#pragma once
#include "Player.hpp"
#include "Slicer.hpp"
#include <condition_variable>
#include <thread>

namespace antioch {

class Loader {
public:
	explicit Loader(Player& engine, int columns);
	~Loader();

	void load(const std::string& path); // "" to take out what is in
	struct State {
		std::string path, name, error; // the one that was asked for last; an error if it couldn't be read
		bool busy;
	};
	State state() const;
	void wait(); // until there is nothing to do (for the tests, and for a render that can't wait)

	// Any thread, at any time: the slices follow.
	std::atomic<float> sensitivity{1.f};
	std::atomic<bool> slicing{false}; // AUTO is in use

private:
	Player& engine;
	const int columns;
	mutable std::mutex mutex;
	std::condition_variable wake, idle;
	State now = {"", "", "", false};
	bool asked = false, working = false;
	std::atomic<bool> stop{false}, over{false};
	std::shared_ptr<const Sample> sample;
	std::unique_ptr<Slicer> slicer;
	float cutWith = -1.f;
	std::thread thread; // the last, because it uses all the others

	void run();
	void read(const std::string& path);
	void cut();
};

} // namespace antioch
