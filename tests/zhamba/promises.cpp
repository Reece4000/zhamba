#include "rig.hpp"
#include "random.hpp"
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
static Ints pitches(Rig& r, int n, long every = 1000, int inst = 0) {
	Ints p;
	for (int i = 0; i < n; i++) {
		r.run(every);
		p.push_back((int) std::lround(r.out(CH_PITCH, inst) * 12.f));
	}
	return p;
}
static Rig tracks(std::vector<std::string> lines) {
	for (const char* l : {"SONG 0 00 01 02 03", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "CHAIN 2 0 02 00", "CHAIN 3 0 03 00"})
		lines.push_back(l);
	Rig r(lines);
	r.playSong();
	return r;
}
static float at(Rig& r, int channel, long sample) {
	r.run(sample + 1 - r.now);
	return r.out(channel);
}

// ---- The manual's own patterns and examples
TEST(promise_bass_follows_lead) {
	Rig r = tracks({"PROJECT 02 00 02", "PHRASE 0 0 C-4 64 0", "PHRASE 0 8 D#4 64 0", "PHRASE 0 C G-4 64 0", "PHRASE 1 0 C-4 64 3 NTE 00 TSP F4", "PHRASE 1 8 C-4 64 3 NTE 00", "PHRASE 1 C C-4 64 3 NTE 00"});
	r.run(6000 * 16);
	Ints lead = r.notes(0), bass = r.notes(3);
	for (int& n : lead)
		n -= 12;
	CHECK_EQ(bass, lead);
}
TEST(promise_hat_rolls) {
	Rig r({"INST 2 \"\" 00 01", "PHRASE 0 0 C-4 64 2 RET 03 INP A0", "PHRASE 0 4 C-4 64 2 RET 03 INP A0"});
	r.before = [&](long t) { r.in.in[0] = t >= 24000 ? 10.f : 0.f; };
	r.phrase().run(6000 * 8);
	CHECK_EQ(r.at(2), (Times{0, 24000, 27000, 30000, 33000, 36000, 39000, 42000, 45000}));
}
TEST(promise_gaps) {
	Rig r = tracks({"INST 0 \"\" 00 04 00", "PHRASE 0 0 C-4 64 0", "PHRASE 0 4 C-4 64 0", "PHRASE 1 0 E-4 64 1 IFH 01", "PHRASE 1 2 E-4 64 1 IFH 01", "PHRASE 1 4 E-4 64 1 IFH 01", "PHRASE 1 6 E-4 64 1 IFH 01"});
	r.run(6000 * 8);
	CHECK_EQ(r.at(1), (Times{12000, 36000}));
}
TEST(promise_random_in_key) {
	Rig r({"PROJECT 00 00 01", "PHRASE 0 0 C-4 64 0 RND 07", "PHRASE 0 1 --- -- -- HOP F0"}, 8000.f);
	r.phrase().run(1000 * 400);
	std::set<int> n;
	for (int k : r.notes())
		n.insert(k);
	CHECK_EQ(Ints(n.begin(), n.end()), (Ints{0, 2, 4, 5, 7}));
}
TEST(promise_examples) {
	Rig hop({"PHRASE 0 7 --- -- -- HOP 24"});
	hop.phrase().run(6000 * 15);
	CHECK_EQ(hop.rows(), (Ints{0, 1, 2, 3, 4, 5, 6, 4, 5, 6, 4, 5, 6, 7, 8}));
	Rig eight({"PHRASE 0 8 --- -- -- HOP 00"});
	eight.phrase().run(6000 * 10);
	CHECK_EQ(eight.rows(), (Ints{0, 1, 2, 3, 4, 5, 6, 7, 0, 1}));
	Rig rep({"PHRASE 0 0 C-4 64 0 CC1 10", "PHRASE 0 1 --- -- -- REP 08"});
	rep.phrase();
	Ints v;
	for (int i = 0; i < 4; i++) {
		rep.run(6000);
		v.push_back((int) std::lround(rep.out(CH_CC1) * 25.5f));
	}
	CHECK_EQ(v, (Ints{0x10, 0x18, 0x20, 0x28}));
	CHECK_EQ(step("C-4 64 0 RET 03", 0.f, 1).at(), (Times{0, 3000}));
	CHECK_NEAR(step("C-4 64 0 VEL 40").out(CH_VEL), 5., .05);
	CHECK_NEAR(step("C-4 64 0 MOD 80").out(CH_MOD), 5., .05);
	// the example of the TABLE section
	Rig t({"INST 0 \"\" 00 00 00 06 01", "TABLE 0 0 00 7F", "TABLE 0 1 0C 60", "TABLE 0 2 00 40", "TABLE 0 3 07 20", "TABLE 0 4 00 -- HOP 02", "PHRASE 0 0 C-4 64 0"});
	t.phrase();
	CHECK_EQ(pitches(t, 8, 6000), (Ints{0, 12, 0, 7, 0, 7, 0, 7}));
	// without a HOP a table starts again after row F, and it stops with the note
	Rig w({"INST 0 \"\" 00 14 00 01 01", "TABLE 0 0 01 --", "TABLE 0 F 0F --", "PHRASE 0 0 C-4 64 0"});
	w.phrase();
	CHECK_EQ(pitches(w, 24), (Ints{1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15, 1, 0, 0, 0, 0, 0, 0, 0}));
}
TEST(promise_vib_rate) { // VIB 54: about 6 times a second, half a semitone
	Rig r({"PHRASE 0 0 C-4 64 0 VIB 54"});
	r.phrase();
	int ups = 0;
	float hi = 0.f, was = 0.f;
	for (int n = 0; n < 48000; n++) {
		r.run(1);
		const float p = r.out(CH_PITCH);
		ups += was < 0.f && p >= 0.f;
		was = p;
		hi = std::max(hi, p);
	}
	CHECK(ups >= 5 && ups <= 6);
	CHECK_NEAR(hi, .5 / 12., 1e-3);
}
// ---- each command on a step without a note changes the note that plays
TEST(promise_commands_without_a_note) {
	auto second = [](const std::string& c, int channel) {
		Rig r({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 --- -- -- " + c, "TABLE 9 0 09 --"});
		r.phrase().run(6000 + 1500);
		return r.out(channel);
	};
	CHECK_NEAR(second("VEL 20", CH_VEL), 32 / 12.7, 1e-4);
	CHECK_NEAR(second("CC4 FF", CH_CC4), 10., 1e-4);
	CHECK_NEAR(second("ARP C0", CH_PITCH), 1., 1e-4);
	CHECK_NEAR(second("KIL 01", CH_GATE), 0., 0.);
	Rig roll({"PHRASE 0 0 C-4 64 0", "PHRASE 0 1 --- -- -- RET 02"});
	roll.phrase().run(12000);
	CHECK_EQ(roll.at(), (Times{0, 8000, 10000}));
	// in each column
	for (const char* c : {"CC1 FF", "--- 00 CC1 FF", "--- 00 --- 00 CC1 FF"})
		CHECK_NEAR(second(c, CH_CC1), 10., 1e-4);
	for (const char* c : {"DEL 02", "--- 00 DEL 02", "--- 00 --- 00 DEL 02"})
		CHECK_EQ(step(std::string("C-4 64 0 ") + c).at(), (Times{2000}));
}
TEST(promise_extreme_values) {
	// every command with every edge value, alone, twice, in a table: outputs in range and time goes on
	for (int cmd = 1; cmd < kCommands; cmd++)
		for (const char* v : {"00", "01", "0F", "10", "F0", "FF", "80", "7F"})
			for (const char* other : {"", " RET 02", " INP A0", " RND FF", " CHA 80", " IFH A1", " DEL 03", " REP 01", " KIL 02"}) {
				const std::string c = std::string(" ") + commandName(cmd) + " " + v;
				Rig r({"PHRASE 0 0 C-4 64 0" + c + other, "PHRASE 0 1 C-4 64 0" + c + c, "PHRASE 0 2 --- -- --" + c, "PHRASE 0 3 OFF" + c, "PHRASE 0 5 E-9" + c, "TABLE 0 0 05 40" + c + other, "TABLE 0 1 05 40" + c + c}, 2400.f);
				r.in.in[0] = 6.f;
				r.phrase().run(2000);
				bool fine = true;
				for (int c2 = 0; c2 < kChannels; c2++)
					fine = fine && std::fabs(r.out(c2)) <= 10.f;
				fine = fine && (r.steps.size() >= 1 || cmd == CMD_HOP);
				if (!fine)
					failed(__FILE__, __LINE__, c + other);
			}
}
TEST(promise_scales) {
	for (int key = 0; key < 12; key++)
		for (int s = 0; s < kScales; s++) {
			Song song;
			song.b[Song::proj(PROJ_KEY)] = (uint8_t) key;
			song.b[Song::proj(PROJ_SCALE)] = (uint8_t) s;
			for (int n = 0; n < 128; n++) {
				const int q = song.quantize((float) n);
				bool in = kScaleList[s].mask >> (((q - key) % 12 + 12) % 12) & 1, nearer = false;
				for (int k = 0; k < 128; k++)
					nearer = nearer || ((kScaleList[s].mask >> (((k - key) % 12 + 12) % 12) & 1) && std::abs(k - n) < std::abs(q - n));
				if (!in || nearer)
					failed(__FILE__, __LINE__, "scale");
			}
		}
}
// ---- modulators
TEST(promise_LFO_shapes) {
	const float want[5][4] = {{0, 1, 0, -1}, {0, 1, 0, -1}, {1, .5, 0, -.5}, {-1, -.5, 0, .5}, {1, 1, -1, -1}}; // at 0, 1/4, 1/2, 3/4
	for (int s = 0; s < 5; s++) {
		Rig r({"MOD 0 0 03 03 7F 0" + std::to_string(s) + " 04 01", "CC 0 1 \"\" 01 80", "PHRASE 0 0 C-4 64 0"});
		r.phrase();
		for (int q = 0; q < 4; q++)
			CHECK_NEAR(at(r, CH_CC1, 6000 * q + (q == 2 ? 10 : 10)), want[s][q] * 5. + .02, .05);
	}
}
TEST(promise_modulators_every_destination) {
	for (int d = 2; d < kModDests; d++) {
		Rig r({"MOD 0 0 01 0" + std::to_string(d) + " 40 00 20 00", "PHRASE 0 0 C-4 64 0"});
		r.phrase().run(100);
		for (int c = 0; c < kCcs; c++)
			CHECK_NEAR(r.out(CH_MOD + c), c == d - 2 ? 10. * 64 / 127 : 0., 1e-3);
	}
	Rig p({"MOD 0 0 01 00 04 00 20 00", "PHRASE 0 0 C-4 64 0"});
	p.phrase().run(100);
	CHECK_NEAR(p.out(CH_PITCH), 1. / 12., 1e-5);
	Rig down({"MOD 0 0 01 00 FC 00 20 00", "PHRASE 0 0 C-4 64 0"});
	down.phrase().run(100);
	CHECK_NEAR(down.out(CH_PITCH), -1. / 12., 1e-5);
	// an AHD runs to its end though the note is shorter, an ADSR's release starts with the note's end
	Rig ahd({"INST 0 \"\" 00 01", "MOD 0 0 01 01 7F 00 06 00", "PHRASE 0 0 C-4 7F 0"});
	ahd.phrase().run(3000);
	CHECK_NEAR(ahd.out(CH_GATE), 0., 0.);
	CHECK_NEAR(ahd.out(CH_VEL), 10., 1e-3);
	Rig adsr({"INST 0 \"\" 00 01", "MOD 0 0 02 01 7F 00 00 FF 04", "PHRASE 0 0 C-4 7F 0"});
	adsr.phrase();
	CHECK_NEAR(at(adsr, CH_VEL, 900), 10., 1e-3);
	CHECK_NEAR(at(adsr, CH_VEL, 3000), 2.5, .02);
	CHECK_NEAR(at(adsr, CH_VEL, 5100), 0., 1e-3);
}
// ---- flow
TEST(promise_tracks_of_different_lengths) {
	Rig r({"SONG 0 00 01", "SONG 1 00", "SONG 2 00", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "CHAIN 1 1 02 00", "PHRASE 0 0 C-4 64 0", "PHRASE 1 0 C-4 64 1", "PHRASE 2 0 D-4 64 1"}, 8000.f);
	r.playSong().run(1000 * 16 * 7);
	CHECK_EQ(r.at(0).size(), 7u);
	CHECK_EQ(r.notes(1), (Ints{0, 2, 0, 2, 0, 2, 0}));
}
TEST(promise_play_chain) {
	Rig r({"SONG 0 00 00", "CHAIN 0 0 00 00", "CHAIN 0 1 00 05", "PHRASE 0 0 C-4 64 0"}, 8000.f);
	r.engine.play(PLAY_CHAIN, 3, 0, 0, 0);
	r.run(1000 * 16 * 5);
	CHECK_EQ(r.notes(), (Ints{0, 5, 0, 5, 0}));
	for (const StepShown& s : r.steps)
		if (s.track != 3)
			failed(__FILE__, __LINE__, "another track plays");
}
TEST(promise_edit_while_playing) { // the cell, the chain and the phrase under the playhead go away
	Rig r({"SONG 0 00", "SONG 1 00", "CHAIN 0 0 00 00", "CHAIN 0 1 01 00", "PHRASE 0 0 C-4 64 0", "PHRASE 1 0 D-4 64 0"}, 8000.f);
	r.playSong(1).run(1000 * 17);
	r.song.b[Song::row(1, 0)] = kNone;
	r.song.b[Song::chain(0, 1)] = kNone;
	r.engine.setSong(&r.song);
	r.run(1000 * 16 * 4);
	CHECK(r.notes().size() >= 5);
	r.song = Song();
	r.engine.setSong(&r.song);
	r.run(1000 * 16 * 4);
	CHECK(r.engine.isPlaying());
}
TEST(promise_random_edits_while_playing) {
	Random dice(77);
	for (uint32_t seed = 0; seed < 20; seed++) {
		Rig r({}, 4000.f);
		r.song = randomSong(seed);
		r.engine.setSong(&r.song);
		r.playSong();
		bool fine = true;
		for (int k = 0; k < 400; k++) {
			const Song other = randomSong(seed + 100 + (uint32_t) k % 7);
			const int from = dice(Song::SIZE - 600);
			std::copy(other.b + from, other.b + from + 600, r.song.b + from);
			r.engine.setSong(&r.song);
			r.engine.setSampleRate(k % 2 ? 4000.f : 9000.f);
			for (int n = 0; n < 40; n++) {
				r.engine.process(r.in);
				for (int v = 0; v < kInstruments; v++)
					for (int c = 0; c < kChannels; c++)
						fine = fine && std::fabs(r.engine.out(v, c)) <= 10.f;
			}
		}
		CHECK(fine);
	}
}
// ---- time
TEST(promise_hours) { // four hours of steps on time, and an LFO that stays with them
	const float rate = 3000.f;
	const int tempo = 133;
	Rig r({"TEMPO 133", "MOD 0 0 03 02 7F 03 10 00", "CC 0 0 \"\" 01 80"}, rate);
	r.phrase();
	const double len = rate * 60. / tempo / 4.;
	long steps = 0;
	double worst = 0.;
	r.engine.setListener(nullptr);
	struct Count : Listener {
		long n = 0;
		void onStep(const StepShown&) override { n++; }
	} count;
	r.engine.setListener(&count);
	const long total = (long) rate * 3600 * 4;
	for (long n = 0; n < total; n++) {
		const long was = count.n;
		r.engine.process(r.in);
		if (count.n != was) {
			worst = std::max(worst, std::fabs(n - std::ceil(steps * len - 1e-6)));
			steps++;
		}
	}
	CHECK(worst < 1.);
	CHECK_EQ(steps, (long) std::ceil(total / len));
	const double phase = r.engine.voice(0).mod[0].phase, song = std::fmod(total / len / 16., 1.);
	CHECK_NEAR(phase, song, 1e-4);
}
TEST(promise_hours_with_a_clock) {
	Rig r({"PROJECT 00 00 00 03"}, 3000.f);
	r.in.clockPatched = true;
	struct Count : Listener {
		long n = 0;
		void onStep(const StepShown&) override { n++; }
	} count;
	r.engine.setListener(&count);
	r.phrase();
	long pulses = 0;
	bool on = true;
	double next = 0.;
	for (long n = 0; n < 3000L * 3600; n++) {
		r.in.clock = 0.f;
		if (n >= next) {
			next += 56.39 + (pulses % 5) * 3.;
			pulses++;
			r.in.clock = 10.f;
		}
		r.engine.process(r.in);
		on = on && count.n == (pulses + 5) / 6;
	}
	CHECK(on);
}
TEST(promise_sample_rate_change) {
	Rig r({"PHRASE 0 0 C-4 64 0"});
	r.phrase().run(6000);
	r.engine.setSampleRate(96000.f);
	r.run(12000 * 3 + 1);
	CHECK_EQ(r.stepTimes, (Times{0, 6000, 18000, 30000, 42000}));
}
TEST(promise_tempo_edit_while_playing) {
	Rig r({"PHRASE 0 0 C-4 64 0"});
	r.phrase().run(6000);
	r.song.setTempo(240);
	r.engine.setSong(&r.song);
	r.run(9001);
	CHECK_EQ(r.stepTimes, (Times{0, 6000, 9000, 12000, 15000}));
}
TEST(promise_clock_rate_changed_while_playing) {
	Rig r({"PROJECT 00 00 00 03"});
	r.in.clockPatched = true;
	r.before = [&](long t) { r.in.clock = t % 1000 < 48 ? 10.f : 0.f; };
	r.phrase().run(6000 * 2 + 3000);
	r.song.b[Song::proj(PROJ_CLOCK)] = CLOCK_4;
	r.engine.setSong(&r.song);
	r.before = [&](long t) { r.in.clock = t >= 18000 && (t - 18000) % 6000 < 48 ? 10.f : 0.f; };
	r.run(3000 + 12001);
	CHECK_EQ(r.stepTimes, (Times{0, 6000, 12000, 18000, 24000, 30000}));
}
// ---- recording
TEST(promise_record_velocity_range_and_scale) {
	Rig r({"PROJECT 00 00 01 00 00 00 00 00 00 00 01 02 01 00 02"}); // major; pitch A, gate B, velocity C; 2 octaves over A's range
	CHECK_EQ((int) r.song.b[Song::proj(PROJ_REC_RANGE)], 2);
	r.before = [&](long t) {
		r.in.in[0] = 2.6f; // 6.24 semitones: F# goes to F
		r.in.in[1] = t >= 1000 && t < 3000 ? 10.f : 0.f;
		r.in.in[2] = 5.f;
	};
	r.engine.setArmed(0, 0);
	r.phrase().run(4000);
	CHECK(r.recorded.size() == 2);
	CHECK_EQ((int) r.recorded[0].note, kMiddleC + 5);
	CHECK_EQ((int) r.recorded[0].vel, 64);
}
// ---- who owns an instrument
TEST(promise_shared_instrument) {
	Rig r = tracks({"INST 3 \"\" 00 00 -- 01 01 00 01", "PHRASE 0 0 C-4 64 3 RET 02", "PHRASE 1 1 G-4 40 3", "PHRASE 0 2 --- -- -- ARP 37", "PHRASE 0 3 --- -- -- CC1 FF"});
	r.run(6000 * 4);
	CHECK_EQ(r.at(3), (Times{0, 2000, 4000, 6000}));
	CHECK_NEAR(r.out(CH_PITCH, 3), 7. / 12., 1e-5);
	CHECK_NEAR(r.out(CH_CC1, 3), 10., 1e-4);
}
TEST(promise_legato) {
	Rig r({"MOD 0 0 01 02 7F 00 06 00", "PHRASE 0 0 C-4 64 0", "PHRASE 0 1 E-4 20", "PHRASE 0 2 --- -- 0", "PHRASE 0 3 G-4 -- -- SLD 03"});
	r.phrase().run(7000);
	CHECK_EQ(r.hits.size(), 1u);
	CHECK_NEAR(r.out(CH_PITCH), 4. / 12., 1e-5);
	CHECK_NEAR(r.out(CH_MOD), 0., 1e-5); // no new envelope
	r.run(6000);
	CHECK_EQ(r.notes(), (Ints{0, 4})); // the previous note again
	r.run(6000 + 500);
	CHECK_NEAR(r.out(CH_PITCH), 5.5 / 12., 1e-2);
	CHECK_EQ(r.hits.size(), 2u);
}
// ---- other suspects
TEST(promise_first_note_slides_from_nowhere) {
	Rig r({"PHRASE 0 0 C-6 64 0 SLD 06"});
	r.phrase().run(1);
	CHECK_NEAR(r.out(CH_PITCH), 2., 1e-4);
}
TEST(promise_start_is_the_same_every_time) {
	Rig r({"PHRASE 0 0 C-6 64 0 SLD 06 VIB 54", "PHRASE 0 3 G-3 64 0"});
	std::vector<float> a, b;
	r.phrase();
	for (int i = 0; i < 30000; i++) { r.run(1); a.push_back(r.out(CH_PITCH)); }
	r.phrase();
	for (int i = 0; i < 30000; i++) { r.run(1); b.push_back(r.out(CH_PITCH)); }
	CHECK(a == b);
}
TEST(promise_two_notes_of_RET_at_7F_louder) { CHECK_NEAR(step("C-4 64 0 RET F3").hits[1].vel, 10., 1e-4); }
