#include "rig.hpp"
#include <algorithm>

TEST(output_volts) {
	const char* notes[] = {"C-0", "A-3", "C-4", "C-5", "B-9"};
	const double volts[] = {-4., -3. / 12., 0., 1., 71. / 12.};
	for (int i = 0; i < 5; i++) {
		Rig r({std::string("PHRASE 0 0 ") + notes[i] + " 7F 0"});
		r.phrase().run(1);
		CHECK_NEAR(r.out(CH_PITCH), volts[i], 1e-5);
		CHECK_NEAR(r.out(CH_GATE), 10., 0.);
		CHECK_NEAR(r.out(CH_VEL), 10., 1e-5);
		CHECK_NEAR(r.out(CH_MOD), 0., 0.);
	}
	Rig r({"PHRASE 0 0 C-4 -- 0", "PHRASE 0 1 --- 40 --"});
	r.phrase().run(1);
	CHECK_NEAR(r.out(CH_VEL), 100 / 12.7, 1e-4); // without a velocity
	r.run(6000);
	CHECK_NEAR(r.out(CH_VEL), 64 / 12.7, 1e-4); // a velocity by itself
	CHECK_EQ(r.hits.size(), 1u);
}

TEST(output_is_quiet_before_anything_plays) {
	Rig r({"CC 3 1 \"CUT\" 00 80", "CC 3 2 \"PAN\" 01 80"});
	r.run(100);
	for (int i = 0; i < kInstruments; i++) {
		CHECK_NEAR(r.out(CH_PITCH, i), 0., 0.);
		CHECK_NEAR(r.out(CH_GATE, i), 0., 0.);
	}
	CHECK_NEAR(r.out(CH_CC1, 3), 128 / 25.5, 1e-4); // but the CCs are where the instrument says
	CHECK_NEAR(r.out(CH_CC2, 3), 128 / 25.5 - 5., 1e-4);
}

TEST(every_instrument_has_an_output_of_its_own) {
	// one track plays all twelve, a step each, a semitone higher every time
	std::vector<std::string> lines = {"CC B 4 \"LAST\" 01 FF", "MOD A 0 01 02 7F 00 04 00"};
	const char* notes[] = {"C-4", "C#4", "D-4", "D#4", "E-4", "F-4", "F#4", "G-4", "G#4", "A-4", "A#4", "B-4"};
	const std::string digits = "0123456789ABCDEF";
	for (int i = 0; i < kInstruments; i++)
		lines.push_back(std::string("PHRASE 0 ") + digits[i] + " " + notes[i] + " 64 " + digits[i]);
	Rig r(lines);
	r.phrase().run(6000 * kInstruments);
	CHECK_EQ(r.hits.size(), (size_t) kInstruments);
	for (int i = 0; i < kInstruments; i++) {
		CHECK_EQ(r.at(i), (Times{6000 * i}));
		CHECK_EQ(r.notes(i), (std::vector<int>{i}));
		CHECK_NEAR(r.out(CH_PITCH, i), i / 12., 1e-5); // and each keeps its pitch when the others play
	}
	CHECK_NEAR(r.out(CH_CC4, 11), 5., 1e-4);
	CHECK_NEAR(r.out(CH_CC4, 3), 0., 0.);
}

TEST(output_follows_a_CC_that_is_changed_while_playing) {
	Rig r({"PHRASE 0 0 C-4 64 0 CC1 FF"});
	r.phrase().run(3000);
	CHECK_NEAR(r.out(CH_CC1), 10., 1e-4);
	r.song.b[Song::cc(0, 1, CC_VALUE)] = 51;
	r.engine.setSong(&r.song);
	r.run(1);
	CHECK_NEAR(r.out(CH_CC1), 2., 1e-4);
}

TEST(instrument_transpose_gate_and_scale) {
	Rig r({"INST 0 \"\" F4 04 -- 01 01", "PHRASE 0 0 C-4 64 0"}); // an octave down, four ticks long
	r.phrase().run(6000);
	CHECK_NEAR(r.out(CH_PITCH), -1., 1e-5);
	CHECK_EQ(r.falls[0], (Times{4000}));
	Rig s({"PROJECT 03 00 01", "PHRASE 0 0 C-4 64 0"}); // three semitones up in C major: D
	s.phrase().run(1);
	CHECK_NEAR(s.out(CH_PITCH), 2. / 12., 1e-5);
}

