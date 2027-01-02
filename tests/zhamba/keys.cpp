#include "../../src/zhamba/engine/Editor.hpp"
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
	bool joins = false; // the last step is a recording
	double now = 1.;

	explicit Desk(ScreenId screen = SCREEN_PHRASE) : ed(doc) {
		doc.onEdit = [this](const Edit& e, bool recorded) { // as the plugin does it
			if (recorded && joins)
				history.back().insert(history.back().end(), e.begin(), e.end());
			else
				history.push_back(e);
			joins = recorded;
		};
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
	d.hold('S', "OOO").hold('E', "O"); // everything is cut
	CHECK_EQ(d.get(Song::groove(0, 0)), 6);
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

TEST(editor_changes_the_ticks_of_RET_by_small_steps_and_its_velocity_by_large_ones) { // as on the M8, whose RET is xy too
	Desk d;
	const int step = Song::step(0, 0), next = Song::step(0, 1);
	for (int off : {step, next}) {
		d.doc.set(off, 48);
		d.doc.set(off + 3, CMD_RET);
		d.doc.set(off + 4, 0x03);
	}
	d.doc.finish();
	d.at(0, 4).hold('E', "R");
	CHECK_EQ(d.get(step + 4), 0x04);
	CHECK_EQ(d.ed.info(), std::string("Retrigger every 4 ticks"));
	d.hold('E', "UU");
	CHECK_EQ(d.get(step + 4), 0x24);
	CHECK_EQ(d.ed.info(), std::string("Retrigger every 4 ticks, velocity -16"));
	d.hold('E', "LLLL");
	CHECK_EQ(d.get(step + 4), 0x20);
	CHECK_EQ(d.ed.info(), std::string("Retrigger once, after 2 ticks"));
	d.hold('E', "DD");
	CHECK_EQ(d.ed.info(), std::string("Retrigger off"));
	d.hold('E', "RRR").down('S').tap("O").up('S').tap("D").hold('E', "RU"); // and the same for a selection
	CHECK_EQ(d.get(step + 4), 0x14);
	CHECK_EQ(d.get(next + 4), 0x14);
}

TEST(editor_takes_large_steps_through_the_instruments) {
	Desk d;
	const int step = Song::step(0, 0);
	d.doc.set(step, 48);
	d.doc.set(step + 2, 1);
	d.doc.set(step + 3, CMD_INS);
	d.doc.set(step + 4, 1);
	d.doc.finish();
	for (int col : {2, 4}) { // the step's own instrument, and INS
		const int off = step + col;
		d.at(0, col).hold('E', "U");
		CHECK_EQ(d.get(off), 5);
		d.hold('E', "R");
		CHECK_EQ(d.get(off), 6);
		d.hold('E', "D");
		CHECK_EQ(d.get(off), 2);
		d.hold('E', "D");
		CHECK_EQ(d.get(off), 0);
		d.hold('E', "UUU");
		CHECK_EQ(d.get(off), 11);
	}
	for (ScreenId screen : {SCREEN_INST, SCREEN_MODS}) {
		d.ed.go(screen);
		d.ed.clickInstrument(1);
		d.hold('O', "D"); // down the list
		CHECK_EQ(d.ed.inst, 5);
		d.hold('O', "R");
		CHECK_EQ(d.ed.inst, 6);
		d.hold('O', "UU");
		CHECK_EQ(d.ed.inst, 0);
	}
}

// Wherever the display says "large step", it is larger than a small one.
TEST(editor_large_steps_are_larger_than_small_ones) {
	for (ScreenId screen : {SCREEN_INST, SCREEN_MODS, SCREEN_PROJECT}) {
		Desk d(screen);
		for (int k = 0; k < kMods; k++)
			d.doc.set(Song::mod(0, k, 0), MOD_ADSR);
		d.doc.finish();
		const Editor::Fields all = d.ed.fields();
		for (size_t r = 0; r < all.size(); r++)
			for (size_t c = 0; c < all[r].size(); c++) {
				const Editor::Field& f = all[r][c];
				if (f.off < 0 || f.type == Editor::Field::LIST || f.type == Editor::Field::CHAR || f.type == Editor::Field::REC_VEL)
					continue;
				const int low = f.type == Editor::Field::TEMPO ? f.off + 1 : f.off; // of two bytes
				d.at((int) r, (int) c);
				d.doc.set(low, 100 > f.max ? 20 : 100);
				d.doc.finish();
				const int from = d.get(low);
				d.hold('E', f.max == 127 ? "L" : "R");
				const int small = std::abs(d.get(low) - from);
				d.undo();
				d.hold('E', f.max == 127 ? "D" : "U");
				const int large = std::abs(d.get(low) - from);
				CHECK_EQ(small, 1);
				if (large < 10)
					CHECK_EQ(std::string(f.label), std::string("a large step"));
			}
	}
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
TEST(editor_plays_the_song_from_the_chain) {
	Desk d;
	d.doc.set(Song::row(2, 1), 5);
	for (int r = 0; r < 3; r++) // a chain of three phrases, and another one
		d.doc.set(Song::chain(5, r), r);
	d.doc.set(Song::chain(6, 0), 3);
	d.ed.go(SCREEN_SONG);
	d.ed.track = 1;
	d.at(1, 1).tap("D"); // to row 2 of track 1
	CHECK_EQ((int) d.ed.chain, 5);
	d.ed.go(SCREEN_CHAIN);
	d.at(2, 0);
	const auto plays = [&] {
		d.sent.clear();
		d.hold('S', "P");
		const Message& m = d.sent.back();
		return Ints{m.type, m.a, m.b, m.c, m.d, m.e};
	};
	const auto from = [](int at) { return Ints{Message::PLAY, PLAY_SONG, 1, 2, 5, at}; };
	for (ScreenId s : {SCREEN_CHAIN, SCREEN_PHRASE, SCREEN_GROOVE, SCREEN_INST, SCREEN_MODS, SCREEN_TABLE}) { // at the chain's place
		d.ed.go(s);
		CHECK_EQ(plays(), from(2));
	}
	for (ScreenId s : {SCREEN_PROJECT, SCREEN_SONG}) { // at the top
		d.ed.go(s);
		CHECK_EQ(plays(), from(0));
	}
	d.ed.go(SCREEN_CHAIN);
	d.at(7, 0); // nothing is there
	CHECK_EQ(plays(), from(0));
	d.at(1, 0);
	CHECK_EQ(plays(), from(1));
	d.ed.chain = 6; // a chain that isn't the one in the song
	d.at(0, 0);
	CHECK_EQ(plays(), (Ints{Message::PLAY, PLAY_SONG, 1, 2, 6, 0}));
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
	CHECK_EQ(d.history.size(), 1u);
	d.hold('E', "P");
	CHECK_EQ(d.ed.armed, -1);
	CHECK_EQ(d.history.size(), 1u);
	CHECK_EQ(d.get(Song::step(0, 6)), 62);
	d.undo();
	CHECK(d.doc.song() == before);
}

TEST(editor_undo_of_a_recording_leaves_what_was_there) {
	Desk d;
	d.tap("E").tap("D").tap("E"); // two notes by hand
	const Song written = d.doc.song();
	d.hold('E', "P");
	d.ed.write({0, 1, 50, 90, 0}); // over the second, and twice over the same step
	d.ed.write({0, 3, 60, 90, 0});
	d.ed.write({0, 1, 52, 90, 0});
	const Song recorded = d.doc.song();
	const Edit step = d.history.back();
	d.undo(); // with REC still on
	CHECK(d.doc.song() == written);
	d.doc.apply(step, true);
	CHECK(d.doc.song() == recorded);
	d.history.push_back(step);
	d.tap("DDDD").tap("E"); // by hand, with REC on: a step of its own
	CHECK(!(d.doc.song() == recorded));
	d.undo();
	CHECK(d.doc.song() == recorded);
}

// A right-clicked Edit stays down while the plugin closes every edit, because Rack's undo can come at any time.
TEST(editor_an_edit_can_be_closed_while_a_key_is_down) {
	for (int fill = 0; fill < 2; fill++)
		for (const char* keys : {"O", "P"}) {
			Desk d, e;
			const Song before = d.doc.song();
			for (Desk* k : {&d, &e}) {
				k->down('E');
				if (fill) { // the same by way of an arrow: it fills the empty step that it comes to
					k->ed.releaseAll();
					k->undo();
					k->down('E');
				}
			}
			d.doc.finish();
			CHECK_EQ(d.history.size(), 1u);
			CHECK(!d.doc.isOpen());
			d.tap(keys).up('E');
			e.tap(keys).up('E');
			CHECK(d.doc.song() == e.doc.song()); // it makes no difference to the song
			while (!d.history.empty())
				d.undo();
			CHECK(d.doc.song() == before);
		}
	Desk d;
	d.down('E');
	d.doc.finish();
	const Song filled = d.doc.song();
	d.tap("U");
	d.doc.finish();
	d.undo();
	CHECK(d.doc.song() == filled); // one step back, not all of them
}

TEST(editor_a_click_from_before_the_screen_changed) {
	for (int s = 0; s < kScreens; s++)
		for (int row : {0, 3, 8, 15, 255})
			for (int col : {0, 2, 8}) {
				Desk d((ScreenId) s);
				d.ed.clickCell(row, col);
				d.tap("RDLU");
				const Editor::Cursor& c = d.ed.cursor();
				if (d.ed.isGrid())
					CHECK(c.row < d.ed.rows() && c.col < d.ed.columns());
				else
					CHECK(c.row < (int) d.ed.fields().size() && c.col < (int) d.ed.fields()[c.row].size());
			}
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

TEST(editor_row_selection_grows_downwards) {
	Desk d; d.at(3, 0).down('S').tap("OO").up('S').tap("DD");
	const Editor::Box b = d.ed.selection();
	CHECK_EQ((Ints{b.r0, b.c0, b.r1, b.c1}), (Ints{3, 0, 5, 8}));
}
TEST(editor_selection_stops_at_the_foot) {
	Desk d; d.at(14, 0).hold('S', "O").tap("DDDD");
	CHECK_EQ(d.ed.selection().r0, 14); CHECK_EQ(d.ed.selection().r1, 15);
}
TEST(editor_option_in_the_command_list_deletes) {
	Desk d; const int c = Song::step(0, 0) + 3; d.doc.set(c, CMD_ARP); d.doc.set(c + 1, 0x37); d.doc.finish();
	d.at(0, 3).down('E').tap("UO").up('E');
	CHECK_EQ(d.get(c), 0);
}
TEST(editor_minus_one_can_be_deleted) {
	Desk d(SCREEN_CHAIN); d.doc.set(Song::chain(0, 0) + 1, 255); d.doc.finish(); d.at(0, 1).hold('E', "O");
	CHECK_EQ(d.get(Song::chain(0, 0) + 1), 0);
}
TEST(editor_values_can_be_cut_and_pasted_back) {
	Desk d; for (int r = 0; r < 3; r++) { d.doc.set(Song::step(0, r) + 3, CMD_CC1); d.doc.set(Song::step(0, r) + 4, 0x40 + r); } d.doc.finish();
	d.at(0, 4).hold('S', "O").tap("DD").hold('E', "O"); d.at(0, 4).hold('S', "E");
	for (int r = 0; r < 3; r++) { CHECK_EQ(d.get(Song::step(0, r) + 3), (int) CMD_CC1); CHECK_EQ(d.get(Song::step(0, r) + 4), 0x40 + r); }
}
TEST(editor_double_edit_after_clone_does_not_paste) {
	Desk d(SCREEN_SONG); d.doc.set(Song::row(0, 0), 0); d.doc.set(Song::row(1, 0), 9); d.doc.set(Song::chain(0, 0), 0); d.doc.set(Song::step(0, 0), 48); d.doc.finish();
	d.at(1, 0).hold('S', "O").tap("O"); d.at(0, 0).down('S').tap("OEE").up('S');
	CHECK(d.get(Song::row(0, 0)) != 9);
	CHECK(d.get(Song::chain(d.get(Song::row(0, 0)), 0)) != 0);
}
TEST(editor_a_note_keeps_what_the_step_has) {
	Desk d; d.doc.set(Song::step(0, 0) + 1, 33); d.doc.set(Song::step(0, 0) + 2, 5); d.doc.finish(); d.at(0, 0).tap("E");
	CHECK_EQ(d.step(0, 0), (Ints{48, 33, 5}));
}
TEST(editor_an_off_can_be_changed) {
	Desk d; d.doc.set(Song::step(0, 0), kOff); d.doc.finish(); d.at(0, 0).hold('E', "R");
	CHECK(d.get(Song::step(0, 0)) < kNotes);
}
TEST(editor_selected_notes_keep_to_the_scale) {
	Desk d; d.doc.set(Song::proj(PROJ_SCALE), 1); for (int r = 0; r < 3; r++) d.doc.set(Song::step(0, r), 48 + 4 * r - (r == 2)); d.doc.finish();
	Desk one; one.doc.load(d.doc.song()); for (int r = 0; r < 3; r++) one.at(r, 0).hold('E', "R");
	d.at(0, 0).hold('S', "O").tap("DD").hold('E', "R");
	for (int r = 0; r < 3; r++) CHECK_EQ(d.get(Song::step(0, r)), one.get(Song::step(0, r)));
}
TEST(editor_defaults_are_a_new_songs) {
	for (ScreenId s : {SCREEN_INST, SCREEN_PROJECT}) { Desk d(s); const Song blank; const Editor::Fields all = d.ed.fields();
		for (size_t r = 0; r < all.size(); r++) for (size_t c = 0; c < all[r].size(); c++) { const Editor::Field f = all[r][c]; if (f.off < 0) continue;
			d.at((int) r, (int) c).hold('E', "R").hold('E', "O"); if (!(d.doc.song() == blank)) { CHECK_EQ(std::string(f.label), std::string("its default")); d.doc.load(blank); } } }
}
TEST(editor_a_new_song_starts_from_nothing) {
	Desk d(SCREEN_SONG); d.tap("E"); for (int i = 0; i < 9; i++) d.hold('E', "R"); d.ed.inst = 7; d.ed.table = 7;
	d.ed.go(SCREEN_PROJECT); d.ed.cursor().row = (int) d.ed.fields().size() - 1; d.tap("EE");
	d.ed.go(SCREEN_SONG); d.at(0, 0).tap("E");
	CHECK_EQ(d.get(Song::row(0, 0)), 0); CHECK_EQ(d.ed.inst, 0); CHECK_EQ(d.ed.table, 0);
}
TEST(editor_option_and_edit_in_either_order) {
	for (int col = 0; col < 9; col++) { Desk a, b; for (Desk* d : {&a, &b}) { const int o = Song::step(0, 0); const int v[9] = {50, 60, 3, CMD_ARP, 0x37, CMD_CC1, 0x55, CMD_TBL, 4}; for (int i = 0; i < 9; i++) d->doc.set(o + i, v[i]); d->doc.finish(); d->at(0, col); }
		a.hold('E', "O"); b.hold('O', "E"); CHECK(a.doc.song() == b.doc.song()); }
}
TEST(editor_large_steps_of_a_selection) {
	Desk d;
	for (int r = 0; r < 4; r++) {
		const int v[9] = {48 + r, 20 + r, r, CMD_CC1, 0x10 + r, CMD_INS, r, CMD_NTE, 0xA0};
		for (int c = 0; c < 9; c++)
			d.doc.set(Song::step(0, r) + c, v[c]);
	}
	d.doc.set(Song::step(0, 2), kOff);
	d.doc.finish();
	auto column = [&d](int c) { return Ints{d.get(Song::step(0, 0) + c), d.get(Song::step(0, 1) + c), d.get(Song::step(0, 2) + c), d.get(Song::step(0, 3) + c)}; };
	auto up = [&d](int c, const char* keys) { d.at(0, c).hold('S', "O").tap("DDD").hold('E', keys).tap("O"); };
	up(0, "U");
	CHECK_EQ(column(0), (Ints{60, 61, kOff, 63}));
	up(0, "UUUUUUUU"); // the highest can't go on, so all stay together
	CHECK_EQ(column(0), (Ints{108, 109, kOff, 111}));
	up(1, "U");
	CHECK_EQ(column(1), (Ints{36, 37, 38, 39}));
	up(1, "D");
	CHECK_EQ(column(1), (Ints{20, 21, 22, 23}));
	up(2, "U");
	CHECK_EQ(column(2), (Ints{4, 5, 6, 7}));
	up(4, "U");
	CHECK_EQ(column(4), (Ints{0x20, 0x21, 0x22, 0x23}));
	up(6, "U");
	CHECK_EQ(column(6), (Ints{4, 5, 6, 7}));
	up(8, "U"); // the source
	CHECK_EQ(column(8), (Ints{0xB0, 0xB0, 0xB0, 0xB0}));
	// what a selection does, a single cell does
	for (int c : {0, 1, 2, 4, 6, 8})
		for (const char* key : {"U", "D", "L", "R"}) {
			Desk one, all;
			for (Desk* q : {&one, &all})
				q->doc.load(d.doc.song());
			for (int r = 0; r < 4; r++)
				if (r != 2 || c) // an OFF on its own becomes a note
					one.at(r, c).hold('E', key);
			all.at(0, c).hold('S', "O").tap("DDD").hold('E', key);
			CHECK(one.doc.song() == all.doc.song());
		}
}

TEST(editor_swings_a_selection) {
	Desk d(SCREEN_GROOVE);
	for (int r = 0; r < 4; r++)
		d.doc.set(Song::groove(0, r), 6);
	d.doc.finish();
	d.at(0, 0).hold('S', "O").tap("DDD").hold('E', "UU");
	CHECK_EQ((Ints{d.get(Song::groove(0, 0)), d.get(Song::groove(0, 1)), d.get(Song::groove(0, 2)), d.get(Song::groove(0, 3))}), (Ints{8, 4, 8, 4}));
}

TEST(editor_clones_deeply) {
	Desk d(SCREEN_SONG);
	d.doc.set(Song::row(0, 0), 0);
	const int phrases[3] = {0, 1, 0};
	for (int r = 0; r < 3; r++)
		d.doc.set(Song::chain(0, r), phrases[r]);
	d.doc.set(Song::step(0, 0), 48);
	d.doc.set(Song::step(1, 0), 50);
	d.doc.finish();
	d.at(0, 0).down('S').tap("OE");
	CHECK_EQ(d.get(Song::row(0, 0)), 1);
	CHECK_EQ(d.get(Song::chain(1, 0)), 0); // the same phrases
	CHECK(d.ed.info().find("phrases") != std::string::npos);
	d.tap("E");
	CHECK_EQ((Ints{d.get(Song::chain(1, 0)), d.get(Song::chain(1, 1)), d.get(Song::chain(1, 2)), d.get(Song::chain(1, 3))}), (Ints{2, 3, 2, kNone})); // one that came twice still does
	CHECK_EQ(d.step(2, 0), d.step(0, 0));
	CHECK_EQ(d.step(3, 0), d.step(1, 0));
	const Song after = d.doc.song();
	d.tap("EE").up('S'); // and that is all
	CHECK(d.doc.song() == after);
	d.undo(); // one edit
	CHECK_EQ(d.get(Song::row(0, 0)), 0);
	CHECK_EQ(d.get(Song::chain(1, 0)), (int) kNone);
}

TEST(editor_new_and_cloned_instruments) {
	Desk d;
	d.doc.set(Song::inst(0, INST_TRANSPOSE), 12);
	d.doc.set(Song::table(0, 1), 7);
	d.doc.set(Song::step(0, 0), 48);
	d.doc.set(Song::step(0, 0) + 2, 0);
	d.doc.set(Song::step(9, 4) + 2, 1); // in use elsewhere
	d.doc.set(Song::step(9, 5) + 5, CMD_INS);
	d.doc.set(Song::step(9, 5) + 6, 2);
	d.doc.set(Song::inst(3, INST_NAME), 'X'); // made already
	d.doc.finish();
	d.at(0, 2).down('E').up('E').down('E').up('E'); // twice, quickly
	CHECK_EQ(d.get(Song::step(0, 0) + 2), 4);
	d.undo();
	CHECK_EQ(d.get(Song::step(0, 0) + 2), 0);
	d.now += 1.;
	d.down('S').tap("OE").up('S');
	CHECK_EQ(d.get(Song::step(0, 0) + 2), 4);
	CHECK_EQ(d.get(Song::inst(4, INST_TRANSPOSE)), 12);
	CHECK_EQ(d.get(Song::inst(4, INST_TABLE)), 4); // a table of its own
	CHECK_EQ(d.get(Song::table(4, 1)), 7);
}

TEST(editor_copies_an_instrument) {
	Desk d(SCREEN_INST);
	d.doc.set(Song::inst(0, INST_NAME), 'K');
	d.doc.set(Song::inst(0, INST_TRANSPOSE), 5);
	d.doc.set(Song::mod(0, 1, 0), MOD_LFO);
	d.doc.finish();
	d.down('S').down('O');
	CHECK_EQ(d.ed.info(), std::string("Instrument 0 K copied"));
	d.up('O').up('S');
	CHECK(!d.ed.hasSelection());
	d.ed.clickInstrument(6);
	d.hold('S', "E");
	CHECK(!std::memcmp(d.doc.song().b + Song::inst(0, 0), d.doc.song().b + Song::inst(6, 0), kInstrumentSize));
	d.undo();
	CHECK_EQ(d.get(Song::inst(6, INST_TRANSPOSE)), 0);
}

// The line at the foot promises only what the keys then do.
TEST(editor_hints_are_true) {
	auto promises = [](const Desk& d, const char* what) { return d.ed.info().find(what) != std::string::npos; };
	for (ScreenId screen : {SCREEN_SONG, SCREEN_CHAIN, SCREEN_PHRASE, SCREEN_TABLE, SCREEN_GROOVE})
		for (int wide = 0; wide < 2; wide++) {
			Desk d(screen);
			for (int col = 0; col + wide < d.ed.columns(); col++) {
				d.doc.load(randomSong(5));
				d.ed.go(screen);
				d.at(3, col).down('S').tap("O");
				const bool clones = promises(d, "clone");
				d.up('S').tap(wide ? "RD" : "D");
				d.down('S');
				CHECK(!promises(d, "clone"));
				d.up('S').down('E');
				const bool moves = promises(d, "move"), large = promises(d, "large step");
				CHECK(moves != (large || promises(d, "swing")));
				const int row = d.ed.selection().r0;
				d.tap("D").up('E');
				CHECK_EQ(d.ed.selection().r0 != row, moves);
				d.tap("O");
				Desk c(screen);
				c.doc.load(d.doc.song());
				c.at(3, col);
				const Song before = c.doc.song();
				c.down('S').tap("OE").up('S');
				if (!(c.doc.song() == before))
					CHECK(clones);
			}
		}
	Desk i(SCREEN_INST), j(SCREEN_PROJECT);
	i.down('S');
	j.down('S');
	CHECK(promises(i, "OPTION copy") && !promises(i, "select"));
	CHECK(!promises(j, "OPTION") && !promises(j, "paste"));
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

// ---- Live mode, rows that come next, solos and fills.
static Ints args(const Message& m) { return Ints{m.type, m.a, m.b, m.c}; }
TEST(editor_live_mode) {
	Desk d(SCREEN_SONG);
	for (int t = 0; t < 4; t++)
		d.doc.set(Song::row(3, t), t);
	d.at(3, 2).ed.track = 2;
	d.hold('S', "L");
	CHECK(d.ed.live);
	CHECK_EQ(args(d.sent.back()), (Ints{Message::LIVE, 1, 0, 0}));
	CHECK(d.ed.screen == SCREEN_SONG);
	d.tap("P"); // also while it plays: no stop
	CHECK_EQ(args(d.sent.back()), (Ints{Message::CUE, 4, 3, 0}));
	d.ed.setPlaying(true, PLAY_SONG);
	d.tap("P");
	CHECK_EQ(args(d.sent.back()), (Ints{Message::CUE, 4, 3, 0}));
	d.hold('S', "P");
	CHECK_EQ(args(d.sent.back()), (Ints{Message::CUE, 4, Engine::CUE_STOP, 0}));
	CHECK_EQ(d.count(Message::STOP), 0);
	d.hold('S', "OR").tap("D"); // a selection: rows 3 and 4, and then tracks 2 and 3
	d.at(3, 1).ed.songReplaced();
	d.ed.track = 1;
	d.hold('S', "O").tap("R");
	d.sent.clear();
	d.tap("P");
	CHECK_EQ(args(d.sent.back()), (Ints{Message::CUE, 2 | 4, 3, 1}));
	d.hold('S', "P");
	CHECK_EQ(args(d.sent.back()), (Ints{Message::CUE, 2 | 4, Engine::CUE_STOP, 1}));
	d.tap("O");
	d.ed.go(SCREEN_CHAIN); // anywhere else the key stops everything
	d.tap("P");
	CHECK(d.sent.back().type == Message::STOP);
	d.ed.setPlaying(false, PLAY_SONG);
	d.hold('S', "P"); // or starts the track
	CHECK_EQ(args(d.sent.back()), (Ints{Message::CUE, 1 << d.ed.track, 3, 0}));
	d.ed.cursor().row = 5;
	d.tap("P");
	CHECK(d.sent.back().type == Message::PLAY && d.sent.back().a == PLAY_CHAIN);
	CHECK_EQ((int) d.sent.back().e, 5); // from the cursor
	d.ed.go(SCREEN_SONG);
	d.hold('S', "L");
	CHECK(!d.ed.live);
	CHECK_EQ(args(d.sent.back()), (Ints{Message::LIVE, 0, 0, 0}));
	d.tap("P");
	CHECK(d.sent.back().type == Message::PLAY && d.sent.back().a == PLAY_SONG);
	d.down('S').down('L'); // an arrow that stays down switches once
	for (int i = 0; i < 5; i++)
		d.ed.keyRepeat(KEY_LEFT);
	d.up('L').up('S');
	CHECK(d.ed.live);
	d.ed.reset();
	CHECK(!d.ed.live);
	CHECK(d.history.size() <= 1); // and none of it is an edit
}

TEST(editor_left_and_play_send_the_row) {
	for (bool live : {false, true}) {
		Desk d(SCREEN_SONG);
		d.ed.live = live;
		d.at(5, 3).ed.track = 3;
		d.ed.setPlaying(true, PLAY_SONG);
		d.down('L');
		CHECK_EQ(d.ed.cursor().col, 2);
		d.down('P').up('P');
		CHECK_EQ(args(d.sent.back()), (Ints{Message::CUE, 255, 5, 0}));
		CHECK_EQ(d.ed.cursor().col, 3); // back where it was
		CHECK_EQ(d.ed.track, 3);
		for (int i = 0; i < 9; i++)
			d.ed.keyRepeat(KEY_LEFT);
		CHECK_EQ(d.ed.cursor().col, 3);
		d.down('P').up('P').up('L'); // once more, for the end of the phrase
		CHECK_EQ(d.count(Message::CUE), 2);
		d.tap("L");
		CHECK_EQ(d.ed.cursor().col, 2);
		d.down('L');
		d.ed.keyRepeat(KEY_LEFT);
		CHECK_EQ(d.ed.cursor().col, 0);
		d.up('L');
		CHECK_EQ(d.count(Message::STOP) + d.count(Message::PLAY), 0);
	}
	Desk d(SCREEN_CHAIN); // only on SONG
	d.at(0, 1).down('L').down('P').up('P').up('L');
	CHECK(d.sent.back().type == Message::PLAY);
}

TEST(editor_solo_of_a_side) {
	Desk d(SCREEN_SONG);
	d.at(0, 3).ed.track = 3;
	d.hold('O', "L");
	CHECK_EQ(d.ed.muted, 0xf0);
	CHECK_EQ(args(d.sent.back()), (Ints{Message::MUTE, 0xf0, 0, 0}));
	d.hold('O', "R");
	CHECK_EQ(d.ed.muted, 0x07);
	d.hold('O', "R");
	CHECK_EQ(d.ed.muted, 0);
	d.hold('O', "L").down('O').down('P').up('O').up('P'); // Option comes up first: a solo that stays
	CHECK_EQ(d.ed.muted, 0xf7);
	CHECK_EQ(d.ed.cursor().col, 3);
	d.down('O').down('L');
	for (int i = 0; i < 5; i++)
		d.ed.keyRepeat(KEY_LEFT);
	d.up('L').up('O');
	CHECK_EQ(d.ed.muted, 0xf0);
	d.hold('S', "") .down('S').down('O').tap("P").up('O').up('S');
	CHECK_EQ(d.ed.muted, 0);
}

static Ints notes(const Desk& d, int from = 0, int to = 15, int column = 0) {
	Ints n;
	for (int r = from; r <= to; r++)
		n.push_back(d.get(Song::step(0, r) + column));
	return n;
}
static Desk& select(Desk& d, int row, int col, int rows, int columns = 1) {
	d.at(row, col).hold('S', "O");
	return d.tap(std::string(rows - 1, 'D') + std::string(columns - 1, 'R'));
}
static const int N = kNone;

TEST(editor_fills_every_nth_step) {
	Desk d;
	d.doc.set(Song::step(0, 2), 60);
	d.doc.set(Song::step(0, 2) + 1, 80);
	d.doc.set(Song::step(0, 2) + 2, 5);
	d.doc.set(Song::step(0, 5), kOff);
	d.doc.set(Song::step(0, 7), 62);
	d.doc.set(Song::step(0, 7) + 3, CMD_CC1);
	d.doc.finish();
	const Song before = d.doc.song();
	select(d, 2, 0, 8).hold('O', "L");
	CHECK_EQ(notes(d), (Ints{N, N, 60, 60, 60, 60, 60, 60, 60, 60, N, N, N, N, N, N}));
	CHECK_EQ(d.step(0, 9, 4), (Ints{60, 80, 5, 0}));
	CHECK_EQ(d.step(0, 7, 4), (Ints{60, 80, 5, CMD_CC1})); // commands stay
	CHECK(d.ed.hasSelection());
	d.hold('O', "L");
	CHECK_EQ(notes(d, 2, 9), (Ints{60, N, 60, N, 60, N, 60, N}));
	CHECK_EQ(d.step(0, 3), (Ints{N, N, N}));
	d.hold('O', "L");
	CHECK_EQ(notes(d, 2, 9), (Ints{60, N, N, 60, N, N, 60, N}));
	d.hold('O', "LL"); // four, and then six
	CHECK_EQ(notes(d, 2, 9), (Ints{60, N, N, N, N, N, 60, N}));
	d.hold('O', "LL"); // eight, and every one again
	CHECK_EQ(notes(d, 2, 9), (Ints{60, 60, 60, 60, 60, 60, 60, 60}));
	d.tap("O"); // the selection ends, and Shift and Edit bring back what was there
	CHECK(!d.ed.hasSelection());
	CHECK_EQ(d.ed.cursor().row, 2);
	d.hold('S', "E");
	CHECK(d.doc.song() == before);
	d.undo();
	CHECK_EQ(notes(d, 2, 9), (Ints{60, 60, 60, 60, 60, 60, 60, 60}));
	while (!d.history.empty())
		d.undo();
	CHECK_EQ(notes(d), (Ints(16, N)));

	Desk empty; // nothing there: the note that was used last
	select(empty, 0, 0, 4).hold('O', "LL");
	CHECK_EQ(notes(empty, 0, 4), (Ints{48, N, 48, N, N}));
	CHECK_EQ(empty.step(0, 2), (Ints{48, 100, 0}));
}

TEST(editor_fills_at_random) {
	std::vector<Ints> seen;
	Desk d;
	d.doc.set(Song::step(0, 0), 60);
	select(d, 0, 0, 16);
	d.down('O');
	for (int i = 0; i < 40; i++) {
		d.tap("R");
		const Ints n = notes(d);
		int some = 0;
		for (int r = 0; r < kSteps; r++) {
			CHECK(n[r] == 60 || n[r] == N);
			CHECK_EQ(d.get(Song::step(0, r) + 1), n[r] == N ? N : 100);
			some += n[r] == 60;
		}
		CHECK(some > 0);
		if (std::find(seen.begin(), seen.end(), n) == seen.end())
			seen.push_back(n);
	}
	d.up('O');
	CHECK(seen.size() > 30);
	Desk v; // with the velocities, those are random too
	v.doc.set(Song::step(0, 0), 60);
	select(v, 0, 0, 16, 2).hold('O', "R");
	std::vector<int> levels;
	for (int r = 0; r < kSteps; r++)
		if (v.get(Song::step(0, r)) == 60) {
			levels.push_back(v.get(Song::step(0, r) + 1));
			CHECK(levels.back() >= 32 && levels.back() <= 127);
		}
	CHECK(levels.size() < 2 || *std::min_element(levels.begin(), levels.end()) != *std::max_element(levels.begin(), levels.end()));
	Desk only; // and alone, they change where there is something
	only.doc.set(Song::step(0, 1), 60);
	only.doc.set(Song::step(0, 1) + 1, 0);
	only.doc.set(Song::step(0, 3) + 1, 0);
	select(only, 0, 1, 16).hold('O', "R");
	CHECK_EQ(notes(only, 0, 3), (Ints{N, 60, N, N}));
	CHECK(only.get(Song::step(0, 1) + 1) >= 32 && only.get(Song::step(0, 3) + 1) >= 32);
	CHECK_EQ(only.get(Song::step(0, 0) + 1), N);
	CHECK(only.ed.hasSelection());
}

TEST(editor_random_notes_stay_near_and_in_the_scale) {
	Desk d;
	d.doc.set(Song::proj(PROJ_SCALE), 1); // C major
	for (int r = 0; r < kSteps; r += 2)
		d.doc.set(Song::step(0, r), 60);
	d.doc.set(Song::step(0, 1), kOff);
	d.doc.set(Song::step(0, 14), 118);
	select(d, 0, 0, 16);
	bool low = false, high = false;
	for (int i = 0; i < 60; i++) {
		const bool up = i % 2;
		d.hold('O', up ? "U" : "D");
		for (int r = 0; r < 14; r++) {
			const int n = d.get(Song::step(0, r));
			if (r % 2) {
				CHECK_EQ(n, r == 1 ? (int) kOff : N);
				continue;
			}
			CHECK(up ? n >= 60 && n <= 72 : n >= 48 && n <= 60); // from where it was first, so it never wanders off
			CHECK((0xab5 >> n % 12) & 1);
			low = low || n == 48;
			high = high || n == 72;
		}
		CHECK(d.get(Song::step(0, 14)) < kNotes);
	}
	CHECK(low && high);
	CHECK_EQ((int) d.history.size(), 61); // one undo step each
}

TEST(editor_option_still_copies_a_selection) {
	Desk d;
	d.tap("E").at(0, 0);
	select(d, 0, 0, 1, 3);
	d.down('O');
	CHECK(d.ed.hasSelection());
	d.up('O');
	CHECK(!d.ed.hasSelection());
	d.at(4, 0).hold('S', "E");
	CHECK_EQ(d.step(0, 4), d.step(0, 0));
	select(d, 4, 0, 1, 3).down('O').down('E').up('E').up('O'); // and with Edit, in either order, it cuts
	CHECK_EQ(d.step(0, 4), (Ints{N, N, N}));
	CHECK(!d.ed.hasSelection());
	select(d, 0, 3, 2); // a column that can't be filled: the arrows go to another phrase, as they did
	d.hold('O', "R");
	CHECK(!d.ed.hasSelection());
	CHECK_EQ(d.ed.track, 1);
	select(d, 0, 0, 2).down('O').down('S').up('S').up('O'); // Shift with it mutes for as long as it's held
	CHECK(!d.ed.hasSelection());
	CHECK_EQ(d.ed.muted, 0);
	CHECK_EQ(d.count(Message::MUTE), 2);
}
