#include "rig.hpp"

// A clock of one-millisecond pulses, a whole number of samples apart.
static void clocked(Rig& r, long every, long first = 0) {
	r.in.clockPatched = true;
	r.before = [&r, every, first](long t) { r.in.clock = t >= first && (t - first) % every < 48 ? 10.f : 0.f; };
}
static Times every(long step, int n, long first = 0) {
	Times t;
	for (int i = 0; i < n; i++)
		t.push_back(first + i * step);
	return t;
}

TEST(clock_steps_fall_on_the_pulses) {
	// the same song at every rate: a step is 1, 2, 3 or 6 pulses
	const char* rates[] = {"PROJECT 00 00 00 00", "PROJECT 00 00 00 01", "PROJECT 00 00 00 02", "PROJECT 00 00 00 03"};
	const int pulses[] = {1, 2, 3, 6};
	for (int k = 0; k < 4; k++) {
		Rig r({"SONG 0 00", rates[k]});
		clocked(r, 1501);
		r.phrase().run(1501 * pulses[k] * 9 + 1);
		CHECK_EQ(r.stepTimes, every(1501 * pulses[k], 10));
	}
}

TEST(clock_the_first_step_waits_for_a_pulse) {
	Rig r({"PHRASE 0 0 C-4 64 0"});
	clocked(r, 5000, 777);
	r.phrase().run(12000);
	CHECK_EQ(r.stepTimes, (Times{777, 5777, 10777}));
	CHECK_EQ(r.at(), (Times{777}));
}

TEST(clock_ticks_between_the_pulses_follow_its_tempo) {
	Rig r({"PHRASE 0 0 C-4 64 0", "PHRASE 0 2 C-4 64 0 RET 02"});
	clocked(r, 3000); // twice as fast as the song's own tempo
	r.phrase().run(3000 * 3);
	CHECK_EQ(r.at(), (Times{0, 6000, 7000, 8000}));
	CHECK_NEAR(r.engine.shownTempo(), 240., .01);
}

TEST(clock_that_speeds_up_or_stops) {
	Rig r({"PHRASE 0 0 C-4 64 0 RET 01"});
	r.in.clockPatched = true;
	const Times pulses = {0, 6000, 12000, 14000, 40000}; // early, then very late
	r.before = [&](long t) {
		r.in.clock = 0.f;
		for (long p : pulses)
			if (t >= p && t < p + 48)
				r.in.clock = 10.f;
	};
	r.phrase().run(41000);
	CHECK_EQ(r.stepTimes, pulses); // every pulse is a step, whatever its distance, and nothing plays without one
}

TEST(clock_noise_is_not_a_pulse) {
	Rig r({"PHRASE 0 0 C-4 64 0"});
	r.in.clockPatched = true;
	r.before = [&](long t) { r.in.clock = t % 6000 < 100 ? 1.5f + (t % 2) * .9f - .6f : t % 2 * .05f; }; // chatter above .1 V stays one pulse
	r.phrase().run(18000);
	CHECK_EQ(r.stepTimes, (Times{1, 6001, 12001}));
}

TEST(clock_right_after_a_reset_is_ignored) {
	for (long late = 0; late <= 48; late += 16) { // up to a millisecond
		Rig r({"PHRASE 0 0 C-4 64 0"});
		r.in.clockPatched = true;
		r.before = [&](long t) {
			// a clock every 6,000 that starts over with the reset at 20,000, with its first pulse a little late
			const long since = t < 20000 ? t : t - 20000 - late;
			r.in.clock = since >= 0 && since % 6000 < 48 ? 10.f : 0.f;
			r.in.reset = t >= 20000 && t < 20048 ? 10.f : 0.f;
		};
		r.phrase().run(20000 + 13000);
		CHECK_EQ(r.rows(), (std::vector<int>{0, 1, 2, 3, 0, 1, 2}));
		CHECK_EQ(r.stepTimes, (Times{0, 6000, 12000, 18000, 20000, 26000 + late, 32000 + late}));
	}
	Rig r({"PHRASE 0 0 C-4 64 0"}); // after the millisecond it counts
	r.in.clockPatched = true;
	r.before = [&](long t) {
		r.in.reset = t >= 1000 && t < 1048 ? 10.f : 0.f;
		r.in.clock = t < 48 || (t >= 1000 + 60 && t < 1100) ? 10.f : 0.f;
	};
	r.phrase().run(3000);
	CHECK_EQ(r.stepTimes, (Times{0, 1000, 1060}));
}

