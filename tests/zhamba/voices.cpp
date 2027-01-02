// Instruments that play several notes at once, one for each track.
#include "random.hpp"
#include "rig.hpp"
#include <set>

static std::vector<std::string> song(const char* voices, std::vector<std::string> more) {
	std::vector<std::string> s = {std::string("INST 0 \"\" 00 00 -- 01 01 00 ") + voices, "SONG 0 00 01 02 03", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "CHAIN 2 0 02 00", "CHAIN 3 0 03 00"};
	s.insert(s.end(), more.begin(), more.end());
	return s;
}
// the notes that sound, lowest first, in semitones from C-4
static std::vector<int> sounding(const Rig& r, int inst = 0) {
	std::vector<int> n;
	for (int k = 0; k < r.engine.voicesOf(inst); k++)
		if (r.engine.voice(inst, k).out[CH_GATE] > 0.f)
			n.push_back((int) std::lround(r.engine.voice(inst, k).out[CH_PITCH] * 12.f));
	std::sort(n.begin(), n.end());
	return n;
}
typedef std::vector<int> Ints;

TEST(voices_play_a_chord_from_several_tracks) {
	const std::vector<std::string> notes = {"PHRASE 0 0 C-4 7F 0 MOD 80", "PHRASE 1 0 E-4 40 0", "PHRASE 2 0 G-4 20 0", "PHRASE 1 4 OFF", "PHRASE 2 8 A-4 20 0"};
	Rig r(song("03", notes));
	r.playSong().run(3000);
	CHECK_EQ(sounding(r), (Ints{0, 4, 7}));
	std::vector<int> velocities;
	for (int k = 0; k < 3; k++)
		velocities.push_back((int) std::lround(r.engine.voice(0, k).out[CH_VEL] * 12.7f));
	std::sort(velocities.begin(), velocities.end());
	CHECK_EQ(velocities, (Ints{32, 64, 127})); // each its own
	CHECK_NEAR(r.out(CH_PITCH), 7. / 12., 1e-5); // the cable has the newest
	CHECK_NEAR(r.out(CH_MOD), 128 / 25.5, 1e-4); // one MOD for the instrument: a chord's other notes don't set it back
	r.run(4 * 6000);
	CHECK_EQ(sounding(r), (Ints{0, 7})); // OFF ends its own track's note
	r.run(4 * 6000);
	CHECK_EQ(sounding(r), (Ints{0, 9})); // a track's next note replaces its last one
	CHECK_NEAR(r.out(CH_MOD), 0., 1e-4); // and is a new note: MOD is back at its VALUE
	r.engine.setMute(1);
	r.run(10);
	CHECK_EQ(sounding(r), (Ints{9}));
	// with a single voice it is as it always was
	Rig one(song("01", notes));
	one.playSong().run(3000);
	CHECK_EQ(sounding(one), (Ints{7}));
}

TEST(voices_go_to_the_newest_notes) {
	Rig r(song("02", {"PHRASE 0 0 C-4 7F 0", "PHRASE 1 1 E-4 7F 0", "PHRASE 2 2 G-4 7F 0", "PHRASE 0 3 D-4 7F 0", "PHRASE 1 4 --- -- -- VEL 10"}));
	r.playSong().run(6000 + 100);
	CHECK_EQ(sounding(r), (Ints{0, 4}));
	r.run(6000);
	CHECK_EQ(sounding(r), (Ints{4, 7})); // the oldest had to go
	r.run(6000);
	CHECK_EQ(sounding(r), (Ints{2, 7}));
	r.run(6000); // VEL of a track whose note is gone leaves the others alone
	for (int k = 0; k < 2; k++)
		CHECK_NEAR(r.engine.voice(0, k).out[CH_VEL], 10., 1e-4);
	// a silent one is taken before one that sounds
	Rig s(song("02", {"PHRASE 0 0 C-4 7F 0", "PHRASE 1 1 E-4 7F 0", "PHRASE 1 2 OFF", "PHRASE 2 3 G-4 7F 0"}));
	s.playSong().run(3 * 6000 + 100);
	CHECK_EQ(sounding(s), (Ints{0, 7}));
}

TEST(voices_keep_to_their_tracks) { // also in a long song: a track finds its own voice again
	Rig r(song("04", {"INST 0 \"\" 00 03 -- 01 01 00 04", "PHRASE 0 0 C-4 7F 0", "PHRASE 1 0 E-4 7F 0", "PHRASE 2 1 G-4 7F 0", "PHRASE 3 2 B-4 7F 0"}));
	r.playSong();
	std::set<int> heard[4];
	for (int i = 0; i < 16 * 3 * 60; i++) {
		r.run(100);
		for (int k = 0; k < 4; k++)
			if (r.engine.voice(0, k).out[CH_GATE] > 0.f)
				heard[k].insert((int) std::lround(r.engine.voice(0, k).out[CH_PITCH] * 12.f));
	}
	for (int k = 0; k < 4; k++)
		CHECK_EQ((int) heard[k].size(), 1);
}

TEST(voices_are_heard_apart_by_the_logic) {
	Rig r(song("03", {"PHRASE 0 0 C-4 7F 0", "PHRASE 1 0 E-4 7F 0", "PHRASE 2 0 G-4 7F 0"}));
	r.in.x = 0;
	r.in.y = 2;
	r.playSong().run(3000);
	CHECK_NEAR(r.engine.resultVolts(RESULT_MIN), 0., 1e-4);
	CHECK_NEAR(r.engine.resultVolts(RESULT_MAX), 7. / 12., 1e-4);
	CHECK_NEAR(r.engine.resultGate(RESULT_MIN), 10., 0.); // AND: both sound
}

