// Files: read, drawn, loaded while it plays, and sliced.
#include "../../src/antioch/engine/Loader.hpp"
#include "rig.hpp"
#include <chrono>
#include <cstdio>
#include <thread>

// the same half second in every format: left 440 Hz at .5, right 660 Hz at .25 (made with afconvert, flac and lame)
static void checkTone(const char* file, double rate, double near, int late = 0) {
	std::string error;
	std::shared_ptr<Sample> s = readSample(std::string("files/") + file, 100, error);
	if (!s)
		return failed(file, 0, "can't be read: " + error);
	CHECK_EQ(s->rate, rate);
	CHECK(s->stereo());
	CHECK(s->frames() >= 22050 && s->frames() < 22050 + 3000);
	CHECK_EQ(s->name, std::string(file));
	double most = 0.;
	for (int i = 4000; i < 18000; i++) {
		most = std::max(most, std::fabs(s->left[i + late] - .5 * std::sin(2. * kPi * 440. * i / rate)));
		most = std::max(most, std::fabs(s->right[i + late] - .25 * std::sin(2. * kPi * 660. * i / rate)));
	}
	if (most > near)
		failed(file, 0, "is off by " + show(most));
}
TEST(read_wav) {
	checkTone("tone16.wav", 44100, 1e-4);
	checkTone("tone24.wav", 44100, 1e-5);
	checkTone("tone32f.wav", 44100, 1e-5);
}
TEST(read_aiff) {
	checkTone("tone16.aiff", 44100, 1e-4);
	checkTone("tone24.aiff", 44100, 1e-5);
	checkTone("tone32f.aifc", 44100, 1e-5);
}
TEST(read_flac) { checkTone("tone16.flac", 44100, 1e-4); }
TEST(read_mp3) { checkTone("tone.mp3", 44100, .04); }
TEST(read_ogg) { checkTone("tone.ogg", 44100, .04); }
TEST(read_what_isnt_sound) {
	std::string error;
	CHECK(!readSample("files/nowhere.wav", 10, error));
	CHECK_EQ(error, std::string("MISSING"));
	CHECK(!readSample("files.cpp", 10, error));
	CHECK_EQ(error, std::string("CAN'T READ"));
	CHECK(!readSample("files", 10, error)); // a folder
	CHECK(isSampleName("/a/b.c/Kick.WAV") && isSampleName("C:\\x\\y.Flac") && isSampleName("a.aif") && isSampleName("a.ogg"));
	CHECK(!isSampleName("a.vcv") && !isSampleName("wav") && !isSampleName("a.wav/b"));
}
TEST(read_broken_files) { // cut short, and with bytes thrown about: whatever comes of it, it isn't a crash
	std::mt19937 q(3);
	for (const char* name : {"tone16.wav", "tone24.aiff", "tone32f.aifc", "tone16.flac", "tone.mp3", "tone.ogg"}) {
		std::FILE* f = std::fopen((std::string("files/") + name).c_str(), "rb");
		if (!f)
			return failed(name, 0, "isn't there");
		std::vector<unsigned char> b(1 << 20);
		b.resize(std::fread(b.data(), 1, b.size(), f));
		std::fclose(f);
		for (int i = 0; i < 40; i++) {
			std::vector<unsigned char> c(b.begin(), b.begin() + (i % 2 ? b.size() : q() % b.size()));
			for (int k = 0; k < (i < 4 ? 0 : 1 + (int) (q() % 20)) && !c.empty(); k++)
				c[q() % 3 ? q() % std::min<size_t>(c.size(), 200) : q() % c.size()] = (unsigned char) q();
			const std::string path = std::string("build/broken-") + name;
			f = std::fopen(path.c_str(), "wb");
			std::fwrite(c.data(), 1, c.size(), f);
			std::fclose(f);
			std::string error;
			std::shared_ptr<Sample> s = readSample(path, 50, error);
			if (s)
				for (float x : s->left)
					if (!std::isfinite(x))
						return failed(name, i, "not a number");
		}
	}
}
TEST(drawn) {
	std::shared_ptr<Sample> s = sound(1000, [](int i) { return i < 500 ? 0. : i % 2 ? .5 : -.25; });
	s->draw(10);
	CHECK_EQ((int) s->columns.size(), 10);
	CHECK(s->columns[4].high == 0.f && s->columns[5].high == .5f && s->columns[5].low == -.25f);
	s = flat(3);
	s->draw(10); // fewer frames than columns
	CHECK_NEAR(s->columns[9].high, .8, 1e-6);
}

// ---- Loading.
TEST(load_while_it_plays) {
	Rig r;
	Loader loader(r.e, 100);
	r.set.loop = true;
	r.gate[0] = true;
	std::atomic<bool> done(false);
	std::thread other([&] { // what a person does, with no regard for the sound
		std::mt19937 q(1);
		const char* files[] = {"tone16.wav", "tone.mp3", "tone16.flac", "nowhere.wav", "tone32f.aifc", ""};
		for (int i = 0; i < 60; i++) {
			const std::string file = files[q() % 6];
			loader.slicing = q() % 2;
			loader.sensitivity = .25f + (q() % 100) / 30.f;
			loader.load(file.empty() ? "" : "files/" + file);
			if (q() % 2)
				loader.wait();
		}
		loader.load("files/tone24.wav");
		loader.wait();
		done = true;
	});
	float most = 0.f;
	int n = 0;
	while (!done) {
		r.set.slicing = ++n & 1024;
		r.gate[0] = n & 256;
		r.run(64);
		most = std::max(most, r.step());
		r.clear();
	}
	other.join();
	CHECK(most < .15f);
	CHECK_EQ(loader.state().name, std::string("tone24.wav"));
	CHECK(loader.state().error.empty() && !loader.state().busy);
	r.gate[0] = false;
	r.run(1000);
	r.gate[0] = true;
	r.run(1000);
	CHECK(r.e.shownNow(0));
	r.e.samples.tidy();
	CHECK_EQ((int) r.e.samples.alive(), 1);
}
TEST(load_says_what_is_wrong) {
	Player e;
	Loader loader(e, 100);
	loader.load("files/nowhere.wav");
	loader.wait();
	CHECK_EQ(loader.state().error, std::string("MISSING"));
	CHECK_EQ(loader.state().path, std::string("files/nowhere.wav")); // it is still what the patch wants
	loader.load("");
	loader.wait();
	CHECK(loader.state().error.empty());
}
TEST(sensitivity_follows) {
	Player e;
	Loader loader(e, 100);
	loader.slicing = true;
	loader.load("files/beat.wav");
	loader.wait();
	const size_t few = e.cuts.last()->at.size();
	loader.sensitivity = 4.f;
	for (int i = 0; i < 100 && e.cuts.last()->at.size() == few; i++)
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
	CHECK(e.cuts.last()->at.size() > few);
}