TEST(reset_without_a_clock) {
	Rig r({"SONG 0 00", "CHAIN 0 0 00 00", "PHRASE 0 0 C-4 64 0"});
	r.before = [&](long t) { r.in.reset = t >= 15000 && t < 15048 ? 10.f : 0.f; };
	r.playSong().run(15000 + 6001);
	CHECK_EQ(r.rows(), (std::vector<int>{0, 1, 2, 0, 1}));
	CHECK_EQ(r.stepTimes, (Times{0, 6000, 12000, 15000, 21000}));
}

TEST(run_trigger_starts_and_stops) {
	Rig r({"SONG 0 00", "CHAIN 0 0 00 00", "PHRASE 0 0 C-4 64 0"});
	r.before = [&](long t) { r.in.run = (t >= 100 && t < 148) || (t >= 13000 && t < 13048) || (t >= 30000 && t < 30048) ? 10.f : 0.f; };
	r.run(12999);
	CHECK(r.engine.isPlaying());
	CHECK_EQ(r.stepTimes, (Times{100, 6100, 12100}));
	r.run(2);
	CHECK(!r.engine.isPlaying());
	CHECK_NEAR(r.out(CH_GATE), 0., 0.);
	r.run(6000 + 30000 - 13000); // it goes on from where it was
	CHECK(r.engine.isPlaying());
	CHECK_EQ(r.steps[3].row, 3);
}

TEST(run_gate_plays_while_it_is_high) {
	Rig r({"SONG 0 00", "CHAIN 0 0 00 00", "PHRASE 0 0 C-4 64 0", "PROJECT 00 00 00 00 01"});
	r.before = [&](long t) { r.in.run = t >= 100 && t < 7000 ? 10.f : 0.f; };
	r.run(7000);
	CHECK(r.engine.isPlaying());
	r.run(1);
	CHECK(!r.engine.isPlaying());
	r.engine.play(PLAY_PHRASE, 0, 0, 0, 0); // and the key still works
	r.run(100);
	CHECK(r.engine.isPlaying());
}

TEST(run_and_clock_in_any_order) {
	// a clock module that starts sends both at once; cables can put a sample between them
	for (long runAt = 999; runAt <= 1002; runAt++) {
		Rig r({"SONG 0 00", "CHAIN 0 0 00 00", "PHRASE 0 0 C-4 64 0"});
		r.in.clockPatched = true;
		r.before = [&](long t) {
			r.in.run = t >= runAt && t < runAt + 48 ? 10.f : 0.f;
			r.in.clock = t >= 1000 && (t - 1000) % 6000 < 48 ? 10.f : 0.f;
		};
		r.run(1000 + 12001);
		CHECK_EQ(r.rows(), (std::vector<int>{0, 1, 2}));
		CHECK_EQ(r.stepTimes, (Times{std::max(1000L, runAt), 7000, 13000}));
	}
}

