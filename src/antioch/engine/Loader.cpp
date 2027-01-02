#include "Loader.hpp"
#include <chrono>

namespace antioch {

Loader::Loader(Player& e, int c) : engine(e), columns(c), thread([this] { run(); }) {}

Loader::~Loader() {
	{
		std::lock_guard<std::mutex> lock(mutex);
		over = stop = true;
	}
	wake.notify_all();
	thread.join();
}

void Loader::load(const std::string& path) {
	{
		std::lock_guard<std::mutex> lock(mutex);
		now.path = path;
		now.name = nameOf(path);
		now.error.clear();
		now.busy = asked = stop = true;
	}
	wake.notify_all();
}

Loader::State Loader::state() const {
	std::lock_guard<std::mutex> lock(mutex);
	return now;
}

void Loader::wait() {
	std::unique_lock<std::mutex> lock(mutex);
	idle.wait(lock, [this] { return !asked && !working && (!slicing || !slicer || cutWith == sensitivity); });
}

void Loader::run() {
	std::unique_lock<std::mutex> lock(mutex);
	while (!over) {
		// The sensitivity can be moved by the audio thread, which mustn't wait for anybody, not even to wake this one: so while
		// it counts, it is looked at fifty times a second. Otherwise a few times, to let go of samples that have been replaced.
		if (!asked)
			wake.wait_for(lock, std::chrono::milliseconds(slicing ? 20 : 250), [this] { return asked || over; });
		if (over)
			break;
		working = true;
		const bool load = asked;
		const std::string path = now.path;
		asked = false;
		if (load)
			stop = false;
		lock.unlock();
		if (load)
			read(path);
		else if (slicer && slicing && cutWith != sensitivity)
			cut();
		engine.samples.tidy();
		engine.cuts.tidy();
		lock.lock();
		working = false;
		idle.notify_all();
	}
}

void Loader::read(const std::string& path) {
	std::string error;
	std::shared_ptr<Sample> s;
	if (!path.empty())
		s = readSample(path, columns, error);
	std::unique_ptr<Slicer> q;
	const bool first = slicing; // then its slices are ready when it is heard, and until then the old one plays on
	if (s && first)
		q.reset(new Slicer(*s, &stop));
	{
		std::lock_guard<std::mutex> lock(mutex);
		if (asked) // another one is wanted already
			return;
		now.error = error;
		now.busy = false;
	}
	sample = s;
	slicer = std::move(q);
	cutWith = -1.f;
	engine.previewSlice = -1;
	if (slicer)
		cut();
	engine.samples.give(s);
	if (!s)
		engine.cuts.give(nullptr);
	if (s && !first) {
		slicer.reset(new Slicer(*s, &stop));
		if (!stop)
			cut();
		else
			slicer.reset();
	}
}

void Loader::cut() {
	const float with = sensitivity;
	std::shared_ptr<Cuts> c = std::make_shared<Cuts>();
	c->of = sample;
	c->at = slicer->cut(with);
	engine.cuts.give(c);
	std::lock_guard<std::mutex> lock(mutex);
	cutWith = with;
}

} // namespace antioch
