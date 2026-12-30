// What the displays show, read back from the picture itself.
#include "../src/ui/Font.hpp"
#include "../src/ui/Layout.hpp"
#include "../src/ui/Screen.hpp"
#include "random.hpp"
#include "test.hpp"
#include <algorithm>
#include <map>
#include <set>

using namespace zhamba;
using namespace zhamba::layout;

static const char* const kNames[kScreens] = {"SONG", "CHAIN", "PHRASE", "INST", "TABLE", "PROJECT", "GROOVE", "MODS"};

struct Look {
	Document doc;
	Editor ed;
	Screen screen;
	View view;
	double ms = 0.;

	explicit Look(const Song& song = Song()) : ed(doc) { doc.load(song); }
	Look& draw() { // a second later, when the cursor has arrived
		screen.draw(ed, view, ms += 1000.);
		return *this;
	}
	Look& show(ScreenId s) {
		ed.screen = s;
		return draw();
	}
	Look& press(Key k) {
		ed.keyDown(k, ms / 1000.);
		ed.keyUp(k);
		return *this;
	}
	Colour at(int x, int y) const { return screen.pixels()[y * SW + x]; }

	// Do these big letters stand here? In one colour on another, so also where the cursor has turned them around.
	bool written(const std::string& s, int x, int y) const {
		for (char c : s) {
			std::set<Colour> letter, ground;
			for (int j = 0; j < 9; j++)
				for (int i = 0; i < 8; i++)
					(kBig[c & 127].rows[j] >> (7 - i) & 1 ? letter : ground).insert(at(x + i, y + j));
			if (letter.size() > 1 || ground.size() > 1 || letter == ground)
				return false;
			x += 8;
		}
		return true;
	}
	int count(int x, int y, int w, int h, Colour c) const {
		int n = 0;
		for (int j = y; j < y + h; j++)
			for (int i = x; i < x + w; i++)
				n += at(i, j) == c;
		return n;
	}
	// every place that can be clicked, by what it is
	std::map<std::pair<int, int>, Screen::Hit> places(Screen::Hit::Kind kind) const {
		std::map<std::pair<int, int>, Screen::Hit> all;
		for (int y = 0; y < SH; y += 3)
			for (int x = 0; x < SW; x += 3) {
				const Screen::Hit h = screen.hitAt(x, y);
				if (h.kind == kind)
					all[std::make_pair(h.a, h.b)] = h;
			}
		return all;
	}
};

static std::string hex(int v, int digits = 2) {
	char s[8];
	std::snprintf(s, sizeof s, "%0*X", digits, v);
	return s;
}
static int left(int x) { return kViews[DISPLAY_PATTERN].x + x; }
static int top(int row) { return kViews[DISPLAY_PATTERN].y + FIRST + UP + row * STEP; }

TEST(screen_fills_the_displays_and_nothing_else) {
	for (int theme = 0; theme < kThemes; theme++) {
		Song song = randomSong(theme + 1);
		song.b[Song::proj(PROJ_THEME)] = (uint8_t) theme;
		Look look(song);
		for (int s = 0; s < kScreens; s++) {
			look.show((ScreenId) s);
			std::vector<bool> inside(SW * SH, false);
			for (const Area& v : kViews)
				for (int y = v.y; y < v.y + v.h; y++)
					for (int x = v.x; x < v.x + v.w; x++)
						inside[y * SW + x] = true;
			int empty = 0, spilt = 0;
			for (int i = 0; i < SW * SH; i++) {
				const Colour c = look.screen.pixels()[i];
				empty += inside[i] && c >> 24 != 255;
				spilt += !inside[i] && c;
			}
			CHECK_EQ(empty, 0);
			CHECK_EQ(spilt, 0);
		}
	}
}

