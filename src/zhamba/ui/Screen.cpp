#include "Screen.hpp"
#include "Font.hpp"
#include "Layout.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace zhamba {
using namespace layout;

static const int EW = kViews[DISPLAY_PATTERN].w, OW = kViews[DISPLAY_ROWS].w, KP = K2 - K1;

// ---- Colours.

struct Theme {
	uint32_t bg, bg2, band, ink, mid, dim, sel, mark, rec, play, inst[kInstruments];
};
#define RAINBOW {0xEA5045, 0xF39235, 0xF9C806, 0xB4E04F, 0x4FC46A, 0x2FCFB4, 0x4DB9EE, 0x6C92FF, 0xA488FF, 0xD573DE, 0xF08CB4, 0xE6D3BE}
static const Theme kThemeColours[kThemes] = {
	{0x17070C, 0x200C13, 0x2A111A, 0xFFEBD8, 0xC08C86, 0x613440, 0x5B2A35, 0xF0A78F, 0xFF3048, 0x3DF07A, RAINBOW},
	{0x070D1C, 0x0B1529, 0x121F3A, 0xEAF3FF, 0x8099C4, 0x32466B, 0x24406E, 0x8DB2FF, 0xFF3A55, 0x3DF07A, RAINBOW},
	{0x03181A, 0x062326, 0x0B3135, 0xE6FFF8, 0x68AFA9, 0x215155, 0x14545A, 0x66CFC0, 0xFF4058, 0x5CFF6E, RAINBOW},
	{0x140A00, 0x1D0F01, 0x2A1703, 0xFFD189, 0xC48434, 0x5E390D, 0x533006, 0xE08A1C, 0xFF4420, 0x7CF03C,
		{0xFFB53E, 0xF08A12, 0xFFD98C, 0xD9760A, 0xFFC665, 0xE89A2E, 0xFFE7B5, 0xC9640A, 0xFFCF7A, 0xE0831A, 0xFFDFA0, 0xD08A3A}},
	{0xF3E8DB, 0xEADCCB, 0xE0CFBB, 0x2B0D15, 0x8A625C, 0xC7AF9E, 0xE3B9A6, 0xB4493D, 0xE0102C, 0x008A3C,
		{0xB3201A, 0xAB4A00, 0x8A7000, 0x4E7A00, 0x18753A, 0x00796B, 0x1B6FA8, 0x3552C4, 0x6A3BC0, 0x97249B, 0xB02A63, 0x6B5344}},
	{0x0B0B0C, 0x131315, 0x1E1E21, 0xFFFFFF, 0x9A9AA0, 0x434348, 0x3A3A40, 0x9C9CA4, 0xFF3344, 0x3DF07A,
		{0xFFFFFF, 0xC9C9CE, 0xEDEDF0, 0xA9A9B0, 0xF6F6F8, 0xBABAC0, 0xDCDCE0, 0x9A9AA2, 0xF0F0F2, 0xB2B2B8, 0xE4E4E8, 0xC2C2C8}},
};
enum { THEME_PAPER = 4 };

static Colour rgb(uint32_t c) { return 0xff000000 | (c & 255) << 16 | (c & 0xff00) | c >> 16; }
static Colour mix(Colour a, Colour b, double t) {
	Colour c = 0xff000000;
	for (int k = 0; k < 24; k += 8)
		c |= (Colour) ((a >> k & 255) * (1. - t) + (b >> k & 255) * t) << k;
	return c;
}

Palette palette(int theme) {
	theme = theme < 0 || theme >= kThemes ? 0 : theme;
	const Theme& h = kThemeColours[theme];
	Palette p;
	p.bg = rgb(h.bg);
	p.bg2 = rgb(h.bg2);
	p.band = rgb(h.band);
	p.ink = rgb(h.ink);
	p.mid = rgb(h.mid);
	p.dim = rgb(h.dim);
	p.sel = rgb(h.sel);
	p.mark = rgb(h.mark);
	p.rec = rgb(h.rec);
	p.play = rgb(h.play);
	for (int i = 0; i < kInstruments; i++)
		p.inst[i] = rgb(h.inst[i]);
	p.num = mix(p.dim, p.mid, theme == THEME_PAPER ? .8 : .55);
	p.faint = p.dim;
	return p;
}

// ---- Drawing.

static int nearest(double v) { return (int) std::floor(v + .5); }
static double clamp(double v, double lo, double hi) { return v < lo ? lo : v > hi ? hi : v; }
static std::string hex1(int v) { return std::string(1, "0123456789ABCDEF"[v & 15]); }
static std::string hex2(int v) { return hex1(v >> 4) + hex1(v); }
static std::string decimals(double v, int n) {
	const double by = n == 1 ? 10. : 100., x = std::fabs(v) * by, whole = std::floor(x);
	char s[32];
	if (x - whole == .5) // halfway goes away from 0
		v = (v < 0 ? -1. : 1.) * (whole + 1.) / by;
	std::snprintf(s, sizeof s, "%.*f", n, v);
	return s;
}
static std::string trimmed(std::string s) {
	while (!s.empty() && s.back() == ' ')
		s.pop_back();
	size_t k = 0;
	while (k < s.size() && s[k] == ' ')
		k++;
	return s.substr(k);
}
static std::string upper(std::string s) {
	for (char& c : s)
		if (c >= 'a' && c <= 'z')
			c = (char) (c - 32);
	return s;
}
static const Glyph& smallGlyph(char c) { return kSmall[c & 127]; }

int smallWidth(const std::string& s) {
	int w = 0;
	for (char c : s)
		w += c == ' ' ? 3 : smallGlyph(c).w + 1;
	return w - 1;
}

void drawSmall(Colour* pixels, int width, int height, const std::string& s, int x, int y, Colour c) {
	for (char q : s) {
		const Glyph& g = smallGlyph(q);
		for (int j = 0; j < 7; j++)
			for (int i = 0; i < g.w; i++)
				if (g.rows[j] >> (7 - i) & 1 && x + i >= 0 && x + i < width && y + j >= 0 && y + j < height)
					pixels[(y + j) * width + x + i] = c;
		x += q == ' ' ? 3 : g.w + 1;
	}
}

Screen::Screen() : b(SW * SH, 0), lanes(kLanes), shown(kStepsShown), wasShown(kStepsShown, false) {
	for (double& r : readAt)
		r = -1e9;
	p = palette(0);
	theme = 0;
}

void Screen::setView(int display) {
	const Area& d = kViews[display];
	const Bounds q = {d.x, d.y, d.w, d.h};
	v = q;
}

void Screen::rect(int x, int y, int w, int h, Colour c) { // nothing is drawn outside the display
	const int x1 = std::min(v.w, x + w), y1 = std::min(v.h, y + h);
	x = std::max(x, 0);
	y = std::max(y, 0);
	if (x1 <= x)
		return;
	for (int j = y; j < y1; j++) {
		Colour* row = &b[(j + v.y) * SW + v.x];
		std::fill(row + x, row + x1, c);
	}
}

void Screen::big(const std::string& s, int x, int y, Colour c) {
	for (char q : s) {
		const Glyph& g = kBig[q & 127];
		for (int j = 0; j < 9; j++)
			for (int i = 0; i < 8; i++)
				if (g.rows[j] >> (7 - i) & 1)
					rect(x + i, y + j, 1, 1, c);
		x += 8;
	}
}

