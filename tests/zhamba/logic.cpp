// The logic centre: what comes of two tracks or inputs, and commands that listen to tracks and results.
#include "random.hpp"
#include "rig.hpp"
#include <algorithm>

enum { A = SOURCE_A, B = SOURCE_A + 1 };

static double volts(const Rig& r, Result k) { return r.engine.resultVolts(k); }
static int semitones(const Rig& r, Result k) { return (int) std::lround(volts(r, k) * 12.); }
// AND, OR, XOR, X>Y
static std::string gates(const Rig& r) {
	std::string s;
	for (int k = 0; k < kResults; k++)
		s += r.engine.resultGate(k) > 0.f ? '1' : '0';
	return s;
}
static Rig song(std::vector<std::string> lines, int x = 0, int y = 1) { // chain n is phrase n, and track n plays it
	for (const char* l : {"SONG 0 00 01 02 03", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "CHAIN 2 0 02 00", "CHAIN 3 0 03 00"})
		lines.push_back(l);
	Rig r(lines);
	r.in.x = (uint8_t) x;
	r.in.y = (uint8_t) y;
	r.playSong();
	return r;
}

TEST(logic_of_two_cables) {
	Rig r({});
	r.in.x = A;
	r.in.y = B;
	auto at = [&](float a, float b) {
		r.in.in[0] = a;
		r.in.in[1] = b;
		r.run(500);
	};
	at(2.f, .5f);
	CHECK_NEAR(volts(r, RESULT_MIN), .5, 1e-5);
	CHECK_NEAR(volts(r, RESULT_MAX), 2., 1e-5);
	CHECK_NEAR(volts(r, RESULT_DIFF), 1.5, 1e-5);
	CHECK_NEAR(volts(r, RESULT_HELD), 0., 1e-5); // nothing has struck yet
	CHECK_EQ(gates(r), std::string("0111"));
	at(-3.f, 4.f);
	CHECK_NEAR(volts(r, RESULT_MIN), -3., 1e-5);
	CHECK_NEAR(volts(r, RESULT_DIFF), -7., 1e-5);
	CHECK_NEAR(volts(r, RESULT_HELD), -3., 1e-5); // Y has gone up
	CHECK_EQ(gates(r), std::string("0110"));
	at(1.5f, 4.f);
	CHECK_NEAR(volts(r, RESULT_HELD), -3., 1e-5); // and stays up: X is not taken again
	CHECK_EQ(gates(r), std::string("1100"));
	at(.2f, .1f);
	CHECK_EQ(gates(r), std::string("0001")); // two cables are compared all the time
}
TEST(logic_stays_within_ten_volts) {
	Rig r({});
	r.in.x = A;
	r.in.y = B;
	for (float a : {1e30f, -1e30f, INFINITY, -INFINITY, NAN, 9.f})
		for (float b : {-1e30f, 1e30f, INFINITY, NAN, -9.f}) {
			r.in.in[0] = a;
			r.in.in[1] = b;
			r.run(3000);
			for (int k = 0; k < kResults; k++) {
				CHECK(std::fabs(r.engine.resultVolts(k)) <= 10.f); // not a number is no number up to ten either
				CHECK(r.engine.resultGate(k) == 0.f || r.engine.resultGate(k) == 10.f);
			}
		}
}

// Track 0 holds C-4. Track 1 plays G-3 for three ticks, and E-4 for three.
static const std::vector<std::string> kTwo = {"PHRASE 0 0 C-4 7F 0", "PHRASE 1 0 G-3 40 1 KIL 03", "PHRASE 1 1 E-4 40 1 KIL 03"};

