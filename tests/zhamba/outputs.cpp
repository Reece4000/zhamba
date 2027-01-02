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
	p.engine.previewOff();
	p.run(1);
	CHECK_NEAR(p.out(CH_GATE, 2), 0., 0.);
}

// ---- A new note starts from the instrument's own values.
TEST(outputs_what_a_command_sets_lasts_until_the_next_note) {
	Rig r({"CC 0 0 \"\" 00 20", "CC 0 1 \"\" 00 40", "PHRASE 0 0 C-4 64 0 MOD 80 CC1 FF", "PHRASE 0 1 --- -- -- CC1 C0", "PHRASE 0 2 C-4 64 0", "PHRASE 0 3 D-4 -- --", "PHRASE 0 4 C-4 64 0 CC1 10",
		"PHRASE 0 5 C-4 64 0 RET 02 MOD 90"});
	const float mod = 32 / 25.5f, cc1 = 64 / 25.5f;
	r.phrase().run(3000);
	CHECK_NEAR(r.out(CH_MOD), 128 / 25.5, 1e-4);
	CHECK_NEAR(r.out(CH_CC1), 10., 1e-4);
	r.run(6000); // no new note: it goes on from there
	CHECK_NEAR(r.out(CH_MOD), 128 / 25.5, 1e-4);
	CHECK_NEAR(r.out(CH_CC1), 192 / 25.5, 1e-4);
	r.run(6000);
	CHECK_NEAR(r.out(CH_MOD), mod, 1e-4);
	CHECK_NEAR(r.out(CH_CC1), cc1, 1e-4);
	r.run(12000);
	CHECK_NEAR(r.out(CH_MOD), mod, 1e-4);
	CHECK_NEAR(r.out(CH_CC1), 16 / 25.5, 1e-4);
	r.run(8500); // a note that RET strikes again is still the same one
	CHECK(r.at().size() > 5);
	CHECK_NEAR(r.out(CH_MOD), 144 / 25.5, 1e-4);
}
TEST(outputs_velocity_holds_or_goes_with_the_gate) {
	Rig r({"INST 0 \"A\" 00 02 -- 01 01 00", "INST 1 \"B\" 00 02 -- 01 01 01", "SONG 0 00 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 0 C-4 7F 0", "PHRASE 1 0 C-4 7F 1"});
	r.playSong().run(1500);
	CHECK_NEAR(r.out(CH_VEL, 0), 10., 1e-4);
	CHECK_NEAR(r.out(CH_VEL, 1), 10., 1e-4);
	r.run(1000);
	CHECK_NEAR(r.out(CH_GATE, 1), 0., 0.);
	CHECK_NEAR(r.out(CH_VEL, 0), 10., 1e-4);
	CHECK_NEAR(r.out(CH_VEL, 1), 0., 0.);
}

// ---- A step that is played by hand sounds as it does in the song.
static void byHand(Rig& r, int row, int inst, long samples) { // within run(), so that the note is counted
	const long at = r.now;
	r.before = [&r, row, inst, at](long now) {
		if (now == at)
			r.engine.previewStep(0, row, inst);
	};
	r.run(samples);
	r.before = nullptr;
}
TEST(preview_of_a_step_is_as_the_song_plays_it) {
	const std::vector<std::string> song = {"INST 0 \"A\" 00 08 05 01 01 00", "CC 0 0 \"\" 00 20", "TABLE 5 0 00 -- CC2 44", "TABLE 5 2 03 40", "PHRASE 0 0 C-4 60 0 MOD 80", "PHRASE 0 3 E-4 50 0 ARP 47 CC1 C0 RET 13",
		"PHRASE 0 6 G-4 -- 0 KIL 03 VEL 22", "PHRASE 0 9 A-3 70 0 VIB 4F TBL 05", "PHRASE 0 C C-5 10 0 REP 10 CC1 C0", "PHRASE 0 D C-5 10 0 REP 10 REP 05"};
	for (int row : {0, 3, 6, 9, 12, 13}) {
		Rig played(song), hand(song);
		played.phrase().run(6000 * row);
		hand.engine.previewStep(0, row, 0);
		bool same = true;
		for (int n = 0; n < 5900; n++) {
			played.run(1);
			hand.run(1);
			for (int c = 0; c < kChannels; c++)
				same = same && (std::fabs(played.out(c) - hand.out(c)) < 1e-4f || (c == CH_GATE && n < 60) || (row >= 9 && c == CH_PITCH)); // the note before has its gap, and vibrato goes on turning
		}
		CHECK(same);
	}
}
TEST(preview_of_a_step_leaves_out_what_it_can_not_hear) {
	Rig r({"PHRASE 0 0 C-4 60 0 CHA 01", "PHRASE 0 1 C-4 60 0 IFH 30", "PHRASE 0 2 C-4 64 0 INP 50", "PHRASE 0 3 C-4 64 0 NTE 20", "PHRASE 0 4 C-4 64 0 TMP FF", "PHRASE 0 5 C-4 64 0 HOP FF DEL 04", "PHRASE 0 6 OFF -- --", "PHRASE 0 8 --- -- -- CC1 40",
		"PHRASE 0 9 --- -- -- NTE A0"});
	r.in.in[0] = 1.f;
	for (int row = 0; row < 10; row++) {
		r.hits.clear();
		byHand(r, row, 0, 2500);
		CHECK_EQ(r.hits.size(), row < 6 || row == 9 ? 1u : 0u);
		if (row < 6 && r.hits.size())
			CHECK_NEAR(r.hits[0].volts, 0., 1e-5);
		if (row == 9 && r.hits.size())
			CHECK_NEAR(r.hits[0].volts, 1., 1e-5); // an input can be read at any time
		r.engine.previewOff();
		r.run(2500);
		CHECK_NEAR(r.out(CH_GATE), 0., 0.);
	}
	CHECK_NEAR(r.engine.shownTempo(), 120., 1e-6);
	r.phrase().run(100); // and into a song that plays it doesn't sound
	r.hits.clear();
	byHand(r, 3, 0, 100);
	CHECK_EQ(r.hits.size(), 0u);
}
TEST(preview_of_a_step_knows_the_rows_above) { // the instrument, TSP and REP
	Rig r({"PHRASE 0 0 C-4 64 2 TSP 05 CC1 10", "PHRASE 0 1 C-4 -- -- --- 00 REP 20", "PHRASE 0 2 D-4 64 --"});
	byHand(r, 2, 7, 100);
	CHECK_EQ(r.at(2).size(), 1u);
	CHECK_EQ(r.notes(2)[0], 7);
	CHECK_NEAR(r.out(CH_CC1, 2), 0x50 / 25.5, 1e-4);
	Rig alone({"PHRASE 0 2 D-4 64 --"}); // nobody above names one
	byHand(alone, 2, 7, 100);
	CHECK_EQ(alone.at(7).size(), 1u);
}