TEST(voices_strike_the_cable_again) { // a mono synth on the cable hears each new note, also while another voice holds the last one
	Rig r(song("03", {"PHRASE 0 0 C-4 7F 0", "PHRASE 1 2 E-4 7F 0", "PHRASE 2 4 G-4 7F 0"}));
	r.playSong().run(6 * 6000);
	CHECK_EQ(r.rises[0].size(), (size_t) 3);
	for (size_t i = 1; i < 3 && i < r.rises[0].size(); i++)
		CHECK_EQ(r.rises[0][i] - r.falls[0][i - 1], 48L); // 1 ms
}

TEST(voices_can_be_taken_away_while_they_sound) {
	Rig r(song("04", {"PHRASE 0 0 C-4 7F 0", "PHRASE 1 0 E-4 7F 0", "PHRASE 2 0 G-4 7F 0", "PHRASE 3 0 B-4 7F 0"}));
	r.playSong().run(3000);
	CHECK_EQ((int) sounding(r).size(), 4);
	Song less = r.song;
	less.b[Song::inst(0, INST_VOICES)] = 2;
	r.engine.setSong(&less);
	r.run(10);
	CHECK_EQ((int) sounding(r).size(), 2);
	for (int k = 2; k < kVoices; k++)
		CHECK(!r.engine.voice(0, k).sounds());
	r.engine.setSong(&r.song);
	r.run(10);
	CHECK_EQ((int) sounding(r).size(), 2); // and they don't come back by themselves
	r.run(16 * 6000);
	CHECK_EQ((int) sounding(r).size(), 4);
}

TEST(voices_have_tables_and_envelopes_of_their_own) {
	Rig r(song("02", {"INST 0 \"\" 00 00 05 06 01 00 02", "TABLE 5 0 00 --", "TABLE 5 1 0C --", "TABLE 5 2 00 -- HOP 02", "PHRASE 0 0 C-4 7F 0", "PHRASE 1 1 E-4 7F 0"}));
	r.playSong().run(6000 + 1000);
	CHECK_EQ(sounding(r), (Ints{4, 12})); // the first is in its second row, the second in its first
}

TEST(voices_with_any_song_at_all) {
	for (uint32_t seed = 0; seed < 6; seed++) {
		Rig r({});
		r.song = randomSong(seed);
		Random any(seed);
		for (int i = 0; i < kInstruments; i++)
			r.song.b[Song::inst(i, INST_VOICES)] = (uint8_t) any(kVoices + 1);
		Song other = r.song;
		for (int i = 0; i < kInstruments; i++)
			other.b[Song::inst(i, INST_VOICES)] = (uint8_t) any(kVoices + 1);
		r.engine.setSong(&r.song);
		r.playSong();
		bool ok = true;
		for (int n = 0; n < 200; n++) {
			r.engine.setSong(any(5) ? &r.song : &other);
			if (!any(20))
				r.engine.preview(any(kInstruments), any(kNotes), 100);
			r.run(500);
			for (int i = 0; i < kInstruments; i++) {
				bool has[kTracks][kVoices] = {};
				for (int k = 0; k < kVoices; k++) {
					const Engine::Voice& v = r.engine.voice(i, k);
					ok = ok && (k < r.engine.voicesOf(i) || !v.sounds());
					for (float o : v.out)
						ok = ok && std::isfinite(o) && o >= -10.f && o <= 10.f;
					if (v.owner >= 0)
						ok = ok && v.part < kVoices && !has[v.owner][v.part] && (has[v.owner][v.part] = true); // one voice for each note of its chord
				}
			}
		}
		CHECK(ok);
	}
}

static Ints counted(std::vector<std::string> lines) {
	Rig r(lines);
	uint8_t n[kInstruments];
	r.song.countVoices(n);
	return Ints(n, n + kInstruments);
}
TEST(voices_are_as_many_as_the_tracks_that_play_the_instrument) {
	// by itself, without a setting: as many as tracks name it, however often, in any chain of the song, in a column or with INS
	CHECK_EQ(counted({}), (Ints{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}));
	CHECK_EQ(counted({"SONG 00 00 01 02 -- 03", "SONG 40 04 -- -- 00", "CHAIN 00 00 00 00", "CHAIN 01 00 01 00", "CHAIN 01 01 01 00", "CHAIN 02 00 02 00", "CHAIN 02 02 03 00", "CHAIN 03 00 00 05", "CHAIN 04 00 04 00",
					"PHRASE 00 00 C-4 64 0", "PHRASE 00 05 C-4 64 1", "PHRASE 01 0F E-4 64 0", "PHRASE 02 03 E-4 64 -- INS 0", "PHRASE 03 00 C-4 64 7", "PHRASE 04 00 C-4 64 B", "PHRASE 05 00 C-4 64 2"}),
		(Ints{5, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1})); // phrase 3 comes after the end of its chain, and no chain has phrase 5
	CHECK_EQ(counted({"INST 0 \"\" 00 00 -- 01 01 00 02", "INST 1 \"\" 00 00 -- 01 01 00 08", "SONG 00 00 00 00 00", "CHAIN 00 00 00 00", "PHRASE 00 00 C-4 64 0"})[0], 2);
	Rig r({"SONG 0 00 01 02", "CHAIN 0 0 00 00", "CHAIN 1 0 01 00", "CHAIN 2 0 02 00", "PHRASE 0 0 C-4 7F 4", "PHRASE 1 0 E-4 7F 4", "PHRASE 2 0 G-4 7F 4"});
	r.playSong().run(3000);
	CHECK_EQ(sounding(r, 4), (Ints{0, 4, 7}));
	CHECK_NEAR(r.out(CH_PITCH, 4), 7. / 12., 1e-5); // and the cable has the newest
}