TEST(screen_shows_the_song_as_it_is) {
	for (int seed = 1; seed <= 12; seed++) {
		const Song song = randomSong(seed);
		Look look(song);
		look.ed.phrase = seed % 12;
		look.ed.chain = seed % 8;
		look.ed.table = seed % 4;
		look.show(SCREEN_PHRASE);
		int wrong = 0;
		for (int r = 0; r < kSteps; r++) {
			const uint8_t* o = song.b + Song::step(look.ed.phrase, r);
			wrong += !look.written(noteName(o[0]), left(C1), top(r));
			wrong += !look.written(o[1] > 127 ? "--" : hex(o[1]), left(C2), top(r));
			if (o[2] < kInstruments)
				wrong += !look.written(hex(o[2], 1), left(C3) + 1, top(r));
			static const int x[kColumns] = {K1, K2, K3};
			for (int j = 0; j < kColumns; j++) {
				const int cmd = o[3 + 2 * j], value = o[4 + 2 * j];
				wrong += !look.written(cmd ? commandName(cmd) : "---", left(x[j]), top(r));
				if (!cmd || !commandReadsInput(cmd))
					wrong += !look.written(cmd ? hex(value) : "--", left(x[j]) + 28, top(r));
				else
					wrong += !look.written(hex(value & 15, 1), left(x[j]) + 36, top(r));
			}
		}
		CHECK_EQ(wrong, 0);
		look.show(SCREEN_CHAIN);
		for (int r = 0; r < kSteps; r++) {
			const uint8_t* o = song.b + Song::chain(look.ed.chain, r);
			wrong += !look.written(o[0] == kNone ? "--" : hex(o[0]), left(C1), top(r)) + !look.written(hex(o[1]), left(C2), top(r));
		}
		CHECK_EQ(wrong, 0);
		look.show(SCREEN_SONG);
		const std::map<std::pair<int, int>, Screen::Hit> cells = look.places(Screen::Hit::CELL);
		for (const auto& c : cells) {
			const int v = song.b[Song::row(c.first.first, c.first.second)];
			wrong += !look.written(v == kNone ? "--" : hex(v), c.second.x + 3, c.second.y + UP);
		}
		CHECK_EQ((int) cells.size(), 16 * kTracks);
		CHECK_EQ(wrong, 0);
	}
}

TEST(screen_click_puts_the_cursor_there_as_a_solid_block) {
	Look look(randomSong(3));
	for (int s = 0; s < kScreens; s++) {
		look.show((ScreenId) s);
		const std::map<std::pair<int, int>, Screen::Hit> cells = look.places(Screen::Hit::CELL);
		if (look.ed.isGrid())
			CHECK_EQ((int) cells.size(), std::min(look.ed.rows(), 16) * look.ed.columns());
		else {
			size_t fields = 0;
			for (const auto& row : look.ed.fields())
				fields += row.size();
			CHECK_EQ(cells.size(), fields);
		}
		int astray = 0, hollow = 0;
		for (const auto& c : cells) {
			const Screen::Hit h = c.second;
			look.ed.clickCell(h.a, h.b);
			look.draw();
			astray += look.ed.cursor().row != h.a || look.ed.cursor().col != h.b;
			// most of it is the cursor's colour: the rest is what is written there, and a rim around a field
			hollow += look.count(h.x, h.y, h.w, h.h, look.screen.colours().ink) * (look.ed.isGrid() ? 2 : 3) < h.w * h.h;
		}
		if (astray || hollow)
			std::printf("  on %s\n", kNames[s]);
		CHECK_EQ(astray, 0);
		CHECK_EQ(hollow, 0);
	}
}