TEST(clock_plugged_in_while_it_plays) {
	Rig r({"PHRASE 0 0 C-4 64 0"});
	r.before = [&](long t) {
		r.in.clockPatched = t >= 8000; // in the middle of a step
		r.in.clock = t >= 9000 && (t - 9000) % 6000 < 48 ? 10.f : 0.f;
	};
	r.phrase().run(9000 + 12001);
	CHECK_EQ(r.stepTimes, (Times{0, 6000, 9000, 15000, 21000})); // from the first pulse on, the steps are the clock's
	r.before = [&](long) {
		r.in.clockPatched = false;
		r.in.clock = 0.f;
	};
	const size_t n = r.steps.size();
	r.run(30000);
	CHECK(r.steps.size() >= n + 4); // and pulled out, it plays on
}

TEST(record_writes_to_the_nearest_step) {
	Rig r({"PHRASE 0 8 C-6 64 0"});
	r.in.in[0] = 7.f / 12.f;
	const long gates[][2] = {{1000, 7000}, {11000, 11500}, {20000, 20100}}; // step 0; nearly step 2; early in step 3
	r.before = [&](long t) {
		r.in.in[1] = 0.f;
		for (const auto& g : gates)
			if (t >= g[0] && t < g[1])
				r.in.in[1] = 10.f;
	};
	r.engine.setArmed(0, 0);
	r.phrase().run(24000);
	std::vector<int> got;
	for (const Recorded& n : r.recorded) {
		got.push_back(n.row);
		got.push_back(n.note == kOff ? -1 : n.note - kMiddleC);
	}
	CHECK_EQ(got, (std::vector<int>{0, 7, 1, -1, 2, 7, 3, -1, 3, 7, 4, -1}));
	CHECK_EQ(r.at(), (Times{1000, 11000, 20000})); // heard at once
}

TEST(record_does_not_play_a_note_twice) {
	Rig r({});
	r.in.in[0] = 1.f;
	r.before = [&](long t) { r.in.in[1] = t >= 5000 && t < 9000 ? 10.f : 0.f; };
	r.engine.setArmed(0, 0);
	r.phrase().run(5001);
	CHECK_EQ(r.recorded.size(), 1u);
	const Recorded n = r.recorded[0];
	CHECK_EQ((int) n.row, 1);
	r.song.b[Song::step(0, 1)] = n.note; // what the screen's thread does with it, in time for the step
	r.song.b[Song::step(0, 1) + 1] = n.vel;
	r.song.b[Song::step(0, 1) + 2] = n.inst;
	r.run(6000 * 18);
	CHECK_EQ(r.at(), (Times{5000, 6000 * 17})); // by hand, and when the phrase comes round
}

TEST(record_with_the_chosen_instrument) {
	Rig r({"PHRASE 0 0 C-4 64 1"});
	r.before = [&](long t) { r.in.in[1] = t >= 12100 && t < 13000 ? 10.f : 0.f; };
	r.engine.setArmed(0, 6); // not the track's number, nor what the track plays
	r.phrase().run(12200);
	CHECK_EQ(r.recorded.size(), 1u);
	CHECK_EQ((int) r.recorded[0].inst, 6);
	CHECK_NEAR(r.out(CH_GATE, 6), 10., 0.);
	Rig last({"PHRASE 0 0 C-4 64 1"});
	last.before = [&](long t) { last.in.in[1] = t >= 12100 && t < 13000 ? 10.f : 0.f; };
	last.engine.setArmed(0, 11);
	last.phrase().run(12200);
	CHECK_EQ((int) last.recorded[0].inst, 11);
	CHECK_NEAR(last.out(CH_GATE, 11), 10., 0.);
}

TEST(record_over_the_end_of_a_phrase) {
	Rig r({"SONG 0 00", "CHAIN 0 0 00 00", "CHAIN 0 1 01 00"});
	r.before = [&](long t) { r.in.in[1] = t >= 95000 && t < 95100 ? 10.f : 0.f; };
	r.engine.setArmed(0, 0);
	r.playSong().run(95050);
	CHECK_EQ(r.recorded.size(), 1u);
	CHECK_EQ((int) r.recorded[0].phrase, 1);
	CHECK_EQ((int) r.recorded[0].row, 0);
}