int Screen::small(const std::string& s, int x, int y, Colour c) {
	for (char q : s) {
		if (q == ' ') {
			x += 3;
			continue;
		}
		const Glyph& g = smallGlyph(q);
		for (int j = 0; j < 7; j++)
			for (int i = 0; i < g.w; i++)
				if (g.rows[j] >> (7 - i) & 1)
					rect(x + i, y + j, 1, 1, c);
		x += g.w + 1;
	}
	return x;
}

void Screen::hit(int x, int y, int w, int h, Hit::Kind kind, int a, int c) {
	const Hit q = {kind, x + v.x, y + v.y, w, h, a, c};
	hits.push_back(q);
}

Screen::Hit Screen::hitAt(int x, int y) const {
	for (const Hit& h : hits)
		if (x >= h.x && x < h.x + h.w && y >= h.y && y < h.y + h.h)
			return h;
	const Hit none = {Hit::NOTHING, 0, 0, 0, 0, 0, 0};
	return none;
}

bool Screen::anyHeld() const {
	for (int k = 0; k < kKeys; k++)
		if (held((Key) k))
			return true;
	return false;
}

// ---- The cursor and the selection: always a solid block, whether the keys come from the computer or through the inputs.

void Screen::cursor(int x, int y, int w, int h) {
	if (!gliding || glideScreen != ed->screen) {
		cx = x;
		cy = y;
		cw = w;
		ch = h;
		gliding = true;
		glideScreen = ed->screen;
	}
	else {
		const double a = 1. - std::exp(-(t - lastT) / 22.);
		auto glide = [a](double& from, double to) {
			from += (to - from) * a;
			if (std::fabs(to - from) < .6)
				from = to;
		};
		glide(cx, x);
		glide(cy, y);
		glide(cw, w);
		glide(ch, h);
	}
	hasTarget = true;
}

// Fills a block and turns what stands in it around: the ground takes the colour, and what was written takes the ground's.
void Screen::invert(int x, int y, int w, int h, Colour c, const Bounds* except) {
	const Colour soft = mix(c, p.bg, .72);
	for (int j = std::max(0, y); j < std::min(v.h, y + h); j++) {
		Colour* row = &b[(j + v.y) * SW + v.x];
		const Colour ground = row[EW - 1];
		for (int i = std::max(0, x); i < std::min(EW, x + w); i++) {
			if (except && j >= except->y && j < except->y + except->h && i >= except->x && i < except->x + except->w)
				continue;
			const Colour q = row[i];
			row[i] = q == ground || q == p.bg || q == rest || q == far || q == farMuted ? c : q == p.dim || q == p.faint ? soft : p.bg;
		}
	}
}

void Screen::drawCursor() { // drawn last, so that it inverts what is under it
	if (!hasTarget)
		return;
	const Colour c = ed->armed >= 0 && ed->screen == SCREEN_PHRASE ? p.rec : held(KEY_EDIT) ? p.mark : p.ink;
	invert(nearest(cx), nearest(cy), nearest(cw), nearest(ch), c, nullptr);
}

void Screen::drawSelection() {
	const Bounds c = {nearest(cx), nearest(cy), nearest(cw), nearest(ch)};
	if (hasSelection)
		invert(selected.x, selected.y, selected.w - selected.x, selected.h - selected.y, p.mark, hasTarget ? &c : nullptr);
}

// ---- News from the engine.

void Screen::step(const StepShown& s) {
	if (s.phrase >= kPhrases || s.row >= kSteps)
		return;
	shown[s.phrase * kSteps + s.row] = s;
	wasShown[s.phrase * kSteps + s.row] = true;
}

void Screen::lane(const LaneRow& l) {
	lanes[laneCount % kLanes] = l;
	laneCount++;
	if (laneCount >= kLanes * 1000) // it only has to go on counting beats and places in the ring
		laneCount -= kLanes * 880; // whole beats, and whole columns of laneAt
}

// Twelve rows a step, and eight columns for eleven rows, so that a phrase's sixteen steps are shown. A column always shows the same
// row while it moves to the left: a note keeps its length on the way.
int Screen::laneColumns() const { return (laneCount - 1) * 8 / 11; }
const LaneRow* Screen::laneAt(int x) const {
	const int column = laneColumns() - (PAST - 1 - x), row = column * 11 / 8;
	return laneCount && column >= 0 && laneCount - row <= kLanes ? &lanes[row % kLanes] : nullptr;
}

void Screen::trace(const View& view) {
	for (int k = 0; k < kSources; k++) {
		if (view.readCount[k] != readCount[k])
			readAt[k] = t;
		readCount[k] = view.readCount[k];
	}
	for (int k = 0; k < 4; k++) {
		traces[k][traceCount[k] % kTrace] = view.in[k];
		if (++traceCount[k] >= kTrace * 1000)
			traceCount[k] -= kTrace * 900;
	}
}

// ---- Everything.

void Screen::draw(const Editor& editor, const View& view, double now) {
	ed = &editor;
	st = &view;
	m = editor.doc.song().b;
	t = now;
	hits.clear();
	hasTarget = hasSelection = false;
	const int wanted = m[Song::proj(PROJ_THEME)];
	if (wanted != theme && wanted < kThemes) {
		theme = wanted;
		p = palette(theme);
	}
	for (int k = 0; k < 4; k++) {
		setView(k);
		input(k);
	}
	rest = mix(p.bg, p.mark, .28);
	farMuted = mix(p.bg, p.mark, .35);
	far = mix(p.bg, p.mark, .55);
	setView(DISPLAY_TEMPO);
	tempo();
	setView(DISPLAY_PATTERN);
	rect(0, 0, v.w, v.h, p.bg);
	header();
	switch (ed->screen) {
		case SCREEN_SONG: song(); break;
		case SCREEN_CHAIN: chain(); break;
		case SCREEN_PHRASE: phrase(); break;
		case SCREEN_INST: instrument(); break;
		case SCREEN_TABLE: table(); break;
		case SCREEN_PROJECT: project(); break;
		case SCREEN_GROOVE: groove(); break;
		default: mods(); break;
	}
	if (ed->picking)
		picker();
	drawSelection();
	drawCursor();
	status();
	setView(DISPLAY_ROWS);
	instruments();
	for (int i = 0; i < 2; i++) {
		setView(DISPLAY_X + i);
		source(i);
	}
	setView(DISPLAY_LOGIC);
	logic();
	lastT = t;
}

// The letter, the voltage now, and under it the last second or two with a line at 0 V.
void Screen::input(int k) {
	const int w = v.w, H = v.h, x0 = 13, W = w - x0, y0 = 10, h = H - y0;
	const bool both = m[Song::proj(PROJ_RANGE + k)];
	const int zero = both ? y0 + (h >> 1) : H - 1;
	const std::string letter(1, "ABCD"[k]);
	rect(0, 0, w, H, p.bg);
	if (!st->patched[k]) {
		rect(0, 0, 11, H, p.band);
		big(letter, 2, 6, p.mid);
		for (int i = 0; i < W; i += 4)
			rect(x0 + i, zero, 2, 1, p.num);
		return;
	}
	rect(0, 0, 11, H, t - readAt[SOURCE_A + k] < 130. ? p.inst[1] : p.ink); // it lights up when a command reads it
	big(letter, 2, 6, p.bg);
	rect(x0, zero, W, 1, p.dim);
	int last = -1;
	for (int i = 0; i < W; i++) {
		const int back = (W - 1 - i) * 4;
		if (back >= std::min<int>(traceCount[k], kTrace))
			continue;
		const double volts = traces[k][(traceCount[k] - 1 - back) % kTrace];
		const int y = H - 1 - nearest(clamp(both ? (volts + 5.) / 10. : volts / 10., 0., 1.) * (h - 1));
		const int from = last < 0 ? y : last;
		rect(x0 + i, std::min(y, from), 1, std::abs(y - from) + 1, p.ink);
		last = y;
	}
	const std::string s = decimals(st->in[k], 1);
	small("V", w - 5, 0, p.mid);
	small(s, w - 6 - smallWidth(s), 0, p.ink);
}

