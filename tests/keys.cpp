#include "../src/engine/Editor.hpp"
#include "random.hpp"
#include "test.hpp"
#include <algorithm>

using namespace zhamba;

// An editor with keys to press: L D U R, S(hift) O(ption) E(dit) P(lay).
struct Desk {
	Document doc;
	Editor ed;
	std::vector<Edit> history;
	std::vector<Message> sent;
	double now = 1.;

	explicit Desk(ScreenId screen = SCREEN_PHRASE) : ed(doc) {
		doc.onEdit = [this](const Edit& e) { history.push_back(e); };
		ed.send = [this](const Message& m) { sent.push_back(m); };
		ed.go(screen);
	}
	static Key key(char c) { return (Key) (std::string("LDURSOEP").find(c)); }
	Desk& down(char c) {
		ed.keyDown(key(c), now);
		return *this;
	}
	Desk& up(char c) {
		ed.keyUp(key(c));
		return *this;
	}
	Desk& tap(const std::string& keys) {
		for (char c : keys) {
			down(c).up(c);
			now += .4;
		}
		return *this;
	}
	Desk& hold(char c, const std::string& keys) {
		down(c).tap(keys).up(c);
		now += .4;
		return *this;
	}
	Desk& at(int row, int col) {
		ed.cursor().row = row;
		ed.cursor().col = col;
		return *this;
	}
	void undo() {
		if (history.empty())
			return;
		doc.apply(history.back(), false);
		history.pop_back();
		ed.songReplaced();
	}
	int get(int off) const { return doc.get(off); }
	std::vector<int> step(int phrase, int row, int n = 3) const {
		std::vector<int> v;
		for (int i = 0; i < n; i++)
			v.push_back(get(Song::step(phrase, row) + i));
		return v;
	}
	int count(Message::Type t) const {
		int n = 0;
		for (const Message& m : sent)
			n += m.type == t;
		return n;
	}
};

TEST(editor_notes) {
	Desk d;
	d.tap("E");
	CHECK_EQ(d.step(0, 0), (Ints{48, 100, 0}));
	d.hold('E', "RR");
	CHECK_EQ(d.get(Song::step(0, 0)), 50);
	d.hold('E', "U");
	CHECK_EQ(d.get(Song::step(0, 0)), 62);
	CHECK_EQ(d.history.size(), 3u); // a key held is one edit
	d.undo();
	CHECK_EQ(d.get(Song::step(0, 0)), 50);
	d.undo();
	CHECK_EQ(d.get(Song::step(0, 0)), 48);
	d.tap("DE"); // the next takes the last one's note
	CHECK_EQ(d.get(Song::step(0, 1)), 48);
	d.hold('E', "O");
	CHECK_EQ(d.step(0, 1), (Ints{kNone, kNone, kNone}));
	d.hold('E', "O"); // on an empty step: a note off
	CHECK_EQ(d.step(0, 1), (Ints{kOff, kNone, kNone}));
	d.hold('O', "E"); // the other way round deletes it as well
	CHECK_EQ(d.step(0, 1), (Ints{kNone, kNone, kNone}));
}

TEST(editor_notes_keep_to_the_scale) {
	Desk d;
	d.doc.set(Song::proj(PROJ_SCALE), 1); // C major
	d.tap("E").hold('E', "RRR");
	CHECK_EQ(d.get(Song::step(0, 0)), 53);
	d.hold('E', "LLLL");
	CHECK_EQ(d.get(Song::step(0, 0)), 47);
}

