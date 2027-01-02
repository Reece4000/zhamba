#include "rig.hpp"
#include <algorithm>

static Rig play(const std::string& step, float a = 0.f, int steps = 2) {
	Rig r({"PHRASE 0 0 " + step});
	r.in.in[0] = a;
	r.phrase().run(6000 * steps);
	return r;
}

TEST(command_ARP) {
	Rig r({"PHRASE 0 0 C-4 64 0 ARP 47"});
	std::vector<int> heard;
	r.phrase();
	for (int i = 0; i < 6; i++) {
		r.run(1000);
		heard.push_back((int) std::lround(r.out(CH_PITCH) * 12.f));
	}
	CHECK_EQ(heard, (std::vector<int>{0, 4, 7, 0, 4, 7}));
}
TEST(command_CC1_to_CC4_and_MOD) {
	Rig r({"CC 0 2 \"RES\" 01 00", "PHRASE 0 0 C-4 64 0 CC1 FF CC2 80 CC3 33", "PHRASE 0 1 --- -- -- CC4 66 MOD 99"});
	r.phrase().run(6100);
	CHECK_NEAR(r.out(CH_CC1), 10., 1e-4);
	CHECK_NEAR(r.out(CH_CC2), 128. / 25.5 - 5., 1e-4); // this one goes from -5 to 5 V
	CHECK_NEAR(r.out(CH_CC3), 2., 1e-4);
	CHECK_NEAR(r.out(CH_CC4), 4., 1e-4);
	CHECK_NEAR(r.out(CH_MOD), 6., 1e-4);
}
TEST(command_CHA) {
	CHECK_EQ(play("C-4 64 0 CHA 00").hits.size(), 0u);
	CHECK_EQ(play("C-4 64 0 CHA FF").hits.size(), 1u);
	std::vector<std::string> all;
	for (int i = 0; i < 16; i++)
		all.push_back("PHRASE 0 " + std::to_string(i / 10 * 10 + i % 10) + " C-4 64 0 CHA 40");
	for (int i = 10; i < 16; i++)
		all[i] = std::string("PHRASE 0 ") + "ABCDEF"[i - 10] + " C-4 64 0 CHA 40";
	Rig r(all, 8000.f);
	r.phrase().run(1000 * 16 * 100);
	CHECK_NEAR(r.hits.size() / 1600., .25, .04);
	// what stands to the right of it isn't touched
	Rig right({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 C-4 64 0 CC1 FF CHA 00 CC2 FF"});
	right.phrase().run(6100);
	CHECK_NEAR(right.out(CH_CC1), 0., 0.);
	CHECK_NEAR(right.out(CH_CC2), 10., 1e-4);
}
TEST(command_DEL) { CHECK_EQ(play("C-4 64 0 DEL 03").at(), (Times{3000})); }
TEST(command_GRV) {
	Rig r({"GROOVE 1 03 03", "PHRASE 0 1 --- -- -- GRV 01"});
	r.phrase().run(12001);
	CHECK_EQ(r.stepTimes, (Times{0, 6000, 9000, 12000}));
}
TEST(command_HLD) {
	Rig r({"PHRASE 0 1 C-4 64 0 HLD A0"});
	r.before = [&](long t) { r.in.in[0] = t < 20000 ? 10.f : 0.f; };
	r.phrase().run(6000 * 6);
	CHECK_EQ(r.rows(), (std::vector<int>{0, 1, 1, 1, 2, 3}));
	CHECK_EQ(r.hits.size(), 3u);
	Rig low({"PHRASE 0 1 C-4 64 0 HLD A1"});
	low.phrase().run(6000 * 4);
	CHECK_EQ(low.rows(), (std::vector<int>{0, 1, 1, 1}));
}
TEST(command_HOP) {
	Rig next({"CHAIN 0 0 00 00", "CHAIN 0 1 01 00", "SONG 0 00", "PHRASE 0 2 C-4 64 0 HOP 05"}); // takes no time, and its own note isn't played
	next.playSong().run(6000 * 4);
	CHECK_EQ(next.rows(), (std::vector<int>{0, 1, 5, 6}));
	CHECK_EQ(next.hits.size(), 0u);
	Rig back({"PHRASE 0 2 --- -- -- HOP 20"}); // twice back to row 0
	back.phrase().run(6000 * 8);
	CHECK_EQ(back.rows(), (std::vector<int>{0, 1, 0, 1, 0, 1, 2, 3}));
	Rig stop({"PHRASE 0 0 C-4 64 0", "PHRASE 0 2 --- -- -- HOP FF"});
	stop.phrase().run(6000 * 8);
	CHECK_EQ(stop.rows(), (std::vector<int>{0, 1}));
	CHECK_NEAR(stop.out(CH_GATE), 0., 0.);
	Rig forever({"PHRASE 0 0 --- -- -- HOP 00"}); // it comes to an end even so
	forever.phrase().run(6000 * 2);
	CHECK(forever.steps.size() <= 2);
}
TEST(command_IFH) {
	CHECK_EQ(play("C-4 64 0 IFH A0", 10.f).hits.size(), 1u);
	CHECK_EQ(play("C-4 64 0 IFH A0", 0.f).hits.size(), 0u);
	CHECK_EQ(play("C-4 64 0 IFH A1", 0.f).hits.size(), 1u);
	CHECK_EQ(play("C-4 64 0 IFH A1", 10.f).hits.size(), 0u);
}
TEST(command_INP) {
	CHECK_EQ(play("C-4 64 0 RET 06 INP A0", 10.f).at(), (Times{0, 6000}));
	CHECK_EQ(play("C-4 64 0 RET 06 INP A0", 5.f).at(), (Times{0, 3000, 6000, 9000}));
	CHECK_EQ(play("C-4 64 0 RET 06 INP A0", 0.f).at(), (Times{0}));
	CHECK_EQ(play("C-4 64 0 CHA FF INP A0", 0.f).hits.size(), 0u);
	CHECK_EQ(play("C-4 64 0 CHA FF INP A1", 0.f).hits.size(), 1u);
	CHECK_EQ(play("C-4 64 0 DEL 04 INP A0", 5.f).at(), (Times{2000}));
	CHECK_EQ(play("C-4 64 0 INS 07 INP A0", 10.f).at(7), (Times{0}));
	CHECK_NEAR(play("C-4 64 0 INP A0", 5.f).out(CH_VEL), 50. / 12.7, 1e-4); // in the first column: the velocity
	// a retrigger goes on following the input while the note sounds
	Rig r({"PHRASE 0 0 C-4 64 0 RET 06 INP A0"});
	r.before = [&](long t) { r.in.in[0] = t < 6500 ? 10.f : 3.4f; };
	r.phrase().run(12000);
	CHECK_EQ(r.at(), (Times{0, 6000, 8000, 10000}));
	// an input set to -5 to 5 V
	Rig both({"PROJECT 00 00 00 00 00 01", "PHRASE 0 0 C-4 64 0 DEL 04 INP A0"});
	both.phrase().run(6000);
	CHECK_EQ(both.at(), (Times{2000}));
}
TEST(command_INS) {
	CHECK_EQ(play("C-4 64 0 INS 05").at(5), (Times{0}));
	CHECK_EQ(play("--- -- -- INS 05 INS 03").hits.size(), 0u); // no note, no trigger
	CHECK_EQ(play("C-4 64 0 INS 0B").at(11), (Times{0}));
	Rig up({"PHRASE 0 0 C-4 64 0 INS 09", "PHRASE 0 1 C-4 64 0 REP 01", "PHRASE 0 2 C-4 64 0", "PHRASE 0 3 C-4 64 0"});
	up.phrase().run(6000 * 4);
	CHECK_EQ(up.at(9), (Times{0}));
	CHECK_EQ(up.at(10), (Times{6000}));
	CHECK_EQ(up.at(11), (Times{12000, 18000})); // and no further than the last one
	Rig any({"PHRASE 0 0 C-4 64 0 INS 0A RND 0F", "PHRASE 0 1 --- -- -- HOP F0"}, 8000.f);
	any.phrase().run(1000 * 100);
	CHECK(any.at(10).size() > 0 && any.at(11).size() > 0);
	CHECK_EQ(any.at(10).size() + any.at(11).size(), any.hits.size());
}
TEST(command_JMP) {
	CHECK_EQ(play("C-4 64 0 JMP A0", 5.f).rows(), (std::vector<int>{8, 9}));
	CHECK_EQ(play("C-4 64 0 JMP A4", 5.f).rows(), (std::vector<int>{2, 3}));
	CHECK_EQ(play("C-4 64 0 JMP A0", 10.f).rows(), (std::vector<int>{15, 15}));
}
TEST(command_KIL) {
	CHECK_EQ(play("C-4 64 0 KIL 03").falls[0], (Times{3000}));
	CHECK_EQ(play("C-4 64 0 KIL 00").rises[0], Times());
}
TEST(command_NTE) {
	CHECK_NEAR(play("C-4 64 0 NTE A0", 1.25f).out(CH_PITCH), 1.25, 1e-5);
	CHECK_NEAR(play("C-4 64 0 NTE A2", 5.f).out(CH_PITCH), 1., 1e-5); // two octaves over the range, from the step's note
	Rig r({"PROJECT 00 00 01", "PHRASE 0 0 C-4 64 0 NTE A0"}); // C major: C# goes to C, the lower of the two
	r.in.in[0] = 1.f / 12.f;
	r.phrase().run(10);
	CHECK_NEAR(r.out(CH_PITCH), 0., 1e-5);
	CHECK_NEAR(play("C-4 64 0 NTE A0", 1e30f).out(CH_PITCH), 71. / 12., 1e-5);
	CHECK_NEAR(play("C-4 64 0 NTE A0", NAN).out(CH_PITCH), 0., 1e-5);
}
TEST(command_REP) {
	Rig r({"PHRASE 0 0 C-4 64 0 CC1 10", "PHRASE 0 1 --- -- -- REP 10", "PHRASE 0 4 --- -- -- REP 00"});
	std::vector<int> v;
	r.phrase();
	for (int i = 0; i < 6; i++) {
		r.run(6000);
		v.push_back((int) std::lround(r.out(CH_CC1) * 25.5f));
	}
	CHECK_EQ(v, (std::vector<int>{0x10, 0x20, 0x30, 0x40, 0x40, 0x40}));
}
TEST(command_RET) {
	Rig r = play("C-4 64 0 RET 14");
	CHECK_EQ(r.at(), (Times{0, 4000, 8000}));
	CHECK_NEAR(r.hits[1].vel, (100 - 8) / 12.7, 1e-4);
	CHECK_NEAR(r.hits[2].vel, (100 - 16) / 12.7, 1e-4);
	CHECK_NEAR(play("C-4 64 0 RET 94").hits[1].vel, 108 / 12.7, 1e-4);
	CHECK_EQ(r.rises[0], (Times{0, 4048, 8048}));
}
// Every strike has the instrument's GATE, however short, and the roll goes on when it has closed.
TEST(command_RET_with_a_short_gate) {
	Rig same({"INST 0 \"\" 00 03", "PHRASE 0 0 C-4 64 0 RET 03", "PHRASE 0 2 OFF"});
	same.phrase().run(6000 * 4);
	CHECK_EQ(same.at(), (Times{0, 3000, 6000, 9000})); // and none with the OFF
	CHECK_EQ(same.rises[0], (Times{0, 3048, 6048, 9048}));
	CHECK_EQ(same.falls[0], (Times{3000, 6000, 9000, 12000}));
	Rig gaps({"INST 0 \"\" 00 01", "PHRASE 0 0 C-4 64 0 RET 03", "PHRASE 0 1 C-4 64 0"}); // the gate closes in between
	gaps.phrase().run(6000 * 3);
	CHECK_EQ(gaps.rises[0], (Times{0, 3000, 6000}));
	CHECK_EQ(gaps.falls[0], (Times{1000, 4000, 7000}));
	Rig longer({"INST 0 \"\" 00 04", "PHRASE 0 0 C-4 64 0 RET 03 KIL 08"}); // KIL ends the roll as well
	longer.phrase().run(6000 * 4);
	CHECK_EQ(longer.at(), (Times{0, 3000, 6000}));
	CHECK_EQ(longer.falls[0], (Times{3000, 6000, 8000}));
	Rig late({"INST 0 \"\" 00 02", "PHRASE 0 0 C-4 64 0", "PHRASE 0 1 --- -- -- RET 02"}); // the note is over already
	late.phrase().run(6000 * 3);
	CHECK_EQ(late.at(), (Times{0}));
	Rig off({"INST 0 \"\" 00 02", "PHRASE 0 0 C-4 64 0 RET 03", "PHRASE 0 1 --- -- -- RET 00"});
	off.phrase().run(6000 * 3);
	CHECK_EQ(off.at(), (Times{0, 3000}));
	Rig input({"INST 0 \"\" 00 01", "PHRASE 0 0 C-4 64 0 RET 04 INP A0"}); // an input starts it after the gate, and stops it
	input.before = [&](long t) { input.in.in[0] = t > 6500 && t < 15500 ? 10.f : 0.f; };
	input.phrase().run(6000 * 5);
	CHECK_EQ(input.at(), (Times{0, 10000, 14000}));
	Rig table({"INST 0 \"\" 00 01 02 01 01", "TABLE 2 0 00 --", "TABLE 2 1 01 --", "TABLE 2 2 02 --", "TABLE 2 3 03 --", "PHRASE 0 0 C-4 64 0 RET 03"}); // its table runs on
	table.phrase().run(3500);
	CHECK_NEAR(table.out(CH_PITCH), 3. / 12., 1e-5);
}
TEST(command_RET_stops_when_it_has_faded_out) {
	Rig r({"INST 0 \"\" 00 02", "PHRASE 0 0 C-4 20 0 RET 22"}); // 32, 16, and then nothing
	r.phrase().run(6000 * 4);
	CHECK_EQ(r.at(), (Times{0, 2000}));
	CHECK_NEAR(r.hits[1].vel, 16 / 12.7, 1e-4);
	CHECK_NEAR(r.out(CH_VEL), 16 / 12.7, 1e-4); // for the release of the last one
	CHECK_NEAR(r.out(CH_GATE), 0., 0.);
	Rig hold({"PHRASE 0 0 C-4 20 0 RET 22"}); // a gate without an end closes then too
	hold.phrase().run(6000 * 4);
	CHECK_EQ(hold.at(), (Times{0, 2000}));
	CHECK_EQ(hold.falls[0], (Times{2000, 4000}));
	Rig up({"PHRASE 0 0 C-4 74 0 RET 93"}); // louder, and no louder than 7F
	up.phrase().run(10000);
	CHECK_EQ(up.at(), (Times{0, 3000, 6000, 9000}));
	CHECK_NEAR(up.hits[3].vel, 10., 1e-4);
}
TEST(command_RET_with_y_at_0_strikes_once) { // as on the M8: x is then the ticks to wait
	Rig r = play("C-4 64 0 RET 30", 0.f, 3);
	CHECK_EQ(r.at(), (Times{0, 3000}));
	CHECK_NEAR(r.hits[1].vel, 100 / 12.7, 1e-4); // as loud as the note
	CHECK_NEAR(r.out(CH_GATE), 10., 0.); // a note without a gate's end goes on
	CHECK_EQ(play("C-4 64 0 RET 90", 0.f, 3).at(), (Times{0, 9000}));
	CHECK_EQ(play("C-4 64 0 RET 00", 0.f, 3).at(), (Times{0}));
	Rig gaps({"INST 0 \"\" 00 01", "PHRASE 0 0 C-4 64 0 RET 30"}); // the gate has closed by then, and the second note has its own length
	gaps.phrase().run(6000 * 3);
	CHECK_EQ(gaps.at(), (Times{0, 3000}));
	CHECK_EQ(gaps.falls[0], (Times{1000, 4000}));
	Rig after({"INST 0 \"\" 00 02", "PHRASE 0 0 C-4 64 0 RET 30", "PHRASE 0 1 --- -- -- RET 03"}); // the note is over, so there is nothing to strike again
	after.phrase().run(6000 * 3);
	CHECK_EQ(after.at(), (Times{0, 3000}));
	Rig next({"INST 0 \"\" 00 02", "PHRASE 0 0 C-4 64 0 RET 60", "PHRASE 0 1 C-4 64 1"}); // the track's next note comes first, also in the same tick
	next.phrase().run(6000 * 3);
	CHECK_EQ(next.at(0), (Times{0}));
	CHECK_EQ(next.at(1), (Times{6000}));
	Rig off({"PHRASE 0 0 C-4 64 0 RET 60", "PHRASE 0 1 OFF"});
	off.phrase().run(6000 * 3);
	CHECK_EQ(off.at(), (Times{0}));
	CHECK_NEAR(off.out(CH_GATE), 0., 0.);
	for (const char* gate : {"00", "01"}) { // one more after the strike of this tick, and that ends the others
		Rig every({std::string("INST 0 \"\" 00 ") + gate, "PHRASE 0 0 C-4 64 0 RET 03", "PHRASE 0 1 --- -- -- RET 20"});
		every.phrase().run(6000 * 3);
		CHECK_EQ(every.at(), (Times{0, 3000, 6000, 8000}));
	}
	CHECK_EQ(play("C-4 64 0 RET 60 INP A0", 10.f).at(), (Times{0, 6000})); // an input sets the ticks
	CHECK_EQ(play("C-4 64 0 RET 60 INP A0", 5.f).at(), (Times{0, 3000}));
	CHECK_EQ(play("C-4 64 0 RET 60 INP A0", 0.f).at(), (Times{0}));
	CHECK_EQ(play("C-4 64 0 RET 23 INP A0", 0.f).at(), (Times{0})); // that isn't one strike after 2 ticks
}
TEST(command_RET_ends_with_the_tracks_next_note) {
	const std::vector<std::string> song = {"INST 0 \"\" 00 02", "INST 1 \"\" 00 02", "SONG 0 00 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 0 C-4 64 0 RET 03", "PHRASE 0 1 C-4 64 1", "PHRASE 1 1 C-4 64 2"};
	Rig r(song);
	r.playSong().run(6000 * 4);
	CHECK_EQ(r.at(0), (Times{0, 3000})); // not once more together with the next note
	CHECK_EQ(r.at(1), (Times{6000}));
	Rig other({"INST 0 \"\" 00 02", "SONG 0 00 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 0 C-4 64 0 RET 03", "PHRASE 1 1 C-4 64 2"}); // another track's note doesn't
	other.playSong().run(6000 * 2);
	CHECK_EQ(other.at(0), (Times{0, 3000, 6000, 9000}));
	Rig hold({"PHRASE 0 0 C-4 64 0 RET 03", "PHRASE 0 1 C-4 64 1"}); // a note without a gate's end stays, as it does without RET
	hold.phrase().run(6000 * 2);
	CHECK_EQ(hold.at(0), (Times{0, 3000}));
	CHECK_NEAR(hold.out(CH_GATE), 10., 0.);
	CHECK_NEAR(hold.out(CH_VEL), 100 / 12.7, 1e-4);
	Rig reads({"INST 0 \"\" 00 02", "SONG 0 00 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 0 C-4 64 0 RET 03", "PHRASE 1 1 C-4 64 2 IFH 01"}); // who listens hears the strike of the same tick
	reads.playSong().run(6000 * 2);
	CHECK_EQ(reads.at(2), Times());
}
TEST(command_REV) {
	Rig r({"PHRASE 0 2 --- -- -- REV A0"});
	r.before = [&](long t) { r.in.in[0] = t < 33000 ? 10.f : 0.f; };
	r.phrase().run(6000 * 9);
	CHECK_EQ(r.rows(), (std::vector<int>{0, 1, 2, 1, 0, 15, 0, 1, 2}));
}
TEST(command_RND) {
	Rig value({"PHRASE 0 0 --- -- -- INS 00 CC1 40 RND 0F", "PHRASE 0 1 --- -- -- HOP F0"}, 8000.f);
	int lo = 999, hi = 0;
	value.phrase();
	for (int i = 0; i < 400; i++) {
		value.run(1000);
		const int v = (int) std::lround(value.out(CH_CC1) * 25.5f);
		lo = std::min(lo, v);
		hi = std::max(hi, v);
	}
	CHECK_EQ(lo, 0x40);
	CHECK_EQ(hi, 0x4f);
	Rig note({"PHRASE 0 0 C-4 64 0 RND 13", "PHRASE 0 1 --- -- -- HOP F0"}, 8000.f); // up to an octave and three semitones
	note.phrase().run(1000 * 400);
	std::vector<int> n = note.notes();
	CHECK_EQ(*std::min_element(n.begin(), n.end()), 0);
	CHECK_EQ(*std::max_element(n.begin(), n.end()), 15);
}
TEST(command_SLD) {
	Rig r({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 C-5 64 0 SLD 04"});
	r.phrase().run(6000 + 2000);
	CHECK_NEAR(r.out(CH_PITCH), .5, 1e-3);
	r.run(2001);
	CHECK_NEAR(r.out(CH_PITCH), 1., 1e-5);
	Rig legato({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 C-5"}); // no instrument: the pitch changes and the gate stays
	legato.phrase().run(6001);
	CHECK_NEAR(legato.out(CH_PITCH), 1., 1e-5);
	CHECK_EQ(legato.falls[0], Times());
}
TEST(command_TBL) {
	Rig r({"TABLE 3 0 0C --", "TABLE 3 1 07 40", "PHRASE 0 0 C-4 64 0 TBL 03"});
	r.phrase().run(1);
	CHECK_NEAR(r.out(CH_PITCH), 1., 1e-5);
	r.run(1000);
	CHECK_NEAR(r.out(CH_PITCH), 7. / 12., 1e-5);
	CHECK_NEAR(r.out(CH_VEL), 100 / 12.7 * 64 / 127, 1e-4);
	r.run(1000);
	CHECK_NEAR(r.out(CH_PITCH), 0., 1e-5);
}
TEST(command_TMP) {
	Rig r({"PHRASE 0 1 --- -- -- TMP 3C"});
	r.phrase().run(6000 + 12000 + 12000 + 1);
	CHECK_EQ(r.rows().size(), 4u);
	CHECK_NEAR(r.engine.shownTempo(), 60., 1e-3);
}
TEST(command_TSP) {
	Rig r({"PHRASE 0 0 C-4 64 0 TSP FE", "PHRASE 0 1 C-4 64 0", "PHRASE 0 2 C-4 64 0 TSP 00"});
	r.phrase().run(6000 * 3);
	CHECK_EQ(r.notes(), (std::vector<int>{-2, -2, 0}));
}
TEST(command_VEL) { CHECK_NEAR(play("C-4 64 0 VEL 7F").out(CH_VEL), 10., 1e-5); }
TEST(command_VIB) {
	Rig r({"PHRASE 0 0 C-4 64 0 VIB F8"});
	float lo = 0.f, hi = 0.f;
	r.phrase();
	for (int i = 0; i < 6000; i++) {
		r.run(1);
		lo = std::min(lo, r.out(CH_PITCH));
		hi = std::max(hi, r.out(CH_PITCH));
	}
	CHECK_NEAR(hi, 1. / 12., 1e-3); // 8 is a semitone either way
	CHECK_NEAR(lo, -1. / 12., 1e-3);
}

TEST(tables) {
	// HOP goes to a row, x times, or for ever; a table's speed is in ticks a row, and 0 is a row for every note
	Rig loop({"INST 0 \"\" 00 00 02 02 01", "TABLE 2 0 01 --", "TABLE 2 1 02 --", "TABLE 2 2 03 -- HOP 01", "PHRASE 0 0 C-4 64 0"});
	std::vector<int> n;
	loop.phrase().run(1);
	for (int i = 0; i < 6; i++) {
		n.push_back((int) std::lround(loop.out(CH_PITCH) * 12.f));
		loop.run(2000);
	}
	CHECK_EQ(n, (std::vector<int>{1, 2, 2, 2, 2, 2}));
	Rig note({"INST 0 \"\" 00 00 02 00 01", "TABLE 2 0 00 --", "TABLE 2 1 05 --", "PHRASE 0 0 C-4 64 0", "PHRASE 0 1 C-4 64 0"});
	note.phrase().run(6000);
	CHECK_NEAR(note.out(CH_PITCH), 0., 1e-5);
	note.run(6000);
	CHECK_NEAR(note.out(CH_PITCH), 5. / 12., 1e-5);
	// NTE in a table starts from the note every time
	Rig nte({"INST 0 \"\" 02 00 02 01 01", "TABLE 2 0 00 -- NTE A1 HOP 00", "PHRASE 0 0 C-4 64 0"});
	nte.in.in[0] = 5.f;
	nte.phrase().run(6000);
	CHECK_NEAR(nte.out(CH_PITCH), 8. / 12., 1e-5);
}