// Whatever plays where the cursor stands, what is written there can be read: the same letters as without the cursor and at rest.
TEST(screen_cursor_leaves_the_text_readable_while_it_plays) {
	const ScreenId grids[] = {SCREEN_SONG, SCREEN_CHAIN, SCREEN_PHRASE, SCREEN_TABLE};
	for (int theme = 0; theme < kThemes; theme++) {
		Song song = randomSong(11 + theme);
		song.b[Song::proj(PROJ_THEME)] = theme;
		for (ScreenId s : grids) {
			Look look(song);
			look.ed.muted = 0xaa; // every other track
			look.show(s);
			const Palette& p = look.screen.colours();
			const std::map<std::pair<int, int>, Screen::Hit> cells = look.places(Screen::Hit::CELL);
			auto letters = [&look](const Screen::Hit& h, Colour ground, Colour other) {
				std::vector<bool> l;
				for (int y = h.y; y < h.y + h.h; y++)
					for (int x = h.x; x < h.x + h.w - 1; x++)
						l.push_back(look.at(x, y) != ground && look.at(x, y) != other);
				return l;
			};
			int lost = 0;
			for (const auto& c : cells) {
				const Screen::Hit h = c.second;
				look.view.playing = false;
				look.ed.clickCell((h.a + 5) % 16, h.b);
				look.draw();
				const std::vector<bool> plain = letters(h, look.at(h.x, h.y), p.bg);
				look.ed.clickCell(h.a, h.b);
				look.view.playing = true;
				look.view.mode = s == SCREEN_SONG ? PLAY_SONG : s == SCREEN_CHAIN ? PLAY_CHAIN : PLAY_PHRASE;
				for (int k = 0; k < kTracks; k++) {
					View::TrackView& a = look.view.tracks[k];
					a.on = true;
					a.song = h.a;
					a.chain = look.ed.chain;
					a.chainRow = s == SCREEN_CHAIN ? h.a : 1;
					a.phrase = look.ed.phrase;
					a.row = s == SCREEN_PHRASE ? h.a : 7;
					a.inst = look.ed.inst;
				}
				look.view.voices[look.ed.inst].table = look.ed.table;
				look.view.voices[look.ed.inst].tableRow = h.a;
				look.draw();
				lost += letters(h, p.ink, p.ink) != plain;
			}
			if (lost)
				std::printf("  theme %s, %s: %d of %d cells\n", kThemeNames[theme], kNames[s], lost, (int) cells.size());
			CHECK_EQ(lost, 0);
		}
	}
}

// A triangle points at every row that plays, and at no other: beside the row's number, and on SONG beside the track's cell.
TEST(screen_points_at_the_row_that_plays) {
	const ScreenId grids[] = {SCREEN_SONG, SCREEN_CHAIN, SCREEN_PHRASE, SCREEN_TABLE};
	for (int theme = 0; theme < kThemes; theme++)
		for (ScreenId s : grids)
			for (int muted = 0; muted < 2; muted++) {
				Song song = randomSong(21 + theme);
				song.b[Song::proj(PROJ_THEME)] = (uint8_t) theme;
				Look look(song);
				look.view.mode = PLAY_SONG;
				const int track = s == SCREEN_SONG ? 5 : 2, row = 6;
				View::TrackView& a = look.view.tracks[track];
				a.on = true;
				a.song = a.chainRow = a.row = row;
				a.chain = look.ed.chain;
				a.phrase = look.ed.phrase;
				for (View::VoiceView& voice : look.view.voices)
					voice.table = voice.tableRow = -1;
				if (muted)
					look.ed.muted = 0xff;
				const bool dim = muted && s != SCREEN_TABLE; // no track plays instrument 3 here
				const Area& v = kViews[DISPLAY_PATTERN];
				look.show(s);
				const Palette& p = look.screen.colours();
				CHECK_EQ(look.count(v.x, v.y, v.w, v.h, p.play), 0); // it stands still
				look.view.playing = true;
				if (s == SCREEN_TABLE) {
					look.view.voices[3].table = look.ed.table;
					look.view.voices[3].tableRow = row;
				}
				look.draw();
				if (dim) {
					CHECK_EQ(look.count(v.x, v.y, v.w, v.h, p.play), 0);
					look.ed.muted = 0; // it is there all the same, only dimmer
					const Colour quiet = look.at(s == SCREEN_SONG ? left(END - 16 - (7 - track) * 41 - 10) : left(PLAYS), top(row) + 4);
					CHECK(quiet != p.bg && quiet != p.play);
					look.draw();
				}
				const int x = s == SCREEN_SONG ? left(END - 16 - (7 - track) * 41 - 10) : left(PLAYS);
				CHECK_EQ(look.count(x, top(row) - 1, 6, 11, p.play), 11 + 9 + 7 + 5 + 3 + 1);
				CHECK_EQ(look.count(v.x, v.y, v.w, v.h, p.play), 36);
			}
}

