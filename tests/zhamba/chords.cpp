// Chords that one step plays: CHD and OFS.
#include "random.hpp"
#include "rig.hpp"

typedef std::vector<int> Ints;
static Ints sounding(const Rig& r, int inst = 0) { // in semitones from C-4, lowest first
	Ints n;
	for (int k = 0; k < r.engine.voicesOf(inst); k++)
		if (r.engine.voice(inst, k).out[CH_GATE] > 0.f)
			n.push_back((int) std::lround(r.engine.voice(inst, k).out[CH_PITCH] * 12.f));
	std::sort(n.begin(), n.end());
	return n;
}
static Ints voltages(const Rig& r, int channel, int inst = 0) { // of the voices that sound, in tenths
	Ints n;
	for (int k = 0; k < r.engine.voicesOf(inst); k++)
		if (r.engine.voice(inst, k).sounds())
			n.push_back((int) std::lround(r.engine.voice(inst, k).out[channel] * 10.f));
	return n;
}
static std::vector<std::string> with(std::vector<std::string> more) {
	more.insert(more.begin(), {"SONG 0 00", "CHAIN 0 0 00 00"});
	return more;
}
static Ints chord(const std::string& commands, const std::string& note = "C-4", const std::string& project = "") {
	std::vector<std::string> s = with({"PHRASE 0 0 " + note + " 7F 0 " + commands});
	if (!project.empty())
		s.push_back(project);
	Rig r(s);
	r.playSong().run(3000);
	return sounding(r);
}

