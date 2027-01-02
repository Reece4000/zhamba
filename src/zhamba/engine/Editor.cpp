#include "Editor.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>

namespace zhamba {

const char* const kThemeNames[kThemes] = {"WINE", "NAVY", "LAGOON", "AMBER", "PAPER", "MONO"};

static const char* const kClocks[] = {"4 PPQN", "8 PPQN", "12 PPQN", "24 PPQN"};
static const char* const kRuns[] = {"TRIGGER", "GATE"};
static const char* const kRanges[] = {"0-10V", ZH_PLUSMINUS "5V"};
static const char* const kShortRanges[] = {"0-10", ZH_PLUSMINUS "5"};
static const char* const kKeyNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char* const kDests[] = {"PITCH", "VEL", "MOD", "CC1", "CC2", "CC3", "CC4"};
static const char* const kTypes[] = {"---", "AHD", "ADSR", "LFO"};
static const char* const kShapes[] = {"SIN", "TRI", "DOWN", "UP", "SQR", "RND"};
static const char* const kTrigs[] = {"FREE", "RETR", "ONCE"};
static const char* const kInputs[] = {"A", "B", "C", "D"};
static const char* const kAfterGate[] = {"HOLD", "GATE"};
static const char* const kVoiceCounts[kVoices + 1] = {"AUTO", "1", "2", "3", "4", "5", "6", "7", "8"};
static const int kSpacings[] = {1, 2, 3, 4, 6, 8}; // of notes that are filled in
static const char* const kOnOff[] = {"OFF", "ON"};
static const int kInstrumentStep = 4; // a large step: 16 would be past all twelve
static const char* const kOctaves[] = {"V/OCT", "1 OCT", "2 OCT", "3 OCT", "4 OCT", "5 OCT"};
static const char* const kScaleNames[] = {"CHROMATIC", "MAJOR", "MINOR", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYDIAN", "LOCRIAN", "HARM MINOR", "MELO MINOR",
	"PENTA MAJOR", "PENTA MINOR", "BLUES", "WHOLE TONE"};

// The commands as they lie in the list of all of them: a column for each kind.
static const char* const kPick[5][9] = {
	{"PITCH", "ARP", "CHD", "OFS", "SLD", "VIB", "TSP", nullptr},
	{"PLAY", "CHA", "DEL", "KIL", "RET", "REP", "RND", "INS", nullptr},
	{"OUTPUT", "VEL", "MOD", "CC1", "CC2", "CC3", "CC4", nullptr},
	{"SONG", "HOP", "GRV", "TBL", "TMP", nullptr},
	{"INPUT", "NTE", "INP", "IFH", "JMP", "HLD", "REV", nullptr},
};

template <typename T>
static T clamp(T v, T lo, T hi) { return v < lo ? lo : v > hi ? hi : v; }
static std::string format(const char* f, ...) __attribute__((format(printf, 1, 2)));
static std::string format(const char* f, ...) {
	char s[160];
	va_list a;
	va_start(a, f);
	std::vsnprintf(s, sizeof s, f, a);
	va_end(a);
	return s;
}
static std::string counted(int n, const char* word) { return format("%d %s%s", n, word, n == 1 ? "" : "s"); }
// a number with a sign and no more digits than it needs
static std::string plus(double v, int digits) {
	std::string s = format("%.*f", digits, v);
	if (s.find('.') != std::string::npos) {
		while (s.back() == '0')
			s.pop_back();
		if (s.back() == '.')
			s.pop_back();
	}
	if (s == "-0")
		s = "0";
	return v > 0 && s != "0" ? "+" + s : s;
}

int Editor::pickColumns() { return 5; }
const char* const* Editor::pickColumn(int x) { return kPick[x]; }
static int pickLength(int x) {
	int n = 0;
	while (kPick[x][n + 1])
		n++;
	return n;
}

// The map: PROJECT, GROOVE and MODS above SONG, CHAIN, PHRASE, INST and TABLE.
int Editor::leadsTo(ScreenId from, Key k) {
	static const signed char map[kScreens][4] = {
		// left, down, up, right
		{-1, -1, SCREEN_PROJECT, SCREEN_CHAIN},
		{SCREEN_SONG, -1, SCREEN_PROJECT, SCREEN_PHRASE},
		{SCREEN_CHAIN, -1, SCREEN_GROOVE, SCREEN_INST},
		{SCREEN_PHRASE, -1, SCREEN_MODS, SCREEN_TABLE},
		{SCREEN_INST, -1, SCREEN_MODS, -1},
		{-1, SCREEN_SONG, -1, SCREEN_GROOVE},
		{SCREEN_PROJECT, SCREEN_PHRASE, -1, SCREEN_MODS},
		{SCREEN_GROOVE, SCREEN_INST, -1, -1},
	};
	return k <= KEY_RIGHT ? map[from][k] : -1;
}

// ---- Where things are.

int Editor::rows() const { return screen == SCREEN_SONG ? kSongRows : kSteps; }
int Editor::columns() const {
	switch (screen) {
		case SCREEN_SONG: return kTracks;
		case SCREEN_CHAIN: return 2;
		case SCREEN_PHRASE: return 9;
		case SCREEN_TABLE: return 8;
		default: return 1;
	}
}

Editor::Cell Editor::cell(int row, int col) const {
	Cell c = {0, TICKS};
	switch (screen) {
		case SCREEN_SONG: c.off = Song::row(row, col); c.kind = CHAIN; break;
		case SCREEN_CHAIN: c.off = Song::chain(chain, row) + col; c.kind = col ? TSP : PHRASE; break;
		case SCREEN_PHRASE: c.off = Song::step(phrase, row) + col; c.kind = col == 0 ? NOTE : col == 1 ? VEL : col == 2 ? INST : col % 2 ? CMD : VALUE; break;
		case SCREEN_TABLE: c.off = Song::table(table, row) + col; c.kind = col == 0 ? TSP : col == 1 ? VEL : col % 2 ? VALUE : CMD; break;
		default: c.off = Song::groove(groove, row); break;
	}
	return c;
}

static Editor::Field number(int off, const char* label, int x, int min, int max, int def, Editor::Field::Type type = Editor::Field::NUMBER) {
	Editor::Field f = {off, type, label, x, min, max, def, nullptr, -1};
	return f;
}
template <int N>
static Editor::Field list(int off, const char* label, int x, const char* const (&names)[N], int def = 0) {
	Editor::Field f = {off, Editor::Field::LIST, label, x, 0, N - 1, def, names, -1};
	return f;
}

Editor::Fields Editor::fields() const {
	Fields f;
	auto row = [&](std::vector<Field> r) { f.push_back(r); };
	if (screen == SCREEN_INST) {
		const int i = Song::inst(inst);
		std::vector<Field> name;
		for (int n = 0; n < 8; n++)
			name.push_back(number(i + INST_NAME + n, "NAME", 62 + n * 8, 0, 0, ' ', Field::CHAR));
		name.push_back(list(i + INST_VOICES, "VOICES", 246, kVoiceCounts));
		row(name);
		row({number(i + INST_TRANSPOSE, "TRANSPOSE", 62, -60, 60, 0, Field::TRANSPOSE), number(i + INST_GATE, "GATE", 220, 0, 255, 0, Field::GATE)});
		row({number(i + INST_TABLE, "TABLE", 62, 0, kTables - 1, inst, Field::TABLE), number(i + INST_TABLE_SPEED, "TABLE SPEED", 220, 0, 255, 1)});
		row({number(i + INST_ARP_SPEED, "ARP SPEED", 62, 1, 255, 1), list(i + INST_VEL, "VEL", 220, kAfterGate)});
		for (int c = 0; c < kCcs; c++) {
			std::vector<Field> r;
			const int o = Song::cc(inst, c, 0);
			for (int n = 0; c && n < 6; n++)
				r.push_back(number(o + n, "NAME", 40 + n * 8, 0, 0, ' ', Field::CHAR));
			r.push_back(list(o + CC_RANGE, "RANGE", 96, kRanges));
			r.push_back(number(o + CC_VALUE, "VALUE", 146, 0, 255, 0));
			for (Field& q : r)
				q.cc = c;
			row(r);
		}
	}
	else if (screen == SCREEN_MODS) {
		for (int k = 0; k < kMods; k++) {
			const int o = Song::mod(inst, k, 0), x = 119, wide = 92, narrow = 46;
			row({list(o, "TYPE", x, kTypes), list(o + 1, "TO", x + wide, kDests), number(o + 2, "AMOUNT", x + 2 * wide, -127, 127, 127, Field::AMOUNT)});
			switch (at(o)) {
				case MOD_AHD: row({number(o + 3, "ATTACK", x, 0, 255, 0), number(o + 4, "HOLD", x + wide, 0, 255, 0), number(o + 5, "DECAY", x + 2 * wide, 0, 255, 12)}); break;
				case MOD_ADSR:
					row({number(o + 3, "ATTACK", x, 0, 255, 0), number(o + 4, "DECAY", x + narrow, 0, 255, 12), number(o + 5, "SUSTAIN", x + 2 * narrow, 0, 255, 128),
						number(o + 6, "RELEASE", x + 3 * narrow, 0, 255, 12)});
					break;
				case MOD_LFO: row({list(o + 3, "SHAPE", x, kShapes), number(o + 4, "STEPS", x + wide, 1, 255, 16), list(o + 5, "TRIG", x + 2 * wide, kTrigs)}); break;
				default: row({});
			}
		}
	}
	else if (screen == SCREEN_PROJECT) {
		const int j = Song::PROJ, x = 84;
		row({number(j + PROJ_TEMPO, "TEMPO", x, kMinTempo, kMaxTempo, 120, Field::TEMPO)});
		row({number(j + PROJ_TRANSPOSE, "TRANSPOSE", x, -60, 60, 0, Field::TRANSPOSE)});
		row({list(j + PROJ_KEY, "KEY", x, kKeyNames), list(j + PROJ_SCALE, "SCALE", x + 28, kScaleNames)});
		row({number(j + PROJ_QUANTIZE, "LIVE QUANTIZE", x, 0, 255, 0, Field::QUANTIZE)});
		row({list(j + PROJ_CLOCK, "CLOCK IN", x, kClocks)});
		row({list(j + PROJ_RUN, "RUN IN", x, kRuns)});
		std::vector<Field> inputs;
		for (int k = 0; k < 4; k++)
			inputs.push_back(list(j + PROJ_RANGE + k, "INPUTS", x + 8 + 51 * k, kShortRanges));
		row(inputs);
		row({list(j + PROJ_REC_PITCH, "PITCH", x + 27, kInputs), list(j + PROJ_REC_GATE, "GATE", x + 71, kInputs, 1), number(j + PROJ_REC_VEL, "VEL", x + 111, 0, 3, kNone, Field::REC_VEL)});
		row({list(j + PROJ_REC_RANGE, "RECORD RANGE", x, kOctaves)});
		row({list(j + PROJ_PREVIEW, "NOTE PREVIEW", x, kOnOff, 1)});
		row({list(j + PROJ_THEME, "THEME", x, kThemeNames)});
		row({number(-1, "NEW SONG", x, 0, 0, 0, Field::NEW_SONG)});
	}
	return f;
}

Editor::Field Editor::field() const {
	const Fields f = fields();
	const std::vector<Field>& r = f[std::min<size_t>(cursor().row, f.size() - 1)];
	return r[std::min<size_t>(cursor().col, r.size() - 1)];
}

Editor::Box Editor::selection() const {
	const Box b = {std::min(sel.r0, sel.r1), std::min(sel.c0, sel.c1), std::max(sel.r0, sel.r1), std::max(sel.c0, sel.c1)};
	return b;
}

// ---- Keys.

void Editor::message(Message::Type t, int a, int b, int c, int d, int e) {
	const Message m = {t, (int16_t) a, (int16_t) b, (int16_t) c, (int16_t) d, (int16_t) e};
	if (send)
		send(m);
}

void Editor::keyDown(Key k, double time) {
	if (isHeld(k))
		return;
	held |= 1 << k;
	now = time;
	press(k);
	mendGroove();
}

void Editor::press(Key k) {
	switch (k) {
		case KEY_EDIT:
			if (isHeld(KEY_SHIFT) && cloned) // twice: what is in it as well
				return cloneDeeper();
			if (isHeld(KEY_SHIFT) && selecting)
				return selFresh ? clone() : interpolate();
			if (isHeld(KEY_SHIFT))
				return paste();
			if (isHeld(KEY_OPTION))
				return cut();
			edit();
			return previewStep();
		case KEY_OPTION:
			if (isHeld(KEY_EDIT)) {
				stopPreview();
				picking = false; // the list closes, and the command is deleted
				return cut();
			}
			if (isHeld(KEY_SHIFT))
				return select();
			if (selecting) { // it ends when the key comes up, unless an arrow fills it
				if (!filling.on)
					copy();
				leaving = true;
			}
			return;
		case KEY_SHIFT:
			if (leaving)
				endSelection();
			if (isHeld(KEY_OPTION) && !selecting) {
				muteHeld = true;
				muteBefore = muted;
				soloBefore = solo;
				muted ^= 1 << track;
				solo = -1;
				sendMute();
			}
			return;
		case KEY_PLAY:
			if (leaving)
				endSelection();
			if (isHeld(KEY_SHIFT) && isHeld(KEY_OPTION)) {
				muteHeld = false;
				muted = 0;
				solo = -1;
				return sendMute();
			}
			if (isHeld(KEY_OPTION)) {
				muteHeld = true;
				muteBefore = muted;
				soloBefore = solo;
				solo = solo == track ? -1 : track;
				muted = solo < 0 ? 0 : 255 & ~(1 << track);
				return sendMute();
			}
			if (isHeld(KEY_EDIT)) {
				unfresh();
				stopPreview();
				if (screen == SCREEN_INST || screen == SCREEN_MODS || screen == SCREEN_TABLE)
					return preview();
				return toggleArm();
			}
			if (isHeld(KEY_LEFT) && screen == SCREEN_SONG && !isHeld(KEY_SHIFT))
				return playRow();
			return play(isHeld(KEY_SHIFT));
		default: arrow(k, false);
	}
}

void Editor::keyUp(Key k) {
	if (!isHeld(k))
		return;
	held &= ~(1 << k);
	if (k == KEY_EDIT) {
		fresh = false;
		stopPreview();
		if (picking)
			endPick();
	}
	// Option let go first keeps a mute or a solo; the other key let go first takes it back
	if (muteHeld && (k == KEY_SHIFT || k == KEY_PLAY)) {
		if (isHeld(KEY_OPTION)) {
			muted = muteBefore;
			solo = soloBefore;
			sendMute();
		}
		muteHeld = false;
	}
	if (k == KEY_OPTION) {
		muteHeld = false;
		if (leaving)
			endSelection();
	}
	if (k == KEY_SHIFT)
		selFresh = cloned = copied = false;
	if (!held)
		doc.finish();
}

void Editor::keyRepeat(Key k) {
	if (k > KEY_RIGHT || !isHeld(k) || (k == KEY_LEFT && rowSent))
		return;
	arrow(k, true);
	mendGroove();
}

void Editor::releaseAll() {
	for (int k = 0; k < kKeys; k++)
		keyUp((Key) k);
}

void Editor::arrow(Key k, bool repeated) {
	const int dx = k == KEY_LEFT ? -1 : k == KEY_RIGHT ? 1 : 0, dy = k == KEY_UP ? -1 : k == KEY_DOWN ? 1 : 0;
	fresh = wiping = false;
	if (picking)
		return movePick(dx, dy);
	if (isHeld(KEY_EDIT)) {
		if (selecting)
			return shift(dx, dy);
		uint8_t was[9];
		const uint8_t* step = doc.song().b + Song::step(phrase, cursors[SCREEN_PHRASE].row);
		std::memcpy(was, step, sizeof was);
		change(dx, -dy);
		if (picking || std::memcmp(was, step, sizeof was))
			previewStep();
		return;
	}
	if (isHeld(KEY_SHIFT) && !selecting) {
		const int to = leadsTo(screen, k);
		if (k == KEY_LEFT && screen == SCREEN_SONG && !repeated)
			return toggleLive();
		if (repeated || to < 0)
			return;
		if (screen <= SCREEN_PHRASE)
			follow();
		return go((ScreenId) to);
	}
	if (isHeld(KEY_OPTION) && selecting) {
		if (canFill()) {
			if (!repeated)
				fillSelection(dx, dy);
			return;
		}
		endSelection();
	}
	if (isHeld(KEY_OPTION) && screen == SCREEN_SONG && dx) {
		if (!repeated)
			soloSide(dx);
		return;
	}
	if (isHeld(KEY_OPTION))
		return jump(dx, dy);
	if (!repeated) {
		leftFrom = k == KEY_LEFT ? cursor().col : -1;
		rowSent = false;
	}
	move(dx, dy);
}

// ---- Moving about.

void Editor::move(int dx, int dy) {
	filling = Filling();
	Cursor& c = cursor();
	if (isGrid()) {
		const int n = rows();
		if (selecting && dx && selMode) // from here on it is cells again
			sel.c0 = c.col;
		if (selecting && dy && selMode) // whole rows stay whole
			c.row = sel.r1;
		c.row = screen == SCREEN_SONG || selecting ? clamp(c.row + dy, 0, n - 1) : (c.row + dy + n) % n;
		c.col = clamp(c.col + dx, 0, columns() - 1);
		if (screen == SCREEN_SONG) {
			track = c.col;
			scroll();
		}
		if (selecting) {
			selFresh = false;
			sel.r1 = c.row;
			if (dx || !selMode) {
				sel.c1 = c.col;
				selMode = 0;
			}
		}
		return follow();
	}
	const Fields f = fields();
	c.col = std::min<int>(c.col, (int) f[c.row].size() - 1);
	if (dy) {
		const int x = f[c.row][c.col].x, end = (int) f.size() - 1;
		int r = clamp(c.row + dy, 0, end);
		while (f[r].empty() && r > 0 && r < end)
			r += dy;
		if (!f[r].empty()) {
			int best = 0;
			for (int i = 1; i < (int) f[r].size(); i++)
				if (std::abs(f[r][i].x - x) < std::abs(f[r][best].x - x))
					best = i;
			c.row = r;
			c.col = best;
		}
	}
	c.col = clamp(c.col + dx, 0, (int) f[c.row].size() - 1);
}

void Editor::scroll() {
	const int r = cursors[SCREEN_SONG].row;
	songTop = clamp(songTop, std::max(0, r - 15), std::min(r, kSongRows - 16));
}

// The path: what the screens to the right will show.
void Editor::follow() {
	if (screen == SCREEN_SONG) {
		const int v = at(Song::row(cursor().row, cursor().col));
		if (v != kNone) {
			chain = v;
			const int p = at(Song::chain(v, 0));
			if (p != kNone) {
				phrase = p;
				cursors[SCREEN_CHAIN].row = 0;
			}
		}
	}
	else if (screen == SCREEN_CHAIN) {
		const int v = at(Song::chain(chain, cursor().row));
		if (v != kNone)
			phrase = v;
	}
	else if (screen == SCREEN_PHRASE)
		pointInst();
}

// The instrument of the step under the cursor, or of the last one above it that names one. Tracks have none of their own.
void Editor::pointInst() {
	if (screen != SCREEN_PHRASE)
		return;
	const Cursor& c = cursor();
	int i = kNone;
	for (int r = c.row; i >= kInstruments && r >= 0; r--)
		i = at(Song::step(phrase, r) + 2);
	if (i < kInstruments) {
		inst = i;
		const int t = at(Song::inst(i, INST_TABLE));
		if (t < kTables)
			table = t;
	}
	if (c.col >= 3) {
		const int off = Song::step(phrase, c.row) + 3 + (c.col - 3) / 2 * 2;
		if (at(off) == CMD_TBL)
			table = at(off + 1) % kTables;
		if (at(off) == CMD_GRV)
			groove = at(off + 1) % kGrooves;
	}
}

void Editor::go(ScreenId to) {
	selecting = wiping = false;
	if (to == SCREEN_TABLE && screen == SCREEN_INST && at(Song::inst(inst, INST_TABLE)) < kTables)
		table = at(Song::inst(inst, INST_TABLE));
	screen = to;
	if (to == SCREEN_SONG) {
		cursor().col = track;
		scroll();
	}
	if (!isGrid()) {
		const Fields f = fields();
		cursor().row = std::min<int>(cursor().row, (int) f.size() - 1);
		if (f[cursor().row].empty())
			cursor().row--;
	}
}

// Option and the arrows: the next track, phrase, chain, instrument, table or groove.
void Editor::jump(int dx, int dy) {
	Cursor &song = cursors[SCREEN_SONG], &inChain = cursors[SCREEN_CHAIN];
	switch (screen) {
		case SCREEN_SONG:
			if (dy) {
				song.row = clamp(song.row + dy * 16, 0, kSongRows - 1);
				scroll();
				follow();
			}
			break;
		case SCREEN_CHAIN:
		case SCREEN_PHRASE:
			if (dx) {
				track = clamp(track + dx, 0, kTracks - 1);
				song.col = track;
				const int v = at(Song::row(song.row, track));
				if (v != kNone) {
					chain = v;
					int p = at(Song::chain(v, inChain.row));
					if (p == kNone) {
						inChain.row = 0;
						p = at(Song::chain(v, 0));
					}
					if (p != kNone)
						phrase = p;
				}
			}
			else if (screen == SCREEN_PHRASE) {
				const int r = inChain.row + dy;
				if (r >= 0 && r < kSteps && at(Song::chain(chain, r)) != kNone) {
					inChain.row = r;
					phrase = at(Song::chain(chain, r));
				}
			}
			else {
				const int r = clamp(song.row + dy, 0, kSongRows - 1), v = at(Song::row(r, track));
				if (v != kNone) {
					song.row = r;
					scroll();
					chain = v;
				}
			}
			pointInst();
			break;
		case SCREEN_INST:
		case SCREEN_MODS:
			inst = clamp(inst + dx + dy * kInstrumentStep, 0, kInstruments - 1);
			if (fields()[cursor().row].empty())
				cursor().row--;
			break;
		case SCREEN_TABLE: table = clamp(table + dx + dy * 16, 0, kTables - 1); break;
		case SCREEN_GROOVE: groove = clamp(groove + dx + dy * 16, 0, kGrooves - 1); break;
		default: break;
	}
}

void Editor::clickCell(int row, int col) {
	if (isGrid() ? row >= rows() || col >= columns() : row >= (int) fields().size() || col >= (int) fields()[row].size())
		return; // it was drawn before the screen changed
	selecting = wiping = fresh = false;
	cursor().row = row;
	cursor().col = col;
	if (screen == SCREEN_SONG)
		track = col;
	if (isGrid())
		follow();
}

void Editor::clickInstrument(int i) {
	inst = clamp(i, 0, kInstruments - 1);
	go(screen == SCREEN_MODS ? SCREEN_MODS : SCREEN_INST);
}

void Editor::songReplaced() {
	selecting = picking = fresh = wiping = false;
	if (!isGrid()) {
		if (fields()[cursor().row].empty())
			cursor().row--;
		return;
	}
	const Cell c = cell(cursor().row, cursor().col);
	if (c.kind != CMD && c.kind != VALUE && at(c.off) < kOff)
		last[c.kind] = at(c.off);
}

void Editor::putCursor(ScreenId s, int row, int col) {
	const ScreenId now = screen;
	screen = s;
	if (isGrid()) {
		cursor().row = clamp(row, 0, rows() - 1);
		cursor().col = clamp(col, 0, columns() - 1);
	}
	else {
		const Fields f = fields();
		cursor().row = clamp(row, 0, (int) f.size() - 1);
		if (f[cursor().row].empty())
			cursor().row--;
		cursor().col = clamp(col, 0, (int) f[cursor().row].size() - 1);
	}
	screen = now;
	if (s == SCREEN_SONG)
		scroll();
}

void Editor::reset() {
	screen = SCREEN_SONG;
	cursors[SCREEN_PROJECT] = Cursor();
	startAfresh();
	selecting = picking = fresh = wiping = false;
	muted = 0;
	solo = armed = -1;
	muteHeld = live = leaving = rowSent = false;
}

// ---- Edit.

void Editor::unfresh() {
	for (size_t k = fresh ? filled.size() : 0; k--;) // the edit may be closed by now
		set(filled[k].offset, filled[k].before);
	fresh = false;
}

// A command's value, to what the command takes. `was` is the command that the value was written for, if that is known.
void Editor::fit(int off, int was) {
	const int c = at(off), v = at(off + 1);
	if (!c)
		set(off + 1, 0);
	else if (commandReadsSource(c)) {
		if (was >= 0 && !commandReadsSource(was) && !isInput(v >> 4))
			set(off + 1, 0xa0);
		else if ((v & 15) > commandDigitMax(c))
			set(off + 1, v & 0xf0);
	}
	else if (v > commandMax(c))
		set(off + 1, 0);
}

void Editor::insertCommand(int off) {
	set(off, last[CMD]);
	set(off + 1, last[VALUE]);
	fit(off, lastOf);
}

void Editor::edit() {
	fill();
	if (fresh)
		filled = doc.since(freshAt);
}

void Editor::fill() {
	const int key = (screen * 256 + cursor().row) * 256 + cursor().col;
	const bool twice = now - tapped < .32 && tapCell == key;
	tapped = twice ? -1e9 : now;
	tapCell = key;
	if (!isGrid()) {
		if (field().type == Field::NEW_SONG) {
			if (wiping)
				newSong();
			wiping = !wiping;
		}
		return;
	}
	if (selecting)
		return;
	const Cell c = cell(cursor().row, cursor().col);
	const int v = at(c.off);
	if (c.kind == CMD ? !v : c.kind == VALUE ? !at(c.off - 1) : c.kind != TSP && v == kNone) {
		fresh = true;
		freshAt = doc.openLength();
	}
	if (twice) {
		const int n = unused(c.kind, c.off);
		if (n >= 0) {
			set(c.off, n);
			if (c.kind != VALUE)
				last[c.kind] = n;
			return follow();
		}
	}
	switch (c.kind) {
		case NOTE:
			if (v == kNone)
				insertNote(c.off);
			else if (v != kOff)
				last[NOTE] = v;
			pointInst();
			break;
		case INST:
			if (v == kNone)
				set(c.off, inst);
			else
				last[INST] = v;
			pointInst();
			break;
		case VEL:
			if (v == kNone)
				set(c.off, screen == SCREEN_TABLE ? 127 : last[VEL]);
			else
				last[VEL] = v;
			break;
		case CMD:
			if (!v)
				insertCommand(c.off);
			else {
				last[CMD] = lastOf = v;
				last[VALUE] = at(c.off + 1);
			}
			break;
		case VALUE:
			if (!at(c.off - 1))
				insertCommand(c.off - 1);
			else {
				last[VALUE] = v;
				lastOf = at(c.off - 1);
			}
			break;
		case CHAIN:
		case PHRASE:
		case TICKS:
			if (v == kNone)
				set(c.off, last[c.kind]);
			else
				last[c.kind] = v;
			follow();
			break;
		default: break;
	}
}

// A cell's value after a small step (dx) or a large one (dy), for a single cell and for a selection alike. -1: it doesn't go there.
int Editor::stepped(const Cell& c, int dx, int dy) const {
	const int v = at(c.off);
	int max = kOff;
	switch (c.kind) {
		case NOTE: {
			if (v >= kNotes)
				return -1;
			int n = v + dy * 12;
			if (dx) { // the next note of the scale
				const int mask = kScaleList[at(Song::proj(PROJ_SCALE)) % kScales].mask, key = at(Song::proj(PROJ_KEY));
				do
					n += dx;
				while (n >= 0 && n < kNotes && !(mask >> ((n - key + 12) % 12) & 1));
			}
			return n < 0 || n >= kNotes ? -1 : n;
		}
		case TSP: return clamp(s8((uint8_t) v) + dx + dy * 12, -128, 127) & 255;
		case VALUE: {
			const int cmd = at(c.off - 1);
			if (!cmd)
				return -1;
			if (commandReadsSource(cmd))
				return clamp((v >> 4) + dy, 0, kSources - 1) << 4 | clamp((v & 15) + dx, 0, (int) commandDigitMax(cmd));
			return clamp(v + dx + dy * (cmd == CMD_INS ? kInstrumentStep : 16), 0, (int) commandMax(cmd));
		}
		case CMD: return -1;
		case INST: max = kInstruments - 1; break;
		case VEL: max = 127; break;
		default: break;
	}
	return v == kNone ? -1 : clamp(v + dx + dy * (c.kind == INST ? kInstrumentStep : 16), 0, max);
}

// Swing: what one row of a groove gets, its neighbour gives.
void Editor::swing(int row, int dy) {
	const int one = Song::groove(groove, row), other = Song::groove(groove, row ^ 1), v = at(one), w = at(other);
	if (v != kNone && w != kNone && v + dy >= 1 && w - dy >= 1) {
		set(one, v + dy);
		set(other, w - dy);
	}
}

// A note comes into a step. What the step has already, it keeps.
void Editor::insertNote(int off) {
	set(off, last[NOTE]);
	if (at(off + 1) == kNone)
		set(off + 1, last[VEL]);
	if (at(off + 2) == kNone)
		set(off + 2, inst);
}

void Editor::change(int dx, int dy) {
	if (!isGrid())
		return changeField(dx, dy);
	const Cell c = cell(cursor().row, cursor().col);
	const int v = at(c.off);
	if (c.kind == CMD) {
		if (dy)
			return startPick(c.off, v ? v : last[CMD]);
		set(c.off, (std::max(v, 0) - 1 + dx + kCommands - 1) % (kCommands - 1) + 1);
		fit(c.off, v);
		last[CMD] = lastOf = at(c.off);
		last[VALUE] = at(c.off + 1);
		return;
	}
	if (c.kind == TICKS && dy)
		return swing(cursor().row, dy);
	if (c.kind == NOTE && v == kOff) { // an OFF becomes a note
		insertNote(c.off);
		return pointInst();
	}
	if (v == kNone && c.kind != VALUE && c.kind != TSP)
		return edit();
	const int to = stepped(c, dx, dy);
	if (to < 0)
		return;
	set(c.off, to);
	last[c.kind] = to;
	if (c.kind == VALUE)
		lastOf = at(c.off - 1);
	follow();
}

void Editor::changeField(int dx, int dy) {
	const Field f = field();
	const int v = f.off >= 0 ? at(f.off) : 0;
	switch (f.type) {
		case Field::CHAR: {
			const int n = (int) sizeof kNameCharacters - 1;
			const char* p = v ? std::strchr(kNameCharacters, v) : nullptr;
			return set(f.off, kNameCharacters[((p ? (int) (p - kNameCharacters) : 0) + dx + dy * 8 + n) % n]);
		}
		case Field::TEMPO: {
			const int bpm = clamp(doc.song().tempo() + dx + dy * 10, f.min, f.max);
			set(f.off, bpm >> 8);
			return set(f.off + 1, bpm & 255);
		}
		case Field::LIST:
			set(f.off, clamp(v + dx + dy, 0, f.max));
			if (f.list == kTypes && at(f.off) != v) { // another kind of modulator starts from its own values
				for (int k = 3; k < MOD_SIZE; k++)
					set(f.off + k, 0);
				const Fields all = fields();
				for (const Field& q : all[cursor().row + 1])
					set(q.off, q.def);
			}
			return;
		case Field::TRANSPOSE:
		case Field::AMOUNT: return set(f.off, clamp(s8((uint8_t) v) + dx + dy * (f.type == Field::AMOUNT ? 16 : 12), f.min, f.max) & 255);
		case Field::TABLE:
		case Field::REC_VEL: {
			const int n = clamp((v == kNone ? -1 : v) + dx + dy * (f.type == Field::TABLE ? 16 : 1), -1, f.max);
			return set(f.off, n < 0 ? (int) kNone : n);
		}
		case Field::GATE:
		case Field::QUANTIZE:
		case Field::NUMBER: return set(f.off, clamp(v + dx + dy * 16, f.min, f.max));
		case Field::NEW_SONG: return;
	}
}

// Edit and Option: delete, or cut the selection.
void Editor::cut() {
	if (fresh) { // Edit went down first, on an empty cell
		const Cell c = cell(cursor().row, cursor().col);
		unfresh();
		if (c.kind == NOTE)
			set(c.off, kOff);
		return;
	}
	if (selecting) {
		copy();
		const Box b = selection();
		for (int r = b.r0; r <= b.r1; r++)
			for (int k = b.c0; k <= b.c1; k++)
				clear(cell(r, k));
		selecting = false;
		return;
	}
	if (!isGrid()) {
		const Field f = field();
		if (f.type == Field::TEMPO) {
			set(f.off, 0);
			set(f.off + 1, f.def);
		}
		else if (f.off >= 0)
			set(f.off, f.def & 255);
		if (f.list == kTypes)
			for (int k = 3; k < MOD_SIZE; k++)
				set(f.off + k, 0);
		return;
	}
	const Cell c = cell(cursor().row, cursor().col);
	const int v = at(c.off);
	switch (c.kind) {
		case NOTE:
			if (v == kNone)
				return set(c.off, kOff);
			if (v != kOff) {
				last[NOTE] = v;
				if (at(c.off + 1) != kNone)
					last[VEL] = at(c.off + 1);
			}
			for (int k = 0; k < 3; k++)
				set(c.off + k, kNone);
			return;
		case CMD:
			if (v) {
				last[CMD] = lastOf = v;
				last[VALUE] = at(c.off + 1);
			}
			break;
		case VALUE:
			if (at(c.off - 1)) {
				last[VALUE] = v;
				lastOf = at(c.off - 1);
			}
			break;
		case TSP: break;
		default:
			if (v != kNone)
				last[c.kind] = v;
			break;
	}
	clear(c);
}

void Editor::clear(const Cell& c) {
	switch (c.kind) {
		case CMD:
			set(c.off, 0);
			set(c.off + 1, 0);
			break;
		case VALUE:
			set(c.off, commandReadsSource(at(c.off - 1)) ? 0xa0 : 0);
			break;
		case TSP: set(c.off, 0); break;
		default: set(c.off, kNone); break;
	}
}

// A groove has one row at least, and time passes in it.
void Editor::mendGroove() {
	if (screen != SCREEN_GROOVE)
		return;
	const int first = Song::groove(groove, 0), n = doc.song().grooveLength(groove);
	if (at(first) == kNone)
		return set(first, 6);
	for (int r = 0; r < n; r++)
		if (at(first + r))
			return;
	set(first + (cursor().row < n ? cursor().row : 0), 1);
}

// ---- Selecting.

void Editor::select() {
	if (screen == SCREEN_INST || screen == SCREEN_MODS) { // the instrument, all of it
		const uint8_t* from = doc.song().b + Song::inst(inst, 0);
		instrument.assign(from, from + kInstrumentSize);
		copied = true;
	}
	if (!isGrid())
		return;
	const int r = cursor().row, c = cursor().col, w = columns() - 1;
	filling = Filling();
	if (!selecting) {
		const Box b = {r, c, r, c};
		sel = b;
		selecting = selFresh = true;
		selMode = 0;
		return;
	}
	selFresh = false;
	selMode = (selMode + 1) % 3; // the cell, the row, everything
	const int top = selMode < 2 ? r : screen == SCREEN_SONG ? songTop : 0;
	const int foot = selMode < 2 ? r : screen == SCREEN_SONG ? songTop + 15 : rows() - 1;
	const Box b = {top, selMode ? 0 : c, foot, selMode ? w : c};
	sel = b;
}

void Editor::copy(const Box& b) {
	clipboard.clear();
	for (int r = b.r0; r <= b.r1; r++) {
		std::vector<Copied> row;
		for (int k = b.c0; k <= b.c1; k++) {
			const Cell c = cell(r, k);
			const Copied q = {c.kind, at(c.off)};
			row.push_back(q);
		}
		clipboard.push_back(row);
	}
}

void Editor::paste() { // onto columns of the same kind: from the cursor on, or else the first that fit
	if ((screen == SCREEN_INST || screen == SCREEN_MODS) && !instrument.empty()) {
		for (int i = 0; i < kInstrumentSize; i++)
			set(Song::inst(inst, i), instrument[i]);
		if (fields()[cursor().row].empty())
			cursor().row--;
	}
	if (clipboard.empty() || !isGrid())
		return;
	const int n = (int) clipboard[0].size(), w = columns(), top = cursor().row;
	auto fits = [&](int a) {
		for (int k = 0; k < n; k++)
			if (a + k >= w || cell(0, a + k).kind != clipboard[0][k].kind)
				return false;
		return true;
	};
	int from = cursor().col;
	if (!fits(from))
		for (from = 0; from < w && !fits(from);)
			from++;
	if (from >= w)
		return;
	for (int r = 0; r < (int) clipboard.size() && top + r < rows(); r++) {
		const Cell alone = cell(top + r, from + n - 1); // a command that comes without its value
		const int was = alone.kind == CMD ? at(alone.off) : -1;
		for (int k = 0; k < n; k++)
			set(cell(top + r, from + k).off, clipboard[r][k].value);
		for (int k = 0; k < n; k++) {
			const Cell c = cell(top + r, from + k);
			if (c.kind == CMD || c.kind == VALUE)
				fit(c.kind == CMD ? c.off : c.off - 1, k == n - 1 ? was : -1);
		}
	}
	follow();
}

// Whether up and down move the selection, as they do on an M8: on SONG, and when it is several columns wide. In a single column they
// are a large step, as they are without a selection. A column of commands has no steps, so that moves too.
bool Editor::movesSelection() const {
	const Box b = selection();
	return screen == SCREEN_SONG || b.c0 != b.c1 || cell(b.r0, b.c0).kind == CMD;
}

// Edit and the arrows with a selection: a small or a large step for all its values, or it moves.
void Editor::shift(int dx, int dy) {
	const Box b = selection();
	filling = Filling();
	if (dx || !movesSelection()) {
		if (dy && screen == SCREEN_GROOVE) {
			for (int r = b.r0; r <= b.r1; r++)
				if (!(r & 1) || r == b.r0) // a pair once
					swing(r, -dy);
			return;
		}
		for (int pass = 0; pass < 2; pass++) // notes go all together or not at all, so that a melody stays what it is
			for (int r = b.r0; r <= b.r1; r++)
				for (int k = b.c0; k <= b.c1; k++) {
					const Cell c = cell(r, k);
					const int to = stepped(c, dx, -dy);
					if (pass && to >= 0)
						set(c.off, to);
					else if (!pass && to < 0 && c.kind == NOTE && at(c.off) < kNotes)
						return;
				}
		return;
	}
	if (!dy || b.r0 + dy < 0 || b.r1 + dy >= rows())
		return;
	// the row in the way goes to the other end
	const int edge = dy > 0 ? b.r1 + 1 : b.r0 - 1, back = dy > 0 ? b.r0 : b.r1;
	for (int k = b.c0; k <= b.c1; k++) {
		const uint8_t moved = at(cell(edge, k).off);
		for (int r = edge; r != back; r -= dy)
			set(cell(r, k).off, at(cell(r - dy, k).off));
		set(cell(back, k).off, moved);
		for (int r = std::min(edge, back); r <= std::max(edge, back); r++) // a value may have come to another command
			if (cell(r, k).kind == VALUE && k == b.c0)
				fit(cell(r, k).off - 1);
			else if (cell(r, k).kind == CMD && k == b.c1)
				fit(cell(r, k).off);
	}
	sel.r0 += dy;
	sel.r1 += dy;
	cursor().row += dy;
	if (screen == SCREEN_SONG)
		scroll();
}

void Editor::interpolate() {
	const Box b = selection();
	if (b.c0 != b.c1 || b.r1 - b.r0 < 2)
		return;
	const Cell first = cell(b.r0, b.c0), end = cell(b.r1, b.c0);
	const int from = at(first.off), to = at(end.off);
	if (first.kind == CMD || (first.kind != VALUE && first.kind != TSP && (from >= kOff || to >= kOff)))
		return;
	const int cmd = first.kind == VALUE ? at(first.off - 1) : 0;
	if (first.kind == VALUE && (!cmd || commandReadsSource(cmd)))
		return;
	for (int r = b.r0; r <= b.r1; r++) {
		const Cell c = cell(r, b.c0);
		const double p = (double) (r - b.r0) / (b.r1 - b.r0);
		if (c.kind == VALUE)
			set(c.off - 1, cmd);
		const double a = c.kind == TSP ? s8((uint8_t) from) : from, z = c.kind == TSP ? s8((uint8_t) to) : to;
		set(c.off, (int) std::floor(a + (z - a) * p + .5) & 255);
		if (c.kind == VALUE)
			fit(c.off - 1);
	}
	selecting = false;
}

// The selection has been copied: it is over.
void Editor::endSelection() {
	if (filling.on && selecting) // what was there before is pasted back from here
		cursor().row = selection().r0;
	selecting = leaving = false;
	filling = Filling();
}

// Option and the arrows fill a selection of notes, or of velocities alone.
bool Editor::canFill() const { return screen == SCREEN_PHRASE && selection().c0 <= 1; }

int Editor::any(int n) {
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	return (int) (seed % (unsigned) n);
}

// Left: the first note on every step, then on every second one, and so on. Right: on some of them, each time on others. Up and
// down: every note goes somewhere else, at most an octave away. A selection of velocities gets others with Right.
void Editor::fillSelection(int dx, int dy) {
	const Box b = selection();
	leaving = false;
	const bool notes = b.c0 == 0, velocities = b.c0 <= 1 && b.c1 >= 1;
	if (!filling.on) {
		const Box all = {b.r0, 0, b.r1, std::max(b.c1, 2)}; // with everything that is going to change
		copy(notes ? all : b);
		filling.on = true;
		filling.note = (uint8_t) last[NOTE];
		filling.vel = (uint8_t) last[VEL];
		filling.inst = (uint8_t) inst;
		for (int r = b.r1; r >= b.r0; r--) { // the first note there
			const int off = Song::step(phrase, r);
			filling.notes[r] = at(off);
			if (at(off) >= kNotes)
				continue;
			filling.note = at(off);
			if (at(off + 1) != kNone)
				filling.vel = at(off + 1);
			if (at(off + 2) != kNone)
				filling.inst = at(off + 2);
		}
	}
	if (!notes) {
		for (int r = b.r0; dx > 0 && r <= b.r1; r++)
			if (at(Song::step(phrase, r)) < kNotes || at(Song::step(phrase, r) + 1) != kNone)
				set(Song::step(phrase, r) + 1, 32 + any(96));
		return;
	}
	if (dy) {
		const int mask = kScaleList[at(Song::proj(PROJ_SCALE)) % kScales].mask, key = at(Song::proj(PROJ_KEY));
		for (int r = b.r0; r <= b.r1; r++) {
			if (filling.notes[r] >= kNotes)
				continue;
			std::vector<int> there;
			for (int n = 0; n <= 12; n++) {
				const int to = filling.notes[r] - dy * n;
				if (to >= 0 && to < kNotes && mask >> ((to - key + 12) % 12) & 1)
					there.push_back(to);
			}
			if (!there.empty())
				set(Song::step(phrase, r), there[any((int) there.size())]);
		}
		return pointInst();
	}
	const int spacings = (int) (sizeof kSpacings / sizeof *kSpacings);
	if (dx < 0)
		filling.spacing = (filling.spacing + 1) % spacings;
	const int sure = b.r0 + any(b.r1 - b.r0 + 1); // one of them at least
	for (int r = b.r0; r <= b.r1; r++) {
		const int off = Song::step(phrase, r);
		const bool on = dx < 0 ? (r - b.r0) % kSpacings[filling.spacing] == 0 : r == sure || any(2);
		set(off, on ? filling.note : kNone);
		set(off + 1, !on ? (int) kNone : dx > 0 && velocities ? 32 + any(96) : filling.vel);
		set(off + 2, on ? filling.inst : kNone);
		filling.notes[r] = at(off);
	}
	pointInst();
}

// ---- New ones and copies.

bool Editor::isEmpty(int off, int size) const {
	static const Song blank;
	return std::memcmp(doc.song().b + off, blank.b + off, size) == 0;
}

// The first chain, phrase, table or groove that is empty and isn't used, or -1.
int Editor::unused(Kind kind, int off) const {
	std::vector<bool> used(256, false);
	if (kind == CHAIN) {
		for (int i = 0; i < kSongRows * kTracks; i++)
			used[at(Song::SONG + i)] = true;
		for (int i = 0; i < kChains; i++)
			if (!used[i] && isEmpty(Song::chain(i, 0), kSteps * 2))
				return i;
	}
	else if (kind == PHRASE) {
		for (int i = 0; i < kChains * kSteps; i++)
			used[at(Song::CHAIN + i * 2)] = true;
		for (int i = 0; i < kPhrases; i++)
			if (!used[i] && isEmpty(Song::step(i, 0), kSteps * 9))
				return i;
	}
	else if (kind == INST || (kind == VALUE && at(off - 1) == CMD_INS)) { // no step plays it, and neither it nor its table has been touched
		for (int i = 0; i < kPhrases * kSteps; i++) {
			const uint8_t* step = doc.song().b + Song::step(i / kSteps, i % kSteps);
			used[step[2]] = true;
			for (int k = 3; k < 9; k += 2)
				if (step[k] == CMD_INS)
					used[step[k + 1]] = true;
		}
		for (int i = 0; i < kInstruments; i++)
			if (!used[i] && isEmpty(Song::inst(i, 0), kInstrumentSize) && isEmpty(Song::table(i, 0), kSteps * 8))
				return i;
	}
	else if (kind == VALUE && at(off - 1) == CMD_TBL) {
		for (int i = kInstruments; i < kTables; i++) // the first ones are the instruments' own
			if (isEmpty(Song::table(i, 0), kSteps * 8))
				return i;
	}
	else if (kind == VALUE && at(off - 1) == CMD_GRV) {
		for (int i = 1; i < kGrooves; i++)
			if (isEmpty(Song::groove(i, 0), kSteps))
				return i;
	}
	return -1;
}

void Editor::copyBytes(int from, int to, int n) {
	for (int i = 0; i < n; i++)
		set(to + i, at(from + i));
}

void Editor::clone() {
	const Cell c = cell(cursor().row, cursor().col);
	const int v = at(c.off), n = unused(c.kind, c.off);
	selecting = false;
	if (n < 0 || (c.kind != VALUE && v == kNone))
		return;
	switch (c.kind) {
		case CHAIN: copyBytes(Song::chain(v, 0), Song::chain(n, 0), kSteps * 2); break;
		case PHRASE: copyBytes(Song::step(v, 0), Song::step(n, 0), kSteps * 9); break;
		case INST: cloneInstrument(v, n); break;
		case VALUE:
			if (at(c.off - 1) == CMD_INS)
				cloneInstrument(v, n);
			else if (at(c.off - 1) == CMD_TBL)
				copyBytes(Song::table(v % kTables, 0), Song::table(n, 0), kSteps * 8);
			else
				copyBytes(Song::groove(v % kGrooves, 0), Song::groove(n, 0), kSteps);
			break;
		default: return;
	}
	set(c.off, n);
	last[c.kind] = n;
	if (c.kind == VALUE)
		lastOf = at(c.off - 1);
	follow();
	tapped = -1e9;
	cloned = true;
}

// A second Edit after the clone of a chain: its phrases are cloned too. All of them, or none if there aren't enough free ones.
void Editor::cloneDeeper() {
	if (screen != SCREEN_SONG || cell(cursor().row, cursor().col).kind != CHAIN)
		return;
	const int to = at(cell(cursor().row, cursor().col).off);
	std::vector<bool> used(256, false);
	for (int i = 0; i < kChains * kSteps; i++)
		used[at(Song::CHAIN + i * 2)] = true;
	std::vector<int> copyOf(256, -1);
	int next = 0;
	for (int r = 0; r < kSteps; r++) {
		const int p = at(Song::chain(to, r));
		if (p == kNone || copyOf[p] >= 0)
			continue;
		while (next < kPhrases && (used[next] || !isEmpty(Song::step(next, 0), kSteps * 9)))
			next++;
		if (next >= kPhrases)
			return;
		copyOf[p] = next++;
	}
	for (int p = 0; p < kPhrases; p++)
		if (copyOf[p] >= 0)
			copyBytes(Song::step(p, 0), Song::step(copyOf[p], 0), kSteps * 9);
	for (int r = 0; r < kSteps; r++)
		if (at(Song::chain(to, r)) != kNone)
			set(Song::chain(to, r), copyOf[at(Song::chain(to, r))]);
	cloned = false; // once
	follow();
}

// With its own table, if that is the one it plays.
void Editor::cloneInstrument(int from, int to) {
	copyBytes(Song::inst(from, 0), Song::inst(to, 0), kInstrumentSize);
	if (at(Song::inst(from, INST_TABLE)) == from) {
		copyBytes(Song::table(from, 0), Song::table(to, 0), kSteps * 8);
		set(Song::inst(to, INST_TABLE), to);
	}
}

void Editor::newSong() {
	Song blank;
	blank.b[Song::proj(PROJ_THEME)] = at(Song::proj(PROJ_THEME));
	doc.replace(blank);
	message(Message::STOP);
	muted = 0;
	solo = -1;
	sendMute();
	startAfresh();
}

// At the beginning of everything, with nothing left of another song.
void Editor::startAfresh() {
	for (ScreenId s : {SCREEN_SONG, SCREEN_CHAIN, SCREEN_PHRASE, SCREEN_INST, SCREEN_TABLE, SCREEN_GROOVE, SCREEN_MODS})
		cursors[s] = Cursor();
	songTop = track = chain = phrase = inst = table = groove = 0;
	static const int first[kKinds] = {0, 0, kMiddleC, 100, 0, CMD_ARP, 0, 0, 6};
	std::copy(first, first + kKinds, last);
	lastOf = CMD_ARP;
}

// ---- Playing.

void Editor::preview() { // the instrument
	stopPreview();
	previewing = true;
	message(Message::PREVIEW, inst, last[NOTE] + s8(at(Song::proj(PROJ_TRANSPOSE))), 100);
}

// On PHRASE, whatever Edit changes in a step is heard at once, for as long as it is held.
void Editor::previewStep() {
	stopPreview();
	if (screen != SCREEN_PHRASE || playing || selecting || picking || !at(Song::proj(PROJ_PREVIEW)))
		return;
	previewing = true;
	message(Message::PREVIEW_STEP, phrase, cursor().row, inst);
}

void Editor::stopPreview() {
	if (previewing)
		message(Message::PREVIEW_OFF);
	previewing = false;
}

// Live mode: every track plays for itself.
void Editor::toggleLive() {
	live = !live;
	message(Message::LIVE, live);
}

// The tracks on one side of the cursor, and its own, play alone. Once more, and all play again.
void Editor::soloSide(int dx) {
	const int side = dx < 0 ? (2 << track) - 1 : 255 & ~((1 << track) - 1);
	muted = muted == (255 & ~side) ? 0 : 255 & ~side;
	solo = -1;
	sendMute();
}

// Left and Play: the whole row comes next. Left has moved the cursor, and it goes back.
void Editor::playRow() {
	if (leftFrom >= 0) {
		cursor().col = track = leftFrom;
		follow();
	}
	rowSent = true;
	message(Message::CUE, 255, cursor().row);
}

void Editor::play(bool song) {
	const int row = cursors[SCREEN_SONG].row;
	if (live && screen == SCREEN_SONG) {
		const Box b = selection();
		if (selecting) // all of that, at once
			return message(Message::CUE, ((2 << b.c1) - 1) & ~((1 << b.c0) - 1), song ? (int) Engine::CUE_STOP : b.r0, 1);
		return message(Message::CUE, 1 << track, song ? (int) Engine::CUE_STOP : row);
	}
	if (playing && (!song || mode == PLAY_SONG))
		return message(Message::STOP);
	if (live && (song || screen == SCREEN_PROJECT))
		return message(Message::CUE, 1 << track, row);
	if (song || screen == SCREEN_SONG || screen == SCREEN_PROJECT) {
		// from the other screens at the phrase where the cursor is in the chain, if that chain is the one in the song
		const int r = cursors[SCREEN_CHAIN].row;
		const bool inChain = screen != SCREEN_SONG && screen != SCREEN_PROJECT && at(Song::row(row, track)) == chain && at(Song::chain(chain, r)) != kNone;
		message(Message::PLAY, PLAY_SONG, track, row, chain, inChain ? r : 0);
	}
	else if (screen == SCREEN_CHAIN)
		message(Message::PLAY, PLAY_CHAIN, track, row, chain, cursor().row); // from the phrase at the cursor
	else
		message(Message::PLAY, PLAY_PHRASE, track, row, chain, phrase);
}

void Editor::toggleArm() {
	armed = armed < 0 ? track : -1;
	message(Message::ARM, armed, inst);
}

// ---- The list of all commands: up or down with Edit held opens it, and letting go of Edit takes the one under the cursor.

void Editor::startPick(int off, int cmd) {
	picking = true;
	pickOff = off;
	pickWas = at(off);
	pickX = 0;
	pickY = 1;
	const std::string name = commandName(cmd);
	for (int x = 0; x < pickColumns(); x++)
		for (int y = 1; y <= pickLength(x); y++)
			if (name == kPick[x][y]) {
				pickX = x;
				pickY = y;
			}
}

void Editor::movePick(int dx, int dy) {
	pickX = (pickX + dx + pickColumns()) % pickColumns();
	const int n = pickLength(pickX);
	pickY = dy ? (pickY - 1 + dy + n) % n + 1 : std::min(pickY, n);
}

void Editor::endPick() {
	picking = false;
	set(pickOff, commandByName(kPick[pickX][pickY]));
	fit(pickOff, pickWas);
	last[CMD] = lastOf = at(pickOff);
	last[VALUE] = at(pickOff + 1);
}

// ---- Words.

std::string Editor::instName(int i) const {
	std::string s((const char*) doc.song().b + Song::inst(i, INST_NAME), 8);
	s.erase(s.find_last_not_of(' ') + 1);
	return s.empty() ? s : " " + s;
}
std::string Editor::ccName(int c) const {
	std::string s((const char*) doc.song().b + Song::cc(inst, c, 0), 6);
	s.erase(s.find_last_not_of(' ') + 1);
	return s.empty() ? s : " " + s;
}

std::string Editor::fieldText(const Field& f) const {
	const int v = f.off >= 0 ? at(f.off) : 0;
	switch (f.type) {
		case Field::CHAR: return std::string(1, (char) v);
		case Field::GATE: return v ? format("%02X", v) : "HOLD";
		case Field::TABLE: return v < kTables ? format("%02X", v) : "--";
		case Field::LIST:
			if (f.list == kVoiceCounts && !v) {
				uint8_t n[kInstruments];
				doc.song().countVoices(n);
				return format("AUTO %d", n[inst]);
			}
			return f.list[std::min(v, f.max)];
		case Field::TEMPO: return format("%d", doc.song().tempo());
		case Field::AMOUNT: return format("%c%02X", s8((uint8_t) v) < 0 ? '-' : '+', std::abs(s8((uint8_t) v)));
		case Field::REC_VEL: return v > 3 ? "--" : kInputs[v];
		case Field::QUANTIZE: return v ? format("%02X", v) : "CHAIN";
		case Field::NEW_SONG: return "CLEAR";
		default: return format("%02X", v);
	}
}

// A source as a note or an amount.
std::string Editor::sourceName(int source) const {
	if (isTrack(source))
		return format("track %d", source);
	if (isInput(source))
		return format("input %c", "ABCD"[source - SOURCE_A]);
	const std::string a = sourceName(sourceX), b = sourceName(sourceY);
	switch (resultOf(source)) {
		case RESULT_MIN: return "the lower of " + a + " and " + b;
		case RESULT_MAX: return "the higher of " + a + " and " + b;
		case RESULT_DIFF: return a + " minus " + b;
		default: return a + ", held by " + b;
	}
}

// And as a gate.
std::string Editor::sourceIs(int source, bool inverted, const char* when, const char* unless) const {
	const std::string one = std::string(when) + " " + sourceName(source);
	if (isTrack(source))
		return one + (inverted ? " is silent" : " plays");
	if (isInput(source))
		return one + (inverted ? " is low" : " is high");
	auto on = [this](int k) { return sourceName(k) + (isTrack(k) ? " plays" : " is high"); };
	const std::string a = sourceName(sourceX), b = sourceName(sourceY), all = std::string(inverted ? unless : when) + " ";
	switch (resultOf(source)) {
		case RESULT_MIN: return all + (isTrack(sourceX) && isTrack(sourceY) ? a + " and " + b + " both play" : on(sourceX) + " and " + on(sourceY));
		case RESULT_MAX: return all + (isTrack(sourceX) == isTrack(sourceY) ? a + " or " + on(sourceY) : on(sourceX) + " or " + on(sourceY));
		case RESULT_DIFF: return all + "only one of " + a + " and " + b + (isTrack(sourceX) && isTrack(sourceY) ? " plays" : " is high");
		default: return all + a + " is higher than " + b;
	}
}

// What a command does with its value.
std::string Editor::describe(int cmd, int v) const {
	const int x = v >> 4, y = v & 15;
	const char* name = commandName(cmd);
	const bool inTable = screen == SCREEN_TABLE;
	switch (cmd) {
		case CMD_ARP: return v ? format("Arpeggio +%d +%d", x, y) : "Arpeggio off";
		case CMD_CHA: return format("Chance %d%%", (int) std::floor(v / 2.55 + .5));
		case CMD_CHD: {
			static const char* const which[4] = {"", ", 1st inversion", ", 2nd inversion", ", 3rd inversion"};
			return std::string("Chord: ") + chordName(v) + which[chordInversion(v)];
		}
		case CMD_DEL: return "Delay " + counted(v, "tick");
		case CMD_GRV: return format("Groove %02X", v);
		case CMD_HLD: return "Repeat this step " + sourceIs(x, y, "while", "until");
		case CMD_HOP:
			if (inTable)
				return format("Hop to row %X", y) + (x ? ", " + counted(x, "time") : "");
			if (v == 255)
				return "Stop the track";
			return x ? format("Hop back to row %X, ", y) + counted(x, "time") : format("Hop to row %X of the next phrase", y);
		case CMD_IFH: return "Play " + sourceIs(x, y, "if", "unless");
		case CMD_INP: {
			const int column = cursor().col - (inTable ? 2 : 3);
			std::string of = "velocity";
			if (column >= 2) {
				const int off = cell(cursor().row, cursor().col - column % 2).off - 2;
				of = at(off) ? format("%s %02X", commandName(at(off)), at(off + 1)) : "of nothing: no command on the left";
			}
			return sourceName(x) + " sets how much " + of + (y ? ", inverted" : "");
		}
		case CMD_INS: return format("Instrument %X", v) + instName(v % kInstruments);
		case CMD_JMP: return "Jump to the row " + sourceName(x) + " points at" + (y ? format(", of %d", y) : "");
		case CMD_KIL: return v ? "Kill after " + counted(v, "tick") : "Kill";
		case CMD_NTE: return "Note from " + sourceName(x) + (y ? ", over " + counted(y, "octave") : isInput(x) ? ", V/OCT" : "");
		case CMD_OFS: return x && y ? format("Notes +%d and +%d", x, y) : v ? format("Note +%d", x + y) : "No other notes";
		case CMD_REP: return v ? format("Repeat, adding %02X each step", v) : "Repeat off";
		case CMD_RET: return y ? "Retrigger every " + counted(y, "tick") + (x && x != 8 ? format(", velocity %+d", x < 8 ? -x * 8 : (x - 8) * 8) : "") : x ? "Retrigger once, after " + counted(x, "tick") : "Retrigger off";
		case CMD_REV: return "Play backwards " + sourceIs(x, y, "while", "unless");
		case CMD_RND: return format("Random, up to +%X and +%X", x, y);
		case CMD_SLD: return "Slide over " + counted(v, "tick");
		case CMD_TBL: return format("Table %02X", v);
		case CMD_TMP: return format("Tempo %d BPM", std::max<int>(kMinTempo, v));
		case CMD_TSP: return "Transpose " + plus(s8((uint8_t) v), 0);
		case CMD_VEL: return format("Velocity %.1f V", v / 12.7);
		case CMD_VIB: return y ? format("Vibrato, speed %d, depth %d", x, y) : "Vibrato off";
		case CMD_MOD: return format("Mod %.1f V", doc.song().ccVolts(inst, 0, v));
		case CMD_CC1:
		case CMD_CC2:
		case CMD_CC3:
		case CMD_CC4: return name + ccName(cmd - CMD_CC1 + 1) + format(" %.1f V", doc.song().ccVolts(inst, cmd - CMD_CC1 + 1, v));
	}
	return "";
}

static std::string inGeneral(const std::string& name) {
	static const char* const lines[][2] = {{"ARP", "Arpeggio: +x and +y semitones"}, {"CHD", "Chord: type y, inversion x"}, {"OFS", "Add notes, +x and +y semitones"},
		{"SLD", "Slide to this note over xx ticks"}, {"VIB", "Vibrato: speed x, depth y"},
		{"TSP", "Transpose the track"}, {"CHA", "Chance that what is to the left plays"}, {"DEL", "Delay the step by xx ticks"}, {"KIL", "Kill the note after xx ticks"},
		{"RET", "Retrigger every y ticks, velocity by x"}, {"REP", "Repeat the last command, adding xx"}, {"RND", "Randomise the value on the left"},
		{"INS", "Instrument for this note"}, {"VEL", "Velocity"}, {"MOD", "Mod"}, {"HOP", "Hop to row y of the next phrase"}, {"GRV", "Groove for this track"},
		{"TBL", "Run a table"}, {"TMP", "Tempo"}, {"NTE", "Note from an input, a track or logic"}, {"INP", "An input, a track or logic sets how much of the command on the left"},
		{"IFH", "Play only if an input, a track or logic is high"}, {"JMP", "Jump to the row an input, a track or logic points at"}, {"HLD", "Repeat this step while an input, a track or logic is high"},
		{"REV", "Play backwards while an input, a track or logic is high"}};
	for (const auto& l : lines)
		if (name == l[0])
			return l[1];
	return name;
}

std::string Editor::place() const {
	return screen == SCREEN_CHAIN || screen == SCREEN_PHRASE ? format("TRACK %d", track) : "";
}

std::string Editor::info() const {
	if (picking)
		return inGeneral(kPick[pickX][pickY]);
	if (isHeld(KEY_SHIFT) && cloned)
		return screen == SCREEN_SONG ? "Cloned.  EDIT again clones its phrases too" : "Cloned";
	if (isHeld(KEY_SHIFT) && copied)
		return format("Instrument %X", inst) + instName(inst) + " copied";
	if (selecting) {
		const Box b = selection();
		const Cell c = cell(cursor().row, cursor().col);
		if (isHeld(KEY_SHIFT)) {
			const int cmd = c.kind == VALUE ? at(c.off - 1) : 0;
			const bool clones = c.kind == CHAIN || c.kind == PHRASE || c.kind == INST || cmd == CMD_TBL || cmd == CMD_GRV || cmd == CMD_INS;
			return std::string("OPTION wider") + (selFresh ? (clones ? "   EDIT clone" : "") : b.c0 == b.c1 && b.r1 - b.r0 > 1 && c.kind != CMD ? "   EDIT fill in between" : "");
		}
		if (isHeld(KEY_OPTION) && canFill() && !isHeld(KEY_EDIT))
			return b.c0 ? ZH_RIGHT " random velocities" : filling.spacing > 0 ? format(ZH_LEFT " every %d steps   " ZH_RIGHT " at random   " ZH_UP ZH_DOWN " random notes", kSpacings[filling.spacing])
																			 : ZH_LEFT " every step   " ZH_RIGHT " at random   " ZH_UP ZH_DOWN " random notes";
		if (!isHeld(KEY_EDIT))
			return canFill() ? "OPTION copy, or hold it for fills   EDIT+OPTION cut" : live && screen == SCREEN_SONG ? "OPTION copy   EDIT+OPTION cut   PLAY at once" : "OPTION copy   EDIT+OPTION cut";
		return std::string(c.kind == CMD && b.c0 == b.c1 ? "" : ZH_LEFT ZH_RIGHT " small step   ") + ZH_UP ZH_DOWN + (movesSelection() ? " move" : c.kind == TICKS ? " swing" : " large step") + "   OPTION cut";
	}
	if (isHeld(KEY_SHIFT) && isHeld(KEY_OPTION))
		return "PLAY all tracks on";
	if (isHeld(KEY_SHIFT) && screen == SCREEN_SONG)
		return std::string(live ? ZH_LEFT " song mode  " : ZH_LEFT " live mode  ") + ZH_RIGHT ZH_UP " screen  OPTION select  EDIT paste  PLAY " + (live ? "stop track" : "song");
	if (isHeld(KEY_SHIFT))
		return std::string(ZH_LEFT ZH_RIGHT ZH_UP ZH_DOWN " screen  ") + (isGrid() ? "OPTION select  EDIT paste  " : screen == SCREEN_PROJECT ? "" : "OPTION copy  EDIT paste  ") + "PLAY song";
	if (isHeld(KEY_OPTION)) {
		static const char* const moves[kScreens] = {ZH_LEFT ZH_RIGHT " solo side  " ZH_UP ZH_DOWN " 16 rows", ZH_LEFT ZH_RIGHT " track  " ZH_UP ZH_DOWN " chain", ZH_LEFT ZH_RIGHT " track  " ZH_UP ZH_DOWN " phrase",
			ZH_LEFT ZH_RIGHT " instrument", ZH_LEFT ZH_RIGHT " table", "", ZH_LEFT ZH_RIGHT " groove", ZH_LEFT ZH_RIGHT " instrument"};
		return std::string(moves[screen]) + "  EDIT delete  SHIFT mute  PLAY solo";
	}
	if (!isGrid()) {
		const Field f = field();
		const int v = f.off >= 0 ? at(f.off) : 0;
		const std::string label = f.label;
		if (f.type == Field::NEW_SONG)
			return wiping || isHeld(KEY_EDIT) ? "EDIT again clears the song" : "";
		if (isHeld(KEY_EDIT))
			return f.type == Field::LIST || f.type == Field::REC_VEL ? ZH_LEFT ZH_RIGHT ZH_UP ZH_DOWN " change   OPTION default" : ZH_LEFT ZH_RIGHT " small step   " ZH_UP ZH_DOWN " large step   OPTION default";
		if (f.type == Field::GATE)
			return v ? "Gate closes after " + counted(v, "tick") : "Gate stays open until the next note";
		if (f.type == Field::TRANSPOSE)
			return "Transpose " + plus(s8((uint8_t) v), 0);
		if (f.type == Field::AMOUNT)
			return format("Amount %d%%", (int) std::floor(s8((uint8_t) v) / 1.27 + .5)) + (at(f.off - 1) == DEST_PITCH ? ", " + plus(s8((uint8_t) v) / 4., 1) + " semitones" : "");
		if (label == "TABLE SPEED")
			return v ? counted(v, "tick") + " a table row" : "One table row a note";
		if (label == "ARP SPEED")
			return counted(v, "tick") + " an arpeggio note";
		if (f.list == kVoiceCounts)
			return v == 1 ? "One note at a time: the newest track takes over" : v ? format("Up to %d tracks play it at once", v) : "A note for each track that plays it";
		if (f.list == kAfterGate)
			return v ? "VEL goes to 0 V with the gate" : "VEL holds after the gate, for releases";
		if (label == "VALUE")
			return (f.cc ? format("CC%d", f.cc) : "MOD") + format(" %.1f V at the start of every note", doc.song().ccVolts(inst, f.cc, v));
		if (label == "ATTACK" || label == "HOLD" || label == "DECAY" || label == "RELEASE") {
			std::string word = label;
			for (size_t i = 1; i < word.size(); i++)
				word[i] = (char) std::tolower(word[i]);
			return word + " " + counted(v, "tick");
		}
		if (label == "SUSTAIN")
			return format("Sustain %d%%", (int) std::floor(v / 2.55 + .5));
		if (label == "STEPS")
			return counted(v, "step") + " a cycle";
		if (f.type == Field::QUANTIZE)
			return v ? "What is cued starts on the next " + counted(v, "step") : "What is cued waits for the end of the chain";
		return "";
	}
	const Cell c = cell(cursor().row, cursor().col);
	const int v = at(c.off);
	if (isHeld(KEY_EDIT))
		return c.kind == CMD ? ZH_LEFT ZH_RIGHT " next   " ZH_UP ZH_DOWN " all commands   OPTION delete"
			: c.kind == NOTE ? ZH_LEFT ZH_RIGHT " note   " ZH_UP ZH_DOWN " octave   OPTION delete"
			: c.kind == TICKS ? ZH_LEFT ZH_RIGHT " small step   " ZH_UP ZH_DOWN " swing   OPTION delete"
			: c.kind == VALUE && commandReadsSource(at(c.off - 1)) ? ZH_LEFT ZH_RIGHT " second digit   " ZH_UP ZH_DOWN " source   OPTION delete"
							 : ZH_LEFT ZH_RIGHT " small step   " ZH_UP ZH_DOWN " large step   OPTION delete";
	switch (c.kind) {
		case CMD: return describe(v, at(c.off + 1));
		case VALUE: return describe(at(c.off - 1), v);
		case TSP: return "Transpose " + plus(s8((uint8_t) v), 0);
		case TICKS: {
			const int n = doc.song().grooveLength(groove);
			int all = 0;
			for (int r = 0; r < kSteps; r++) {
				const int t = at(Song::groove(groove, r % n));
				all += t == kNone ? 6 : t;
			}
			std::string beats = plus(all / 24., 2);
			return format("A phrase lasts %d ticks, ", all) + (beats[0] == '+' ? beats.substr(1) : beats) + " beats";
		}
		default: break;
	}
	if (live && screen == SCREEN_SONG)
		return v == kNone ? format("PLAY stops track %d", track) : format("PLAY starts chain %02X on track %d", v, track);
	if (v == kNone)
		return "";
	switch (c.kind) {
		case NOTE: return v == kOff ? "Note off" : "V/OCT " + plus((v - kMiddleC) / 12., 3) + " V";
		case VEL: return format("Velocity %.1f V", v / 12.7);
		case INST: return format("Instrument %X", v) + instName(v % kInstruments);
		default: return "";
	}
}

} // namespace zhamba
