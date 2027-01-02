// A sound in memory, and how it gets there from a file.
#pragma once
#include <memory>
#include <string>
#include <vector>

namespace antioch {

struct Sample {
	std::vector<float> left, right; // right is empty if the sound is mono
	double rate = 44100.;
	std::string path, name;

	struct Column { // what the display draws of a part of it, from -1 to 1
		float low, high, loud;
	};
	std::vector<Column> columns;

	int frames() const { return (int) left.size(); }
	bool stereo() const { return !right.empty(); }
	const float* channel(int c) const { return c && stereo() ? right.data() : left.data(); }
	float mono(int i) const { return stereo() ? (left[i] + right[i]) / 2.f : left[i]; }
	double seconds() const { return frames() / rate; }
	void draw(int columns); // works out `columns`
};

// WAV, AIFF, FLAC, MP3 and Ogg Vorbis. Nothing, and a word in `error`, if it can't be read. Of more than two channels the first
// two are taken.
std::shared_ptr<Sample> readSample(const std::string& path, int columns, std::string& error);
bool isSampleName(const std::string& path); // by its ending
std::string nameOf(const std::string& path);

} // namespace antioch
