#include "../../src/zhamba/engine/Document.hpp"
#include "random.hpp"
#include "rig.hpp"
#include <algorithm>

TEST(save_and_load_brings_everything_back) {
	for (uint32_t i = 0; i < 40; i++) {
		const Song s = randomSong(i);
		Song back;
		CHECK(back.load(s.save()));
		CHECK(back == s);
	}
	const Song blank;
	Song back = randomSong(1);
	CHECK(back.load(blank.save()));
	CHECK(back == blank);
	CHECK(blank.save().size() < 5); // an empty song is a few lines
}

TEST(save_is_plain_text) {
	Song s;
	s.b[Song::step(0x1a, 3)] = 49;
	s.b[Song::step(0x1a, 3) + 1] = 0x7f;
	s.b[Song::step(0x1a, 3) + 5] = CMD_RET;
	s.b[Song::step(0x1a, 3) + 6] = 0x04;
	const std::vector<std::string> lines = s.save();
	CHECK_EQ(lines.back(), std::string("PHRASE 1A 03 C#4 7F -- --- 00 RET 04"));
}

TEST(save_and_load_every_instrument) {
	// each with a name of its own, so that none can take another's place
	Song s;
	for (int i = 0; i < kInstruments; i++) {
		s.b[Song::inst(i, INST_NAME)] = (uint8_t) ('A' + i);
		s.b[Song::inst(i, INST_TRANSPOSE)] = (uint8_t) i;
		s.b[Song::cc(i, 4, CC_VALUE)] = (uint8_t) (100 + i);
		s.b[Song::mod(i, 2, 0)] = MOD_AHD;
		s.b[Song::mod(i, 2, 5)] = (uint8_t) (20 + i);
		s.b[Song::step(0, i) + 2] = (uint8_t) i;
	}
	const std::vector<std::string> lines = s.save();
	auto has = [&](const std::string& l) { return std::find(lines.begin(), lines.end(), l) != lines.end(); };
	CHECK(has("INST 9 \"J       \" 09 00 09 01 01 00 00")); // numbers are hexadecimal, here too
	CHECK(has("INST A \"K       \" 0A 00 0A 01 01 00 00"));
	CHECK(has("INST B \"L       \" 0B 00 0B 01 01 00 00"));
	Song back;
	CHECK(back.load(lines));
	CHECK(back == s);
	// what a song doesn't mention is as in an empty one: each instrument has the table with its own number
	CHECK(back.load({"ZHAMBA 1", "INST 7 \"SEVEN\" 00 00 07 01 01"}));
	for (int i = 0; i < kInstruments; i++)
		CHECK_EQ((int) back.b[Song::inst(i, INST_TABLE)], i);
	// and there is no thirteenth
	const Song was = back;
	CHECK(back.load({"ZHAMBA 1", "INST 7 \"SEVEN\" 00 00 07 01 01", "INST C \"NO\" 01 01 01 01 01", "CC C 0 \"NO\" 01 01", "MOD 10 0 01 01 01"}));
	CHECK(back == was);
}

TEST(load_a_song_from_before_vel_had_a_choice) { // VEL holds there, as it did
	Song s;
	CHECK(s.load({"ZHAMBA 1", "INST 1 \"OLD\" 00 03 01 01 02"}));
	CHECK_EQ((int) s.b[Song::inst(1, INST_ARP_SPEED)], 2);
	CHECK_EQ((int) s.b[Song::inst(1, INST_VEL)], 0);
	CHECK(s.load({"ZHAMBA 1", "INST 1 \"NEW\" 00 03 01 01 02 01", "INST 2 \"ODD\" 00 03 01 01 02 77"}));
	CHECK_EQ((int) s.b[Song::inst(1, INST_VEL)], 1);
	CHECK_EQ((int) s.b[Song::inst(2, INST_VEL)], 1);
	Song back;
	CHECK(back.load(s.save()));
	CHECK(back == s);
}

TEST(load_survives_a_damaged_song) {
	Song s = randomSong(3);
	const Song was = s;
	CHECK(!s.load({}));
	CHECK(!s.load({"something else"}));
	CHECK(s == was); // and leaves the song as it is
	CHECK(s.load({"ZHAMBA 9", "PHRASE", "PHRASE ZZ 00", "PHRASE FF 00 C-4", "PHRASE 00 10 C-4", "PHRASE 00 00 H-4 64 0", "PHRASE 00 01 C-4 FF C XYZ 12 RET 04", "TEMPO 99999", "INST 9", "INST 0 NAME", "MOD 0 0 FF FF 80 FF", "WHAT 1 2 3", "", "GROOVE 0 00 00", "CC 0 7 \"A\" 00 00", "CHAIN 00"}));
	CHECK_EQ(s.tempo(), (int) kMaxTempo);
	CHECK_EQ((int) s.b[Song::step(0, 1)], (int) kMiddleC);
	CHECK_EQ((int) s.b[Song::step(0, 1) + 2], (int) kNone);
	CHECK_EQ((int) s.b[Song::step(0, 1) + 3], 0); // a command from a later version is left out
	CHECK_EQ((int) s.b[Song::step(0, 1) + 5], (int) CMD_RET); // and its neighbours stay
	CHECK(s.b[Song::groove(0, 0)] != 0); // a groove that would never let time pass
	// random bytes in the lines of a real song
	Random r(5);
	for (int i = 0; i < 300; i++) {
		std::vector<std::string> lines = randomSong((uint32_t) i % 5).save();
		for (int k = 0; k < 40; k++) {
			std::string& l = lines[1 + r((int) lines.size() - 1)];
			if (!l.empty())
				l[r((int) l.size())] = (char) (r(4) ? 32 + r(95) : r(256));
		}
		Song t;
		CHECK(t.load(lines));
		Song clean = t;
		clean.sanitize();
		CHECK(clean == t);
	}
}