// Two lines, each from the left edge to the right: the tempo, and how the song is running.
void Screen::tempo() {
	const int w = v.w, h = v.h, y = h - 7;
	rect(0, 0, w, h, p.bg);
	const std::string n = std::to_string((int) std::lround(st->tempo));
	const Glyph& first = kBig[n[0] & 127];
	int left = 8;
	for (uint8_t row : first.rows)
		for (int i = 0; i < left; i++)
			if (row >> (7 - i) & 1)
				left = i;
	big(n, -left, 0, st->playing ? p.ink : p.mid);
	if (n.size() < 4)
		smallRight("BPM", w, 2, p.mid);
	if (ed->armed >= 0) {
		rect(0, h - 11, w, 11, (int64_t) std::floor(t / 400.) % 2 && st->playing ? mix(p.rec, p.bg, .35) : p.rec);
		smallRight("REC", w - 2, h - 9, theme == THEME_PAPER ? p.bg : 0xffffffff);
		return;
	}
	if (!st->playing) {
		rect(0, y, 7, 7, p.mid);
		smallRight("STOP", w, y, p.mid);
		return;
	}
	for (int i = 0; i < 4; i++)
		rect(i * 2, y + i, 2, 7 - i * 2, p.play);
	static const char* const modes[] = {"SONG", "CHAIN", "PHRASE"};
	smallRight(ed->live && st->mode == PLAY_SONG ? "LIVE" : modes[st->mode], w, y, p.ink); // what plays; where it is, the screens show
}

// The path from song to table, and the map that Shift and the arrows walk.
void Screen::header() {
	const bool shift = held(KEY_SHIFT) && !ed->hasSelection() && !held(KEY_OPTION);
	rect(0, 0, EW, BAND, p.band);
	struct Tab {
		ScreenId screen;
		int x, y;
		const char* name;
		std::string number;
	};
	const Tab tabs[kScreens] = {
		{SCREEN_SONG, CX, 15, ed->live ? "LIVE" : "SONG", hex2(ed->cursors[SCREEN_SONG].row)}, {SCREEN_CHAIN, C2, 15, "CHAIN", hex2(ed->chain)},
		{SCREEN_PHRASE, K1, 15, "PHRASE", hex2(ed->phrase)}, {SCREEN_INST, K2, 15, "INST", hex1(ed->inst)}, {SCREEN_TABLE, K3, 15, "TABLE", hex2(ed->table)},
		{SCREEN_PROJECT, CX, 4, "PROJECT", ""}, {SCREEN_GROOVE, K1, 4, "GROOVE", hex2(ed->groove)}, {SCREEN_MODS, K2, 4, "MODS", ""}};
	for (const Tab& q : tabs) {
		const bool on = q.screen == ed->screen, low = q.y > 5;
		bool near = false;
		for (int k = KEY_LEFT; k <= KEY_RIGHT; k++)
			near = near || (shift && Editor::leadsTo(ed->screen, (Key) k) == q.screen);
		const int w = smallWidth(q.name), wn = q.number.empty() ? 0 : low ? (int) q.number.size() * 8 + 2 : smallWidth(q.number) + 3, W = w + wn;
		if (near)
			rect(q.x - 3, low ? 14 : 2, W + 6, low ? 13 : 11, p.sel);
		if (on)
			rect(q.x, low ? 25 : 12, W, low ? 2 : 1, p.mark);
		const Colour c = on || near ? p.ink : p.mid;
		small(q.name, q.x, low ? q.y + 2 : q.y, c);
		if (!q.number.empty()) {
			if (low)
				big(q.number, q.x + w + 3, q.y, on || near ? p.ink : mix(p.mid, p.ink, .35));
			else
				small(q.number, q.x + w + 3, q.y, c);
		}
		hit(q.x - 3, low ? 14 : 0, W + 6, low ? 13 : 14, Hit::SCREEN, q.screen, 0);
	}
}

// ---- The screens.

void Screen::heads(const std::vector<Head>& l) {
	for (const Head& h : l)
		small(h.text, h.x, HEAD, p.mid);
}
int Screen::rowY(int r) { return FIRST + UP + r * STEP; }

void Screen::rowGround(int r, bool on, Colour c, int y) {
	if (on)
		rect(0, y - UP, EW, STEP, mix(p.bg, c, .3));
	else if (r % 4 == 0)
		rect(0, y - UP, EW, STEP, p.bg2);
}

bool Screen::isSelected(int r, int c) const {
	if (!ed->hasSelection())
		return false;
	const Editor::Box s = ed->selection();
	return r >= s.r0 && r <= s.r1 && c >= s.c0 && c <= s.c1;
}

// Remembers the selection and the cursor, to be drawn over the text, and makes a place to click.
void Screen::cellBox(int r, int c, int x, int w, int shownRow) {
	const int y = rowY(shownRow < 0 ? r : shownRow);
	if (isSelected(r, c)) {
		if (!hasSelection) {
			const Bounds none = {SW, SH, 0, 0};
			selected = none;
			hasSelection = true;
		}
		selected.x = std::min(selected.x, x - 3);
		selected.y = std::min(selected.y, y - UP);
		selected.w = std::max(selected.w, x + w + 2);
		selected.h = std::max(selected.h, y - UP + STEP);
	}
	if (ed->cursor().row == r && ed->cursor().col == c)
		cursor(x - 3, y - UP, w + 5, STEP);
	hit(x - 3, y - UP, w + 6, STEP, Hit::CELL, r, c);
}

// Points at the row that plays, from its left. Dim if only muted tracks play it.
void Screen::playhead(int x, int y, bool isMuted) {
	for (int i = 0; i < 6; i++)
		rect(x + i, y - 1 + i, 1, 11 - i * 2, isMuted ? mix(p.bg, p.play, .45) : p.play);
}

std::vector<Screen::Playing> Screen::playing() const {
	std::vector<Playing> l;
	if (st->playing)
		for (int k = 0; k < kTracks; k++)
			if (st->tracks[k].on) {
				const Playing q = {k, &st->tracks[k]};
				l.push_back(q);
			}
	return l;
}

int Screen::chainLength(int c) const {
	int n = 0;
	while (n < kSteps && c < kChains && m[Song::chain(c, n)] != kNone)
		n++;
	return n ? n : 1;
}