TEST(editor_a_step_sounds_while_edit_is_down) {
	Desk d;
	d.at(2, 0).down('E');
	CHECK_EQ(d.count(Message::PREVIEW_STEP), 1);
	CHECK_EQ(d.count(Message::PREVIEW_OFF), 0);
	CHECK_EQ((int) d.sent.back().b, 2); // the row
	d.up('E');
	CHECK_EQ(d.count(Message::PREVIEW_OFF), 1);
	for (int col = 1; col < 9; col++) { // whatever is changed in the step is heard
		d.sent.clear();
		d.at(2, col).hold('E', col == 3 || col == 5 || col == 7 ? "R" : "U");
		CHECK_EQ(d.count(Message::PREVIEW_STEP), 2);
		CHECK_EQ(d.count(Message::PREVIEW_OFF), 2);
	}
	d.sent.clear();
	d.doc.set(Song::step(0, 2) + 1, 127);
	d.at(2, 1).hold('E', "U"); // it can't go higher: that is no change
	CHECK_EQ(d.count(Message::PREVIEW_STEP), 1);
	d.sent.clear();
	d.ed.setPlaying(true, PLAY_PHRASE); // but not into a phrase that plays
	d.at(2, 0).tap("E");
	CHECK_EQ(d.count(Message::PREVIEW_STEP), 0);
	d.ed.setPlaying(false, PLAY_PHRASE);
	d.doc.set(Song::proj(PROJ_PREVIEW), 0);
	d.tap("E");
	CHECK_EQ(d.count(Message::PREVIEW_STEP), 0);
}

TEST(editor_copy_and_paste) {
	Desk d;
	d.tap("E").hold('S', "O");
	CHECK(d.ed.hasSelection());
	d.tap("DRR");
	const Editor::Box b = d.ed.selection();
	CHECK_EQ((Ints{b.r0, b.c0, b.r1, b.c1}), (Ints{0, 0, 1, 2}));
	d.tap("O");
	CHECK(!d.ed.hasSelection());
	d.tap("DDD").hold('S', "E"); // the cursor is on another column: it finds the one that fits
	CHECK_EQ(d.step(0, 4), (Ints{48, 100, 0}));
	CHECK_EQ(d.step(0, 5), (Ints{kNone, kNone, kNone}));
	d.at(0, 0).hold('S', "O").tap("DRR").hold('E', "O"); // cut
	CHECK_EQ(d.step(0, 0), (Ints{kNone, kNone, kNone}));
	d.at(8, 0).hold('S', "E");
	CHECK_EQ(d.step(0, 8), (Ints{48, 100, 0}));
	// wider with every Option: the cell, the row, everything
	d.at(3, 1).down('S').tap("OO");
	CHECK_EQ(d.ed.selection().c1, 8);
	CHECK_EQ(d.ed.selection().r1, 3);
	d.tap("O").up('S');
	CHECK_EQ(d.ed.selection().r0, 0);
	CHECK_EQ(d.ed.selection().r1, 15);
}

TEST(editor_moves_a_selection) {
	Desk d;
	d.tap("E").hold('S', "O").tap("RR").hold('E', "DD");
	CHECK_EQ(d.step(0, 0), (Ints{kNone, kNone, kNone}));
	CHECK_EQ(d.step(0, 2), (Ints{48, 100, 0}));
	CHECK_EQ(d.ed.cursor().row, 2);
	d.hold('E', "R");
	CHECK_EQ(d.step(0, 2), (Ints{49, 101, 1}));
	d.hold('E', "UUUUU"); // stops at the top
	CHECK_EQ(d.step(0, 0), (Ints{49, 101, 1}));
}

TEST(editor_interpolates) {
	Desk d;
	d.doc.set(Song::step(0, 0) + 1, 0);
	d.doc.set(Song::step(0, 4) + 1, 100);
	d.at(0, 1).hold('S', "O").tap("DDDD").hold('S', "E");
	Ints v;
	for (int r = 0; r < 5; r++)
		v.push_back(d.get(Song::step(0, r) + 1));
	CHECK_EQ(v, (Ints{0, 25, 50, 75, 100}));
}