// Up and down go to the field that is nearest on the screen. The editor has its own list of where they are.
TEST(screen_up_and_down_go_to_the_nearest_field) {
	static const ScreenId screens[] = {SCREEN_INST, SCREEN_MODS, SCREEN_PROJECT};
	for (ScreenId s : screens)
		for (int type = 0; type < (s == SCREEN_MODS ? 27 : 1); type++) {
			Song song;
			int kinds = type;
			for (int k = 0; k < kMods; k++, kinds /= 3)
				song.b[Song::mod(0, k, 0)] = (uint8_t) (1 + kinds % 3);
			song.sanitize();
			Look look(song);
			look.show(s);
			const std::map<std::pair<int, int>, Screen::Hit> fields = look.places(Screen::Hit::CELL);
			for (const auto& from : fields)
				for (int d = -1; d <= 1; d += 2) {
					const int row = from.first.first + d, x = from.second.x;
					int nearest = -1;
					for (const auto& to : fields)
						if (to.first.first == row && (nearest < 0 || std::abs(to.second.x - x) < std::abs(fields.at(std::make_pair(row, nearest)).x - x)))
							nearest = to.first.second;
					if (nearest < 0)
						continue;
					look.ed.clickCell(from.first.first, from.first.second);
					look.press(d < 0 ? KEY_UP : KEY_DOWN);
					if (look.ed.cursor().row != row || look.ed.cursor().col != nearest)
						failed(__FILE__, __LINE__, std::string(kNames[s]) + ": from " + show(from.first.first) + "/" + show(from.first.second) + (d < 0 ? " up" : " down") +
							" to " + show(look.ed.cursor().row) + "/" + show(look.ed.cursor().col) + ", but " + show(row) + "/" + show(nearest) + " is nearest");
				}
		}
}

TEST(screen_map_leads_to_every_screen) {
	Look look;
	for (int s = 0; s < kScreens; s++)
		CHECK_EQ((int) look.show((ScreenId) s).places(Screen::Hit::SCREEN).size(), (int) kScreens);
}

TEST(screen_selection_is_a_solid_block) {
	Look look(randomSong(5));
	look.show(SCREEN_PHRASE);
	look.ed.clickCell(4, 1);
	look.ed.keyDown(KEY_SHIFT, 1.);
	look.press(KEY_OPTION);
	look.ed.keyUp(KEY_SHIFT);
	look.press(KEY_DOWN).press(KEY_DOWN).press(KEY_RIGHT);
	CHECK(look.ed.hasSelection());
	look.draw();
	const std::map<std::pair<int, int>, Screen::Hit> cells = look.places(Screen::Hit::CELL);
	for (int r = 4; r <= 6; r++)
		for (int c = 1; c <= 2; c++) {
			const Screen::Hit h = cells.at(std::make_pair(r, c));
			const Colour fill = r == 6 && c == 2 ? look.screen.colours().ink : look.screen.colours().mark; // the cursor stands out in it
			CHECK(look.count(h.x, h.y, h.w - 1, h.h, fill) > 0);
			CHECK_EQ(look.count(h.x, h.y, h.w - 1, h.h, look.screen.colours().bg2), 0);
		}
	const Screen::Hit out = cells.at(std::make_pair(7, 1));
	CHECK_EQ(look.count(out.x, out.y, out.w, out.h, look.screen.colours().mark), 0);
}