void Screen::song() {
	auto X = [](int k) { return END - 16 - (7 - k) * 41; };
	const bool lit = (int64_t) std::floor(t / 160.) % 2;
	small("TRACK", CX, HEAD, p.mid);
	for (int k = 0; k < kTracks; k++) {
		small(hex1(k), X(k), HEAD, isMuted(k) ? p.dim : ed->track == k ? p.ink : p.mid);
		if (isMuted(k))
			rect(X(k) - 2, HEAD + 3, 8, 1, p.mid);
	}
	for (int i = 0; i < 16; i++) {
		const int r = ed->songTop + i, y = rowY(i);
		rowGround(r, false, 0, y);
		big(hex2(r), CX, y, r % 4 ? p.num : p.mid);
		for (int k = 0; k < kTracks; k++) {
			const int c = m[Song::row(r, k)], x = X(k);
			const View::TrackView& a = st->tracks[k];
			const bool stops = a.cue == Engine::CUE_STOP || (a.cue >= 0 && m[Song::row(a.cue, k)] == kNone); // when its time comes
			if (st->playing && st->mode == PLAY_SONG && a.on && a.song == r) { // how far the chain has got
				const double done = (a.chainRow * 16 + a.row) / (chainLength(c) * 16.);
				if (isSelected(r, k))
					rect(x, y + 9, std::max(1, nearest(16 * done)), 1, p.ink);
				else {
					rect(x - 3, y - UP, 21, STEP, rest);
					rect(x - 3, y - UP, nearest(21 * done), STEP, isMuted(k) ? farMuted : far);
				}
				if (!stops || lit)
					playhead(x - 10, y, isMuted(k));
			}
			if (st->playing && a.cue == r && lit) // it comes next
				playhead(x - 10, y, isMuted(k));
			cellBox(r, k, x, 16, i);
			big(c == kNone ? "--" : hex2(c), x, y, c == kNone ? p.dim : isMuted(k) ? p.mid : p.ink);
		}
	}
}

void Screen::chain() {
	heads({{"PH", C1}, {"TSP", C2}, {"STEPS", K1}});
	const std::vector<Playing> all = playing();
	for (int r = 0; r < kSteps; r++) {
		const int y = rowY(r), ph = m[Song::chain(ed->chain, r)], ts = m[Song::chain(ed->chain, r) + 1];
		const View::TrackView* here = nullptr;
		bool quiet = true;
		for (const Playing& q : all)
			if (st->mode < PLAY_PHRASE && q.at->chain == ed->chain && q.at->chainRow == r) {
				here = here ? here : q.at;
				quiet = quiet && isMuted(q.track);
			}
		rowGround(r, here, p.mark, y);
		p.faint = here ? p.num : p.dim;
		if (here)
			playhead(PLAYS, y, quiet);
		big(hex1(r), CX, y, here ? p.ink : r % 4 ? p.num : p.mid);
		cellBox(r, 0, C1, 16);
		big(ph == kNone ? "--" : hex2(ph), C1, y, ph == kNone ? p.faint : p.ink);
		cellBox(r, 1, C2, 16);
		big(hex2(ts), C2, y, ts ? p.ink : p.faint);
		for (int s = 0; s < kSteps; s++) { // the phrase, step by step
			const int x = K1 + s * 14;
			if (ph == kNone) {
				if (s % 4 == 0)
					rect(x, y + 4, 2, 1, p.dim);
				continue;
			}
			const uint8_t* o = m + Song::step(ph, s);
			const bool now = here && here->row == s;
			if (now)
				rect(x - 1, y - 1, 13, 11, p.ink);
			if (o[0] < kNotes) {
				const int h = 2 + nearest((o[1] > 127 ? 100 : o[1]) / 127. * 7);
				rect(x, y + 9 - h, 11, h, now ? p.bg : o[2] < kInstruments ? p.inst[o[2]] : p.mid);
			}
			else
				rect(x + 4, y + 4, 3, 1, now ? p.bg : p.faint);
		}
	}
	p.faint = p.dim;
}

void Screen::phrase() {
	heads({{"NOTE", C1}, {"VEL", C2}, {"INST", C3}, {"CMD", K1}, {"CMD", K2}, {"CMD", K3}});
	const std::vector<Playing> all = playing();
	int sounding = -1;
	for (int r = 0; r < kSteps; r++) {
		const int off = Song::step(ed->phrase, r), y = rowY(r), n = m[off], vel = m[off + 1], i = m[off + 2];
		bool here = false, quiet = true;
		for (const Playing& q : all)
			if (q.at->phrase == ed->phrase && q.at->row == r) {
				here = true;
				quiet = quiet && isMuted(q.track);
			}
		const int at = ed->phrase * kSteps + r;
		const StepShown* live = here && ed->phrase < kPhrases && wasShown[at] ? &shown[at] : nullptr;
		const bool cut = live && live->cut;
		const int ic = i < kInstruments ? i : sounding;
		rowGround(r, here, p.mark, y);
		p.faint = here ? p.num : p.dim;
		big(hex1(r), CX, y, here ? p.ink : r % 4 ? p.num : p.mid);
		if (n < kNotes) // how long the note is held
			sounding = ic;
		else if (n == kOff)
			sounding = -1;
		if (sounding >= 0)
			rect(HOLDS, y - UP + (n < kNotes ? 2 : 0), 3, n < kNotes ? STEP - 2 : STEP, mix(p.bg, p.inst[sounding], n < kNotes ? 1. : .55));
		if (here)
			playhead(PLAYS, y, quiet);
		cellBox(r, 0, C1, 24);
		big(noteName((uint8_t) n), C1, y, n == kNone ? p.faint : cut ? p.mid : ic < 0 ? p.mid : p.inst[ic]); // as written: what a command makes of it is heard, and seen at the outputs
		cellBox(r, 1, C2, 16);
		big(vel > 127 ? "--" : hex2(vel), C2, y, vel > 127 ? p.faint : cut ? p.mid : p.ink);
		cellBox(r, 2, C3 + 1, 8);
		if (i < kInstruments) {
			rect(C3, y - 1, 9, 11, cut ? p.mid : p.inst[i]);
			big(hex1(i), C3 + 1, y, p.bg);
		}
		else
			big("-", C3, y, p.faint);
		commands(off + 3, y, r, 3, live);
	}
	p.faint = p.dim;
}

void Screen::commands(int off, int y, int r, int firstColumn, const StepShown* live) {
	for (int j = 0; j < kColumns; j++) {
		const int k = m[off + j * 2], x = K1 + j * KP;
		const bool touched = live && live->touched >> j & 1, cut = live && live->cut && j < live->cut - 1;
		const int value = touched ? live->value[j] : m[off + j * 2 + 1];
		cellBox(r, firstColumn + j * 2, x, 24);
		cellBox(r, firstColumn + j * 2 + 1, x + 28, 16);
		const Colour c = !k ? p.faint : cut ? p.mid : p.ink; // dim on the playing row: skipped this time
		big(k ? commandName(k) : "---", x, y, c);
		if (!k)
			big("--", x + 28, y, p.faint);
		else if (commandReadsSource(k)) { // the source it reads
			rect(x + 26, y - 1, 8, 11, cut ? mix(p.bg, p.mid, .55) : p.mid);
			small(hex1(value >> 4), x + 28, y + 1, p.bg);
			big(hex1(value), x + 36, y, c);
		}
		else
			big(hex2(value), x + 28, y, touched ? p.inst[1] : c);
	}
}

