// Live mode and cues: tracks that go to a row of the song when it is their time.
#include "rig.hpp"
#include "random.hpp"
#include <algorithm>

static const long PHRASE = 96000, STEP = 6000;
enum { NONE = Engine::CUE_NONE, STOP = Engine::CUE_STOP };
typedef std::vector<int> Ints;

// Track 0 has chains of one phrase and plays instrument 0, track 1 has chains of two on instrument 1, and track 2 has one only in
// row 2. Every chain starts with a note that tells which it is: row r plays r semitones above C-4, and with an octave more in its second phrase.
static std::vector<std::string> song(std::vector<std::string> more = {}) {
	std::vector<std::string> s = {"SONG 0 00 10 --", "SONG 2 02 12 22", "SONG 4 04 14 --",
		"CHAIN 00 0 00 00", "CHAIN 02 0 02 00", "CHAIN 04 0 04 00", "CHAIN 10 0 10 00", "CHAIN 10 1 10 0C", "CHAIN 12 0 12 00", "CHAIN 12 1 12 0C", "CHAIN 14 0 14 00", "CHAIN 14 1 14 0C", "CHAIN 22 0 22 00",
		"PHRASE 00 0 C-4 64 0", "PHRASE 02 0 D-4 64 0", "PHRASE 04 0 E-4 64 0", "PHRASE 10 0 C-4 64 1", "PHRASE 12 0 D-4 64 1", "PHRASE 14 0 E-4 64 1", "PHRASE 22 0 D-4 64 2"};
	s.insert(s.end(), more.begin(), more.end());
	return s;
}
static Ints places(const Rig& r) { // where each track is in the song, or -1
	Ints p;
	for (int n = 0; n < 3; n++)
		p.push_back(r.engine.isPlaying() && r.engine.track(n).on ? r.engine.track(n).song : -1);
	return p;
}

TEST(cue_a_row_starts_when_the_longest_chain_has_ended) {
	Rig r(song());
	r.playSong().run(1000);
	r.engine.cue(255, 2);
	CHECK_EQ(r.engine.cued(0), 2);
	CHECK_EQ(r.engine.cued(1), 2);
	CHECK_EQ(r.engine.cued(2), 2);
	CHECK_EQ(r.engine.cued(3), (int) NONE); // it has nothing there, and it is silent already
	r.run(4 * PHRASE - 1000);
	CHECK_EQ(r.notes(0), (Ints{0, 0, 2, 2})); // its chain is over sooner, and it goes round until the others are ready
	CHECK_EQ(r.notes(1), (Ints{0, 12, 2, 14}));
	CHECK_EQ(r.at(0), (Times{0, PHRASE, 2 * PHRASE, 3 * PHRASE}));
	CHECK_EQ(r.at(1), (Times{0, PHRASE, 2 * PHRASE, 3 * PHRASE}));
	CHECK_EQ(r.at(2), (Times{2 * PHRASE, 3 * PHRASE})); // all at the same moment
	CHECK_EQ(r.engine.cued(1), (int) NONE);
	r.engine.rewind(); // the song was started there now
	r.run(10);
	CHECK_EQ(places(r), (Ints{2, 2, 2}));
}

TEST(cue_twice_goes_at_the_end_of_the_phrase) {
	Rig r(song());
	r.playSong().run(1000);
	r.engine.cue(255, 2);
	r.engine.cue(255, 2);
	r.run(PHRASE);
	CHECK_EQ(places(r), (Ints{2, 2, 2}));
	CHECK_EQ(r.at(2), (Times{PHRASE}));
	CHECK_EQ(r.notes(1), (Ints{0, 2}));
}

TEST(cue_an_empty_cell_stops_the_track) {
	Rig r(song());
	r.playSong(2).run(1000);
	r.engine.cue(255, 4); // track 2 has nothing in row 4
	r.run(2 * PHRASE);
	CHECK_EQ(places(r), (Ints{4, 4, -1}));
	CHECK_NEAR(r.out(CH_GATE, 2), 0., 0.);
	CHECK_NEAR(r.out(CH_GATE, 1), 10., 0.);
	r.engine.cue(255, 7); // nobody has: that is the end
	r.run(2 * PHRASE);
	CHECK_EQ(places(r), (Ints{-1, -1, -1}));
	CHECK(!r.engine.isPlaying());
	for (int i = 0; i < 3; i++)
		CHECK_NEAR(r.out(CH_GATE, i), 0., 0.);
}

TEST(cue_from_a_chain_or_a_phrase_that_loops) {
	Rig r(song());
	r.phrase(4, 1).run(STEP * 3);
	r.engine.cue(255, 2);
	r.run(PHRASE);
	CHECK(r.engine.playMode() == PLAY_SONG);
	CHECK_EQ(places(r), (Ints{2, 2, 2}));
	CHECK_EQ(r.at(2), (Times{PHRASE}));
}

