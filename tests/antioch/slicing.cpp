// The slices are Lodo's. The numbers are what its own analyseSamplerSlices() says of the same file.
#include "../../src/antioch/engine/Slicer.hpp"
#include "rig.hpp"

static std::shared_ptr<Sample> beat() {
	std::string error;
	std::shared_ptr<Sample> s = readSample("files/beat.wav", 10, error);
	if (!s)
		failed(__FILE__, __LINE__, error);
	return s;
}
TEST(slicer_cuts_as_lodo_does) {
	const Slicer q(*beat());
	CHECK_EQ(q.cut(.25), (Ints{0, 11024, 19294, 33074, 44100}));
	CHECK_EQ(q.cut(1.), (Ints{0, 11024, 19294, 21806, 33074, 44100}));
	CHECK_EQ(q.cut(1.5), (Ints{0, 11024, 19294, 21806, 30318, 33074, 44100}));
	CHECK_EQ(q.cut(3.), (Ints{0, 3072, 11024, 16530, 19294, 21806, 25022, 30318, 33074, 44100}));
	CHECK_EQ(q.cut(4.), (Ints{0, 3072, 11024, 16530, 19294, 21806, 25022, 30318, 33074, 38586, 44100}));
	CHECK_EQ(q.cut(.25), (Ints{0, 11024, 19294, 33074, 44100})); // and the same again, whatever came between
	CHECK_EQ(q.cut(99.), q.cut(4.));
	CHECK_EQ(q.cut(0.), q.cut(.25));
}
TEST(slicer_finds_nothing_in_nothing) {
	CHECK_EQ(Slicer(*flat(48000, 0.)).cut(4.), (Ints{0, 48000}));
	CHECK_EQ(Slicer(*flat(1)).cut(1.), (Ints{0, 1}));
	CHECK_EQ(Slicer(*flat(100)).cut(1.), (Ints{0, 100}));
}
TEST(slicer_has_a_limit) {
	std::shared_ptr<Sample> s = sound(48000 * 30, [](int i) { return i % 9600 < 2400 ? std::sin(i * .3) * (1. - (i % 9600) / 2400.) : 0.; });
	const std::vector<int> c = Slicer(*s).cut(4.);
	CHECK_EQ((int) c.size(), kMostSlices + 1);
	CHECK_EQ(c.back(), 48000 * 30);
}
TEST(slicer_stops_when_told) {
	const std::atomic<bool> stop(true);
	CHECK_EQ(Slicer(*beat(), &stop).cut(1.), (Ints{0, 44100}));
}