void Screen::table() {
	heads({{"TSP", C1}, {"VEL", C2}, {"CMD", K1}, {"CMD", K2}, {"CMD", K3}});
	for (int r = 0; r < kSteps; r++) {
		const int off = Song::table(ed->table, r), y = rowY(r), vel = m[off + 1];
		int who = -1; // several instruments may run the same table, each on a row of its own
		for (int i = 0; i < kInstruments; i++)
			if (st->voices[i].table == ed->table && st->voices[i].tableRow == r)
				who = i;
		const bool on = who >= 0;
		rowGround(r, on, on ? p.inst[who] : 0, y);
		p.faint = on ? p.num : p.dim;
		if (on)
			playhead(PLAYS, y, isMutedInstrument(who));
		big(hex1(r), CX, y, on ? p.ink : r % 4 ? p.num : p.mid);
		cellBox(r, 0, C1, 16);
		big(hex2(m[off]), C1, y, m[off] ? p.ink : p.faint);
		cellBox(r, 1, C2, 16);
		big(vel > 127 ? "--" : hex2(vel), C2, y, vel > 127 ? p.faint : p.ink);
		commands(off + 2, y, r, 2, nullptr);
	}
	p.faint = p.dim;
}

void Screen::groove() {
	heads({{"TICKS", C1}});
	const uint8_t* g = m + Song::groove(ed->groove, 0);
	int n = 0;
	while (n < kSteps && g[n] != kNone)
		n++;
	for (int r = 0; r < kSteps; r++) {
		const int y = rowY(r), ticks = g[r];
		rowGround(r, false, 0, y);
		big(hex1(r), CX, y, r % 4 ? p.num : p.mid);
		cellBox(r, 0, C1, 16);
		big(ticks == kNone ? "--" : hex2(ticks), C1, y, ticks == kNone ? p.dim : p.ink);
		const int w = ticks == kNone ? n ? g[r % n] : 0 : ticks;
		for (int k = 0; k < std::min(w, 32); k++)
			rect(C2 + k * 7, y + 1, 6, 7, ticks == kNone ? p.band : k % 6 == 0 ? p.mark : mix(p.bg, p.mark, .5));
	}
}

// A field of INST, MODS or PROJECT. Returns where it ends.
int Screen::field(const Editor::Field& f, int r, int c, int x, int y, Colour col) {
	const std::string s = ed->fieldText(f);
	const int w = std::max(8, (int) s.size() * 8);
	if (ed->cursor().row == r && std::min(ed->cursor().col, rowLength - 1) == c) {
		if (f.type == Editor::Field::CHAR)
			cursor(x - 1, y - 1, 9, 11);
		else
			cursor(x - 2, y - 1, w + 3, 11);
	}
	big(s, x, y, col);
	const int beside = f.type == Editor::Field::CHAR ? 0 : 2; // letters stand close together
	hit(x - beside, y - 2, w + 2 * beside, 13, Hit::CELL, r, c);
	return x + w;
}

void Screen::instrument() {
	const Editor::Fields f = ed->fields();
	const Colour col = p.inst[ed->inst];
	const float* o = st->voices[ed->inst].out;
	auto at = [&](int r, int c, int x, int y, Colour q) {
		rowLength = (int) f[r].size();
		field(f[r][c], r, c, x, y, q);
	};
	auto label = [&](const char* s, int x, int y) { small(s, x, y + 2, p.mid); };
	label("NAME", CX, rowY(1));
	rect(C2 - 1, rowY(1) + 11, 72, 1, p.dim);
	for (int c = 0; c < 8; c++)
		at(0, c, C2 + c * 9, rowY(1), col);
	label("VOICES", K2, rowY(1)); // a name of eight letters reaches past K1
	at(0, 8, K2 + 36, rowY(1), p.ink);
	label("TRANSPOSE", CX, rowY(3));
	at(1, 0, C2, rowY(3), p.ink);
	label("GATE", K1, rowY(3));
	at(1, 1, K2, rowY(3), p.ink);
	label("TABLE", CX, rowY(4));
	at(2, 0, C2, rowY(4), p.ink);
	label("TABLE SPEED", K1, rowY(4));
	at(2, 1, K2, rowY(4), p.ink);
	label("ARP SPEED", CX, rowY(5));
	at(3, 0, C2, rowY(5), p.ink);
	label("VEL", K1, rowY(5));
	at(3, 1, K2, rowY(5), p.ink);

	static const char* const names[kChannels] = {"V/OCT", "GATE", "VEL", "MOD", "CC1", "CC2", "CC3", "CC4"};
	const int hy = rowY(8) - UP - 10;
	rect(0, hy - 7, EW, 1, p.band);
	small("NAME", C2, hy, p.mid);
	small("RANGE", K1, hy, p.mid);
	small("VALUE", K2, hy, p.mid);
	smallRight("OUTPUT", END, hy, p.mid);
	for (int k = 0; k < kChannels; k++) { // the eight channels of this instrument's cable, live
		const int y = rowY(8 + k), c = k - 3;
		if (k % 2 == 0)
			rect(0, y - UP, EW, STEP, p.bg2);
		small(names[k], CX, y + 2, k < 3 ? p.mid : p.ink);
		const bool both = k == 0 || (c >= 0 && m[Song::cc(ed->inst, c, CC_RANGE)]);
		if (c >= 0) {
			const int r = 4 + c, last = (int) f[r].size() - 1;
			if (c)
				for (int n = 0; n < 6; n++)
					at(r, n, C2 + n * 8, y, p.ink);
			at(r, last - 1, K1, y, p.mid);
			at(r, last, K2, y, p.ink);
		}
		const int x0 = K2 + 32, w = 64;
		const double volts = clamp(both ? (o[k] + 5.) / 10. : o[k] / 10., 0., 1.);
		rect(x0, y + 4, w, 3, p.band);
		if (both) {
			const int a = x0 + w / 2, e = x0 + nearest(volts * w);
			rect(std::min(a, e), y + 2, std::max(1, std::abs(e - a)), 7, col);
			rect(a, y + 1, 1, 9, p.dim);
		}
		else
			rect(x0, y + 2, nearest(volts * w), 7, col);
		smallRight(decimals(o[k], 2), END, y + 2, p.ink);
	}
}

// A modulator's curve, 0 to 1, at a place from 0 to 1 in its picture.
static double curve(const uint8_t* q, double x) {
	if (q[0] == MOD_LFO) {
		static const double steps[] = {.2, .9, .5, .7, .1, .6, .35, .8};
		const double u = std::fmod(x * 2., 1.);
		switch (q[3]) {
			case LFO_SIN: return .5 + .5 * std::sin(u * 6.2832);
			case LFO_TRI: return u < .25 ? .5 + u * 2 : u < .75 ? 1 - (u - .25) * 2 : (u - .75) * 2;
			case LFO_DOWN: return 1 - u;
			case LFO_UP: return u;
			case LFO_SQR: return u < .5 ? 1 : 0;
			default: return steps[std::min(7, (int) std::floor(x * 8))];
		}
	}
	auto fall = [](double u) { return u * u; };
	if (q[0] == MOD_AHD) {
		const double a = q[3], h = q[4], d = q[5], at = x * std::max(1., a + h + d);
		return at < a ? at / a : at < a + h ? 1 : d ? fall(std::max(0., 1 - (at - a - h) / d)) : 0;
	}
	const double a = q[3], d = q[4], s = q[5] / 255., r = q[6], at = x * std::max(1., a + d + 24 + r);
	return at < a ? at / a : at < a + d ? s + (1 - s) * fall(1 - (at - a) / d) : at < a + d + 24 ? s : r ? s * fall(std::max(0., 1 - (at - a - d - 24) / r)) : 0;
}