TEST(screen_instruments_stand_level_with_their_jacks) {
	Look look;
	look.show(SCREEN_SONG);
	const std::map<std::pair<int, int>, Screen::Hit> rows = look.places(Screen::Hit::INSTRUMENT);
	CHECK_EQ((int) rows.size(), (int) kInstruments);
	for (const auto& r : rows)
		CHECK_NEAR(SY + r.second.y + r.second.h / 2., kOutputs[r.first.first].y, 1.);
}

TEST(screen_instrument_number_is_filled_only_while_it_sounds) {
	Look look;
	look.view.voices[7].gate = true;
	look.view.voices[7].trig = 1;
	look.view.voices[7].out[CH_GATE] = 10.f;
	look.show(SCREEN_SONG);
	const Area& v = kViews[DISPLAY_ROWS];
	for (int i = 0; i < kInstruments; i++) {
		const bool filled = look.count(v.x + v.w - 11, v.y + 1 + i * ROW, 11, 5, look.screen.colours().inst[i]) == 55;
		CHECK_EQ(filled, i == 7);
	}
}

TEST(screen_input_shows_volts_only_when_patched) {
	Look look;
	look.view.in[0] = look.view.in[1] = 5.f;
	look.view.patched[1] = true;
	look.show(SCREEN_SONG);
	const Colour ink = look.screen.colours().ink;
	for (int k = 0; k < 4; k++) {
		const Area& v = kViews[k];
		CHECK_EQ(look.count(v.x, v.y, 2, v.h, ink) == 2 * v.h, k == 1); // the letter's ground
		CHECK_EQ(look.count(v.x + 13, v.y, v.w - 13, 7, ink) > 0, k == 1);
	}
}

TEST(screen_tempo_is_what_the_engine_says) {
	Look look;
	const Area& v = kViews[DISPLAY_TEMPO];
	for (int bpm : {200, 255, 88}) { // their first digits begin at the left edge of their letters
		look.view.tempo = (float) bpm;
		look.show(SCREEN_SONG);
		const std::string s = show(bpm);
		int blank = 8;
		for (int j = 0; j < 9; j++)
			for (int i = 0; i < blank; i++)
				if (kBig[(int) s[0]].rows[j] >> (7 - i) & 1)
					blank = i;
		CHECK(look.written(s.substr(1), v.x - blank + 8, v.y));
	}
}

TEST(screen_has_every_letter_it_needs) {
	std::set<char> large, little;
	auto add = [](std::set<char>& to, const std::string& s) { to.insert(s.begin(), s.end()); };
	for (int seed = 0; seed < 40; seed++) {
		Look look(randomSong(seed + 1));
		Random r(seed + 1);
		for (int n = 0; n < 200; n++) {
			const Key k = (Key) r(kKeys);
			if (r(3))
				look.ed.keyDown(k, n * .1);
			else
				look.ed.releaseAll();
			if (!r(20))
				look.ed.go((ScreenId) r(kScreens));
			add(little, look.ed.info());
			add(little, look.ed.place());
			if (!look.ed.isGrid())
				for (const auto& row : look.ed.fields())
					for (const Editor::Field& f : row) {
						add(large, look.ed.fieldText(f));
						add(little, f.label);
					}
		}
	}
	for (int c = 0; c < kCommands; c++)
		add(large, commandName(c));
	for (int n = 0; n < kNotes; n++)
		add(large, noteName((uint8_t) n));
	std::string missing;
	for (char c : large)
		if (c != ' ' && !kBig[c & 127].w)
			missing += c;
	for (char c : little) {
		const char q = c >= 'a' && c <= 'z' ? (char) (c - 32) : c;
		if (q != ' ' && !kSmall[q & 127].w)
			missing += c;
	}
	CHECK_EQ(missing, std::string());
}

