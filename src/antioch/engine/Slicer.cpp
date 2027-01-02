#include "Slicer.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <deque>
#include <limits>
#include <numeric>

namespace antioch {
namespace {

// Lodo's OnsetDetectionOptions, as they stand there.
const double kPi = 3.14159265358979323846;
enum { kOrder = 11, kFrame = 1 << kOrder, kHop = 512, kHistory = 8, kBands = 24 };
const double kLowest = 20., kHighest = 16000., kBacktrack = .018, kZeroSearch = .003;
const float kDecay = .72f, kHighBias = .35f;
const float kEnvelopeWeight = 2.4f, kFluxWeight = 1.f, kShapeWeight = .4f, kColourWeight = .55f, kCentroidWeight = .32f;
const float kLeastScore = 2.2f, kLeastEnergy = .08f;
const float kLeastDb = -120.f, kLeastMagnitude = 1.0e-9f, kLeastRms = 1.0e-7f;

template <typename T>
T clamp(T v, T lo, T hi) { return v < lo ? lo : hi < v ? hi : v; }
float toDb(float gain) { return gain > 0.f ? std::max(kLeastDb, std::log10(gain) * 20.f) : kLeastDb; }

// How strong each frequency is in kFrame numbers.
class Spectrum {
public:
	Spectrum() : turns(kFrame / 2), work(kFrame), order(kFrame) {
		for (int i = 0; i < kFrame / 2; i++)
			turns[i] = std::polar(1., -2. * kPi * i / kFrame);
		for (int i = 0; i < kFrame; i++) {
			int r = 0;
			for (int k = 0; k < kOrder; k++)
				r |= (i >> k & 1) << (kOrder - 1 - k);
			order[i] = r;
		}
	}
	void magnitudes(const std::vector<float>& x, std::vector<float>& out) {
		for (int i = 0; i < kFrame; i++)
			work[order[i]] = x[i];
		for (int size = 2; size <= kFrame; size *= 2)
			for (int from = 0, step = kFrame / size; from < kFrame; from += size)
				for (int k = 0; k < size / 2; k++) {
					std::complex<double>&a = work[from + k], &b = work[from + k + size / 2];
					const std::complex<double>& t = turns[k * step];
					const std::complex<double> q(b.real() * t.real() - b.imag() * t.imag(), b.real() * t.imag() + b.imag() * t.real());
					b = a - q;
					a += q;
				}
		for (int i = 0; i <= kFrame / 2; i++)
			out[i] = (float) std::sqrt(work[i].real() * work[i].real() + work[i].imag() * work[i].imag());
	}

private:
	std::vector<std::complex<double>> turns, work;
	std::vector<int> order;
};

struct Bin {
	int fft;
	float hz, weight;
	int band, colour;
};

struct Features {
	std::vector<float> db;
	std::array<float, kBands> shape;
	std::array<float, 3> colour;
	float rms = 0.f, energyDb = kLeastDb, hopRms = 0.f, hopPeak = 0.f, hopEnergyDb = kLeastDb, hopPeakDb = kLeastDb, centroid = 0.f;
	Features() {
		shape.fill(0.f);
		colour.fill(0.f);
	}
};

std::vector<Bin> makeBins(double rate, float& totalWeight) {
	std::vector<Bin> bins;
	const double lowest = kLowest, highest = std::min(kHighest, rate * .5);
	const int first = std::max(1, (int) std::ceil(lowest * kFrame / rate)), last = std::min(kFrame / 2, (int) std::floor(highest * kFrame / rate));
	totalWeight = 0.f;
	for (int k = first; k <= last; k++) {
		Bin b;
		b.fft = k;
		b.hz = (float) (k * rate / kFrame);
		const double span = std::log(highest / lowest);
		const float place = b.hz <= 0.f || highest <= lowest || !(span > 0.) ? 0.f : clamp((float) (std::log((double) b.hz / lowest) / span), 0.f, 1.f);
		b.band = clamp((int) (place * kBands), 0, kBands - 1);
		b.weight = 1.f + kHighBias * place;
		b.colour = b.hz < 250.f ? 0 : b.hz < 4000.f ? 1 : 2;
		bins.push_back(b);
		totalWeight += b.weight;
	}
	return bins;
}

template <size_t N>
void normalise(std::array<float, N>& v, float sum) {
	if (sum <= std::numeric_limits<float>::epsilon()) {
		v.fill(0.f);
		return;
	}
	const float by = 1.f / sum;
	for (float& q : v)
		q *= by;
}

// What came before, the latest counting most.
void average(const std::deque<Features>& history, Features& b) {
	b.db.assign(history.back().db.size(), 0.f);
	b.energyDb = b.hopEnergyDb = b.hopPeakDb = 0.f;
	float weight = 1.f, total = 0.f;
	for (std::deque<Features>::const_reverse_iterator f = history.rbegin(); f != history.rend(); ++f) {
		for (size_t i = 0; i < f->db.size(); i++)
			b.db[i] += f->db[i] * weight;
		for (size_t i = 0; i < b.shape.size(); i++)
			b.shape[i] += f->shape[i] * weight;
		for (size_t i = 0; i < b.colour.size(); i++)
			b.colour[i] += f->colour[i] * weight;
		b.rms += f->rms * weight;
		b.energyDb += f->energyDb * weight;
		b.hopRms += f->hopRms * weight;
		b.hopPeak += f->hopPeak * weight;
		b.hopEnergyDb += f->hopEnergyDb * weight;
		b.hopPeakDb += f->hopPeakDb * weight;
		b.centroid += f->centroid * weight;
		total += weight;
		weight *= kDecay;
	}
	const float by = 1.f / total;
	for (float& v : b.db)
		v *= by;
	for (float& v : b.shape)
		v *= by;
	for (float& v : b.colour)
		v *= by;
	for (float* v : {&b.rms, &b.energyDb, &b.hopRms, &b.hopPeak, &b.hopEnergyDb, &b.hopPeakDb, &b.centroid})
		*v *= by;
}

float smoothstep(float from, float to, float x) {
	if (to <= from)
		return x >= to ? 1.f : 0.f;
	const float t = clamp((x - from) / (to - from), 0.f, 1.f);
	return t * t * (3.f - 2.f * t);
}

float scoreOf(const Features& f, const Features& b, const std::vector<Bin>& bins, float totalWeight, float meanRms, int& support) {
	support = 0;
	if (f.db.empty() || b.db.empty() || totalWeight <= 0.f)
		return 0.f;
	std::array<float, kBands> rise, count;
	rise.fill(0.f);
	count.fill(0.f);
	float flux = 0.f;
	for (size_t i = 0; i < f.db.size(); i++) {
		const float up = std::max(0.f, f.db[i] - b.db[i]);
		flux += up * bins[i].weight;
		rise[bins[i].band] += up;
		count[bins[i].band] += 1.f;
	}
	for (int k = 0; k < kBands; k++)
		if (count[k] > 0.f && rise[k] / count[k] >= 1.25f)
			support++;
	const float energyUp = std::max(0.f, f.energyDb - b.energyDb), hopUp = std::max(0.f, f.hopEnergyDb - b.hopEnergyDb), peakUp = std::max(0.f, f.hopPeakDb - b.hopPeakDb);
	const float levelUp = std::max(0.f, (f.hopRms - b.hopRms) / std::max(meanRms, kLeastRms));
	float shape = 0.f, colour = 0.f;
	for (size_t i = 0; i < f.shape.size(); i++)
		shape += std::abs(f.shape[i] - b.shape[i]);
	shape *= .5f;
	for (size_t i = 0; i < f.colour.size(); i++) {
		const float d = f.colour[i] - b.colour[i];
		colour += d * d;
	}
	colour = std::sqrt(colour);
	const float centroid = f.centroid > 1.f && b.centroid > 1.f ? std::abs(std::log2(f.centroid / b.centroid)) : 0.f;
	const float energy = std::max(f.rms, f.hopRms) / std::max(meanRms, kLeastRms), gate = smoothstep(kLeastEnergy, std::max(kLeastEnergy * 3.f, .35f), energy);
	const float loudness = clamp(std::pow(std::max(energy, 0.f), .35f), .2f, 2.25f);

	float score = 0.f;
	score += kEnvelopeWeight * (hopUp * 1.15f + peakUp * .45f + levelUp * 3.f);
	score += kFluxWeight * (flux / totalWeight);
	score += .25f * energyUp;
	score += kShapeWeight * shape * 11.f * gate;
	score += kColourWeight * colour * 8.f * gate;
	score += kCentroidWeight * centroid * 4.5f * gate;
	if (shape >= .08f || colour >= .12f)
		support += 2;
	if (hopUp >= 3.f || peakUp >= 4.5f || levelUp >= .25f)
		support += 2;
	return score * loudness;
}

float medianOf(std::vector<float> v) {
	if (v.empty())
		return 0.f;
	const size_t half = v.size() / 2;
	std::nth_element(v.begin(), v.begin() + (std::ptrdiff_t) half, v.end());
	float median = v[half];
	if (v.size() % 2 == 0)
		median = (*std::max_element(v.begin(), v.begin() + (std::ptrdiff_t) half) + median) * .5f;
	return median;
}

float thresholdOf(const std::vector<float>& scores, float sensitivity) {
	const float median = medianOf(scores);
	std::vector<float> away;
	away.reserve(scores.size());
	for (float s : scores)
		away.push_back(std::abs(s - median));
	const float mad = medianOf(std::move(away));
	return std::max(kLeastScore / sensitivity, median + std::max(mad, .15f) * (3.4f / sensitivity));
}

bool isPeak(const std::vector<float>& scores, int i, int radius) {
	for (int k = std::max(0, i - radius); k <= std::min((int) scores.size() - 1, i + radius); k++)
		if (k != i && scores[k] > scores[i])
			return false;
	return true;
}

} // namespace

Slicer::Slicer(const Sample& sample, const std::atomic<bool>* stop) : rate(sample.rate) {
	const int n = sample.frames();
	if (!n || !(rate > 0.))
		return;
	mono.resize(n);
	for (int i = 0; i < n; i++)
		mono[i] = sample.mono(i);

	// how loud it is, without its silences
	float peak = 0.f;
	for (float x : mono)
		peak = std::max(peak, std::abs(x));
	const float silence = std::max(peak * .01f, 1.0e-5f);
	double squares = 0.;
	int64_t count = 0;
	for (float x : mono)
		if (!(std::abs(x) < silence)) {
			squares += (double) x * x;
			count++;
		}
	if (!count) {
		for (float x : mono)
			squares += (double) x * x;
		count = n;
	}
	meanRms = std::max(kLeastRms, (float) std::sqrt(squares / count));

	float totalWeight;
	const std::vector<Bin> bins = makeBins(rate, totalWeight);
	if (bins.empty())
		return;
	std::vector<float> window(kFrame), x(kFrame), magnitudes(kFrame / 2 + 1);
	for (int i = 0; i < kFrame; i++)
		window[i] = (float) (.5 - .5 * std::cos(2. * kPi * i / (kFrame - 1)));
	Spectrum spectrum;
	std::deque<Features> history;
	std::vector<float> raw;
	const int hops = 1 + (n - 1) / kHop;
	raw.reserve(hops);
	frameRms.reserve(hops);
	support.reserve(hops);
	for (int h = 0; h < hops; h++) {
		if (stop && *stop) {
			frameRms.clear();
			support.clear();
			return;
		}
		Features f;
		double all = 0., hop = 0.;
		int inHop = 0;
		for (int i = 0; i < kFrame; i++) {
			const int k = h * kHop + i;
			const float v = at(k);
			x[i] = v * window[i];
			all += (double) v * v;
			if (i < kHop && k < n) {
				hop += (double) v * v;
				f.hopPeak = std::max(f.hopPeak, std::abs(v));
				inHop++;
			}
		}
		f.rms = (float) std::sqrt(all / kFrame);
		f.energyDb = toDb(std::max(f.rms, kLeastRms));
		if (inHop)
			f.hopRms = (float) std::sqrt(hop / inHop);
		f.hopEnergyDb = toDb(std::max(f.hopRms, kLeastRms));
		f.hopPeakDb = toDb(std::max(f.hopPeak, kLeastRms));
		spectrum.magnitudes(x, magnitudes);
		f.db.resize(bins.size());
		float total = 0.f, weighted = 0.f, power = 0.f;
		for (size_t i = 0; i < bins.size(); i++) {
			const Bin& b = bins[i];
			const float m = std::max(magnitudes[b.fft] / (float) kFrame, kLeastMagnitude), p = m * m;
			f.db[i] = toDb(m);
			f.shape[b.band] += p;
			f.colour[b.colour] += p;
			power += p;
			total += m;
			weighted += m * b.hz;
		}
		normalise(f.shape, power);
		normalise(f.colour, power);
		f.centroid = total > kLeastMagnitude ? weighted / total : (float) clamp(rate * .25, 20., 16000.);

		frameRms.push_back(std::max(f.hopRms, f.rms * .25f));
		int supported = 0;
		float score = 0.f;
		if (!history.empty()) {
			Features before;
			average(history, before);
			score = scoreOf(f, before, bins, totalWeight, meanRms, supported);
		}
		raw.push_back(score);
		support.push_back(supported);
		history.push_back(std::move(f));
		if (history.size() > kHistory)
			history.pop_front();
	}
	exact.assign(raw.size(), -1);
	scores = raw;
	for (size_t i = 1; i + 1 < raw.size(); i++)
		scores[i] = raw[i - 1] * .25f + raw[i] * .5f + raw[i + 1] * .25f;
}

float Slicer::meanAbs(int centre, int radius) const {
	const int from = std::max(0, centre - radius), to = std::min((int) mono.size(), centre + radius + 1);
	if (from >= to)
		return 0.f;
	double sum = 0.;
	for (int i = from; i < to; i++)
		sum += std::abs(mono[i]);
	return (float) (sum / (to - from));
}

// From the hop that was found to the sample where the level begins to rise.
int64_t Slicer::refine(int frame) const {
	const int n = (int) mono.size(), start = frame * kHop;
	const int before = std::max(kHop * 3, (int) std::round(kBacktrack * rate)), after = std::max((int) kHop, (int) std::round(.018 * rate));
	const int from = std::max(0, start - before), to = std::min(n - 1, start + after);
	if (from >= to)
		return clamp(start, 0, std::max(0, n - 1));
	const int radius = std::max(8, (int) std::round(.0015 * rate)), step = std::max(4, radius / 3);
	float peak = 0.f;
	for (int i = from; i <= to; i++)
		peak = std::max(peak, std::abs(mono[i]));
	auto riseAt = [&](int i) {
		const float a = meanAbs(i - radius, radius), b = meanAbs(i + radius, radius), rise = b - a;
		return rise + rise / std::max(a, meanRms * .05f) * meanRms * .2f;
	};
	int best = start;
	float most = -std::numeric_limits<float>::infinity();
	for (int i = from + radius; i <= to - radius; i += step) {
		const float rise = riseAt(i);
		if (rise > most) {
			most = rise;
			best = i;
		}
	}
	const float useful = std::max({meanRms * .015f, peak * .0025f, kLeastRms * 4.f});
	if (most > useful) { // the first rise that explains the peak, not the strongest after it
		const float enough = std::max(useful, most * .45f);
		for (int i = from + radius; i <= to - radius; i += step)
			if (riseAt(i) >= enough) {
				best = i;
				break;
			}
	}
	const int attackFrom = std::max(from, best - radius * 5), attackTo = std::min(to, best + radius * 2);
	const float threshold = std::max({meanRms * .08f, peak * .08f, kLeastRms * 4.f});
	for (int i = attackFrom; i <= attackTo; i++) {
		const float here = std::abs(mono[i]), next = i + 1 < n ? std::abs(mono[i + 1]) : here;
		if (std::max(here, next) >= threshold)
			return i;
	}
	return best;
}

// Back to where the wave crosses zero, and never on into the attack.
int64_t Slicer::snap(int64_t sample) const {
	const int n = (int) mono.size();
	if (n <= 1)
		return sample;
	const int centre = clamp((int) sample, 0, n - 1), radius = std::max(1, (int) std::round(kZeroSearch * rate));
	auto crosses = [&](int i) { return i > 0 && i < n && ((mono[i - 1] <= 0.f && mono[i] >= 0.f) || (mono[i - 1] >= 0.f && mono[i] <= 0.f)); };
	if (crosses(centre))
		return centre;
	int best = centre;
	float least = std::abs(mono[centre]);
	for (int k = 1; k <= radius; k++) {
		const int i = centre - k;
		if (crosses(i))
			return i;
		if (i >= 0 && std::abs(mono[i]) < least) {
			least = std::abs(mono[i]);
			best = i;
		}
	}
	return best;
}

Slicer::Candidate Slicer::candidate(int frame, float score, bool anchored) const {
	if (exact[frame] < 0)
		exact[frame] = snap(clamp<int64_t>(refine(frame), 0, std::max<int64_t>(0, (int64_t) mono.size() - 1)));
	const Candidate c = {exact[frame], score, anchored};
	return c;
}

std::vector<Slicer::Candidate> Slicer::find(double wanted) const {
	std::vector<Candidate> found, kept;
	if (scores.empty())
		return kept;
	const float sensitivity = (float) wanted, threshold = thresholdOf(scores, sensitivity);
	const double spacing = clamp(.1 / std::sqrt(wanted), .035, .22);
	const int leastSupport = wanted >= 2. ? 2 : wanted <= .5 ? 4 : 3, radius = std::max(1, (int) std::round(.020 * rate / kHop));

	const float audible = std::max(meanRms * .35f, kLeastRms * 4.f);
	for (size_t i = 0; i < frameRms.size(); i++)
		if (frameRms[i] >= audible) {
			found.push_back(candidate((int) i, threshold, true));
			break;
		}
	for (int i = 0; i < (int) scores.size(); i++) {
		if (scores[i] < threshold)
			continue;
		const bool strong = scores[i] >= threshold * (1.75f / std::sqrt(sensitivity));
		if ((support[i] < leastSupport && !strong) || !isPeak(scores, i, radius))
			continue;
		found.push_back(candidate(i, scores[i], false));
	}
	std::sort(found.begin(), found.end(), [](const Candidate& a, const Candidate& b) { return a.at == b.at ? a.score > b.score : a.at < b.at; });

	const int64_t apart = (int64_t) (spacing * rate);
	for (const Candidate& c : found) {
		if (kept.empty() || c.at - kept.back().at >= apart) {
			kept.push_back(c);
			continue;
		}
		Candidate& last = kept.back();
		if (last.anchored && c.at >= last.at)
			continue;
		if (c.anchored || c.score > last.score)
			last = c;
	}
	return kept;
}

std::vector<int> Slicer::cut(double sensitivity) const {
	const double n = (double) mono.size();
	std::vector<double> places = {0.};
	if (!std::isfinite(sensitivity))
		sensitivity = 1.;
	for (const Candidate& c : find(clamp(sensitivity, kLeastSensitivity, kMostSensitivity))) {
		const double place = (double) c.at / n;
		if (place > .015 && place < 1.)
			places.push_back(place);
	}
	places.push_back(1.);
	std::sort(places.begin(), places.end());
	places.erase(std::unique(places.begin(), places.end(), [](double a, double b) { return std::abs(a - b) <= 1.0e-5; }), places.end());
	if (places.size() > kMostSlices + 1)
		places.resize(kMostSlices + 1);
	places.front() = 0.;
	places.back() = 1.;
	std::vector<int> frames;
	for (double p : places)
		frames.push_back((int) std::llround(p * n));
	return frames;
}

} // namespace antioch
