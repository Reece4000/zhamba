#include "rig.hpp"

TEST(timing_steps_are_exact) {
	Rig r({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 C-4 64 0", "PHRASE 0 4 C-4 64 0", "PHRASE 0 F C-4 64 0"});
	r.phrase().run(6000 * 17);
	CHECK_EQ(r.at(), (Times{0, 6000, 24000, 90000, 96000}));
}

// At tempos that don't divide the sample rate, every step is the first sample at or after its time, however long it plays.
static void playsExactly(float rate, int tempo, int seconds) {
	Rig r({"TEMPO " + std::to_string(tempo)}, rate);
	r.phrase().run((long) rate * seconds);
	const double step = rate * 60. / tempo / 4.;
	bool exact = r.stepTimes.size() > 7;
	for (size_t i = 0; i < r.stepTimes.size(); i++)
		exact = exact && std::fabs(r.stepTimes[i] - std::ceil(i * step - 1e-6)) < 1.;
	CHECK(exact);
}
TEST(timing_does_not_drift_44100) { playsExactly(44100.f, 133, 60); }
TEST(timing_does_not_drift_48000) { playsExactly(48000.f, 97, 30); }
TEST(timing_does_not_drift_96000) { playsExactly(96000.f, 299, 10); }
TEST(timing_does_not_drift_192000) { playsExactly(192000.f, 21, 6); }

TEST(timing_groove) {
	Rig swing({"GROOVE 0 08 04"});
	swing.phrase().run(24001);
	CHECK_EQ(swing.stepTimes, (Times{0, 8000, 12000, 20000, 24000}));
	Rig skip({"GROOVE 0 06 00"}); // a 00 leaves the step out
	skip.phrase().run(12001);
	CHECK_EQ(skip.rows(), (std::vector<int>{0, 2, 4}));
	CHECK_EQ(skip.stepTimes, (Times{0, 6000, 12000}));
}

TEST(timing_retriggered_gate_falls_for_a_millisecond) {
	Rig r({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 C-4 64 0"});
	r.phrase().run(12000);
	CHECK_EQ(r.rises[0], (Times{0, 6048}));
	CHECK_EQ(r.falls[0], (Times{6000}));
	Rig off({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 OFF", "PHRASE 0 2 C-4 64 0"}); // after a pause it rises at once
	off.phrase().run(18000);
	CHECK_EQ(off.rises[0], (Times{0, 12000}));
}

TEST(song_chains_and_loops) {
	Rig r({"SONG 0 00", "SONG 1 01", "CHAIN 0 0 00 00", "CHAIN 0 1 01 0C", "CHAIN 1 0 01 00", "PHRASE 0 0 C-4 64 0 HOP FF", "PHRASE 1 0 C-5 64 0"});
	r.song.b[Song::step(0, 0) + 3] = 0; // no HOP: whole phrases
	r.playSong().run(6000 * 16 * 4);
	CHECK_EQ(r.notes(), (std::vector<int>{0, 24, 12, 0}));
	CHECK_EQ(r.at(), (Times{0, 96000, 192000, 288000}));
}

TEST(song_block_loops_to_its_own_start) {
	Rig r({"SONG 0 00", "SONG 2 01", "SONG 3 02", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "CHAIN 2 0 02 00", "PHRASE 0 0 C-3 64 0", "PHRASE 1 0 C-4 64 0", "PHRASE 2 0 C-5 64 0"});
	r.playSong(2).run(6000 * 16 * 3 + 1);
	CHECK_EQ(r.notes(), (std::vector<int>{0, 12, 0, 12}));
}

TEST(two_tracks_on_one_voice_last_note_wins) {
	const std::string one = "INST 3 \"\" 00 00 -- 01 01 00 01";
	Rig r({one, "SONG 0 00 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 0 C-4 64 3", "PHRASE 0 4 --- -- - KIL 00", "PHRASE 1 2 G-4 40 3", "PHRASE 1 6 OFF"});
	r.playSong().run(6000 * 3);
	CHECK_EQ(r.notes(3), (std::vector<int>{0, 7}));
	CHECK_NEAR(r.out(CH_PITCH, 3), 7. / 12., 1e-5);
	r.run(6000 * 2); // the first track's KIL is for a note that isn't its own any more
	CHECK_NEAR(r.out(CH_GATE, 3), 10., 0.);
	r.run(6000 * 2);
	CHECK_NEAR(r.out(CH_GATE, 3), 0., 0.);

	Rig same({one, "SONG 0 00 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 0 C-4 64 3", "PHRASE 1 0 G-4 40 3"}); // at the same moment: the later track
	same.playSong().run(100);
	CHECK_NEAR(same.out(CH_PITCH, 3), 7. / 12., 1e-5);
	CHECK_EQ(same.rises[3], (Times{0}));
}

TEST(a_track_has_no_instrument_until_a_step_names_one) {
	Rig r({"SONG 0 00 00 00 00 00 00 00 00", "CHAIN 0 0 00 00", "PHRASE 0 0 C-4 64", "PHRASE 0 1 --- -- -- CC1 FF", "PHRASE 0 2 C-4 64 2", "PHRASE 0 3 --- -- -- CC1 FF"});
	r.playSong().run(11000);
	CHECK(r.hits.empty()); // whatever the track's number is
	for (int t = 0; t < kTracks; t++)
		CHECK_EQ(r.engine.track(t).inst, (int) kNone);
	for (int i = 0; i < kInstruments; i++)
		CHECK_NEAR(r.out(CH_CC1, i), 0., 0.);
	r.run(8000);
	for (int t = 0; t < kTracks; t++) // all eight tracks play instrument 2, and no other
		CHECK_EQ(r.engine.track(t).inst, 2);
	for (int i = 0; i < kInstruments; i++) {
		CHECK_EQ(r.rises[i].size(), i == 2 ? 1u : 0u);
		CHECK_NEAR(r.out(CH_CC1, i), i == 2 ? 10. : 0., 1e-4);
	}
}