static float at(Rig& r, int channel, long sample) {
	r.run(sample + 1 - r.now);
	return r.out(channel);
}

TEST(modulator_AHD) {
	Rig r({"MOD 0 0 01 02 7F 04 02 08", "PHRASE 0 0 C-4 64 0"}); // to MOD: up in 4 ticks, 2 at the top, down in 8
	r.phrase();
	CHECK_NEAR(at(r, CH_MOD, 2000), 5., .01);
	CHECK_NEAR(at(r, CH_MOD, 5000), 10., .001);
	CHECK_NEAR(at(r, CH_MOD, 10000), 2.5, .01);
	CHECK_NEAR(at(r, CH_MOD, 15000), 0., .001);
}
TEST(modulator_ADSR) {
	Rig r({"MOD 0 0 02 03 7F 02 02 80 04", "PHRASE 0 0 C-4 64 0", "PHRASE 0 1 OFF"}); // to CC1
	r.phrase();
	CHECK_NEAR(at(r, CH_CC1, 1000), 5., .01);
	CHECK_NEAR(at(r, CH_CC1, 5000), 128 / 25.5, .001);
	CHECK_NEAR(at(r, CH_CC1, 8000), 128 / 25.5 / 4, .01);
	CHECK_NEAR(at(r, CH_CC1, 10100), 0., .001);
}
TEST(modulator_LFO) {
	Rig r({"MOD 0 0 03 02 7F 03 01 01", "CC 0 0 \"\" 01 80", "PHRASE 0 0 C-4 64 0"}); // up, a step long, from the note on
	r.phrase();
	CHECK_NEAR(at(r, CH_MOD, 1500), -2.5, .05);
	CHECK_NEAR(at(r, CH_MOD, 4500), 2.5, .05);
	CHECK_NEAR(at(r, CH_MOD, 7500), -2.5, .05);
	Rig once({"MOD 0 0 03 02 7F 03 01 02", "CC 0 0 \"\" 01 80", "PHRASE 0 0 C-4 64 0"});
	once.phrase();
	CHECK_NEAR(at(once, CH_MOD, 7500), 5., .05);
}
TEST(modulator_to_pitch_and_velocity) {
	Rig r({"MOD 0 0 01 00 30 00 01 04", "MOD 0 1 01 01 7F 00 00 06", "PHRASE 0 0 C-4 7F 0"}); // 30h is 12 semitones
	r.phrase();
	CHECK_NEAR(at(r, CH_PITCH, 500), 1., .001);
	CHECK_NEAR(at(r, CH_PITCH, 5500), 0., .001);
	CHECK_NEAR(at(r, CH_VEL, 6000), 0., .01);
}
TEST(outputs_stay_in_their_range) {
	Rig r({"MOD 0 0 01 02 7F 00 20 00", "MOD 0 1 01 02 7F 00 20 00", "MOD 0 2 01 00 7F 00 20 00", "CC 0 0 \"\" 00 FF", "PHRASE 0 0 B-9 7F 0"});
	r.phrase().run(100);
	CHECK_NEAR(r.out(CH_MOD), 10., 0.);
	CHECK(r.out(CH_PITCH) <= 10.f);
}

TEST(mute_and_preview) {
	Rig r({"SONG 0 00 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 0 C-4 64 0", "PHRASE 1 0 C-4 64 1", "PHRASE 0 1 C-4 64 0", "PHRASE 1 1 C-4 64 1"});
	r.playSong().run(100);
	r.engine.setMute(1);
	r.run(1);
	CHECK_NEAR(r.out(CH_GATE, 0), 0., 0.); // quiet at once
	r.run(8000);
	CHECK_EQ(r.at(0).size(), 1u);
	CHECK_EQ(r.at(1).size(), 2u);
	Rig p({});
	p.engine.preview(2, kMiddleC + 12, 127);
	p.run(10);
	CHECK_NEAR(p.out(CH_PITCH, 2), 1., 1e-5);
	CHECK_NEAR(p.out(CH_GATE, 2), 10., 0.);
	p.engine.previewOff(2);
	p.run(1);
	CHECK_NEAR(p.out(CH_GATE, 2), 0., 0.);
}
