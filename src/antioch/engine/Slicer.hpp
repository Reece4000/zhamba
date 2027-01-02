// Where a sound is cut into slices: Lodo's onset detector (SpectralOnsetDetector.cpp and SamplerSliceAnalysis.cpp), number for
// number, so that a sound gets the same slices here as there. It is in two parts, because only the second depends on the
// sensitivity: how much every moment sounds like a beginning is worked out once, and the cuts from that as often as they are asked for.
#pragma once
#include "Sample.hpp"
#include <atomic>

namespace antioch {

enum { kMostSlices = 92 }; // as in Lodo
const double kLeastSensitivity = .25, kMostSensitivity = 4.;

class Slicer {
public:
	// The slow part. It stops early, and there is nothing to cut, once `stop` is true.
	explicit Slicer(const Sample& sample, const std::atomic<bool>* stop = nullptr);

	// The first frame of every slice, and the end of the last one: 0, ..., frames(). Two numbers mean that there is nothing to cut.
	// For one thread at a time.
	std::vector<int> cut(double sensitivity) const;

private:
	struct Candidate {
		int64_t at;
		float score;
		bool anchored;
	};
	std::vector<float> mono;
	double rate;
	float meanRms = 0.f;
	std::vector<float> scores, frameRms; // of every hop
	std::vector<int> support;
	mutable std::vector<int64_t> exact; // where in a hop it begins, once it has been looked for; -1 before

	float at(int i) const { return i < 0 || i >= (int) mono.size() ? 0.f : mono[i]; }
	float meanAbs(int centre, int radius) const;
	int64_t refine(int frame) const;
	int64_t snap(int64_t sample) const;
	Candidate candidate(int frame, float score, bool anchored) const;
	std::vector<Candidate> find(double sensitivity) const;
};

} // namespace antioch