// Whatever the keys, the clicks and the engine do. The sanitizers watch.
TEST(screen_takes_anything) {
	for (int seed = 1; seed <= 24; seed++) {
		Random r(seed);
		Look look(randomSong(seed));
		for (int n = 0; n < 60; n++) {
			for (int k = r(4); k > 0; k--)
				if (r(3))
					look.ed.keyDown((Key) r(kKeys), n * .1);
				else
					look.ed.keyUp((Key) r(kKeys));
			View& v = look.view;
			v.playing = r(3) > 0;
			v.mode = (PlayMode) r(3);
			v.tempo = (float) (20 + r(236));
			look.ed.setPlaying(v.playing, v.mode);
			for (int k = 0; k < 4; k++) {
				v.in[k] = (float) (r(400) - 200) / 10.f;
				v.patched[k] = r(2) > 0;
				v.readCount[k] = (uint8_t) r(256);
			}
			for (View::TrackView& t : v.tracks) {
				const View::TrackView q = {r(2) > 0, (uint8_t) r(256), (uint8_t) r(kChains), (uint8_t) r(kSteps), (uint8_t) r(kPhrases), (uint8_t) r(kSteps), (uint8_t) (r(4) ? r(kInstruments) : kNone)};
				t = q;
			}
			LaneRow lane;
			for (int i = 0; i < kInstruments; i++) {
				View::VoiceView& q = v.voices[i];
				for (float& o : q.out)
					o = (float) (r(200) - 100) / 10.f;
				q.level = lane.level[i] = (float) r(100) / 99.f;
				q.gate = lane.gate[i] = r(2) > 0;
				q.trig = lane.trig[i] = (uint8_t) r(256);
				q.table = (int8_t) (r(kTables + 1) - 1);
				q.tableRow = (int8_t) (r(kSteps + 1) - 1);
				lane.pitch[i] = (float) (r(200) - 100) / 10.f;
				for (View::ModView& mod : q.mod) {
					const View::ModView z = {(float) r(300), (float) (r(300) - 100), (float) r(100) / 99.f, (float) r(100) / 99.f};
					mod = z;
				}
			}
			look.screen.lane(lane);
			look.screen.trace(v);
			StepShown step = StepShown();
			step.phrase = (uint8_t) r(256);
			step.row = (uint8_t) r(256);
			look.screen.step(step);
			look.screen.draw(look.ed, v, look.ms += r(60));
			const Screen::Hit h = look.screen.hitAt(r(SW), r(SH));
			if (h.kind == Screen::Hit::CELL && !look.ed.hasSelection() && !look.ed.picking)
				look.ed.clickCell(h.a, h.b);
			else if (h.kind == Screen::Hit::SCREEN)
				look.ed.go((ScreenId) h.a);
			else if (h.kind == Screen::Hit::INSTRUMENT)
				look.ed.clickInstrument(h.a);
		}
	}
	CHECK(true);
}

TEST(screen_place_from_a_patch) { // what a saved patch says is put within bounds
	Random r(9);
	for (int seed = 1; seed <= 30; seed++) {
		Look look(randomSong(seed));
		for (int s = 0; s < kScreens; s++)
			look.ed.putCursor((ScreenId) s, r(2000) - 1000, r(2000) - 1000);
		for (int s = 0; s < kScreens; s++)
			look.show((ScreenId) s);
		look.ed.putCursor(SCREEN_PHRASE, 7, 2);
		look.show(SCREEN_PHRASE);
		CHECK_EQ(look.ed.cursor().row, 7);
		CHECK_EQ(look.ed.cursor().col, 2);
		look.ed.reset();
		CHECK_EQ((int) look.ed.screen, (int) SCREEN_SONG);
		CHECK_EQ(look.ed.cursor().row + look.ed.cursor().col + look.ed.track + look.ed.phrase, 0);
	}
}