TEST(editor_commands) {
	Desk d;
	d.at(0, 3).down('E').tap("U");
	CHECK(d.ed.picking);
	d.tap("R").up('E'); // from ARP to the column beside it
	CHECK(!d.ed.picking);
	CHECK_EQ(d.get(Song::step(0, 0) + 3), (int) CMD_CHA);
	d.now += 1;
	d.tap("R").hold('E', "UUR");
	CHECK_EQ(d.get(Song::step(0, 0) + 4), 0x21);
	d.at(0, 3).hold('E', "O");
	CHECK_EQ(d.get(Song::step(0, 0) + 3), 0);
	CHECK_EQ(d.get(Song::step(0, 0) + 4), 0);
	// every command is in the list once
	Ints seen(kCommands, 0);
	for (int x = 0; x < Editor::pickColumns(); x++)
		for (const char* const* n = Editor::pickColumn(x) + 1; *n; n++)
			seen[commandByName(*n)]++;
	CHECK_EQ(seen[0], 0);
	seen[0] = 1;
	CHECK_EQ(seen, Ints(kCommands, 1));
}

TEST(editor_commands_that_read_a_track_an_input_or_a_result) {
	Desk d;
	const int off = Song::step(0, 0) + 3;
	d.at(0, 3).tap("E").down('E').tap("U");
	for (int x = 0; x < Editor::pickColumns(); x++)
		for (int y = 1; Editor::pickColumn(x)[y]; y++)
			if (commandByName(Editor::pickColumn(x)[y]) == CMD_NTE) {
				d.ed.pickX = x;
				d.ed.pickY = y;
			}
	d.up('E');
	CHECK_EQ(d.get(off), (int) CMD_NTE);
	CHECK_EQ(d.get(off + 1), 0xa0); // input A, until another is chosen
	CHECK_EQ(d.ed.info(), std::string("Note from input A, V/OCT"));
	d.now += 1;
	std::vector<std::string> up;
	d.ed.sourceX = 4;
	d.ed.sourceY = SOURCE_A + 3;
	d.tap("R").hold('E', "UUUUU");
	for (int n = 0; n < 16; n++) {
		up.push_back(d.ed.info());
		d.hold('E', "D");
	}
	CHECK_EQ(up[0], std::string("Note from track 4, held by input D"));
	CHECK_EQ(up[1], std::string("Note from track 4 minus input D"));
	CHECK_EQ(up[2], std::string("Note from input D, V/OCT"));
	CHECK_EQ(up[6], std::string("Note from the higher of track 4 and input D"));
	CHECK_EQ(up[7], std::string("Note from the lower of track 4 and input D"));
	CHECK_EQ(up[8], std::string("Note from track 7"));
	CHECK_EQ(up[15], std::string("Note from track 0"));
	d.hold('E', "UUURR");
	CHECK_EQ(d.get(off + 1), 0x32);
	CHECK_EQ(d.ed.info(), std::string("Note from track 3, over 2 octaves"));
	// another command that reads keeps the source, and one that doesn't isn't given one
	d.now += 1;
	d.tap("L").hold('E', "R");
	const int next = d.get(off);
	CHECK(commandReadsSource(next) || d.get(off + 1) == 0x32);
	d.doc.set(off, CMD_IFH);
	auto says = [&](int value) {
		d.doc.set(off + 1, value);
		return d.ed.info();
	};
	d.tap("R");
	CHECK_EQ(says(0x20), std::string("Play if track 2 plays"));
	CHECK_EQ(says(0x21), std::string("Play if track 2 is silent"));
	CHECK_EQ(says(0xa0), std::string("Play if input A is high"));
	CHECK_EQ(says(0xa1), std::string("Play if input A is low"));
	CHECK_EQ(says(0x80), std::string("Play if track 4 plays and input D is high"));
	CHECK_EQ(says(0xe1), std::string("Play unless only one of track 4 and input D is high"));
	d.ed.sourceY = 5;
	CHECK_EQ(says(0x80), std::string("Play if track 4 and track 5 both play"));
	CHECK_EQ(says(0x90), std::string("Play if track 4 or track 5 plays"));
	CHECK_EQ(says(0xf0), std::string("Play if track 4 is higher than track 5"));
}