void Screen::mods() {
	const Editor::Fields f = ed->fields();
	const Colour col = p.inst[ed->inst];
	const int X = CX, W = 104, H = 58;
	for (int k = 0; k < kMods; k++) {
		const int y = FIRST + k * 72;
		const uint8_t* q = m + Song::mod(ed->inst, k, 0);
		if (k)
			rect(0, y - 6, EW, 1, p.band);
		rect(X, y, W, H + 4, p.bg2);
		small("MOD " + hex1(k + 1), X + 5, y + 6, p.num);
		if (q[0]) { // the curve as it is, and where it is now
			const bool down = s8(q[2]) < 0;
			const double amount = std::abs(s8(q[2])) / 127.;
			auto level = [&](double x) {
				const double c = curve(q, x) * amount;
				return nearest(y + H - (down ? 1 - c : c) * (H - 16) + 1);
			};
			int last = 0;
			for (int x = 0; x < W; x++) {
				const int e = level((double) x / W);
				rect(X + x, e, 1, y + H + 3 - e, mix(p.bg2, col, .22));
				if (x && std::abs(e - last) > 1)
					rect(X + x, std::min(e, last), 2, std::abs(e - last) + 1, col);
				rect(X + x, e, 1, 2, col);
				last = e;
			}
			const View::ModView& s = st->voices[ed->inst].mod[k];
			double at;
			if (q[0] == MOD_LFO)
				at = s.phase / 2.;
			else if (q[0] == MOD_AHD)
				at = s.time / std::max(1., (double) q[3] + q[4] + q[5]);
			else {
				const double all = q[3] + q[4] + 24. + q[6];
				at = s.released >= 0 ? (q[3] + q[4] + 24. + s.released) / all : std::min((double) s.time, q[3] + q[4] + 12.) / all;
			}
			if (at >= 0. && at < 1.) {
				const int x = X + (int) std::floor(at * W), e = level(at);
				rect(x, y, 1, H + 4, p.mid);
				rect(x - 2, e - 1, 5, 5, p.ink);
			}
		}
		for (int half = 0; half < 2; half++) {
			const std::vector<Editor::Field>& row = f[k * 2 + half];
			for (int c = 0; c < (int) row.size(); c++) {
				const int x = K1 + c * (row.size() == 4 ? 46 : KP), yy = y + 5 + half * 31;
				small(row[c].label, x, yy + 1, p.mid);
				rowLength = (int) row.size();
				field(row[c], k * 2 + half, c, x, yy + 11, q[0] ? p.ink : p.dim);
			}
		}
	}
}

void Screen::project() {
	enum { TEMPO, KEY = 2, INPUTS = 6, RECORD };
	static const int group[] = {0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 3}, ground[] = {1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1}; // what belongs together stands together
	const Editor::Fields f = ed->fields();
	for (int r = 0; r < (int) f.size(); r++) {
		const int y = FIRST + r * 16 + group[r] * 6 + 3;
		if (ground[r])
			rect(0, y - 3, EW, 16, p.bg2);
		small(r == RECORD ? "RECORD" : f[r][0].label, CX, y + 2, p.mid);
		int x = C3;
		rowLength = (int) f[r].size();
		for (int c = 0; c < rowLength; c++) {
			if (r == INPUTS) {
				const int at = C3 + c * 52;
				rect(at, y, 8, 9, p.mid);
				small(std::string(1, "ABCD"[c]), at + 2, y + 1, p.bg);
				field(f[r][c], r, c, at + 10, y, p.ink);
				continue;
			}
			if (r == RECORD)
				x = small(f[r][c].label, x, y + 2, p.mid) + 4;
			x = field(f[r][c], r, c, x, y, p.ink) + (r == RECORD ? 14 : 12);
			if (r == KEY && c == 0)
				x = K1;
			if (r == TEMPO)
				small("BPM", x - 8, y + 2, p.mid);
		}
	}
}

// The list of all commands.
void Screen::picker() {
	static const int X[] = {CX, C2, K1, K2, K3};
	rect(0, BAND, EW, v.h - BAND, p.bg);
	hits.clear();
	for (int x = 0; x < Editor::pickColumns(); x++) {
		const char* const* names = Editor::pickColumn(x);
		small(names[0], X[x], HEAD, p.mid);
		for (int k = 1; names[k]; k++) {
			const int y = rowY(k * 2 - 2);
			const bool on = ed->pickX == x && ed->pickY == k;
			if (on)
				rect(X[x] - 3, y - UP, 29, STEP, p.ink);
			big(names[k], X[x], y, on ? p.bg : p.ink);
			hit(X[x] - 3, y - UP, 30, 2 * STEP, Hit::PICK, x, k);
		}
	}
	hasTarget = gliding = false;
}

// What is under the cursor, or what the keys do; and the track, where nothing else tells it.
void Screen::status() {
	if (keysDo())
		return;
	const std::string s = upper(ed->info()), where = ed->picking ? "" : ed->place();
	if (!s.empty())
		small(s, CX, SAYS, anyHeld() && !ed->picking ? p.mid : p.ink);
	const int w = smallWidth(where);
	if (!where.empty() && w + smallWidth(s) < END - CX - 8) {
		small(where, END - w, SAYS, p.mid);
		if (isMuted(ed->track))
			rect(END - w - 1, SAYS + 3, w + 2, 1, p.ink);
	}
}

// While a key is held: the other keys, bright, and what each does then.
bool Screen::keysDo() {
	if (ed->picking || !(anyHeld() || ed->hasSelection()))
		return false;
	const std::string s = trimmed(upper(ed->info()));
	std::vector<std::string> parts; // two spaces or more stand between them
	for (size_t k = 0; k < s.size();) {
		const size_t end = std::min(s.find("  ", k), s.size());
		parts.push_back(s.substr(k, end - k));
		k = end;
		while (k < s.size() && s[k] == ' ')
			k++;
	}
	if (parts.empty())
		return false;
	const std::string key = parts[0].substr(0, parts[0].find_first_of(" +"));
	bool arrows = !key.empty();
	for (char c : key)
		arrows = arrows && c >= 1 && c <= 4;
	if (key.size() == parts[0].size() || !(arrows || key == "SHIFT" || key == "OPTION" || key == "EDIT" || key == "PLAY"))
		return false;
	int all = (int) parts.size() - 1, x = CX;
	for (const std::string& q : parts)
		all += smallWidth(q);
	const int gap = std::min(14, (int) std::floor((double) (END - CX - all) / std::max<int>(1, (int) parts.size() - 1)));
	for (const std::string& q : parts) {
		const size_t space = q.find(' ');
		x = small(q.substr(0, space), x, SAYS, p.ink) + 3;
		x = small(space == std::string::npos ? "" : q.substr(space + 1), x, SAYS, p.mid) + gap;
	}
	return true;
}

// ---- The instruments.