TEST(live_tracks_play_for_themselves) {
	Rig r(song());
	r.engine.setLive(true);
	r.engine.cue(1, 9); // an empty cell
	CHECK(!r.engine.isPlaying());
	r.engine.cue(1 << 1, 2); // nothing plays: it starts, and alone
	r.run(1000);
	CHECK_EQ(places(r), (Ints{-1, 2, -1}));
	r.engine.cue(1, 0); // silent ones wait for the chain that plays
	r.run(2 * PHRASE - 1000);
	CHECK_EQ(places(r), (Ints{-1, 2, -1}));
	r.run(1);
	CHECK_EQ(places(r), (Ints{0, 2, -1}));
	r.engine.cue(1, 4); // and one that plays for its own, which is shorter
	r.run(PHRASE);
	CHECK_EQ(places(r), (Ints{4, 2, -1}));
	r.engine.cue(1, STOP);
	r.run(PHRASE - 2);
	CHECK_EQ(places(r), (Ints{4, 2, -1}));
	r.run(2);
	CHECK_EQ(places(r), (Ints{-1, 2, -1}));
	CHECK_NEAR(r.out(CH_GATE, 0), 0., 0.);
	r.engine.cue(1 << 1, STOP); // the last one
	r.run(2 * PHRASE);
	CHECK(!r.engine.isPlaying());
	r.engine.cue(1, 2); // and from the beginning
	r.run(1);
	CHECK_EQ(places(r), (Ints{2, -1, -1}));
}

TEST(live_goes_on_down_the_song_and_round_its_block) {
	Rig r(song({"SONG 5 00"}));
	r.engine.setLive(true);
	r.engine.cue(1, 4);
	r.run(4 * PHRASE);
	CHECK_EQ(r.notes(0), (Ints{4, 0, 4, 0}));
}

TEST(live_a_cue_can_be_changed) {
	Rig r(song());
	r.engine.setLive(true);
	r.engine.cue(1 << 1, 0);
	r.run(1000);
	r.engine.cue(1 << 1, 2);
	r.engine.cue(1 << 1, 4); // another one: not a second press
	r.run(PHRASE);
	CHECK_EQ(places(r), (Ints{-1, 0, -1}));
	CHECK_EQ(r.engine.cued(1), 4);
	r.engine.cue(1, 2);
	r.engine.cue(1, STOP); // it hasn't begun
	CHECK_EQ(r.engine.cued(0), (int) NONE);
	r.engine.cue(1, 2);
	r.engine.stop();
	CHECK_EQ(r.engine.cued(0), (int) NONE);
	CHECK_EQ(r.engine.cued(1), (int) NONE);
}

TEST(live_quantize_counts_steps) {
	Rig r(song({"PROJECT 00 00 00 00 00 00 00 00 00 00 01 FF 01 00 00 04"}));
	CHECK_EQ((int) r.song.b[Song::proj(PROJ_QUANTIZE)], 4);
	r.engine.setLive(true);
	r.engine.cue(1 << 1, 0);
	r.run(STEP * 5);
	r.engine.cue(1 << 1, 2); // in the middle of a phrase
	r.engine.cue(1, 2);      // and one that is silent
	r.run(STEP * 3);
	CHECK_EQ(places(r), (Ints{-1, 0, -1}));
	r.run(1);
	CHECK_EQ(places(r), (Ints{2, 2, -1}));
	CHECK_EQ(r.at(0), (Times{8 * STEP}));
	CHECK_EQ(r.at(1), (Times{0, 8 * STEP}));
	r.run(PHRASE - 1);
	r.engine.setLive(false); // it is about live mode only
	r.engine.cue(255, 4);
	r.run(4 * STEP + 1);
	CHECK_EQ(places(r), (Ints{2, 2, -1}));
	r.run(2 * PHRASE);
	CHECK_EQ(places(r), (Ints{4, 4, -1}));
}

TEST(live_at_once) {
	Rig r(song());
	r.engine.setLive(true);
	r.engine.cue(255, 0, true);
	r.run(1);
	CHECK_EQ(places(r), (Ints{0, 0, -1}));
	r.run(3 * STEP);
	r.engine.cue(6, 2, true);
	r.run(1000);
	CHECK_EQ(places(r), (Ints{0, 2, 2}));
	CHECK_EQ(r.notes(1), (Ints{0, 2}));
	r.engine.cue(6, STOP, true);
	r.run(1);
	CHECK_EQ(places(r), (Ints{0, -1, -1}));
}

TEST(live_reset_starts_every_chain_again) {
	Rig r(song());
	r.engine.setLive(true);
	r.engine.cue(1 << 1, 2);
	r.run(1000);
	r.engine.cue(1, 4);
	r.run(2 * PHRASE + STEP * 2);
	CHECK_EQ(places(r), (Ints{4, 2, -1}));
	r.engine.cue(1 << 2, 2); // what is cued comes in with it
	r.engine.rewind();
	const long at = r.now;
	r.run(1000);
	CHECK_EQ(places(r), (Ints{4, 2, 2}));
	CHECK_EQ(r.at(2), (Times{at}));
	CHECK_EQ(r.at(1).back(), at);
	r.engine.cue(7, STOP);
	r.engine.rewind();
	r.run(1000);
	CHECK(!r.engine.isPlaying());
}