TEST(editor_walks_the_screens) {
	Desk d(SCREEN_SONG);
	d.tap("E").hold('S', "R");
	CHECK_EQ((int) d.ed.screen, (int) SCREEN_CHAIN);
	d.tap("E").tap("D").down('E').up('E');
	d.now += .1;
	d.down('E').up('E'); // twice: one that isn't used
	d.now += 1;
	CHECK_EQ(d.get(Song::chain(0, 0)), 0);
	CHECK_EQ(d.get(Song::chain(0, 1)), 1);
	d.hold('S', "R");
	CHECK_EQ((int) d.ed.screen, (int) SCREEN_PHRASE);
	CHECK_EQ(d.ed.phrase, 1);
	d.hold('S', "U");
	CHECK_EQ((int) d.ed.screen, (int) SCREEN_GROOVE);
	d.hold('E', "U"); // swing
	CHECK_EQ(d.get(Song::groove(0, 0)), 7);
	CHECK_EQ(d.get(Song::groove(0, 1)), 5);
	d.hold('S', "DR");
	CHECK_EQ((int) d.ed.screen, (int) SCREEN_INST);
	d.hold('S', "U");
	CHECK_EQ((int) d.ed.screen, (int) SCREEN_MODS);
	d.hold('E', "R");
	CHECK_EQ(d.get(Song::mod(0, 0, 0)), (int) MOD_AHD);
	CHECK_EQ(d.get(Song::mod(0, 0, 5)), 12); // a decay to begin with
	d.tap("D").hold('E', "RR");
	CHECK_EQ(d.get(Song::mod(0, 0, 3)), 2);
	d.hold('S', "DR");
	CHECK_EQ((int) d.ed.screen, (int) SCREEN_TABLE);
	d.hold('S', "R"); // nothing further that way
	CHECK_EQ((int) d.ed.screen, (int) SCREEN_TABLE);
}

TEST(editor_keeps_tracks_and_instruments_apart) {
	Desk d;
	d.ed.clickInstrument(3);
	d.ed.go(SCREEN_SONG);
	d.at(0, 0).tap("RRRRRRRRR");
	CHECK_EQ(d.ed.track, 7);
	CHECK_EQ(d.ed.inst, 3); // another track, the same instrument
	CHECK_EQ(d.ed.place(), std::string("")); // SONG has the track's number at its head
	d.doc.set(Song::row(0, 5), 4);
	d.doc.set(Song::chain(4, 0), 8);
	d.doc.set(Song::step(8, 2), 48);
	d.doc.set(Song::step(8, 2) + 2, 6);
	d.doc.finish();
	d.tap("LL");
	d.hold('S', "R");
	CHECK_EQ(d.ed.place(), std::string("TRACK 5")); // counted from 0
	CHECK_EQ(d.ed.inst, 3);
	d.hold('S', "R");
	d.at(0, 0).tap("D");
	CHECK_EQ(d.ed.inst, 3); // no step has named one yet
	d.tap("D");
	CHECK_EQ(d.ed.inst, 6);
	d.tap("DD");
	CHECK_EQ(d.ed.inst, 6); // it holds for the steps below
	d.hold('O', "LL");
	CHECK_EQ(d.ed.track, 3);
	d.hold('E', "P");
	CHECK_EQ((int) d.sent.back().type, (int) Message::ARM); // what is recorded gets the chosen instrument
	CHECK_EQ((int) d.sent.back().a, 3);
	CHECK_EQ((int) d.sent.back().b, 6);
}
TEST(editor_a_groove_always_has_time_in_it) {
	Desk d(SCREEN_GROOVE);
	d.tap("D").hold('E', "O").tap("U").hold('E', "LLLLLLLL"); // one row, down to nothing
	CHECK_EQ(d.get(Song::groove(0, 0)), 1);
	CHECK_EQ(d.get(Song::groove(0, 1)), (int) kNone);
	d.hold('E', "O");
	CHECK_EQ(d.get(Song::groove(0, 0)), 6);
	d.hold('S', "O").hold('E', "D"); // moved away
	CHECK_EQ(d.get(Song::groove(0, 0)), 6);
	CHECK_EQ(d.get(Song::groove(0, 1)), 6);
}

