#include "Screen.hpp"
#include "Font.hpp"
#include <algorithm>
#include <cstdio>

namespace antioch {

enum { W = layout::WAVE_W, H = layout::WAVE_H };
enum { HEAD = 14 }; // the name of the file, and from there on the wave

// ---- Colours: Zhamba's six themes.

struct Theme {
	uint32_t bg, bg2, band, ink, mid, dim, sel, mark, rec, hue[12];
};
#define RAINBOW {0xEA5045, 0xF39235, 0xF9C806, 0xB4E04F, 0x4FC46A, 0x2FCFB4, 0x4DB9EE, 0x6C92FF, 0xA488FF, 0xD573DE, 0xF08CB4, 0xE6D3BE}
const char* const kThemeNames[kThemes] = {"Wine", "Navy", "Lagoon", "Amber", "Paper", "Mono"};
enum { PAPER = 4 };
static const Theme kThemeColours[kThemes] = {
	{0x17070C, 0x200C13, 0x2A111A, 0xFFEBD8, 0xC08C86, 0x613440, 0x5B2A35, 0xF0A78F, 0xFF3048, RAINBOW},
	{0x070D1C, 0x0B1529, 0x121F3A, 0xEAF3FF, 0x8099C4, 0x32466B, 0x24406E, 0x8DB2FF, 0xFF3A55, RAINBOW},
	{0x03181A, 0x062326, 0x0B3135, 0xE6FFF8, 0x68AFA9, 0x215155, 0x14545A, 0x66CFC0, 0xFF4058, RAINBOW},
	{0x140A00, 0x1D0F01, 0x2A1703, 0xFFD189, 0xC48434, 0x5E390D, 0x533006, 0xE08A1C, 0xFF4420,
		{0xFFB53E, 0xF08A12, 0xFFD98C, 0xD9760A, 0xFFC665, 0xE89A2E, 0xFFE7B5, 0xC9640A, 0xFFCF7A, 0xE0831A, 0xFFDFA0, 0xD08A3A}},
	{0xF3E8DB, 0xEADCCB, 0xE0CFBB, 0x2B0D15, 0x8A625C, 0xC7AF9E, 0xE3B9A6, 0xB4493D, 0xE0102C,
		{0xB3201A, 0xAB4A00, 0x8A7000, 0x4E7A00, 0x18753A, 0x00796B, 0x1B6FA8, 0x3552C4, 0x6A3BC0, 0x97249B, 0xB02A63, 0x6B5344}},
	{0x0B0B0C, 0x131315, 0x1E1E21, 0xFFFFFF, 0x9A9AA0, 0x434348, 0x3A3A40, 0x9C9CA4, 0xFF3344,
		{0xFFFFFF, 0xC9C9CE, 0xEDEDF0, 0xA9A9B0, 0xF6F6F8, 0xBABAC0, 0xDCDCE0, 0x9A9AA2, 0xF0F0F2, 0xB2B2B8, 0xE4E4E8, 0xC2C2C8}},
};
static Colour rgb(uint32_t c) { return 0xff000000 | (c & 255) << 16 | (c & 0xff00) | c >> 16; }

static Colour blend(Colour a, Colour b, float t) {
	Colour c = 0xff000000;
	for (int k = 0; k < 24; k += 8)
		c |= (Colour) std::lround((a >> k & 255) + ((float) (b >> k & 255) - (float) (a >> k & 255)) * t) << k;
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
	p.num = blend(p.dim, p.mid, theme == PAPER ? .8f : .55f);
	for (int i = 0; i < 12; i++)
		p.hue[i] = rgb(h.hue[i]);
	return p;
}

// ---- Drawing.

// One of the displays to draw on. What is outside of it is left out.
struct Canvas {
	Colour* const b; // its first pixel
	const int width, height;
	Canvas(std::vector<Colour>& all, const layout::Rect& d) : b(&all[((int) (d.y + layout::kInside) - layout::SY) * layout::SW + (int) (d.x + layout::kInside) - layout::SX]), width((int) (d.w - 2 * layout::kInside)), height((int) (d.h - 2 * layout::kInside)) {}
	Colour at(int x, int y) const { return b[y * layout::SW + x]; }
	void dot(int x, int y, Colour c) {
		if (x >= 0 && y >= 0 && x < width && y < height)
			b[y * layout::SW + x] = c;
	}
	void rect(int x, int y, int w, int h, Colour c) {
		for (int j = y; j < y + h; j++)
			for (int i = x; i < x + w; i++)
				dot(i, j, c);
	}
	void glyph(const Glyph& g, int rows, int x, int y, Colour c) {
		for (int j = 0; j < rows; j++)
			for (int i = 0; i < g.w; i++)
				if (g.rows[j] >> (7 - i) & 1)
					dot(x + i, y + j, c);
	}
	int small(const std::string& s, int x, int y, Colour c) { // returns where the next one begins
		for (char q : s) {
			const Glyph& g = kSmall[q & 127];
			glyph(g, 7, x, y, c);
			x += q == ' ' ? 3 : g.w + 1;
		}
		return x;
	}
	int big(const std::string& s, int x, int y, Colour c) {
		for (char q : s) {
			glyph(kBig[q & 127], 9, x, y, c);
			x += 8;
		}
		return x;
	}
};
static int smallWidth(const std::string& s) {
	int w = 0;
	for (char q : s)
		w += q == ' ' ? 3 : kSmall[q & 127].w + 1;
	return w - 1;
}

// A text as the typeface has it: capitals, the letters without their accents, and a dot for what there is nothing for.
static std::string letters(const std::string& s, const Glyph* font) {
	static const char latin[] = "AAAAAAACEEEEIIIIDNOOOOOXOUUUUYTSAAAAAAACEEEEIIIIDNOOOOO.OUUUUYTY"; // U+00C0 to U+00FF
	std::string out;
	for (size_t i = 0; i < s.size();) {
		const unsigned char first = (unsigned char) s[i++];
		unsigned c = first;
		if (first >= 0x80) {
			c = first & (first >= 0xF0 ? 7 : first >= 0xE0 ? 15 : 31);
			while (i < s.size() && ((unsigned char) s[i] & 0xC0) == 0x80)
				c = c << 6 | ((unsigned char) s[i++] & 63);
			if (c >= 0x300 && c < 0x370) // an accent by itself, as macOS has them in names
				continue;
			c = c >= 0xC0 && c < 0x100 ? (unsigned) latin[c - 0xC0] : '.';
		}
		c = c >= 'a' && c <= 'z' ? c - 32 : c;
		out += c == ' ' || font[c].w ? (char) c : c == '_' ? ' ' : '.';
	}
	return out;
}
static std::string withoutEnding(const std::string& name) {
	const size_t k = name.find_last_of('.');
	return k == std::string::npos || !k ? name : name.substr(0, k);
}

void Screen::draw(const View& view) {
	p = palette(view.theme);
	drawWave(view);
	drawEnvelope(view);
	drawHead(view);
	drawInputs(view);
	for (int k = 0; k < layout::kControls; k++)
		drawControl(k, view.controls[k]);
}

// ---- The sound.

// The name of the file, how long it is, and how many slices there are.
void Screen::drawHead(const View& v) {
	Canvas c(w, layout::kWave);
	c.rect(0, 0, W, HEAD - 1, p.band);
	c.rect(0, HEAD - 1, W, 1, p.bg);
	if (v.name.empty())
		return;
	std::string right;
	if (!v.busy && v.error.empty() && v.cuts.size() > 1)
		right = std::to_string(v.cuts.size() - 1) + " SLICES";
	else if (v.busy)
		right = "LOADING";
	else
		right = v.error;
	if (!right.empty())
		c.small(right, W - 4 - smallWidth(right), 4, v.busy || v.error.empty() ? p.mid : p.rec);
	char t[40] = "";
	if (v.sample && v.error.empty() && !v.busy) {
		const double long_ = v.sample->seconds();
		if (long_ >= 60.)
			std::snprintf(t, sizeof t, "%d:%04.1f", (int) (long_ / 60.), std::fmod(long_, 60.));
		else
			std::snprintf(t, sizeof t, long_ >= 1. ? "%.2f S" : "%.0f MS", long_ >= 1. ? long_ : long_ * 1000.);
	}
	const int room = W - 8 - (right.empty() ? 0 : smallWidth(right) + 8) - (*t ? smallWidth(t) + 7 : 0);
	const Colour colour = v.sample && v.error.empty() ? p.ink : p.mid;
	std::string s = letters(withoutEnding(v.name), kBig);
	int x;
	if (s.find('.') == std::string::npos && (int) s.size() * 8 <= room)
		x = c.big(s, 4, 2, colour) + 6;
	else {
		s = letters(withoutEnding(v.name), kSmall);
		if (smallWidth(s) > room) {
			while (!s.empty() && smallWidth(s + "...") > room)
				s.pop_back();
			s += "...";
		}
		x = c.small(s, 4, 4, colour) + 6;
	}
	c.small(t, x, 4, p.mid);
}

static int column(const View& v, double frame) { return (int) std::floor(frame * W / v.sample->frames()); }

void Screen::drawWave(const View& v) {
	const Colour bg = p.bg, ink = p.ink, mark = p.mark;
	Canvas c(w, layout::kWave);
	c.rect(0, 0, W, H, bg);
	const bool slices = v.cuts.size() > 1 && v.sample;
	const int top = HEAD, middle = top + (H - top) / 2, half = (H - top) / 2 - 1;
	if (!v.sample || v.sample->columns.size() != (size_t) W) {
		if (!v.busy && v.error.empty()) {
			static const std::string first = "DROP A SAMPLE HERE", second = "OR PRESS LOAD";
			c.big(first, (W - (int) first.size() * 8) / 2, middle - 12, p.mid);
			c.small(second, (W - smallWidth(second)) / 2, middle + 3, p.num);
		}
		return;
	}
	// Everything is drawn by parts: the whole sample is one, or each slice. Between its START and its END a part is lit, and
	// one that is being played is brighter the louder its note is.
	const int parts = slices ? (int) v.cuts.size() - 1 : 1, all = v.sample->frames();
	const float end = std::max(v.start, v.end);
	std::vector<float> level(parts, 0.f);
	std::vector<bool> plays(parts, false);
	for (const View::Note& n : v.notes)
		if (slices && n.slice >= 0 && n.slice < parts) {
			level[n.slice] = std::max(level[n.slice], std::max(0.f, std::min(1.f, n.level)));
			plays[n.slice] = true;
		}
	for (int i = 0; i < parts; i++) {
		const int from = slices ? v.cuts[i] : 0, to = slices ? v.cuts[i + 1] : all;
		const int x0 = column(v, from), x1 = i == parts - 1 ? (int) W : column(v, to);
		const int a = column(v, from + (double) v.start * (to - from)), b = std::max(a + 1, column(v, from + (double) end * (to - from)));
		const Colour own = slices ? hue(i) : mark;
		const float light = slices ? level[i] : .6f;
		c.rect(x0, top, x1 - x0, H - top, plays[i] ? blend(p.bg2, own, .06f + .16f * light) : p.bg2);
		for (int x = x0; x < x1; x++) {
			const Sample::Column& q = v.sample->columns[x];
			const bool lit = x >= a && x < b;
			const Colour edge = blend(bg, own, lit ? .3f + .2f * light : .12f), core = blend(bg, own, lit ? .62f + .38f * light : .24f);
			const int y0 = middle - (int) std::lround(std::min(1.f, q.high) * half), y1 = middle - (int) std::lround(std::max(-1.f, q.low) * half);
			c.rect(x, y0, 1, y1 - y0 + 1, edge);
			const int l = (int) std::lround(std::min(1.f, q.loud) * half), c0 = std::max(y0, middle - l), c1 = std::min(y1, middle + l);
			c.rect(x, c0, 1, std::max(1, c1 - c0 + 1), core);
		}
		if (slices && i && x0)
			c.rect(x0 - 1, HEAD, 1, H - HEAD, bg);
	}
	for (int pass = 0; slices && pass < 2; pass++) // the numbers, those of the slices that play over the others
		for (int i = 0; i < parts; i++) {
			if (plays[i] != (pass == 1))
				continue;
			char t[8];
			std::snprintf(t, sizeof t, "%d", i + 1);
			const int wide = smallWidth(t), x0 = column(v, v.cuts[i]), x1 = column(v, v.cuts[i + 1]), x = std::min((int) W - wide - 4, x0);
			if (plays[i]) {
				c.rect(x, HEAD, wide + 4, 9, blend(bg, hue(i), .6f + .4f * level[i]));
				c.small(t, x + 2, HEAD + 1, bg);
			}
			else if (x0 + 2 + wide <= x1)
				c.small(t, x + 2, HEAD + 1, blend(bg, hue(i), .85f));
		}
	if (!slices) { // START and END, with a flag to take them by
		const int a = std::min((int) W - 1, column(v, (double) v.start * all)), b = std::max(a, std::min((int) W - 1, column(v, (double) end * all) - (end >= 1.f ? 1 : 0)));
		for (int k = 0; k < 2; k++) {
			const int x = k ? b : a;
			const Colour q = v.held == k + 1 ? ink : mark;
			c.rect(x, top, 1, H - top, q);
			for (int i = 0; i < 5; i++)
				c.rect(k ? x - i : x, H - 5 + i, i + 1, 1, q);
		}
	}
	for (const View::Note& n : v.notes) {
		const int x = std::max(0, std::min((int) W - 1, (int) (n.place * W)));
		c.rect(x, top, 1, H - top, blend(colourOf(n), ink, .5f + .5f * std::max(0.f, std::min(1.f, n.level))));
	}
}

// How long each stage is drawn: a short one is still to be seen, and a long one leaves room for the others.
static int wide(float seconds) { return seconds <= 0.f ? 0 : 3 + (int) std::lround(72.f * std::cbrt(std::min(1.f, seconds / 5.f))); }

// The envelope lies over the wave as a line, and every note that sounds is a dot on it.
void Screen::drawEnvelope(const View& v) {
	const Colour bg = p.bg;
	Canvas c(w, layout::kWave);
	const int top = HEAD + 13, foot = H - 3, tall = foot - top;
	if (!v.sample && !v.bending)
		return; // there the words are
	if (v.bending)
		for (int y = HEAD; y < H; y++)
			for (int x = 0; x < W; x++)
				c.dot(x, y, blend(bg, c.at(x, y), .45f));
	const Envelope::Times& t = v.envelope;
	const int a = wide(t.attack), d = wide(t.decay), r = wide(t.release), s = W - a - d - r;
	Curve curve;
	curve.set(v.shape);
	const float sustain = std::max(0.f, std::min(1.f, t.sustain));
	int ys[W];
	for (int x = 0; x < W; x++) {
		float level = sustain;
		if (x < a)
			level = curve.at((x + .5f) / a);
		else if (x < a + d)
			level = 1.f - (1.f - sustain) * curve.at((x - a + .5f) / d);
		else if (x >= a + d + s)
			level = sustain * (1.f - curve.at((x - a - d - s + .5f) / r));
		ys[x] = foot - (int) std::lround(level * tall);
	}
	for (int pass = 0; pass < 2; pass++) // a dark seam first, so that it can be told from the wave
		for (int x = 0; x < W; x++) {
			const int before = x ? ys[x - 1] : ys[0], y0 = std::min(ys[x], before), y1 = std::max(y0 + 1, std::max(ys[x], before)); // without gaps where it is steep
			if (pass)
				c.rect(x, y0, 1, y1 - y0, p.ink);
			else
				for (int y : {y0 - 1, y1})
					if (y >= 0 && y < H)
						c.dot(x, y, blend(c.at(x, y), bg, .6f));
		}
	std::vector<std::pair<int, int>> dots;
	auto isFree = [&](int x, int y) {
		for (const std::pair<int, int>& o : dots)
			if (std::abs(o.first - x) < 6 && std::abs(o.second - y) < 6)
				return false;
		return true;
	};
	std::vector<View::Note> notes = v.notes;
	std::sort(notes.begin(), notes.end(), [](const View::Note& one, const View::Note& other) { return one.voice < other.voice; }); // so that each keeps its place
	for (const View::Note& n : notes) {
		const float part = std::max(0.f, std::min(1.f, n.done));
		float at;
		switch (n.stage) {
			case Envelope::ATTACK: at = part * a; break;
			case Envelope::DECAY: at = a + part * d; break;
			case Envelope::SUSTAIN: at = a + d + s * (1.f - 1.5f / (1.5f + std::max(0.f, n.done))); break; // it gets slower, and never to the end
			case Envelope::RELEASE: at = a + d + s + part * r; break;
			default: continue;
		}
		int x = std::max(3, std::min((int) W - 4, (int) at)), y = ys[x];
		// The notes of a chord are all at the same place. The first is on the line, and the others stand below it, or above where there is no room.
		for (int k = 1; k < 2 * tall / 6 && !isFree(x, y); k++) {
			const int down = ys[x] + 6 * k, up = ys[x] - 6 * k;
			y = down <= foot && isFree(x, down) ? down : up >= top && isFree(x, up) ? up : y;
		}
		dots.push_back({x, y});
		const Colour own = colourOf(n);
		c.rect(x - 3, y - 2, 7, 5, bg);
		c.rect(x - 2, y - 3, 5, 7, bg);
		c.rect(x - 2, y - 2, 5, 5, own);
		c.rect(x - 1, y - 1, 3, 3, blend(own, p.ink, .75f));
	}
}

// ---- The small displays.

// The name small, and under it what comes in. While nothing does there is a broken line.
void Screen::drawInputs(const View& v) {
	enum { V_OCT, GATE, VEL, SLICE, ZHAMBA };
	auto open = [&](int k, const char* name, bool on) {
		Canvas c(w, layout::kInputDisplays[k]);
		c.rect(0, 0, c.width, c.height, p.bg);
		c.small(name, 1, 1, on ? p.ink : p.mid);
		for (int x = 1; !on && x < (k == ZHAMBA ? 46 : c.width); x += 4)
			c.rect(x, 15, 2, 1, p.num);
		return c;
	};
	open(V_OCT, "V/OCT", !v.note.empty()).big(letters(v.note, kBig), 1, 11, p.ink);
	Canvas g = open(GATE, "GATE", v.gated);
	for (int x = 0; v.gated && x < View::kTrace; x++) { // a line that rises and falls with the gate
		int q = v.gate[x];
		if (x && q != View::LOW + View::HIGH && v.gate[x - 1] != q && v.gate[x - 1] != View::LOW + View::HIGH)
			q = View::LOW + View::HIGH;
		g.rect(x, q & View::HIGH ? 11 : 20, 1, q == View::LOW + View::HIGH ? 10 : 1, p.ink);
	}
	Canvas e = open(VEL, "VEL", !v.velocity.empty());
	if (!v.velocity.empty())
		e.small("%", e.big(v.velocity, 1, 11, p.ink) + 1, 13, p.mid);
	Canvas s = open(SLICE, "SLICE", v.slices > 0);
	if (v.slices > 0) {
		int x = 1;
		if (v.slice >= 0) { // its number, filled while it sounds
			const std::string n = std::to_string(v.slice + 1);
			const int wide = (int) n.size() * 8 + 3;
			if (v.sounds)
				s.rect(1, 10, wide, 11, hue(v.slice));
			s.big(n, 3, 11, v.sounds ? p.bg : hue(v.slice));
			x += wide + 3;
		}
		const std::string all = "/" + std::to_string(v.slices);
		if (x + smallWidth(all) <= s.width)
			s.small(all, x, 13, p.mid);
	}
	// A cable from Zhamba: the instrument it comes from, with its colour there, and its five free signals.
	const View::Zhamba& z = v.zhamba;
	Canvas c = open(ZHAMBA, "", z.patched);
	const bool known = z.patched && z.number >= 0;
	if (known) {
		c.rect(0, 0, 12, c.height, p.hue[z.number % 12]);
		c.big(std::string(1, "0123456789AB"[z.number % 12]), 2, 6, p.bg);
	}
	c.small("ZHAMBA", known ? 15 : 1, 1, z.patched ? p.ink : p.mid);
	std::string name = letters(known ? z.name.empty() ? "INST" : z.name : "", kSmall);
	while (!name.empty() && smallWidth(name) > c.width - 51 - 15 - 2)
		name.pop_back();
	c.small(name, 15, 13, known ? p.hue[z.number % 12] : p.mid);
	for (int i = 0; i < 5; i++) {
		const int x = c.width - 50 + i * 10 + 1, top = 9, tall = c.height - top;
		c.rect(x, 0, 9, c.height, p.band);
		c.small(std::string(1, "M1234"[i]), x + (i ? 3 : 2), 1, z.patched && z.used[i] ? p.ink : p.num);
		if (!z.patched)
			continue;
		const float level = std::max(0.f, std::min(1.f, z.both[i] ? .5f + z.volts[i] * .1f : z.volts[i] * .1f));
		const int y = c.height - 1 - (int) std::lround(level * (tall - 1)), zero = z.both[i] ? c.height - 1 - (tall - 1) / 2 : c.height - 1;
		c.rect(x, std::min(y, zero), 9, std::abs(y - zero) + 1, p.sel);
		c.rect(x, y, 9, 1, p.ink);
	}
}

// A control: its name right beside the knob, its value, and at the right what moves it and by how much.
void Screen::drawControl(int k, const View::Control& q) {
	Canvas c(w, layout::kControlDisplays[k]);
	c.rect(0, 0, c.width, c.height, p.bg);
	c.small(layout::kNames[k], 1, 1, q.touched || !q.from.empty() ? p.ink : p.mid);
	c.small(letters(q.unit, kSmall), c.big(letters(q.value, kBig), 1, 11, p.ink) + 1, 13, p.mid);
	if (q.from.empty())
		return;
	const int wide = smallWidth(q.from) + 4;
	const Colour colour = q.pointed ? p.ink : p.mark;
	c.rect(c.width - wide, 0, wide, 9, colour);
	c.small(q.from, c.width - wide + 2, 1, p.bg);
	c.small(q.amount, c.width - smallWidth(q.amount), 13, colour);
}

Screen::Hit Screen::hit(const View& v, float x, float y) {
	Hit h = {Hit::NOTHING, -1, std::max(0.f, std::min(1.f, x / W))};
	if (!v.sample || x < 0.f || y < HEAD || x >= W || y >= H)
		return h;
	h.kind = Hit::SOUND;
	if (v.cuts.size() > 1) {
		const double frame = (double) h.place * v.sample->frames();
		h.kind = Hit::SLICE;
		h.slice = 0;
		while (h.slice + 2 < (int) v.cuts.size() && frame >= v.cuts[h.slice + 1])
			h.slice++;
		return h;
	}
	const float a = std::fabs(x - v.start * W), b = std::fabs(x - std::max(v.start, v.end) * W);
	if (std::min(a, b) <= 5.f) // the nearer one; if they are in the same place, the one that can go to this side
		h.kind = a < b || (a == b && x < v.start * W) ? Hit::START : Hit::END;
	return h;
}

} // namespace antioch