// An instrument's colour as bright as its level. What counts is how far it stands out from the ground, so that the same level
// looks the same in every colour, and none sinks in.
Colour Screen::tone(Colour ground, Colour c, double level, double all) {
	const uint64_t key = (uint64_t) (ground & 0xffffff) << 40 | (uint64_t) (c & 0xffffff) << 16 | nearest(level * 24) << 8 | nearest(all * 100);
	const auto found = tones.find(key);
	if (found != tones.end())
		return found->second;
	if (tones.size() > 6000)
		tones.clear();
	auto light = [](Colour q) {
		static const double share[] = {.2126, .7152, .0722};
		double sum = .05;
		for (int k = 0; k < 3; k++) {
			const double a = (q >> k * 8 & 255) / 255.;
			sum += share[k] * (a <= .03928 ? a / 12.92 : std::pow((a + .055) / 1.055, 2.4));
		}
		return sum;
	};
	const double from = light(ground);
	auto far = [&](Colour q) {
		const double r = light(q) / from;
		return r < 1. ? 1. / r : r;
	};
	const double full = far(c), power = all < 1. ? all + .1 : 1.;
	const double want = level > 1. ? std::pow(full, power)
								   : std::pow(std::max(1.4, std::pow(std::min(1.7, full * .7), 1. - level) * std::pow(full, .62 * level)), power);
	double lo = 0., hi = 1.;
	for (int i = 0; i < 9; i++) {
		const double half = (lo + hi) / 2.;
		(far(mix(ground, c, half)) < want ? lo : hi) = half;
	}
	return tones[key] = mix(ground, c, hi);
}

std::string Screen::nameOf(int i) const { return trimmed(std::string((const char*) m + Song::inst(i, INST_NAME), 8)); }

bool Screen::isMutedInstrument(int i) const { // only muted tracks play it
	bool some = false;
	for (int k = 0; k < kTracks; k++)
		if (st->tracks[k].inst == i) {
			if (!isMuted(k))
				return false;
			some = true;
		}
	return some && !st->voices[i].gate;
}

// A row for each instrument, level with its jack. Time runs from left to right: what it has just played, then its name, the
// note that sounds and its number, and beside that the jack.
void Screen::instruments() {
	const int T = PAST, h = ROW - 1;
	rect(0, 0, OW, v.h, p.bg);
	for (int i = 0; i < kInstruments; i++) {
		const int y0 = PAD + 1 + i * ROW;
		const bool here = ed->inst == i;
		const double all = isMutedInstrument(i) ? .4 : st->playing ? 1. : .55;
		const Colour ground = here ? mix(p.bg2, p.inst[i], .13) : p.bg2;
		rect(0, y0, OW, h, ground);
		for (int a = laneCount % 48; a < 200; a += 48) { // the beats
			const int x = T - 1 - laneColumns() + ((laneCount - a) * 8 + 10) / 11; // the first column of the beat's first row
			if (a && laneCount >= a && x > 0 && x < T)
				rect(x, y0, 1, h, p.band);
		}
		auto on = [&](int x, int k) -> const LaneRow::Note* {
			const LaneRow* l = x < 0 ? nullptr : laneAt(x);
			const LaneRow::Note* n = l ? &l->notes[i][k] : nullptr;
			return n && (n->level > .02f || n->gate) ? n : nullptr;
		};
		const int voices = st->voices[i].voices;
		double lo = 1e9, hi = -1e9;
		for (int x = 0; x < T; x += 2)
			for (int k = 0; k < voices; k++)
				if (const LaneRow::Note* l = on(x, k)) {
					lo = std::min<double>(lo, l->pitch);
					hi = std::max<double>(hi, l->pitch);
				}
		// a note stands higher when it is higher
		const int thick = voices > 1 ? 3 : 5; // so that the notes of a chord stand apart
		const bool some = hi >= lo;
		const double was = hasMiddle[i] ? middle[i] : some ? (lo + hi) / 2 : 0., to = some ? (lo + hi) / 2 : was;
		const double scale = std::min(voices > 1 ? 36. : 18., (h - 6. - thick) / std::max(.01, hi - lo));
		middle[i] = std::fabs(to - was) < .01 ? to : was + (to - was) * .12;
		hasMiddle[i] = true;
		if (!some)
			rect(0, y0 + h / 2 - 1, T, 1, p.band);
		for (int k = 0; k < voices; k++)
			for (int x = 0; x < T; x++) {
				const LaneRow::Note* l = on(x, k);
				if (!l)
					continue;
				int d = 0;
				const LaneRow::Note* before = on(x - 1, k);
				while (d < 2 && before && before->trig == l->trig)
					before = on(x - 1 - ++d, k);
				if (before && !d)
					continue; // a gap of one pixel before the next note
				const int y = (int) clamp(y0 + h / 2 - 1 - thick / 2 - nearest((l->pitch - middle[i]) * scale), y0 + 1, y0 + h - 1 - thick);
				const bool start = d < (before ? 3 : 2) && (!before || before->trig != l->trig);
				rect(x, y, 1, thick, tone(ground, p.inst[i], start ? 1.12 : std::min(1.f, l->level), all));
			}
		const View::VoiceView& q = st->voices[i];
		const bool sounds = q.gate || q.level > .02f, played = q.trig > 0;
		std::string s = nameOf(i);
		while (smallWidth(s) > 29)
			s = trimmed(s.substr(0, s.size() - 1));
		if (sounds)
			rect(OW - 11, y0, 11, h, p.inst[i]);
		big(hex1(i), OW - 9, y0 + 8, sounds ? p.bg : tone(ground, p.inst[i], here ? 1. : .8, 1.)); // its number: filled while it sounds
		small(s, NAMES, y0 + (played ? 4 : 9), here ? p.ink : p.mid);
		if (played) // the note that sounds, or the last one
			small(noteName((uint8_t) clamp(nearest(kMiddleC + q.out[CH_PITCH] * 12.), 0, kNotes - 1)), NAMES, y0 + 14, sounds ? p.inst[i] : p.num);
		hit(0, y0, OW, ROW, Hit::INSTRUMENT, i, 0);
	}
}

// ---- The logic centre.

Colour Screen::colourOf(int source, int inst) const { // a track has the colour of the instrument it plays
	return isInput(source) ? p.ink : inst < kInstruments ? p.inst[inst] : p.mid;
}

// What X or Y is: the letter lights up while its source sounds, and beside it stands the source: a track, not an instrument, or an input.
void Screen::source(int i) {
	const int k = i ? ed->sourceY : ed->sourceX;
	const View::SourceView& q = st->sources[k];
	const Colour c = colourOf(k, q.inst);
	rect(0, 0, v.w, v.h, p.bg);
	rect(0, 0, 11, v.h, q.on ? c : p.band);
	big(i ? "Y" : "X", 2, 6, q.on ? p.bg : c);
	smallRight(isInput(k) ? "IN" : "TRK", v.w, 1, p.mid);
	big(std::string(1, "0123456789ABCD"[k]), v.w - 7, 11, p.ink);
}