TEST(editor_clones) {
	Desk d;
	d.tap("E").hold('S', "L").tap("E");
	d.down('S').tap("OE").up('S');
	CHECK(!d.ed.hasSelection());
	const int n = d.get(Song::chain(0, 0));
	CHECK(n != 0);
	CHECK_EQ(d.step(n, 0), d.step(0, 0));
}

TEST(editor_reaches_every_instrument) {
	Desk d(SCREEN_INST);
	d.hold('O', "RRRRRRRRRRRRRR"); // more often than there are instruments
	CHECK_EQ(d.ed.inst, 11);
	d.hold('O', "L");
	CHECK_EQ(d.ed.inst, 10);
	d.ed.clickInstrument(11);
	CHECK_EQ(d.ed.inst, 11);
	d.doc.set(Song::inst(11, INST_NAME), 'X');
	// the instrument of a step
	const int step = Song::step(0, 0);
	d.doc.set(step, 48);
	d.doc.set(step + 2, 0);
	d.doc.set(step + 3, CMD_INS);
	d.doc.set(step + 5, CMD_TBL);
	d.doc.finish();
	d.ed.go(SCREEN_PHRASE);
	d.at(0, 2).hold('E', "RRRRRRRRRRRRRR");
	CHECK_EQ(d.get(step + 2), 11);
	CHECK_EQ(d.ed.info(), std::string("Instrument B X"));
	d.at(0, 4).hold('E', "RRRRRRRRRRRRRR"); // and INS
	CHECK_EQ(d.get(step + 4), 11);
	CHECK_EQ(d.ed.info(), std::string("Instrument B X"));
	// a new table is one that no instrument starts out with
	d.at(0, 6).down('E').up('E');
	d.now += .1;
	d.down('E').up('E');
	CHECK_EQ(d.get(step + 6), 12);
}

TEST(editor_project) {
	Desk d(SCREEN_PROJECT);
	d.hold('E', "UR");
	CHECK_EQ((int) d.doc.song().tempo(), 131);
	d.hold('E', "O");
	CHECK_EQ((int) d.doc.song().tempo(), 120);
	d.doc.replace(randomSong(1));
	d.doc.finish();
	const Song was = d.doc.song();
	for (int i = 0; i < 20; i++)
		d.tap("D");
	d.tap("E"); // once asks, and going elsewhere forgets it
	CHECK(d.doc.song() == was);
	d.tap("UDE");
	CHECK(d.doc.song() == was);
	d.tap("E");
	Song blank;
	blank.b[Song::proj(PROJ_THEME)] = was.b[Song::proj(PROJ_THEME)];
	CHECK(d.doc.song() == blank);
	d.undo();
	CHECK(d.doc.song() == was);
}

TEST(editor_mute_and_solo) {
	Desk d;
	d.down('O').down('S');
	CHECK_EQ(d.ed.muted, 1);
	d.up('S'); // Option last: only while it was held
	CHECK_EQ(d.ed.muted, 0);
	d.up('O').down('O').down('S').up('O').up('S'); // Option first: it stays
	CHECK_EQ(d.ed.muted, 1);
	d.down('O').down('S').down('P').up('P').up('S').up('O');
	CHECK_EQ(d.ed.muted, 0);
	d.down('O').down('P').up('O').up('P');
	CHECK_EQ(d.ed.muted, 0xfe);
	d.down('O').down('P').up('O').up('P');
	CHECK_EQ(d.ed.muted, 0);
	CHECK_EQ((int) d.sent.back().type, (int) Message::MUTE);
	CHECK_EQ((int) d.sent.back().a, 0);
}

TEST(editor_plays) {
	Desk d;
	d.tap("P");
	CHECK_EQ((int) d.sent.back().type, (int) Message::PLAY);
	CHECK_EQ((int) d.sent.back().a, (int) PLAY_PHRASE);
	d.ed.setPlaying(true, PLAY_PHRASE);
	d.hold('S', "P"); // the song, over a phrase that plays
	CHECK_EQ((int) d.sent.back().type, (int) Message::PLAY);
	CHECK_EQ((int) d.sent.back().a, (int) PLAY_SONG);
	d.ed.setPlaying(true, PLAY_SONG);
	d.tap("P");
	CHECK_EQ((int) d.sent.back().type, (int) Message::STOP);
}

