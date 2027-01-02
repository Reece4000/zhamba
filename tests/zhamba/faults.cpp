#include "random.hpp"
#include "rig.hpp"
#include "../../src/zhamba/engine/Document.hpp"
#include "../../src/zhamba/engine/Player.hpp"
#include <algorithm>
#include <set>

static Rig step(const std::string& s, float a = 0.f, int steps = 2) {
	Rig r({"PHRASE 0 0 " + s});
	r.in.in[0] = a;
	r.phrase().run(6000 * steps);
	return r;
}
static Ints pitches(Rig& r, int n, long every = 1000, int inst = 0) { // the pitch, every so many samples
	Ints p;
	for (int i = 0; i < n; i++) {
		r.run(every);
		p.push_back((int) std::lround(r.out(CH_PITCH, inst) * 12.f));
	}
	return p;
}

// ---- suspects
TEST(fault_JMP_full_level_stays_within_y) {
	CHECK_EQ(step("C-4 64 0 JMP A4", 10.f).rows(), (Ints{3, 4}));
	CHECK_EQ(step("C-4 64 0 JMP A1", 10.f).rows(), (Ints{0, 1}));
	CHECK_EQ(step("C-4 64 0 JMP AF", 10.f).rows(), (Ints{14, 15}));
}
TEST(fault_JMP_table_full_level) {
	Rig r({"INST 0 \"\" 00 00 02 01 01", "TABLE 2 0 00 -- JMP A4", "TABLE 2 3 03 --", "TABLE 2 4 04 --", "PHRASE 0 0 C-4 64 0"});
	r.in.in[0] = 10.f;
	r.phrase();
	CHECK_EQ(pitches(r, 1), (Ints{3}));
}
TEST(fault_table_HOP_to_itself) {
	Rig r({"INST 0 \"\" 00 00 02 01 01", "TABLE 2 0 00 --", "TABLE 2 1 05 --", "TABLE 2 2 07 -- HOP 02", "TABLE 2 3 0C --", "PHRASE 0 0 C-4 64 0"});
	r.phrase();
	CHECK_EQ(pitches(r, 8), (Ints{0, 5, 7, 7, 7, 7, 7, 7}));
	Rig z({"INST 0 \"\" 00 00 02 01 01", "TABLE 2 0 07 -- HOP 00", "TABLE 2 1 0C --", "PHRASE 0 0 C-4 64 0"});
	z.phrase();
	CHECK_EQ(pitches(z, 5), (Ints{7, 7, 7, 7, 7}));
}
TEST(fault_table_loop_with_ARP) { // ARP in row 0, loop in row 1
	Rig r({"INST 0 \"\" 00 00 02 01 01", "TABLE 2 0 00 -- ARP 47", "TABLE 2 1 00 -- HOP 00", "PHRASE 0 0 C-4 64 0"});
	r.phrase();
	CHECK_EQ(pitches(r, 6), (Ints{0, 4, 7, 0, 4, 7}));
}
TEST(fault_RST_then_OFF) {
	Rig r({"PHRASE 0 0 OFF", "PHRASE 0 2 C-4 64 0"});
	r.before = [&](long t) { r.in.reset = t >= 15000 && t < 15048 ? 10.f : 0.f; };
	r.phrase().run(15000 + 3000);
	CHECK_NEAR(r.out(CH_GATE), 0., 0.);
}
TEST(fault_RST_leaves_note_of_step_that_is_not_reached) {
	Rig r({"PHRASE 0 0 C-4 64 0 KIL 03", "PHRASE 0 2 C-4 64 1"});
	r.before = [&](long t) { r.in.reset = t >= 15000 && t < 15048 ? 10.f : 0.f; };
	r.phrase().run(15000 + 3000);
	CHECK_NEAR(r.out(CH_GATE, 1), 0., 0.);
}
TEST(fault_RST_table_speed_0) {
	Rig r({"INST 0 \"\" 00 00 02 00 01", "TABLE 2 0 00 --", "TABLE 2 1 05 --", "TABLE 2 2 07 --", "PHRASE 0 0 C-4 64 0", "PHRASE 0 1 C-4 64 0"});
	r.before = [&](long t) { r.in.reset = t >= 15000 && t < 15048 ? 10.f : 0.f; };
	r.phrase().run(15000 + 7000);
	CHECK_EQ(r.notes(), (Ints{0, 5, 0, 5}));
}
TEST(fault_RST_while_stopped_tempo) {
	Rig r({"PHRASE 0 1 --- -- -- TMP 3C", "PHRASE 0 0 C-4 64 0 CC1 FF"});
	r.phrase().run(13000);
	r.engine.stop();
	r.engine.rewind();
	r.steps.clear();
	r.stepTimes.clear();
	const long at = r.now;
	r.engine.run();
	r.run(7000);
	CHECK_EQ(r.stepTimes, (Times{at, at + 6000}));
}
TEST(fault_RUN_after_the_end_tempo) {
	Rig r({"PHRASE 0 1 --- -- -- TMP 3C", "PHRASE 0 2 --- -- -- HOP FF"});
	r.phrase().run(30000);
	r.engine.stop();
	r.stepTimes.clear();
	const long at = r.now;
	r.engine.run();
	r.run(7000);
	CHECK_EQ(r.stepTimes, (Times{at, at + 6000}));
}
TEST(fault_TMP_first_tick) {
	Rig r({"PHRASE 0 1 --- -- -- TMP 3C"});
	r.phrase().run(6000 + 12000 + 1);
	CHECK_EQ(r.stepTimes, (Times{0, 6000, 18000}));
}
TEST(fault_DEL_a_step_or_more) {
	CHECK_EQ(step("C-4 64 0 DEL 05").at(), (Times{5000}));
	CHECK_EQ(step("C-4 64 0 DEL 06").at(), (Times{6000}));
	CHECK_EQ(step("C-4 64 0 DEL 08").at(), (Times{8000}));
	Rig swing({"GROOVE 0 07 05", "PHRASE 0 0 C-4 64 0 DEL 05", "PHRASE 0 1 C-4 64 0 DEL 05"});
	swing.phrase().run(6000 * 2 + 1);
	CHECK_EQ(swing.at(), (Times{5000, 12000}));
}
TEST(fault_INP_scales_RND) {
	std::set<int> zero, cc;
	for (int i = 0; i < 1; i++) {
		Rig n({"PHRASE 0 0 C-4 64 0 RND 07 INP A0", "PHRASE 0 1 --- -- -- HOP F0"}, 8000.f);
		n.phrase().run(1000 * 200);
		for (int k : n.notes())
			zero.insert(k);
		Rig c({"PHRASE 0 0 C-4 64 0 CC1 40 RND 0F INP A0", "PHRASE 0 1 --- -- -- HOP F0"}, 8000.f);
		c.phrase();
		for (int k = 0; k < 200; k++) {
			c.run(1000);
			cc.insert((int) std::lround(c.out(CH_CC1) * 25.5f));
		}
	}
	CHECK_EQ(Ints(zero.begin(), zero.end()), (Ints{0}));
	CHECK_EQ(Ints(cc.begin(), cc.end()), (Ints{0x40}));
}
TEST(fault_RND_turns_INP) { // INP A0's source by RND
	int level = 0;
	Rig r({"PHRASE 0 0 C-4 64 0 CC1 FF INP A0 RND 10", "PHRASE 0 1 --- -- -- HOP F0"}, 8000.f); // A or B
	r.in.in[0] = 0.f;
	r.in.in[1] = 10.f;
	r.phrase();
	for (int k = 0; k < 200; k++) {
		r.run(1000);
		level += r.out(CH_CC1) > 5.f;
	}
	CHECK(level > 50 && level < 150);
}
TEST(fault_OFF_with_CC) {
	Rig r({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 OFF -- -- CC1 FF"});
	r.phrase().run(9000);
	CHECK_NEAR(r.out(CH_CC1), 10., 1e-4);
	Rig in({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 OFF -- -- MOD FF"});
	in.phrase().run(9000);
	CHECK_NEAR(in.out(CH_MOD), 10., 1e-4);
}
TEST(fault_LFO_RND_retrig) {
	for (const char* trig : {"01", "02"}) {
		std::set<long> v;
		Rig r({std::string("MOD 0 0 03 02 7F 05 04 ") + trig, "CC 0 0 \"\" 01 80", "PHRASE 0 0 C-4 64 0", "PHRASE 0 1 C-4 64 0", "PHRASE 0 2 C-4 64 0", "PHRASE 0 3 C-4 64 0"});
		r.phrase();
		for (int i = 0; i < 4; i++) {
			r.run(6000);
			v.insert(std::lround(r.out(CH_MOD) * 1000));
		}
		CHECK_EQ(v.size(), 4u);
	}
	std::set<long> v;
	Rig once({"MOD 0 0 03 02 7F 05 01 02", "CC 0 0 \"\" 01 80", "PHRASE 0 0 C-4 64 0", "PHRASE 0 4 C-4 64 0", "PHRASE 0 8 C-4 64 0", "PHRASE 0 C C-4 64 0"}); // a whole cycle between the notes
	once.phrase();
	for (int i = 0; i < 64; i++) {
		once.run(6000);
		v.insert(std::lround(once.out(CH_MOD) * 1000));
	}
	CHECK(v.size() > 1);
}
TEST(fault_LFO_ONCE_before_any_note) {
	Rig r({"MOD 0 0 03 02 7F 03 04 02", "CC 0 0 \"\" 01 80"});
	r.run(1000);
	const float was = r.out(CH_MOD);
	r.run(12000);
	CHECK_NEAR(r.out(CH_MOD), was, 1e-3);
}
TEST(fault_HOP_counts_left_over_in_phrase_mode) {
	// row 3 goes back twice; row 2 leaves the phrase while input A is high
	auto rows = [](bool chain) {
		Rig r({"CHAIN 0 0 00 00", "PHRASE 0 3 --- -- -- HOP 20", "PHRASE 0 2 --- -- -- HOP 00 IFH A0"});
		r.before = [&r](long t) { r.in.in[0] = t > 24000 && t < 31000 ? 10.f : 0.f; };
		if (chain)
			r.engine.play(PLAY_CHAIN, 0, 0, 0, 0);
		else
			r.phrase();
		r.run(6000 * 16);
		return r.rows();
	};
	CHECK_EQ(rows(false), rows(true));
}
TEST(fault_two_HOPs_in_a_step) {
	Rig r({"PHRASE 0 3 --- -- -- HOP 10 HOP 12"});
	r.phrase().run(6000 * 40);
	const Ints rows = r.rows();
	CHECK(std::count(rows.begin(), rows.end(), 4) > 0);
}
TEST(fault_HOP_FF_ends_all_its_notes) {
	Rig r({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 C-4 64 1", "PHRASE 0 2 --- -- -- HOP FF"});
	r.phrase().run(6000 * 4);
	CHECK_NEAR(r.out(CH_GATE, 1), 0., 0.);
	CHECK_NEAR(r.out(CH_GATE, 0), 0., 0.);
}
TEST(fault_note_while_muted_is_remembered) {
	Rig r({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 G-4 64 0", "PHRASE 0 2 --- -- 0"});
	r.phrase().run(3000);
	r.engine.setMute(1);
	r.run(6000);
	r.engine.setMute(0);
	r.run(6000);
	CHECK_EQ(r.notes(), (Ints{0, 7}));
}
TEST(fault_record_short_phrase) {
	// 8 steps long; a note played just before the phrase starts over belongs to step 0
	Rig r({"PHRASE 0 8 --- -- -- HOP 00"});
	r.before = [&](long t) { r.in.in[1] = t >= 47500 && t < 49500 ? 10.f : 0.f; };
	r.engine.setArmed(0, 0);
	r.phrase().run(48000 + 6000);
	CHECK(r.recorded.size() > 0);
	if (r.recorded.size())
		CHECK_EQ((int) r.recorded[0].row, 0);
}
TEST(fault_record_short_phrase_leaves_a_skip) {
	// a chain of a short phrase and a whole one: step 8 of the whole one is swallowed afterwards
	Rig r({"CHAIN 0 0 00 00", "CHAIN 0 1 01 00", "PHRASE 0 8 --- -- -- HOP 00", "PHRASE 1 8 C-4 64 3"});
	r.before = [&](long t) { r.in.in[1] = t >= 47500 && t < 49500 ? 10.f : 0.f; };
	r.engine.setArmed(0, 0);
	r.engine.play(PLAY_CHAIN, 0, 0, 0, 0);
	r.run(48000 + 6000 * 10);
	CHECK_EQ(r.at(3), (Times{96000}));
}
TEST(fault_chain_always_began_at_its_first_row) {
	// three phrases with their note on step 0, 1 and 2, and after an empty row a fourth with it on step 3
	const auto begin = [](int row, long n) {
		Rig r({"CHAIN 0 0 00 00", "CHAIN 0 1 01 00", "CHAIN 0 2 02 00", "CHAIN 0 4 03 00", "PHRASE 0 0 C-4 64 0", "PHRASE 1 1 C-4 64 1", "PHRASE 2 2 C-4 64 2", "PHRASE 3 3 C-4 64 3"});
		r.engine.play(PLAY_CHAIN, 0, 0, 0, row);
		r.run(96000 * n);
		return std::vector<Times>{r.at(0), r.at(1), r.at(2), r.at(3)};
	};
	const long P = 96000, S = P / 16; // a phrase and a step
	CHECK(begin(0, 4) == (std::vector<Times>{{0, 3 * P}, {P + S}, {2 * P + 2 * S}, {}}));
	CHECK(begin(1, 4) == (std::vector<Times>{{2 * P}, {S, 3 * P + S}, {P + 2 * S}, {}})); // from there, and then all of it again and again
	CHECK(begin(2, 3) == (std::vector<Times>{{P}, {2 * P + S}, {2 * S}, {}}));
	CHECK(begin(4, 2) == (std::vector<Times>{{P}, {}, {}, {3 * S}}));
	CHECK(begin(3, 1) == (std::vector<Times>{{0}, {}, {}, {}})); // nothing is there
}
TEST(fault_disarm_with_a_key_held) {
	Rig r({});
	r.before = [&](long t) { r.in.in[1] = t >= 1000 && t < 9000 ? 10.f : 0.f; };
	r.engine.setArmed(0, 0);
	r.phrase().run(5000);
	r.engine.setArmed(-1, 0);
	r.run(6000);
	CHECK_NEAR(r.out(CH_GATE), 0., 0.);
}
TEST(fault_change_instrument_with_a_key_held) {
	Rig r({});
	r.before = [&](long t) { r.in.in[1] = t >= 1000 && t < 9000 ? 10.f : 0.f; };
	r.engine.setArmed(0, 0);
	r.phrase().run(5000);
	r.engine.setArmed(0, 1);
	r.run(6000);
	CHECK_NEAR(r.out(CH_GATE), 0., 0.);
}
static Ints classes(Rig& r, int n, long every = 1000) { // the notes without their octaves, each once
	Ints p = pitches(r, n, every);
	for (int& v : p)
		v = ((v % 12) + 12) % 12;
	std::sort(p.begin(), p.end());
	p.erase(std::unique(p.begin(), p.end()), p.end());
	return p;
}
TEST(fault_ARP_keeps_to_the_scale) {
	Rig arp({"PROJECT 00 00 01", "PHRASE 0 0 C-4 64 0 ARP 37"});
	arp.phrase();
	CHECK_EQ(classes(arp, 6), (Ints{0, 2, 7}));
}
TEST(fault_DEL_goes_on_through_empty_steps) {
	Rig r({"PHRASE 0 0 C-4 64 0 DEL 08", "PHRASE 0 4 C-4 64 0 DEL 08", "PHRASE 0 5 E-4 64 0"}); // step 5's own note takes its place
	r.phrase().run(6000 * 8);
	CHECK_EQ(r.at(), (Times{8000, 30000}));
	Rig z({"PHRASE 0 0 C-4 64 0 DEL 06", "PHRASE 0 1 E-4 64 0"});
	z.phrase().run(6000 * 2);
	CHECK_EQ(z.rises[0].size(), 1u);
	CHECK_NEAR(z.out(CH_PITCH), 4. / 12., 1e-5);
}
TEST(fault_table_RET_in_a_loop) { // RET 03 in a table that loops over one row
	Rig r({"INST 0 \"\" 00 00 02 01 01", "TABLE 2 0 00 -- RET 03", "TABLE 2 1 00 -- HOP 00", "PHRASE 0 0 C-4 64 0"});
	r.phrase().run(7000);
	CHECK_EQ(r.at(), (Times{0, 3000, 6000}));
}
TEST(fault_RST_from_the_player_while_a_note_is_held_at_48k) {
	Rig r({"SONG 0 00", "SONG 1 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 4 C-4 64 2", "PHRASE 1 0 C-4 64 5"}); // RST in the second part: its bass drones on through the first
	r.before = [&](long t) { r.in.reset = t >= 100000 && t < 100048 ? 10.f : 0.f; };
	r.playSong().run(100000 + 20000);
	CHECK_NEAR(r.out(CH_GATE, 5), 0., 0.);
}
TEST(fault_RST_and_the_logic_outputs_agree) {
	Rig r({"PHRASE 0 1 C-4 64 2"});
	r.in.x = r.in.y = 0;
	r.before = [&](long t) { r.in.reset = t >= 9000 && t < 9048 ? 10.f : 0.f; };
	r.phrase().run(12000);
	CHECK_NEAR(r.out(CH_GATE, 2), r.engine.resultGate(RESULT_MAX), 0.);
}
TEST(fault_every_load_restores_edges) {
	Song s;
	CHECK(s.load({"ZHAMBA 1", "SONG FF FE", "CHAIN FE F FE 80", "PHRASE FE F B-9 7F B HOP FF CHA 00 REP FF", "TABLE 1F F 80 7F TBL 1F GRV 1F INS 0B", "GROOVE 1F FE"}));
	Song t;
	CHECK(t.load(s.save()));
	CHECK(t == s);
	CHECK_EQ((int) s.b[Song::row(255, 0)], 254);
	CHECK_EQ((int) s.b[Song::step(254, 15)], 119);
}
TEST(fault_every_phrase_row_and_chain_plays) { // the last of everything
	Rig r({"SONG FE 00", "SONG FF FE", "CHAIN 0 0 00 00", "CHAIN FE 0 FE 00", "PHRASE 0 0 C-4 64 0", "PHRASE FE 0 D-4 64 0"}, 8000.f);
	r.playSong(254).run(1000 * 16 * 3);
	CHECK_EQ(r.notes(), (Ints{0, 2, 0}));
}
TEST(fault_player_messages) {
	Player p;
	p.setSampleRate(48000.f);
	Document d;
	d.set(Song::step(0, 0), kMiddleC + 7);
	d.set(Song::step(0, 0) + 2, 0);
	d.sync(p);
	p.send(Message::PLAY, PLAY_PHRASE, 0, 0, 0, 0);
	Inputs in;
	p.process(in);
	CHECK_NEAR(p.out(0, CH_PITCH), 7. / 12., 1e-5);
	CHECK(p.isPlaying());
	p.send(Message::STOP);
	p.process(in);
	CHECK_NEAR(p.out(0, CH_GATE), 0., 0.);
}
TEST(fault_HLD_and_REV_in_a_table) {
	Rig h({"INST 0 \"\" 00 00 02 01 01", "TABLE 2 0 00 --", "TABLE 2 1 05 -- HLD A0", "TABLE 2 2 07 --", "PHRASE 0 0 C-4 64 0"});
	h.before = [&](long t) { h.in.in[0] = t < 3500 ? 10.f : 0.f; };
	h.phrase();
	CHECK_EQ(pitches(h, 6), (Ints{0, 5, 5, 5, 7, 0}));
}
TEST(fault_swing_with_a_clock) {
	Rig r({"GROOVE 0 08 04", "PHRASE 0 0 C-4 64 0"});
	r.in.clockPatched = true;
	r.before = [&](long t) { r.in.clock = t % 6000 < 48 ? 10.f : 0.f; };
	r.phrase().run(24001);
	CHECK_EQ(r.stepTimes, (Times{0, 8000, 12000, 20000, 24000}));
}
TEST(fault_run_resumes_where_it_stopped) {
	Rig r({"PHRASE 0 0 C-4 64 0", "PHRASE 0 3 E-4 64 0"});
	r.phrase().run(15000);
	r.engine.stop();
	r.run(10000);
	r.engine.run();
	r.run(6000);
	CHECK_EQ(r.notes(), (Ints{0, 4}));
}
TEST(fault_record_late_note_in_the_middle) { // ordinary recording still works, with the OFF
	Rig r({});
	r.before = [&](long t) { r.in.in[1] = t >= 5000 && t < 11000 ? 10.f : 0.f; };
	r.engine.setArmed(0, 0);
	r.phrase().run(20000);
	CHECK_EQ(r.recorded.size(), 2u);
	CHECK_EQ((int) r.recorded[0].row, 1);
	CHECK_EQ((int) r.recorded[1].row, 2);
}
TEST(fault_record_short_phrase_goes_round) { // what is written is heard the next time, once
	Rig r({"PHRASE 0 8 --- -- -- HOP 00"});
	r.before = [&](long t) { r.in.in[1] = t >= 47500 && t < 49500 ? 10.f : 0.f; };
	r.engine.setArmed(0, 0);
	r.phrase().run(47600);
	const Recorded n = r.recorded[0];
	Document d;
	d.load(r.song);
	d.write(n);
	r.song = d.song();
	r.engine.setSong(&r.song);
	r.run(48000 * 3);
	CHECK_EQ(r.at(), (Times{47500, 96000, 144000}));
}
TEST(fault_OFF_recorded_in_a_short_phrase) {
	Rig r({"PHRASE 0 8 --- -- -- HOP 00"});
	r.before = [&](long t) { r.in.in[1] = t >= 30000 && t < 47500 ? 10.f : 0.f; };
	r.engine.setArmed(0, 0);
	r.phrase().run(50000);
	CHECK_EQ(r.recorded.size(), 2u);
	CHECK_EQ((int) r.recorded[1].row, 0);
}