// The last sixteen steps of X and Y as lines, and under them when each result was high. Below stand their jacks, in the same order.
void Screen::logic() {
	enum { T = 84, TOP = 64, LINE = 14, SPAN = 192 };
	static const char* const names[kResults] = {"AND", "OR", "XOR", "X>Y"};
	const int W = v.w, X1 = W - 11;
	const double all = st->playing ? 1. : .6;
	rect(0, 0, W, v.h, p.bg);
	rect(0, 0, W, TOP - 1, p.bg2);
	for (int i = 0; i < kResults; i++)
		rect(0, TOP + 1 + i * LINE, W, LINE - 1, p.bg2);
	for (int a = laneCount % 48; a < SPAN; a += 48) { // the beats
		const int x = T - 1 - a * T / SPAN;
		if (x <= 0)
			continue;
		rect(x, 0, 1, TOP - 1, p.band);
		for (int i = 0; i < kResults; i++)
			rect(x, TOP + 1 + i * LINE, 1, LINE - 1, p.band);
	}
	auto at = [&](int x) -> const LaneRow* {
		const int back = (T - 1 - x) * SPAN / T;
		return x >= 0 && back < std::min<int>(laneCount, kLanes) ? &lanes[(laneCount - 1 - back) % kLanes] : nullptr;
	};
	double lo = 1e9, hi = -1e9;
	for (int x = 0; x < T; x += 2)
		if (const LaneRow* l = at(x))
			for (const LaneRow::Compared& q : l->compared)
				if (q.counts) {
					lo = std::min<double>(lo, q.note);
					hi = std::max<double>(hi, q.note);
				}
	if (hi >= lo) { // never closer than ten semitones, and it glides
		const double mid = (lo + hi) / 2., half = std::max(5., (hi - lo) / 2.);
		auto glide = [](double& is, double to) { is = std::fabs(to - is) < .02 ? to : is + (to - is) * .12; };
		glide(lowest, mid - half);
		glide(highest, mid + half);
	}
	auto height = [&](double note) { return (int) clamp(nearest(5. + (highest - note) / (highest - lowest) * (TOP - 13)), 1, TOP - 5); };
	for (int x = 0; x < T; x++) {
		const LaneRow *l = at(x), *before = at(x - 1);
		if (!l)
			continue;
		const LaneRow::Compared* q = l->compared;
		const Colour c[2] = {colourOf(q[0].source, q[0].inst), colourOf(q[1].source, q[1].inst)};
		const int y[2] = {height(q[0].note), height(q[1].note)};
		if (q[0].counts && q[1].counts && y[0] != y[1]) // between the lines the colour of the higher one
			rect(x, std::min(y[0], y[1]) + 1, 1, std::abs(y[0] - y[1]), mix(p.bg2, c[q[0].note > q[1].note + .01f ? 0 : 1], .3 * all));
		for (int i = 1; i >= 0; i--)
			if (q[i].counts) {
				const bool goesOn = before && before->compared[i].counts && before->compared[i].strikes == q[i].strikes;
				rect(x, y[i], 1, 3, mix(p.bg2, c[i], (goesOn ? .8 : 1.) * all));
			}
		for (int i = 0; i < kResults; i++) {
			if (!l->on[i])
				continue;
			const bool was = before && before->on[i], fresh = !was || before->strikes[i] != l->strikes[i];
			if (!fresh || !was) // a gap of one pixel before the next one
				rect(x, TOP + 4 + i * LINE, 1, 7, mix(p.bg2, p.mark, (fresh ? 1. : .62) * all));
		}
	}
	if (const LaneRow* l = at(T - 1)) { // their letters ride on the lines
		const LaneRow::Compared* q = l->compared;
		const int y[2] = {height(q[0].note), height(q[1].note)};
		double to[2];
		for (int i = 0; i < 2; i++)
			to[i] = clamp(y[i] - 4, 0, TOP - 12);
		if (std::fabs(to[0] - to[1]) < 12.) {
			const int up = q[0].note >= q[1].note ? 0 : 1;
			to[up] = nearest(clamp((to[0] + to[1]) / 2., 6, TOP - 18) - 6.);
			to[1 - up] = to[up] + 12.;
		}
		for (int i = 0; i < 2; i++) {
			ride[i] = !riding || std::fabs(to[i] - ride[i]) < .6 ? to[i] : ride[i] + (to[i] - ride[i]) * .35;
			const int r = nearest(ride[i]);
			const Colour c = colourOf(q[i].source, q[i].inst), wire = mix(p.bg2, c, q[i].counts ? .8 : .35);
			rect(T + 2, y[i] + 1, 8, 1, wire);
			rect(T + 10, std::min(y[i] + 1, r + 5), 1, std::abs(y[i] + 1 - r - 5) + 1, wire);
			rect(T + 10, r + 5, X1 - T - 10, 1, wire);
			rect(X1, r, 11, 11, q[i].counts ? c : p.band);
			big(i ? "Y" : "X", X1 + 2, r + 1, q[i].counts ? p.bg : mix(p.bg2, c, .75));
		}
		riding = true;
	}
	for (int i = 0; i < kResults; i++) { // the digit that a command calls it by
		const int y = TOP + 1 + i * LINE, k = sourceOf(i);
		const bool high = st->sources[k].on, read = t - readAt[k] < 130.;
		if (high || read)
			rect(X1, y, 11, LINE - 1, read ? p.inst[1] : p.mark);
		big(hex1(k), X1 + 2, y + 2, high || read ? p.bg : p.mid);
		small(names[i], T + 4, y + 3, high ? p.ink : p.mid);
	}
}

void Lamps::update(const Editor& ed, const View& st, double now) {
	const double dt = std::max(0., std::min(200., now - last));
	const float slow = (float) std::exp(-dt / 90.), quick = (float) std::exp(-dt / 45.);
	const Palette p = palette(0); // the colours of the jacks' rings, in every theme
	const Colour warm = rgb(0xFFD9A8), amber = rgb(0xFFB03A), blue = rgb(0x58A6FF), red = rgb(0xFF5A36);
	const bool first = last < 0.;
	last = now;
	bool hit[kSources];
	for (int k = 0; k < kSources; k++) {
		const View::SourceView& q = st.sources[k];
		hit[k] = q.strikes != strikes[k] || (q.on && !on[k]);
		strikes[k] = q.strikes;
		on[k] = q.on;
	}
	for (int i = 0; i < DIALS * PLACES; i++) {
		const int k = sourceAt(i % PLACES);
		const View::SourceView& q = st.sources[k];
		glow[i] = hit[k] ? 1.f : glow[i] * slow;
		lamps[i].light = k == (i < PLACES ? ed.sourceX : ed.sourceY) ? .55f + .45f * std::max(q.on ? .7f : 0.f, glow[i]) : .34f * glow[i];
		lamps[i].colour = isTrack(k) && q.inst < kInstruments ? p.inst[q.inst] : warm;
	}
	// A lamp beside a jack shows what is at the jack, and nothing else: the more volts the brighter, blue below 0, and a flash
	// when the voltage changes or the gate goes high.
	for (int r = 0; r < kResults; r++) {
		const float v = st.volts[r];
		float &volts = glow[VOLTS + r], &gate = glow[GATES + r];
		volts = std::fabs(v - shown[r]) > .01f && !first ? 1.f : volts * slow;
		if (volts == 1.f || first)
			shown[r] = v;
		lamps[VOLTS + r].light = std::max(volts, std::fabs(v) < .005f ? 0.f : std::min(.6f, .2f + .1f * std::fabs(v)));
		lamps[VOLTS + r].colour = v < 0.f ? blue : amber;
		const bool high = st.gate[r] > 0.f;
		gate = st.rises[r] != rises[r] && !first ? 1.f : high ? std::max(.7f, gate * slow) : gate * quick;
		rises[r] = st.rises[r];
		lamps[GATES + r].light = gate;
		lamps[GATES + r].colour = red;
	}
}

} // namespace zhamba