TEST(live_pause_and_go_on) {
	Rig r(song());
	r.engine.setLive(true);
	r.engine.cue(1 << 1, 2);
	r.run(PHRASE + STEP * 2);
	r.engine.stop();
	r.run(5000);
	r.engine.run();
	r.run(1000);
	CHECK_EQ(places(r), (Ints{-1, 2, -1}));
	CHECK_EQ(r.engine.track(1).chainRow, 1);
}

TEST(cue_waits_for_others_when_its_leader_stops) {
	Rig r(song({"PHRASE 10 4 --- -- -- HOP FF"}));
	r.playSong().run(1000); // track 1 has the longest chain, and ends after four steps
	r.engine.cue(255, 2);
	r.run(PHRASE + 1000);
	CHECK_EQ(places(r), (Ints{2, 2, 2}));
	CHECK_EQ(r.at(2), (Times{PHRASE}));
	Rig all(song({"PHRASE 10 4 --- -- -- HOP FF", "PHRASE 00 4 --- -- -- HOP FF"}));
	all.playSong().run(1000);
	all.engine.cue(255, 2);
	all.run(5 * STEP);
	CHECK_EQ(places(all), (Ints{2, 2, 2})); // nobody is left to wait for
}

TEST(cue_by_hops_grooves_and_late_steps) {
	// the longest chain ends with a hop, in a groove that skips rows, and its last step is late
	Rig r(song({"PHRASE 10 5 G-4 64 1 DEL 08", "PHRASE 10 6 --- -- -- HOP 03", "GROOVE 01 06 00", "PHRASE 00 1 --- -- -- GRV 01"}));
	r.playSong().run(1000);
	r.engine.cue(255, 2);
	r.run(20 * STEP);
	CHECK_EQ(places(r), (Ints{2, 2, 2}));
	CHECK_EQ(r.at(2).size(), 1u);
	CHECK_EQ(r.at(1).back(), r.at(2)[0]);
	const Times first = r.at(0); // its groove makes it twice as fast, so it has gone round since
	CHECK(std::count(first.begin(), first.end(), r.at(2)[0]) == 1);
}

TEST(cue_changes_nothing_until_it_goes) { // with any song at all: the same notes, and then the row as if it had been started there
	long compared = 0;
	for (uint32_t seed = 0; seed < 10; seed++) {
		Rig a({}, 12000.f), b({}, 12000.f);
		a.song = randomSong(seed);
		for (int i = 0; i < kPhrases * kSteps; i++) // chance and hops draw from the same lot, and a leader draws first
			for (int j = 3; j < 9; j += 2) {
				uint8_t* c = a.song.b + Song::PHRASE + i * 9 + j;
				if (c[0] == CMD_RND || c[0] == CMD_CHA || c[0] == CMD_JMP || c[0] == CMD_HLD || c[0] == CMD_REV || c[0] == CMD_INP || c[0] == CMD_NTE || c[0] == CMD_IFH)
					c[0] = c[1] = 0;
			}
		b.song = a.song;
		a.engine.setSong(&a.song);
		b.engine.setSong(&b.song);
		a.playSong().run(1000);
		b.playSong().run(1000);
		a.engine.cue(255, 200); // an empty row
		bool same = true;
		long n = 0;
		for (; n < 4000 && a.engine.isPlaying(); n++) {
			a.run(100);
			b.run(100);
			bool went = false;
			for (int t = 0; t < kTracks; t++)
				went = went || (b.engine.track(t).on && !a.engine.track(t).on);
			if (went)
				break;
			compared++;
			for (int i = 0; i < kInstruments; i++)
				for (int c = 0; c < kChannels; c++)
					same = same && a.engine.out(i, c) == b.engine.out(i, c);
		}
		CHECK(same);
	}
	CHECK(compared > 1000);
}

TEST(live_with_any_song_and_any_keys) {
	for (uint32_t seed = 0; seed < 12; seed++) {
		Rig r({}, 8000.f);
		r.song = randomSong(seed);
		Random any(seed + 77);
		r.song.b[Song::proj(PROJ_QUANTIZE)] = (uint8_t) (any(2) ? any(20) : 0);
		r.engine.setSong(&r.song);
		bool ok = true;
		for (int n = 0; n < 400; n++) {
			switch (any(9)) {
				case 0: r.engine.setLive(any(4)); break;
				case 1: r.engine.cue(255, any(6) - 1); break;
				case 2: r.engine.cue(any(256), any(6) - 1, true); break;
				case 3: r.engine.rewind(); break;
				case 4: any(6) ? (void) 0 : r.engine.stop(); break;
				default: r.engine.cue(1 << any(kTracks), any(6) - 1);
			}
			r.run(any(3000));
			for (int t = 0; t < kTracks; t++) {
				const Engine::Track& q = r.engine.track(t);
				ok = ok && q.song >= 0 && q.song < kSongRows && q.row >= 0 && q.row < kSteps && q.chainRow >= 0 && q.chainRow < kSteps;
				ok = ok && (!q.on || !r.engine.isPlaying() || q.chain < kChains);
			}
		}
		CHECK(ok);
	}
}