TEST(chords_by_name) {
	CHECK_EQ(chord("CHD 00"), (Ints{0, 4, 7}));
	CHECK_EQ(chord("CHD 01"), (Ints{0, 3, 7}));
	CHECK_EQ(chord("CHD 07"), (Ints{0, 3, 7, 10}));
	CHECK_EQ(chord("CHD 0F"), (Ints{0, 4, 7, 11, 14}));
	CHECK_EQ(chord("CHD 40"), (Ints{0, 3, 7, 10, 14})); // the second list
	CHECK_EQ(chord("CHD 45"), (Ints{0, 3, 7, 10, 14, 17}));
	CHECK_EQ(chord("CHD 44"), (Ints{0, 7, 12}));
	// each inversion lifts the lowest note
	CHECK_EQ(chord("CHD 10"), (Ints{4, 7, 12}));
	CHECK_EQ(chord("CHD 20"), (Ints{7, 12, 16}));
	CHECK_EQ(chord("CHD 30"), (Ints{12, 16, 19}));
	CHECK_EQ(chord("CHD 1B"), (Ints{4, 7, 12, 14}));
	CHECK_EQ(chord("CHD 5E"), (Ints{12})); // an octave, turned over, is one note
	CHECK_EQ(chord("CHD 00", "A-3"), (Ints{-3, 1, 4}));
	CHECK_EQ(std::string(chordName(0x1a)), "minor 7 b5");
	CHECK_EQ(std::string(chordName(0x50)), "minor 9");
	for (int v = 0; v < 128; v++) { // none has a gap, and all fit
		const uint8_t c[3] = {CMD_CHD, 0, 0}, x[3] = {(uint8_t) v, 0, 0};
		int above[kVoices];
		const int n = chordOf(c, x, above);
		CHECK(n >= 1 && n <= 6);
		for (int i = 1; i < n; i++)
			CHECK(above[i] > above[i - 1]);
	}
}
TEST(chords_spelled_out) {
	CHECK_EQ(chord("OFS 37"), (Ints{0, 3, 7})); // as ARP 37
	CHECK_EQ(chord("OFS 70"), (Ints{0, 7}));
	CHECK_EQ(chord("OFS 07"), (Ints{0, 7}));
	CHECK_EQ(chord("OFS 47 OFS BE"), (Ints{0, 4, 7, 11, 14}));
	CHECK_EQ(chord("OFS 12 OFS 34 OFS 56"), (Ints{0, 1, 2, 3, 4, 5, 6}));
	CHECK_EQ(chord("CHD 01 OFS A0"), (Ints{0, 3, 7, 10})); // together
	CHECK_EQ(chord("CHD 00 OFS 47"), (Ints{0, 4, 7})); // nothing twice
	CHECK_EQ(chord("CHD 00 CHD 01"), (Ints{0, 3, 7})); // the one further right
	CHECK_EQ(chord("OFS 00"), (Ints{0}));
}
TEST(chords_keep_to_the_scale) {
	CHECK_EQ(chord("CHD 00", "D-4", "PROJECT 00 00 01"), (Ints{2, 5, 9})); // in C major, D is minor: F# goes to F
	CHECK_EQ(chord("OFS 47", "D-4", "PROJECT 00 00 01"), (Ints{2, 5, 9}));
}
TEST(chords_are_one_note) { // everything a step says is for all of it, and the track's next note is single again
	Rig r(with({"INST 0 \"\" 00 00 -- 01 01 00", "PHRASE 0 0 C-4 40 0 CHD 06 MOD 80", "PHRASE 0 1 --- 20 --", "PHRASE 0 2 D-4 7F 0", "PHRASE 0 4 C-4 7F 0 CHD 00", "PHRASE 0 5 OFF",
		"PHRASE 0 6 C-4 7F 0 CHD 00 KIL 03", "PHRASE 0 8 C-4 7F 0 CHD 01", "PHRASE 0 9 F-4"}));
	r.playSong().run(3000);
	CHECK_EQ(r.engine.voicesOf(0), 4);
	CHECK_EQ(sounding(r), (Ints{0, 4, 7, 11}));
	CHECK_EQ(voltages(r, CH_VEL), (Ints{50, 50, 50, 50}));
	CHECK_EQ(voltages(r, CH_MOD), (Ints{50, 50, 50, 50}));
	CHECK_NEAR(r.out(CH_PITCH), 0., 1e-5); // the cable has the lowest note
	CHECK_EQ((int) r.hits.size(), 1);
	CHECK_EQ((int) r.engine.heardNow(0).strikes, 1); // for other tracks it is one note too
	r.run(6000);
	CHECK_EQ(voltages(r, CH_VEL), (Ints{25, 25, 25, 25}));
	r.run(6000);
	CHECK_EQ(sounding(r), (Ints{2}));
	r.run(12000);
	CHECK_EQ(sounding(r), (Ints{0, 4, 7}));
	r.run(6000);
	CHECK_EQ(sounding(r), (Ints{})); // OFF
	r.run(5000);
	CHECK_EQ(sounding(r), (Ints{0, 4, 7}));
	r.run(6000);
	CHECK_EQ(sounding(r), (Ints{})); // KIL
	r.run(7000);
	CHECK_EQ(sounding(r), (Ints{0, 3, 7}));
	const long hits = (long) r.hits.size();
	r.run(6000);
	CHECK_EQ(sounding(r), (Ints{5, 8, 12})); // a note without an instrument moves it, and strikes nothing
	CHECK_EQ((long) r.hits.size(), hits);
	r.engine.setMute(1);
	r.run(10);
	CHECK_EQ(sounding(r), (Ints{}));
}
TEST(chords_change_while_they_are_held) {
	Rig r(with({"PHRASE 0 0 A-3 7F 0 CHD 01 MOD 80", "PHRASE 0 2 --- -- -- CHD 00", "PHRASE 0 4 --- -- -- CHD 07", "PHRASE 0 6 --- -- -- OFS 70", "PHRASE 0 8 --- -- -- OFS 00", "PHRASE 0 9 OFF", "PHRASE 0 A --- -- -- CHD 00"}));
	r.playSong().run(3000);
	CHECK_EQ(sounding(r), (Ints{-3, 0, 4}));
	r.run(12000);
	CHECK_EQ(sounding(r), (Ints{-3, 1, 4}));
	r.run(12000);
	CHECK_EQ(sounding(r), (Ints{-3, 0, 4, 7})); // one more comes in
	CHECK_EQ(voltages(r, CH_MOD), (Ints{50, 50, 50, 50})); // and nothing else changes
	r.run(12000);
	CHECK_EQ(sounding(r), (Ints{-3, 4}));
	r.run(12000);
	CHECK_EQ(sounding(r), (Ints{-3}));
	CHECK_EQ((int) r.hits.size(), 1); // the lowest was struck once
	r.run(12000);
	CHECK_EQ(sounding(r), (Ints{})); // a note that is over doesn't come back
}
TEST(chords_slide) {
	Rig r(with({"PHRASE 0 0 C-4 7F 0 CHD 00", "PHRASE 0 1 D-4 7F 0 CHD 00 SLD 06"}));
	r.playSong().run(6000 + 3000);
	Ints at;
	for (int k = 0; k < 3; k++)
		at.push_back((int) std::lround(r.engine.voice(0, k).out[CH_PITCH] * 120.f));
	std::sort(at.begin(), at.end());
	CHECK_EQ(at, (Ints{10, 50, 80})); // half way, each from its own
	Rig one(with({"PHRASE 0 0 C-4 7F 0", "PHRASE 0 1 C-4 7F 0 CHD 44 SLD 06"}));
	one.playSong().run(6000 + 3000);
	CHECK_NEAR(one.engine.voice(0, 1).out[CH_PITCH], 3.5 / 12., .01); // out of the single note before
}
TEST(chords_are_retriggered_and_run_tables_together) {
	// RET, a table with chance and a random LFO on the pitch: the intervals stay what they are
	Rig r(with({"INST 0 \"\" 00 00 05 03 01 00", "MOD 0 0 03 00 7F 05 01 00 00", "TABLE 5 0 00 -- RND 0C", "TABLE 5 1 0C 40 RND 22 CHA 80", "TABLE 5 2 03 -- HOP 00", "PHRASE 0 0 C-4 7F 0 CHD 07 RET 02", "PHRASE 0 8 C-4 7F 0 CHD 07 VIB 54"}));
	r.playSong();
	bool together = true, moves = false;
	float before = 0.f;
	for (int i = 0; i < 16 * 60; i++) {
		r.run(100);
		const Engine::Voice* v[4];
		for (int k = 0; k < 4; k++)
			v[k] = &r.engine.voice(0, k);
		const float low = v[0]->out[CH_PITCH] * 12.f;
		for (int k = 1; k < 4; k++) {
			together = together && std::fabs(v[k]->out[CH_PITCH] * 12.f - low - v[k]->above) < .001f && v[k]->gate == v[0]->gate && std::fabs(v[k]->out[CH_VEL] - v[0]->out[CH_VEL]) < 1e-5f;
			together = together && (i < 10 || v[k]->trig == v[0]->trig);
		}
		moves = moves || std::fabs(low - before) > 1.f;
		before = low;
	}
	CHECK(together);
	CHECK(moves);
	Rig same(r.song.save()); // the numbers that a chord draws are still the song's
	CHECK(r.hits.size() >= 24);
}
TEST(chords_and_what_else_plays) {
	// two tracks on one instrument: the voices are enough for both
	Rig r({"SONG 0 00 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 0 C-3 7F 0 CHD 07", "PHRASE 1 1 C-5 7F 0", "PHRASE 1 2 D-5 7F 0 OFS 70", "PHRASE 0 3 D-3 7F 0", "PHRASE 1 4 OFF"});
	r.playSong().run(3000);
	CHECK_EQ(r.engine.voicesOf(0), 6);
	r.run(6000);
	CHECK_EQ(sounding(r), (Ints{-12, -9, -5, -2, 12}));
	r.run(6000);
	CHECK_EQ(sounding(r), (Ints{-12, -9, -5, -2, 14, 21}));
	r.run(6000);
	CHECK_EQ(sounding(r), (Ints{-10, 14, 21}));
	r.run(6000);
	CHECK_EQ(sounding(r), (Ints{-10}));
	// fewer voices than notes: the lowest ones play
	Rig few(with({"INST 0 \"\" 00 00 -- 01 01 00 02", "PHRASE 0 0 C-4 7F 0 CHD 07"}));
	few.playSong().run(3000);
	CHECK_EQ(sounding(few), (Ints{0, 3}));
	Rig one(with({"INST 0 \"\" 00 00 -- 01 01 00 01", "PHRASE 0 0 C-4 7F 0 CHD 07"}));
	one.playSong().run(3000);
	CHECK_EQ(sounding(one), (Ints{0}));
	// another track takes its voices: what is left still ends with its own track
	Rig t({"INST 0 \"\" 00 00 -- 01 01 00 03", "SONG 0 00 01", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "PHRASE 0 0 C-3 7F 0 CHD 00", "PHRASE 1 1 C-5 7F 0", "PHRASE 0 2 OFF"});
	t.playSong().run(9000);
	CHECK_EQ((int) sounding(t).size(), 3);
	t.run(6000);
	CHECK_EQ(sounding(t), (Ints{12}));
}
TEST(chords_by_inputs_and_by_chance) {
	Rig r(with({"PHRASE 0 0 C-4 7F 0 CHD 17 INP A0"}));
	r.in.patched[0] = true;
	r.in.in[0] = 0.f;
	r.playSong().run(3000);
	CHECK_EQ(sounding(r), (Ints{4, 7, 12})); // it turns the chord, not the inversion
	Rig o(with({"PHRASE 0 0 C-4 7F 0 OFS 48 INP A0"}));
	o.in.patched[0] = true;
	o.in.in[0] = 5.f;
	o.playSong().run(3000);
	CHECK_EQ(sounding(o), (Ints{0, 2, 4}));
	bool all = true, other = false;
	for (int i = 0; i < 20; i++) {
		Rig a(with({"PHRASE 0 0 C-4 7F 0 CHD 00 RND 0F"}));
		for (int k = 0; k < i; k++)
			a.engine.play(PLAY_SONG, 0, 0, 0, 0), a.run(1000);
		a.playSong().run(3000);
		all = all && sounding(a).size() >= 3;
		other = other || sounding(a) != (Ints{0, 4, 7});
	}
	CHECK(all && other);
}
TEST(chords_by_hand) {
	Rig r({"PHRASE 0 0 C-4 7F 0 CHD 07 KIL 06", "PHRASE 0 1 C-5 7F 0"});
	r.song.b[Song::SONG] = 0;
	r.song.b[Song::chain(0, 0)] = 0;
	r.engine.setSong(&r.song);
	r.engine.previewStep(0, 0, 0);
	r.run(3000);
	CHECK_EQ(sounding(r), (Ints{0, 3, 7, 10}));
	r.run(4000);
	CHECK_EQ(sounding(r), (Ints{}));
	r.engine.previewStep(0, 0, 0);
	r.run(1000);
	r.engine.previewStep(0, 1, 0);
	r.run(1000);
	CHECK_EQ(sounding(r), (Ints{12}));
	r.engine.previewStep(0, 0, 0);
	r.run(1000);
	r.engine.previewOff();
	r.run(10);
	CHECK_EQ(sounding(r), (Ints{}));
}
TEST(chords_have_the_voices_they_need) {
	auto voices = [](std::vector<std::string> lines) {
		Rig r(with(lines));
		uint8_t n[kInstruments];
		r.song.countVoices(n);
		return Ints(n, n + 3);
	};
	CHECK_EQ(voices({"PHRASE 0 0 C-4 64 0 CHD 00", "PHRASE 0 4 C-4 64 0 CHD 0F", "PHRASE 0 8 C-4 64 1"}), (Ints{5, 1, 1}));
	CHECK_EQ(voices({"PHRASE 0 0 C-4 64 0", "PHRASE 0 4 --- -- -- OFS 37", "PHRASE 0 8 C-4 64 1 OFS 70"}), (Ints{3, 3, 1})); // a step without an instrument is for any
	CHECK_EQ(voices({"PHRASE 0 0 C-4 64 0 CHD 00 RND 0F"}), (Ints{6, 1, 1}));
	CHECK_EQ(voices({"PHRASE 0 0 C-4 64 0 CHD 00", "PHRASE 0 1 C-4 64 0 REP 01"}), (Ints{6, 1, 1}));
	CHECK_EQ(voices({"PHRASE 0 0 C-4 64 0 CHD 07 INS 2"}), (Ints{1, 1, 4}));
	CHECK_EQ(voices({"SONG 0 00 00 00", "PHRASE 0 0 C-4 64 0 CHD 0F"}), (Ints{8, 1, 1})); // there are no more
}
TEST(chords_are_saved) {
	Rig r(with({"PHRASE 0 0 C-4 64 0 CHD 17 OFS E0 CHD 7F"}));
	Song back;
	CHECK(back.load(r.song.save()));
	CHECK(!std::memcmp(back.b, r.song.b, Song::SIZE));
	CHECK_EQ((int) back.b[Song::step(0, 0) + 3], (int) CMD_CHD);
	CHECK_EQ((int) back.b[Song::step(0, 0) + 8], 0x7f);
}
