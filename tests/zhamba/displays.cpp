// What the displays show, read back from the picture itself.
#include "../../src/zhamba/ui/Example.hpp"
#include "../../src/zhamba/ui/Font.hpp"
#include "../../src/zhamba/ui/Layout.hpp"
#include "../../src/zhamba/ui/Screen.hpp"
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
				if (!cmd || !commandReadsSource(cmd))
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
		const bool filled = look.count(v.x + v.w - 11, v.y + PAD + 1 + i * ROW, 11, 5, look.screen.colours().inst[i]) == 55;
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

TEST(screen_logic_centre_names_its_sources) {
	Look look;
	const Area &x = kViews[DISPLAY_X], &y = kViews[DISPLAY_Y];
	look.ed.sourceX = 3;
	look.ed.sourceY = SOURCE_A + 1;
	look.view.sources[3].inst = 5;
	look.view.sources[3].on = true;
	look.view.sources[3].note = kMiddleC;
	look.draw();
	const Palette p = look.screen.colours();
	CHECK(look.written("X", x.x + 2, x.y + 6));
	CHECK(look.written("Y", y.x + 2, y.y + 6));
	CHECK(look.count(x.x + x.w - 7, x.y + 11, 7, 9, p.ink) > 0 && look.count(y.x + y.w - 7, y.y + 11, 7, 9, p.ink) > 0); // which source
	CHECK(look.at(x.x, x.y) == p.inst[5]); // filled in the colour of its instrument while it sounds
	CHECK(look.at(y.x, y.y) == p.band);
	auto says = [&](const Area& a, const std::string& word) { // in small letters above it
		std::vector<Colour> want(a.w * a.h, p.bg), is;
		drawSmall(&want[0], a.w, a.h, word, a.w - smallWidth(word), 1, p.mid);
		bool same = smallWidth(word) <= a.w - 12;
		for (int j = 0; j < 9; j++)
			for (int i = 11; i < a.w; i++)
				same = same && look.at(a.x + i, a.y + j) == want[j * a.w + i];
		return same;
	};
	CHECK(says(x, "TRK")); // its number isn't an instrument's
	CHECK(says(y, "IN"));
	look.view.sources[3].on = false;
	look.draw();
	CHECK(look.at(x.x, x.y) == p.band);
	CHECK(look.count(x.x, x.y, 11, x.h, p.inst[5]) > 0); // and in its letter when it is silent
}
TEST(screen_logic_centre_draws_what_was_compared) {
	Look look;
	const Area& v = kViews[DISPLAY_LOGIC];
	LaneRow l = LaneRow();
	const LaneRow::Compared x = {60.f, true, 1, 0, 2}, y = {50.f, true, 1, 1, 4};
	l.compared[0] = x;
	l.compared[1] = y;
	l.on[RESULT_MAX] = true;
	look.ed.sourceX = 0;
	look.ed.sourceY = 1;
	look.view.playing = true;
	look.view.sources[SOURCE_MAX].on = true;
	for (int n = 0; n < 300; n++)
		look.screen.lane(l);
	for (int n = 0; n < 100; n++)
		look.draw();
	const Palette p = look.screen.colours();
	const int line = 14, top = v.h - 1 - kResults * line; // the gates' rows, and where they begin
	auto height = [&](Colour c) { // of the letter that rides on the line
		for (int j = 0; j < top; j++)
			if (look.at(v.x + v.w - 1, v.y + j) == c)
				return j;
		return -1;
	};
	CHECK(height(p.inst[2]) >= 0);
	CHECK(height(p.inst[2]) + 11 < height(p.inst[4]));
	const char* const digits[kResults] = {"8", "9", "E", "F"};
	for (int i = 0; i < kResults; i++) {
		CHECK(look.written(digits[i], v.x + v.w - 9, v.y + top + 1 + i * line + 2));
		CHECK_EQ(look.at(v.x + v.w - 11, v.y + top + 1 + i * line) == p.mark, i == RESULT_MAX);
	}
}
TEST(lamps_show_the_sources_and_what_comes_of_them) {
	Look look;
	Lamps lamps;
	View& v = look.view;
	look.ed.sourceX = 2;
	look.ed.sourceY = SOURCE_A;
	double now = 1000.;
	auto wait = [&](double ms) {
		for (const double end = now + ms; now < end;)
			lamps.update(look.ed, v, now += 16.);
	};
	wait(1000.);
	std::vector<int> lit;
	for (int i = 0; i < Lamps::kLamps; i++)
		if (lamps[i].light > .01f)
			lit.push_back(i);
	CHECK_EQ(lit, (std::vector<int>{2, Lamps::PLACES + 8})); // only the two that are chosen
	v.sources[5].strikes++; // a note on another track
	v.sources[5].inst = 1;
	wait(16.);
	CHECK(lamps[5].light > .25f && lamps[5].light < lamps[2].light);
	CHECK(lamps[5].colour == palette(0).inst[1]);
	wait(1000.);
	CHECK(lamps[5].light < .01f);
	v.sources[2].on = true;
	wait(500.);
	CHECK(lamps[2].light > .8f);
}
TEST(lamps_beside_the_jacks_show_what_is_at_the_jacks) {
	Look look;
	Lamps lamps;
	View& v = look.view;
	double now = 1000.;
	auto wait = [&](double ms) {
		for (const double end = now + ms; now < end;)
			lamps.update(look.ed, v, now += 16.);
	};
	const int volts = Lamps::VOLTS + RESULT_MAX, gate = Lamps::GATES + RESULT_MAX;
	v.volts[RESULT_MAX] = .5f; // a patch that was opened: nothing has changed
	wait(16.);
	CHECK(lamps[volts].light < .3f);
	for (int k = 0; k < kSources; k++) { // notes that leave the jacks as they are light none of their lamps
		v.sources[k].strikes++;
		v.sources[k].on = true;
		v.sources[k].level = 1.f;
	}
	wait(16.);
	for (int k = Lamps::VOLTS; k < Lamps::kLamps; k++)
		CHECK(lamps[k].light < .3f);
	v.volts[RESULT_MAX] = 2.f;
	wait(16.);
	CHECK(lamps[volts].light > .95f);
	wait(1000.);
	CHECK(lamps[volts].light > .3f && lamps[volts].light < .5f);
	const Colour above = lamps[volts].colour;
	v.volts[RESULT_MAX] = -2.f;
	wait(16.);
	CHECK(lamps[volts].colour != above);
	v.volts[RESULT_MAX] = 0.f;
	wait(1500.);
	CHECK(lamps[volts].light < .01f);
	v.gate[RESULT_MAX] = 10.f;
	v.rises[RESULT_MAX]++;
	wait(16.);
	CHECK(lamps[gate].light > .95f);
	wait(1000.);
	CHECK_NEAR(lamps[gate].light, .7, 1e-3);
	v.rises[RESULT_MAX]++; // struck again
	wait(16.);
	CHECK(lamps[gate].light > .95f);
	v.gate[RESULT_MAX] = 0.f;
	wait(500.);
	CHECK(lamps[gate].light < .01f);
	v.rises[RESULT_MAX]++; // a trigger that was over before the picture was drawn
	wait(16.);
	CHECK(lamps[gate].light > .95f);
}
TEST(lamps_beside_the_jacks_follow_a_song) { // whatever plays, a lamp gets brighter only when its jack has changed
	for (int seed = 1; seed <= 12; seed++) {
		Random r(seed);
		Look look(randomSong(seed));
		Player player;
		player.setSampleRate(48000.f);
		player.setSong(look.doc.song());
		player.send(Message::PLAY, PLAY_SONG, 0, 0);
		Lamps lamps;
		Inputs in;
		float light[Lamps::kLamps] = {}, volts[kResults] = {};
		uint8_t rises[kResults] = {};
		bool ok = true;
		for (int n = 0; n < 600; n++) {
			if (!r(100)) {
				in.x = (uint8_t) Lamps::sourceAt(r(Lamps::PLACES));
				in.y = (uint8_t) Lamps::sourceAt(r(Lamps::PLACES));
			}
			for (int k = 0; k < 533; k++)
				player.process(in);
			const View& v = player.view();
			lamps.update(look.ed, v, 1000. + n * 11.1);
			for (int k = 0; k < kResults; k++) {
				const int a = Lamps::VOLTS + k, b = Lamps::GATES + k;
				ok = ok && (lamps[a].light <= light[a] + 1e-4f || v.volts[k] != volts[k]) && (lamps[b].light <= light[b] + 1e-4f || v.rises[k] != rises[k]);
				ok = ok && (lamps[b].light >= .7f || v.gate[k] == 0.f);
				volts[k] = v.volts[k];
				rises[k] = v.rises[k];
				light[a] = lamps[a].light;
				light[b] = lamps[b].light;
			}
		}
		CHECK(ok);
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

// All that the line at the foot ever says of a command has room there.
TEST(screen_line_at_the_foot_is_long_enough) {
	Look look;
	Editor& ed = look.ed;
	std::string longest;
	auto see = [&]() {
		if (smallWidth(ed.info()) > smallWidth(longest))
			longest = ed.info();
	};
	const int off = Song::step(0, 0) + 3;
	for (int k = 0; k < 8; k++)
		look.doc.set(Song::inst(0, INST_NAME) + k, 'W');
	ed.screen = SCREEN_PHRASE;
	ed.putCursor(SCREEN_PHRASE, 0, 3);
	for (int c = 1; c < kCommands; c++) {
		look.doc.set(off, c);
		for (int pair = 0; pair < (commandReadsSource(c) ? 4 : 1); pair++) {
			ed.sourceX = pair & 1 ? SOURCE_A + 3 : 0;
			ed.sourceY = pair & 2 ? SOURCE_A + 3 : 4;
			for (int v = 0; v < 256; v++) {
				look.doc.set(off + 1, v);
				see();
			}
		}
	}
	look.doc.finish();
	ed.keyDown(KEY_EDIT, 1.);
	ed.keyDown(KEY_UP, 1.);
	CHECK(ed.picking);
	for (ed.pickX = 0; ed.pickX < Editor::pickColumns(); ed.pickX++)
		for (ed.pickY = 1; Editor::pickColumn(ed.pickX)[ed.pickY]; ed.pickY++)
			see();
	ed.pickX = 0;
	ed.pickY = 1;
	if (smallWidth(longest) > END - CX)
		std::printf("  %d of %d: %s\n", smallWidth(longest), END - CX, longest.c_str());
	CHECK(smallWidth(longest) <= END - CX);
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
	bool dark = true;
	for (int seed = 1; seed <= 24; seed++) {
		Random r(seed);
		Look look(randomSong(seed));
		Lamps lamps;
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
				const View::TrackView q = {r(2) > 0, (uint8_t) r(256), (uint8_t) r(kChains), (uint8_t) r(kSteps), (uint8_t) r(kPhrases), (uint8_t) r(kSteps), (uint8_t) (r(4) ? r(kInstruments) : kNone), (int16_t) (r(2) ? r(258) - 2 : (int) Engine::CUE_NONE)};
				t = q;
			}
			LaneRow lane;
			for (int i = 0; i < kInstruments; i++) {
				View::VoiceView& q = v.voices[i];
				for (float& o : q.out)
					o = (float) (r(200) - 100) / 10.f;
				for (LaneRow::Note& n : lane.notes[i]) {
					n.level = (float) r(100) / 99.f;
					n.pitch = (float) (r(200) - 100) / 10.f;
					n.gate = r(2) > 0;
					n.trig = (uint8_t) r(256);
				}
				q.level = lane.notes[i][0].level;
				q.gate = lane.notes[i][0].gate;
				q.trig = lane.notes[i][0].trig;
				q.table = (int8_t) (r(kTables + 1) - 1);
				q.tableRow = (int8_t) (r(kSteps + 1) - 1);
				for (View::ModView& mod : q.mod) {
					const View::ModView z = {(float) r(300), (float) (r(300) - 100), (float) r(100) / 99.f, (float) r(100) / 99.f};
					mod = z;
				}
			}
			for (int k = 0; k < kSources; k++) {
				const View::SourceView q = {(float) (r(400) - 200), (float) (r(400) - 200), (float) r(100) / 99.f, r(2) > 0, (uint8_t) r(256), (uint8_t) (r(4) ? r(kInstruments) : kNone)};
				v.sources[k] = q;
			}
			for (LaneRow::Compared& q : lane.compared) {
				const LaneRow::Compared z = {(float) (r(400) - 200), r(2) > 0, (uint8_t) r(256), (uint8_t) Lamps::sourceAt(r(Lamps::PLACES)), (uint8_t) (r(4) ? r(kInstruments) : kNone)};
				q = z;
			}
			for (int k = 0; k < kResults; k++) {
				lane.strikes[k] = (uint8_t) r(256);
				v.volts[k] = (float) (r(200) - 100) / 10.f;
				v.gate[k] = 10.f * (float) r(2);
				v.rises[k] = (uint8_t) r(256);
				lane.on[k] = r(2) > 0;
			}
			look.ed.sourceX = Lamps::sourceAt(r(Lamps::PLACES));
			look.ed.sourceY = Lamps::sourceAt(r(Lamps::PLACES));
			lamps.update(look.ed, v, look.ms);
			for (int k = 0; k < Lamps::kLamps; k++)
				dark = dark && lamps[k].light >= 0.f && lamps[k].light <= 1.f;
			for (int k = r(9); k >= 0; k--)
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
	CHECK(dark);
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

// ---- The mouse.

TEST(a_click_on_a_letter_takes_that_letter) {
	Look look;
	look.show(SCREEN_INST);
	const Editor::Fields f = look.ed.fields();
	int letters = 0;
	for (int r = 0; r < (int) f.size(); r++)
		for (int c = 0; c < (int) f[r].size(); c++) {
			if (f[r][c].type != Editor::Field::CHAR)
				continue;
			letters++;
			int across = 0;
			for (int y = 0; y < SH && !across; y++)
				for (int x = 0; x < SW; x++) {
					const Screen::Hit h = look.screen.hitAt(x, y);
					across += h.kind == Screen::Hit::CELL && h.a == r && h.b == c;
				}
			CHECK_EQ(across, 8); // as wide as it is drawn: the next one starts right after it
		}
	CHECK(letters > 8);
}

TEST(the_command_list_takes_clicks_and_hides_the_rest) {
	Look look;
	look.ed.go(SCREEN_PHRASE);
	look.ed.putCursor(SCREEN_PHRASE, 1, 3);
	look.draw().press(KEY_EDIT);
	look.ed.keyDown(KEY_EDIT, look.ms / 1000. + 1.);
	look.ed.keyDown(KEY_DOWN, look.ms / 1000. + 1.);
	CHECK(look.ed.picking);
	look.draw();
	size_t names = 0;
	for (int x = 0; x < Editor::pickColumns(); x++)
		for (const char* const* name = Editor::pickColumn(x) + 1; *name; name++) // the first is the heading
			names++;
	CHECK_EQ(look.places(Screen::Hit::PICK).size(), names);
	CHECK_EQ(look.places(Screen::Hit::CELL).size(), 0u);
	look.ed.keyUp(KEY_DOWN);
	look.ed.keyUp(KEY_EDIT);
	look.draw();
	CHECK_EQ(look.places(Screen::Hit::PICK).size(), 0u);
	CHECK(look.places(Screen::Hit::CELL).size() > 16);
}

// The browser's picture and the Library's are drawn once, from a widget without a module.
TEST(screen_the_example_is_full_and_always_the_same) {
	Screen one, two, empty;
	const Example a(one), b(two);
	CHECK(a.view.playing);
	CHECK(a.view.mode == PLAY_SONG);
	one.draw(a.editor, a.view, 1000.);
	two.draw(b.editor, b.view, 1000.);
	Document nothing;
	empty.draw(Editor(nothing), View(), 1000.);
	CHECK(std::equal(one.pixels(), one.pixels() + SW * SH, two.pixels()));
	int sounding = 0;
	for (const View::VoiceView& v : a.view.voices)
		sounding += v.trig > 0;
	CHECK_EQ(sounding, 12); // every instrument has played
	for (int d = 0; d < kDisplays; d++) { // and every display has something to say, except the two inputs with nothing patched
		const Area& v = kViews[d];
		int other = 0;
		for (int y = v.y; y < v.y + v.h; y++)
			for (int x = v.x; x < v.x + v.w; x++)
				other += one.pixels()[y * SW + x] != empty.pixels()[y * SW + x];
		CHECK_EQ(other > v.w * v.h / 50, d != 2 && d != 3);
	}
}