TEST(any_song_plays_without_trouble) {
	// whatever is in it: numbers stay numbers, in their range, and time goes on
	for (uint32_t i = 0; i < 60; i++) {
		Rig r({}, 4000.f);
		r.song = randomSong(i);
		r.engine.setSong(&r.song);
		Random dice(i);
		if (i % 3 == 0)
			r.phrase((int) i % 12, (int) i % 8);
		else
			r.playSong((int) i % 4);
		r.engine.setArmed((int) i % 9 - 1, (int) i % kInstruments);
		bool fine = true;
		for (int k = 0; k < 400; k++) {
			for (float& v : r.in.in)
				v = dice(50) ? dice(200) * .1f - 5.f : (dice(2) ? NAN : INFINITY);
			r.in.clockPatched = i % 4 == 1;
			r.in.clock = (float) (dice(3) * 5);
			r.in.run = dice(40) ? 0.f : 10.f;
			r.in.reset = dice(40) ? 0.f : 10.f;
			for (int n = 0; n < 50; n++) {
				r.engine.process(r.in);
				for (int v = 0; v < kInstruments; v++)
					for (int c = 0; c < kChannels; c++) {
						const float o = r.engine.out(v, c);
						fine = fine && o >= -10.f && o <= 10.f;
					}
			}
		}
		CHECK(fine);
	}
}

TEST(undo_is_one_step_for_one_edit) {
	Document d;
	std::vector<Edit> history;
	d.onEdit = [&](const Edit& e, bool) { history.push_back(e); };
	const Song blank = d.song();
	d.set(100, 1);
	d.set(100, 2);
	d.set(200, 3);
	d.finish();
	CHECK_EQ(history.size(), 1u);
	CHECK_EQ(history[0].size(), 2u); // a byte that changed twice is one change
	d.finish();
	d.set(100, 5);
	d.set(100, 2);
	d.finish(); // back to what it was: nothing to undo
	CHECK_EQ(history.size(), 1u);
	const Song edited = d.song();
	d.apply(history[0], false);
	CHECK(d.song() == blank);
	d.apply(history[0], true);
	CHECK(d.song() == edited);
	d.replace(randomSong(4)); // a whole song, too
	d.finish();
	CHECK_EQ(history.size(), 2u);
	d.apply(history[1], false);
	CHECK(d.song() == edited);
	d.set(300, 9);
	d.set(301, 9);
	d.takeBack(1);
	CHECK_EQ((int) d.get(301), (int) edited.b[301]);
	CHECK_EQ((int) d.get(300), 9);
	d.apply(history[0], false); // undo in the middle of an edit
	CHECK_EQ(history.size(), 2u);
	CHECK(!d.isOpen());
	CHECK(d.song() == blank);
}

TEST(undo_all_the_way_and_back) {
	Document d;
	std::vector<Edit> history;
	d.onEdit = [&](const Edit& e, bool) { history.push_back(e); };
	Random r(9);
	std::vector<Song> states(1, d.song());
	for (int i = 0; i < 300; i++) {
		for (int k = r(20); k >= 0; k--)
			d.set(r(Song::SIZE), (uint8_t) r(256));
		d.finish();
		if (history.size() == states.size())
			states.push_back(d.song());
	}
	bool same = true;
	for (size_t i = history.size(); i-- > 0;) {
		d.apply(history[i], false);
		same = same && d.song() == states[i];
	}
	for (size_t i = 0; i < history.size(); i++) {
		d.apply(history[i], true);
		same = same && d.song() == states[i + 1];
	}
	CHECK(same);
}

TEST(a_recorded_note_off_leaves_other_notes_alone) {
	Document d;
	d.write({0, 2, 60, 100, 1});
	d.write({0, 2, kOff, kNone, kNone});
	d.write({0, 3, kOff, kNone, kNone});
	CHECK_EQ((int) d.get(Song::step(0, 2)), 60);
	CHECK_EQ((int) d.get(Song::step(0, 3)), (int) kOff);
}