TEST(editor_a_recording_is_one_edit) {
	Desk d;
	const Song before = d.doc.song();
	d.hold('E', "P");
	CHECK_EQ(d.ed.armed, 0);
	CHECK(d.doc.song() == before); // Edit went down on an empty step, and leaves nothing there
	d.ed.write({0, 3, 60, 90, 0});
	d.tap("D"); // moving about meanwhile doesn't end it
	d.ed.write({0, 6, 62, 90, 0});
	CHECK_EQ(d.history.size(), 0u);
	d.hold('E', "P");
	CHECK_EQ(d.ed.armed, -1);
	CHECK_EQ(d.history.size(), 1u);
	CHECK_EQ(d.get(Song::step(0, 6)), 62);
	d.undo();
	CHECK(d.doc.song() == before);
}

TEST(editor_key_repeat) {
	Desk d;
	d.down('D');
	for (int i = 0; i < 3; i++)
		d.ed.keyRepeat(KEY_DOWN);
	d.up('D');
	d.ed.keyRepeat(KEY_DOWN); // not held any more
	CHECK_EQ(d.ed.cursor().row, 4);
	d.down('S').down('L');
	d.ed.keyRepeat(KEY_LEFT); // one screen at a time
	CHECK_EQ((int) d.ed.screen, (int) SCREEN_CHAIN);
}

static void pressAnything(uint32_t from) {
	for (uint32_t seed = from; seed < from + 2; seed++) {
		Desk d((ScreenId) seed);
		Random r(seed + 40);
		d.doc.load(randomSong(seed));
		const Song start = d.doc.song();
		bool valid = true, inside = true;
		for (int i = 0; i < 40000; i++) {
			const Key k = (Key) r(kKeys);
			if (d.ed.isHeld(k))
				r(4) ? d.ed.keyUp(k) : d.ed.keyRepeat(k);
			else {
				int down = 0;
				for (int q = 0; q < kKeys; q++)
					down += d.ed.isHeld((Key) q);
				if (down < 3)
					d.ed.keyDown(k, d.now);
			}
			d.now += r(300) * .001;
			if (!r(500))
				d.ed.releaseAll();
			if (!r(900) && !d.doc.isOpen())
				d.undo();
			const Editor::Cursor& c = d.ed.cursor();
			if (d.ed.isGrid())
				inside = inside && c.row >= 0 && c.row < d.ed.rows() && c.col >= 0 && c.col < d.ed.columns();
			else
				inside = inside && c.row >= 0 && c.row < (int) d.ed.fields().size() && !d.ed.fields()[c.row].empty();
			if (d.ed.screen == SCREEN_SONG)
				inside = inside && c.row >= d.ed.songTop && c.row < d.ed.songTop + 16;
			if (i % 40 == 0) {
				Song clean = d.doc.song();
				clean.sanitize();
				if (!(clean == d.doc.song()) && valid) {
					valid = false;
					int o = 0;
					while (clean.b[o] == d.doc.get(o))
						o++;
					std::printf("  seed %d, key %d: byte %d is %d, should be %d\n", (int) seed, i, o, d.doc.get(o), clean.b[o]);
				}
			}
		}
		d.ed.releaseAll();
		if (d.ed.armed >= 0)
			d.hold('E', "P");
		d.doc.finish();
		CHECK(valid);
		CHECK(inside);
		CHECK(d.history.size() > 20);
		while (!d.history.empty())
			d.undo();
		CHECK(d.doc.song() == start);
	}
}
TEST(editor_any_keys_at_all_1) { pressAnything(0); }
TEST(editor_any_keys_at_all_2) { pressAnything(2); }
TEST(editor_any_keys_at_all_3) { pressAnything(4); }
TEST(editor_any_keys_at_all_4) { pressAnything(6); }