TEST(logic_of_two_tracks) {
	Rig r = song(kTwo);
	r.run(1500);
	CHECK_EQ(semitones(r, RESULT_MIN), -5);
	CHECK_EQ(semitones(r, RESULT_MAX), 0);
	CHECK_EQ(semitones(r, RESULT_DIFF), 5);
	CHECK_EQ(semitones(r, RESULT_HELD), 0);
	CHECK_EQ(gates(r), std::string("1101"));
	CHECK_NEAR(r.engine.heardNow(SOURCE_MIN).level, 64. / 127., 1e-5);
	CHECK_NEAR(r.engine.heardNow(SOURCE_MAX).level, 1., 1e-5);
	CHECK_NEAR(r.engine.heardNow(SOURCE_DIFF).level, 63. / 127., 1e-5);
	r.run(6000);
	CHECK_EQ(semitones(r, RESULT_MIN), 0);
	CHECK_EQ(semitones(r, RESULT_MAX), 4);
	CHECK_EQ(semitones(r, RESULT_DIFF), -4);
	CHECK_EQ(gates(r), std::string("1100"));
}
TEST(logic_when_a_track_is_silent) {
	Rig r = song(kTwo);
	r.run(4500); // G-3 is over
	CHECK_EQ(gates(r), std::string("0111")); // X is still compared with the note that Y played last
	CHECK_EQ(semitones(r, RESULT_MAX), 0);
	CHECK_EQ(semitones(r, RESULT_DIFF), 5);
	CHECK_NEAR(r.engine.heardNow(SOURCE_MIN).note, kMiddleC, 1e-5); // a command takes the one that sounds
	CHECK_EQ(semitones(r, RESULT_MIN), -5);                    // and the jack waits, so that a voice on MIN and AND fades out on its note
	r.run(6000); // E-4 is over too, and C-4 alone goes on
	CHECK_NEAR(r.engine.heardNow(SOURCE_MAX).note, kMiddleC, 1e-5);
	Rig over = song({"PHRASE 0 0 C-4 7F 0 KIL 03", "PHRASE 1 0 G-3 40 1 KIL 02"});
	over.run(5000); // both: the notes stay, and nothing is high
	CHECK_EQ(gates(over), std::string("0000"));
	CHECK_EQ(semitones(over, RESULT_MIN), -5);
	CHECK_EQ(semitones(over, RESULT_MAX), 0);
	CHECK_EQ(semitones(over, RESULT_DIFF), 5);
	CHECK_NEAR(over.engine.heardNow(SOURCE_MAX).level, 0., 0.);
}
TEST(logic_when_a_track_is_muted) {
	Rig r = song(kTwo);
	r.engine.setMute(2);
	r.run(1500);
	CHECK_EQ(gates(r), std::string("0110"));
	CHECK_EQ(semitones(r, RESULT_MAX), 0);
	CHECK_NEAR(r.engine.heardNow(SOURCE_MIN).note, kMiddleC, 1e-5);
	CHECK(!r.engine.heardNow(1).on);
	r.engine.setMute(0);
	r.run(6000);
	CHECK_EQ(gates(r), std::string("1100"));
}
TEST(logic_when_the_song_stops_and_starts_again) {
	Rig r = song(kTwo);
	r.run(7500);
	r.engine.stop();
	r.run(100);
	CHECK_EQ(gates(r), std::string("0000"));
	CHECK_EQ(semitones(r, RESULT_MAX), 4); // the last note stays at the jack
	// and nothing of what was played before is left in what a song reads when it starts
	std::vector<std::vector<int>> times;
	Rig again = song({"PHRASE 0 0 --- -- -- NTE 10", "PHRASE 0 1 C-4 64 0 NTE 10", "PHRASE 1 0 G-3 40 1", "PHRASE 1 4 B-4 40 1"});
	for (int n = 0; n < 2; n++) {
		again.hits.clear();
		again.playSong().run(6000 * 6);
		times.push_back(again.notes());
	}
	CHECK_EQ(times[0], times[1]);
}
TEST(logic_when_X_is_Y) {
	Rig r = song(kTwo, 1, 1);
	r.run(1500);
	CHECK_EQ(semitones(r, RESULT_MIN), -5);
	CHECK_EQ(semitones(r, RESULT_MAX), -5);
	CHECK_EQ(semitones(r, RESULT_HELD), -5);
	CHECK_NEAR(volts(r, RESULT_DIFF), 0., 0.);
	CHECK_EQ(gates(r), std::string("1100"));
	r.run(3000);
	CHECK_EQ(gates(r), std::string("0000"));
	r.in.x = r.in.y = A;
	r.in.in[0] = 3.f;
	r.run(100);
	CHECK_EQ(gates(r), std::string("1100"));
	CHECK_NEAR(volts(r, RESULT_MAX), 3., 1e-5);
}
TEST(logic_of_a_track_and_a_cable) { // the cable always counts: nothing patched is 0 V, a C-4
	Rig r = song({"PHRASE 0 0 G-4 64 0 KIL 03"}, 0, A);
	r.run(1500);
	CHECK_EQ(semitones(r, RESULT_MIN), 0);
	CHECK_EQ(semitones(r, RESULT_MAX), 7);
	CHECK_EQ(gates(r), std::string("0111"));
	r.run(3000);
	CHECK_EQ(semitones(r, RESULT_MAX), 0);
	CHECK_EQ(gates(r), std::string("0000")); // a comparison with a track in it lasts as long as the track sounds
}
TEST(logic_jacks_follow_slides) {
	Rig r = song({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 C-5 64 0 SLD 06", "PHRASE 1 0 C-3 64 1"});
	r.run(6000 + 3000);
	CHECK_NEAR(volts(r, RESULT_MAX), r.out(CH_PITCH), 1e-3);
	CHECK(volts(r, RESULT_MAX) > .2 && volts(r, RESULT_MAX) < .8);
	CHECK_NEAR(r.engine.heardNow(SOURCE_MAX).note, kMiddleC + 12, 1e-5); // and commands go by where the note is going
}

TEST(logic_gates_fall_for_a_millisecond_before_the_next_note) {
	Rig r = song({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 D-4 64 0", "PHRASE 1 0 C-3 64 1", "PHRASE 2 0 E-4 64 2"});
	std::vector<Times> falls(kResults), rises(kResults);
	std::string was = "0000";
	auto watch = [&](long samples) {
		for (long n = 0; n < samples; n++) {
			r.run(1);
			const std::string is = gates(r);
			for (int k = 0; k < kResults; k++)
				if (is[k] != was[k])
					(is[k] == '1' ? rises : falls)[k].push_back(r.now - 1);
			was = is;
		}
	};
	watch(9000);
	for (int k : {RESULT_MIN, RESULT_MAX}) { // AND and OR, when X strikes
		CHECK_EQ(rises[k], (Times{0, 6048}));
		CHECK_EQ(falls[k], (Times{6000}));
	}
	CHECK_EQ(rises[RESULT_HELD], (Times{0})); // X>Y strikes with Y
	CHECK_EQ(falls[RESULT_HELD], Times());
	r.in.x = 2; // to turn a knob is not to strike a note
	watch(1000);
	CHECK_EQ(falls[RESULT_MIN].size(), 1u);
	CHECK_EQ(semitones(r, RESULT_MAX), 4);
}

// ---- Commands that listen to a track or a result.

TEST(command_NTE_from_a_track_or_a_result) {
	const std::vector<std::string> two = {"PHRASE 0 0 E-4 64 0", "PHRASE 1 0 G-3 64 1", "PHRASE 1 1 B-4 64 1"};
	auto third = [&](const std::string& cmd) {
		std::vector<std::string> lines = two;
		lines.push_back("PHRASE 2 0 C-4 64 2 " + cmd);
		lines.push_back("PHRASE 2 1 C-4 64 2 " + cmd);
		return song(lines).run(12000).notes(2);
	};
	CHECK_EQ(third("NTE 00"), (std::vector<int>{4, 4}));
	CHECK_EQ(third("NTE 10"), (std::vector<int>{-5, 11})); // the note that is struck in the same step
	CHECK_EQ(third("NTE 80"), (std::vector<int>{-5, 4}));
	CHECK_EQ(third("NTE 90"), (std::vector<int>{4, 11}));
	CHECK_EQ(third("NTE E0"), (std::vector<int>{9, -7}));
	CHECK_EQ(third("NTE F0"), (std::vector<int>{4, 4}));
	CHECK_EQ(third("NTE 12"), (std::vector<int>{(int) std::lround(24 * 100 / 127.), (int) std::lround(24 * 100 / 127.)})); // over two octaves by its velocity
}
TEST(command_NTE_takes_the_projects_transposition_once) {
	Rig r = song({"PROJECT 05", "PHRASE 0 0 C-4 64 0", "PHRASE 1 0 C-4 64 1 NTE 00", "PHRASE 2 0 C-4 64 2 NTE A0"});
	r.run(100);
	CHECK_EQ(r.notes(0), (std::vector<int>{r.song.b[Song::proj(PROJ_TRANSPOSE)]}));
	CHECK_EQ(r.notes(1), r.notes(0));
	CHECK_EQ(r.notes(2), r.notes(0)); // a cable's voltage is moved, as it always was
	CHECK(r.notes(0)[0] != 0);
}
TEST(command_IFH_with_a_track_or_a_result) {
	auto third = [](const std::string& cmd) {
		return song({"PHRASE 0 0 E-4 64 0 KIL 09", "PHRASE 1 0 G-3 64 1 KIL 03", "PHRASE 2 0 C-4 64 2 " + cmd, "PHRASE 2 1 C-4 64 2 " + cmd, "PHRASE 2 2 C-4 64 2 " + cmd}).run(18000).at(2);
	};
	CHECK_EQ(third("IFH 00"), (Times{0, 6000}));
	CHECK_EQ(third("IFH 01"), (Times{12000}));
	CHECK_EQ(third("IFH 80"), (Times{0}));
	CHECK_EQ(third("IFH 90"), (Times{0, 6000}));
	CHECK_EQ(third("IFH E0"), (Times{6000}));
	CHECK_EQ(third("IFH F0"), (Times{0, 6000}));
	CHECK_EQ(third("IFH F1"), (Times{12000}));
}
TEST(commands_JMP_INP_HLD_REV_with_a_track) {
	Rig jump = song({"PHRASE 0 0 E-4 40 0", "PHRASE 1 0 C-4 64 1 JMP 00"}); // velocity 64 of 127
	jump.run(100);
	CHECK_EQ(jump.engine.track(1).row, 8);
	Rig much = song({"PHRASE 0 0 E-4 40 0", "PHRASE 1 0 C-4 64 1 DEL 04 INP 00"});
	CHECK_EQ(much.run(6000).at(1), (Times{2000}));
	Rig hold = song({"PHRASE 0 0 E-4 40 0 KIL 0F", "PHRASE 1 0 C-4 64 1 HLD 00"}); // over in the third step
	hold.run(6000 * 5);
	CHECK_EQ(hold.at(1), (Times{0, 6000, 12000}));
	std::vector<int> rows;
	for (const StepShown& s : hold.steps)
		if (s.track == 1)
			rows.push_back(s.row);
	CHECK_EQ(rows, (std::vector<int>{0, 0, 0, 1, 2}));
	Rig back = song({"PHRASE 0 0 E-4 40 0 KIL 0F", "PHRASE 1 0 --- -- -- REV 00"});
	back.run(6000 * 5);
	rows.clear();
	for (const StepShown& s : back.steps)
		if (s.track == 1)
			rows.push_back(s.row);
	CHECK_EQ(rows, (std::vector<int>{0, 15, 14, 15, 0}));
}
// What a step reads is what the tracks that read nothing have just played, and what the others, itself included, played before.
TEST(commands_read_what_was_there_before_their_own_step) {
	// its own note: MIN of track 0 and track 1 is asked before track 0 plays the answer
	Rig own = song({"PHRASE 0 0 C-5 64 0", "PHRASE 0 1 C-2 64 0 NTE 80", "PHRASE 0 2 C-2 64 0 NTE 80", "PHRASE 1 0 G-5 64 1", "PHRASE 1 2 A-3 64 1"});
	CHECK_EQ(own.run(18000).notes(0), (std::vector<int>{12, 12, -3}));
	// two that read each other change places, whichever comes first
	Rig both = song({"PHRASE 0 0 C-5 64 0", "PHRASE 0 1 C-2 64 0 NTE 10", "PHRASE 1 0 G-3 64 1", "PHRASE 1 1 C-2 64 1 NTE 00"});
	both.run(12000);
	CHECK_EQ(both.notes(0), (std::vector<int>{12, -5}));
	CHECK_EQ(both.notes(1), (std::vector<int>{-5, 12}));
}
TEST(commands_RND_and_REP_stay_among_tracks_inputs_or_results) {
	Ints turned[3];
	for (int by = 0; by < 16; by++) {
		turned[0].push_back(amongItsKind(3, ((3 + by) & 15) << 4 | 2) >> 4);
		turned[1].push_back(amongItsKind(SOURCE_A + 1, ((SOURCE_A + 1 + by) & 15) << 4) >> 4);
		turned[2].push_back(amongItsKind(SOURCE_MIN, ((SOURCE_MIN + by) & 15) << 4) >> 4);
	}
	CHECK_EQ(turned[0], (Ints{3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2}));
	CHECK_EQ(turned[1], (Ints{11, 12, 13, 10, 11, 12, 13, 10, 11, 12, 13, 10, 11, 12, 13, 10}));
	for (int s : turned[2])
		CHECK(!isTrack(s) && !isInput(s));
	CHECK_EQ(amongItsKind(3, 0x32), 0x32);
	// the note comes from track 0, then 1, then 2
	Rig r = song({"PHRASE 0 0 C-5 64 0", "PHRASE 1 0 D-5 64 1", "PHRASE 2 0 E-5 64 2", "PHRASE 3 1 C-4 64 3 NTE 00", "PHRASE 3 2 C-4 64 3 REP 10", "PHRASE 3 3 C-4 64 3"});
	CHECK_EQ(r.run(6000 * 4).notes(3), (std::vector<int>{12, 14, 16}));
}

// ---- The same song with its tracks in another order plays the same, to the sample.

static Song manyTracks(uint32_t seed, const int* order) {
	Random r(seed);
	Song s;
	const int quiet[] = {CMD_CHA, CMD_RND, CMD_REP, CMD_TMP, CMD_INS}; // chance is thrown in the order of the tracks; the others need them as they are
	auto commands = [&](uint8_t* c) {
		for (int j = 0; j < kColumns; j++, c += 2) {
			if (r(10) >= 5)
				continue;
			const int cmd = r(3) ? 1 + r(kCommands - 1) : (int) CMD_NTE, value = r(256);
			if (std::count(quiet, quiet + 5, cmd))
				continue;
			c[0] = (uint8_t) cmd;
			c[1] = (uint8_t) (commandReadsSource(cmd) && isTrack(value >> 4) ? order[value >> 4] << 4 | (value & 15) : value);
		}
	};
	for (int t = 0; t < kTracks; t++) {
		s.b[Song::SONG + order[t]] = (uint8_t) t;
		for (int i = 0; i < 2; i++)
			s.b[Song::chain(t, i)] = (uint8_t) (2 * t + i);
		for (int p = 2 * t; p < 2 * t + 2; p++)
			for (int i = 0; i < kSteps; i++) {
				uint8_t* o = s.b + Song::step(p, i);
				if (r(2)) {
					o[0] = (uint8_t) (r(8) ? 40 + r(40) : kOff);
					o[1] = (uint8_t) r(128);
				}
				o[2] = (uint8_t) t; // an instrument of its own
				commands(o + 3);
			}
	}
	for (int t = 0; t < 8; t++)
		for (int i = 0; i < kSteps; i++) {
			s.b[Song::table(t, i)] = (uint8_t) (r(4) ? 0 : r(12));
			commands(s.b + Song::table(t, i) + 2);
		}
	for (int i = 0; i < kInstruments; i++)
		s.b[Song::inst(i, INST_TABLE)] = (uint8_t) (r(2) ? r(8) : kNone);
	s.sanitize();
	return s;
}
TEST(logic_does_not_depend_on_the_order_of_the_tracks) {
	int struck = 0, listened = 0;
	for (int seed = 1; seed <= 60; seed++) {
		Random r(seed + 1000);
		int same[kTracks], order[kTracks];
		for (int t = 0; t < kTracks; t++)
			same[t] = order[t] = t;
		for (int t = kTracks - 1; t > 0; t--)
			std::swap(order[t], order[r(t + 1)]);
		const Song songs[2] = {manyTracks(seed, same), manyTracks(seed, order)};
		Engine e[2];
		Inputs in[2];
		const int x = r(12), y = r(12);
		for (int k = 0; k < 2; k++) {
			e[k].setSampleRate(6000.f);
			e[k].setSong(&songs[k]);
			e[k].play(PLAY_SONG, 0, 0, 0, 0);
			const int* to = k ? order : same;
			in[k].x = (uint8_t) (x < 8 ? to[x] : x + 2);
			in[k].y = (uint8_t) (y < 8 ? to[y] : y + 2);
		}
		int off = 0;
		for (int n = 0; n < 6000 * 6 && !off; n++) {
			if (n % 500 == 0)
				for (int c = 0; c < 4; c++)
					in[0].in[c] = in[1].in[c] = (float) r(100) / 10.f;
			for (int k = 0; k < 2; k++)
				e[k].process(in[k]);
			for (int i = 0; i < kInstruments; i++)
				for (int c = 0; c < kChannels; c++)
					off += e[0].out(i, c) != e[1].out(i, c);
			for (int k = 0; k < kResults; k++)
				off += e[0].resultVolts(k) != e[1].resultVolts(k) || e[0].resultGate(k) != e[1].resultGate(k);
			if (off)
				std::printf("  seed %d, sample %d\n", seed, n);
		}
		CHECK_EQ(off, 0);
		for (int i = 0; i < kInstruments; i++)
			struck += e[0].voice(i).trig;
		listened += e[0].takeRead() & 0xc3ff ? 1 : 0;
	}
	CHECK(struck > 2000);
	CHECK(listened > 50);
}

// A song from before there was a logic centre, with every command that reads an input, also turned by RND and REP. What it has to
// play was written down from the engine of that time.
TEST(logic_leaves_earlier_songs_as_they_were) {
	Rig r({"SONG 0 00 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 0 C-4 64 0 NTE A0", "PHRASE 0 1 C-4 64 0 REP 10", "PHRASE 0 6 C-4 64 0 REP 00", "PHRASE 0 8 C-4 64 0 RET 03 INP B0", "PHRASE 0 9 C-4 64 0 IFH A0",
		"PHRASE 0 A C-4 64 0 IFH D0", "PHRASE 0 B --- -- -- REV D0", "PHRASE 0 C E-4 64 0 JMP C4", "PHRASE 1 0 G-3 64 1 NTE A2 RND 31", "PHRASE 1 1 G-3 64 1 REP 11", "PHRASE 1 7 G-3 64 1 IFH A1 RND 30",
		"PHRASE 1 9 G-3 64 1 HLD D1", "PHRASE 1 A G-3 64 1 NTE D1"});
	r.before = [&](long t) {
		r.in.in[0] = .25f;
		r.in.in[1] = 6.f;
		r.in.in[2] = 2.f;
		r.in.in[3] = t % 40000 < 20000 ? 4.f : .5f;
	};
	r.playSong().run(6000 * 48);
	CHECK_EQ(r.notes(0), (Ints{3, 71, 24, 48, 3, 71, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 71, 3, 3, 71, 24, 48, 3, 71, 0, 0, 0, 0, 0, 0, 0, 0, 3, 71, 24, 6, 3, 71, 3, 71, 24, 6, 3, 71, 3, 3, 71, 24, 48}));
	CHECK_EQ(r.notes(1), (Ints{9, 17, 27, 51, 53, 71, 71, -5, -5, -5, -5, -5, -5, 0, 5, 17, 27, 51, 53, 71, 71, -5, -5, -5, -5, -5, 0, 2, 17, 27, 51, 53, 71, 71}));
	long times[2];
	for (int i = 0; i < 2; i++) {
		times[i] = 0;
		for (long at : r.at(i))
			times[i] = times[i] * 31 % 1000003 + at;
	}
	CHECK_EQ(times[0], 346583L);
	CHECK_EQ(times[1], 1017949L);
}

// ---- X and Y that move while the song plays, as with a CV.
TEST(logic_a_note_counts_that_starts_as_x_gets_to_it) {
	for (int late : {0, 1, 3, 40, 400}) { // samples from the note to the CV
		Rig r = song({"PHRASE 0 0 C-4 7F 0", "PHRASE 1 0 E-4 7F 1", "PHRASE 1 4 G-4 7F 1"}, 0, 3);
		r.run(12000);
		const int before = r.engine.resultStrikes(RESULT_MAX);
		r.run(12000 + late); // G-4 starts
		r.in.x = 1;
		r.run(500);
		CHECK_EQ(semitones(r, RESULT_MAX), 7);
		CHECK_EQ(r.engine.resultStrikes(RESULT_MAX) - before, late < 48 ? 1 : 0); // otherwise to turn a knob strikes nothing
	}
	Rig r({}); // the same for an input
	r.in.x = A;
	r.in.y = B;
	r.in.in[0] = 5.f;
	r.run(1000);
	const int before = r.engine.resultStrikes(RESULT_MAX);
	r.in.in[2] = 5.f;
	r.in.x = SOURCE_A + 2;
	r.run(10);
	CHECK_EQ(r.engine.resultStrikes(RESULT_MAX) - before, 1);
	r.in.x = A;
	r.run(1000);
	CHECK_EQ(r.engine.resultStrikes(RESULT_MAX) - before, 1);
}
TEST(logic_every_voltage_has_a_gate_of_its_own) { // for a splitter
	Rig r = song({"PHRASE 0 0 C-4 7F 0 KIL 0C", "PHRASE 1 1 G-3 40 1 KIL 03", "PHRASE 1 2 E-4 40 1", "PHRASE 1 3 OFF -- --", "PHRASE 1 4 E-4 40 1", "PHRASE 1 5 F-4 40 1"});
	bool ok = true, was = false;
	int strikes = 0;
	for (int n = 0; n < 6000 * 6; n++) {
		r.run(1);
		const Engine& e = r.engine;
		ok = ok && e.voltsGate(RESULT_MIN) == e.resultGate(RESULT_MIN) && e.voltsGate(RESULT_MAX) == e.resultGate(RESULT_MAX) && e.voltsGate(RESULT_DIFF) == e.resultGate(RESULT_MAX);
		const bool high = e.voltsGate(RESULT_HELD) > 0.f;
		strikes += high && !was;
		was = high;
		ok = ok && high == (r.out(CH_GATE, 1) > 0.f); // S&H goes with Y, gaps and all
	}
	CHECK(ok);
	CHECK_EQ(strikes, 4);
}
