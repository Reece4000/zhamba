#include "Sample.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wpedantic"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-value"
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif
// The decoders are this file's own: another plugin's copies can't be mistaken for them.
#define DRWAV_API static
#define DRWAV_PRIVATE static
#define DR_WAV_NO_STDIO
#define DR_WAV_IMPLEMENTATION
#include "../dep/dr_wav.h"
#define DRFLAC_API static
#define DRFLAC_PRIVATE static
#define DR_FLAC_NO_STDIO
#define DR_FLAC_IMPLEMENTATION
#include "../dep/dr_flac.h"
#define DRMP3_API static
#define DRMP3_PRIVATE static
#define DR_MP3_NO_STDIO
#define DR_MP3_IMPLEMENTATION
#include "../dep/dr_mp3.h"
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_STATIC
#include "../dep/stb_vorbis.h"
#undef L
#undef C
#undef R
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace antioch {

static const uint64_t kMostFrames = 1u << 28; // an hour and a half at 48 kHz; the places in it still fit an int
static const int64_t kMostBytes = (int64_t) 2 << 30;

static FILE* openFile(const std::string& path) {
#ifdef _WIN32
	const int n = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, NULL, 0);
	std::vector<wchar_t> wide(n > 0 ? n : 1);
	MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wide.data(), n);
	return _wfopen(wide.data(), L"rb");
#else
	return std::fopen(path.c_str(), "rb");
#endif
}

static bool readAll(const std::string& path, std::vector<uint8_t>& bytes) {
	FILE* f = openFile(path);
	if (!f)
		return false;
	uint8_t part[1 << 16];
	size_t n;
	while ((n = std::fread(part, 1, sizeof part, f)) > 0 && (int64_t) bytes.size() < kMostBytes)
		bytes.insert(bytes.end(), part, part + n);
	const bool ok = !std::ferror(f) && std::feof(f);
	std::fclose(f);
	return ok;
}

// Interleaved sound, a block at a time, into the two channels.
struct Taker {
	Sample& s;
	int channels;
	void add(const float* x, uint64_t frames) {
		for (uint64_t i = 0; i < frames; i++, x += channels) {
			s.left.push_back(std::isfinite(x[0]) ? x[0] : 0.f);
			if (channels > 1)
				s.right.push_back(std::isfinite(x[1]) ? x[1] : 0.f);
		}
	}
};
enum { kBlock = 4096 };

static bool readWav(const std::vector<uint8_t>& b, Sample& s) {
	drwav w;
	if (!drwav_init_memory(&w, b.data(), b.size(), NULL))
		return false;
	Taker t = {s, (int) w.channels};
	s.rate = w.sampleRate;
	if (t.channels > 0) {
		std::vector<float> x((size_t) kBlock * t.channels);
		uint64_t n;
		while (s.left.size() < kMostFrames && (n = drwav_read_pcm_frames_f32(&w, kBlock, x.data())) > 0)
			t.add(x.data(), n);
	}
	drwav_uninit(&w);
	return true;
}
static bool readFlac(const std::vector<uint8_t>& b, Sample& s) {
	drflac* f = drflac_open_memory(b.data(), b.size(), NULL);
	if (!f)
		return false;
	Taker t = {s, f->channels};
	s.rate = f->sampleRate;
	std::vector<float> x((size_t) kBlock * t.channels);
	uint64_t n;
	while (s.left.size() < kMostFrames && (n = drflac_read_pcm_frames_f32(f, kBlock, x.data())) > 0)
		t.add(x.data(), n);
	drflac_close(f);
	return true;
}
static bool readMp3(const std::vector<uint8_t>& b, Sample& s) {
	std::unique_ptr<drmp3> m(new drmp3);
	if (!drmp3_init_memory(m.get(), b.data(), b.size(), NULL))
		return false;
	Taker t = {s, (int) m->channels};
	s.rate = m->sampleRate;
	std::vector<float> x((size_t) kBlock * t.channels);
	uint64_t n;
	while (s.left.size() < kMostFrames && (n = drmp3_read_pcm_frames_f32(m.get(), kBlock, x.data())) > 0)
		t.add(x.data(), n);
	drmp3_uninit(m.get());
	return true;
}
static bool readOgg(const std::vector<uint8_t>& b, Sample& s) {
	int error = 0;
	stb_vorbis* v = stb_vorbis_open_memory(b.data(), (int) std::min<size_t>(b.size(), INT32_MAX), &error, NULL);
	if (!v)
		return false;
	const stb_vorbis_info info = stb_vorbis_get_info(v);
	Taker t = {s, info.channels};
	s.rate = info.sample_rate;
	std::vector<float> x((size_t) kBlock * t.channels);
	int n;
	while (s.left.size() < kMostFrames && (n = stb_vorbis_get_samples_float_interleaved(v, t.channels, x.data(), (int) x.size())) > 0)
		t.add(x.data(), n);
	stb_vorbis_close(v);
	return true;
}

std::string nameOf(const std::string& path) {
	const size_t k = path.find_last_of("/\\");
	return k == std::string::npos ? path : path.substr(k + 1);
}

bool isSampleName(const std::string& path) {
	const size_t k = path.find_last_of('.');
	if (k == std::string::npos)
		return false;
	std::string end = path.substr(k + 1);
	for (char& c : end)
		c = c >= 'A' && c <= 'Z' ? (char) (c + 32) : c;
	for (const char* known : {"wav", "wave", "aif", "aiff", "aifc", "flac", "mp3", "ogg", "oga"})
		if (end == known)
			return true;
	return false;
}

void Sample::draw(int n) {
	columns.assign(n, Column{0.f, 0.f, 0.f});
	const int all = frames();
	for (int c = 0; c < n && all; c++) {
		const int from = (int) ((int64_t) all * c / n), to = std::min(all, std::max(from + 1, (int) ((int64_t) all * (c + 1) / n)));
		Column& q = columns[c];
		double squares = 0.;
		for (int k = 0; k < (stereo() ? 2 : 1); k++) {
			const float* x = channel(k);
			for (int i = from; i < to; i++) {
				q.low = std::min(q.low, x[i]);
				q.high = std::max(q.high, x[i]);
				squares += (double) x[i] * x[i];
			}
		}
		q.loud = (float) std::sqrt(squares / (to - from) / (stereo() ? 2 : 1));
	}
}

std::shared_ptr<Sample> readSample(const std::string& path, int columns, std::string& error) {
	std::vector<uint8_t> bytes;
	error.clear();
	if (!readAll(path, bytes)) {
		error = "MISSING";
		return nullptr;
	}
	std::shared_ptr<Sample> s = std::make_shared<Sample>();
	auto starts = [&bytes](const char* with) { return bytes.size() > 12 && !std::memcmp(bytes.data(), with, 4); };
	bool ok;
	if (starts("fLaC"))
		ok = readFlac(bytes, *s);
	else if (starts("OggS"))
		ok = readOgg(bytes, *s);
	else if (starts("RIFF") || starts("RIFX") || starts("RF64") || starts("FORM") || starts("riff"))
		ok = readWav(bytes, *s);
	else
		ok = readMp3(bytes, *s);
	if (!ok || s->left.empty() || !(s->rate > 0.) || (s->stereo() && s->right.size() != s->left.size())) {
		error = "CAN'T READ";
		return nullptr;
	}
	s->left.shrink_to_fit();
	s->right.shrink_to_fit();
	s->path = path;
	s->name = nameOf(path);
	s->draw(columns);
	return s;
}

} // namespace antioch
