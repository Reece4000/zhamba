// The displays: what the pointer is on, and that nothing is drawn outside of them, whatever there is to show.
#include "../../src/antioch/ui/Screen.hpp"
#include "rig.hpp"
#include <algorithm>

static View viewOf(std::shared_ptr<Sample> s) {
	s->draw(Screen::kColumns);
	View v;
	v.sample = s;
	v.name = "Kick.wav";
	return v;
}
static int count(const Colour* p, int n, Colour c) {
	int k = 0;
	for (int i = 0; i < n; i++)
		k += p[i] == c;
	return k;
}
// One display's pixels by themselves.
static std::vector<Colour> cut(const Screen& s, const layout::Rect& d) {
	std::vector<Colour> out;
	for (int y = (int) (d.y + layout::kInside); y < (int) (d.y + d.h - layout::kInside); y++)
		for (int x = (int) (d.x + layout::kInside); x < (int) (d.x + d.w - layout::kInside); x++)
			out.push_back(s.pixels()[(y - layout::SY) * layout::SW + x - layout::SX]);
	return out;
}
static std::vector<Colour> wave(const Screen& s) { return cut(s, layout::kWave); }
static std::vector<Colour> control(const Screen& s, int k) { return cut(s, layout::kControlDisplays[k]); }
static std::vector<Colour> input(const Screen& s, int k) { return cut(s, layout::kInputDisplays[k]); }
static int count(const std::vector<Colour>& p, Colour c) { return count(p.data(), (int) p.size(), c); }

TEST(screen_hit) {
	const int W = layout::WAVE_W;
	View v = viewOf(flat(1000));
	v.start = .25f;
	v.end = .75f;
	CHECK_EQ((int) Screen::hit(v, W * .25f, 50).kind, (int) Screen::Hit::START);
	CHECK_EQ((int) Screen::hit(v, W * .75f, 50).kind, (int) Screen::Hit::END);
	CHECK_EQ((int) Screen::hit(v, W * .5f, 50).kind, (int) Screen::Hit::SOUND);
	CHECK_EQ((int) Screen::hit(v, W * .5f, 5).kind, (int) Screen::Hit::NOTHING); // the name
	CHECK_EQ((int) Screen::hit(v, W * .5f, layout::WAVE_H).kind, (int) Screen::Hit::NOTHING);
	v.start = v.end = 1.f; // both at the right edge: START can still be taken back
	CHECK_EQ((int) Screen::hit(v, W - 1, 50).kind, (int) Screen::Hit::START);
	v.start = v.end = 0.f;
	CHECK_EQ((int) Screen::hit(v, 1, 50).kind, (int) Screen::Hit::END);
	v.cuts = {0, 500, 750, 1000};
	CHECK_EQ(Screen::hit(v, 10, 50).slice, 0);
	CHECK_EQ(Screen::hit(v, W * .55f, 50).slice, 1);
	CHECK_EQ(Screen::hit(v, W - 1, 50).slice, 2);
	CHECK_EQ((int) Screen::hit(View(), 10, 50).kind, (int) Screen::Hit::NOTHING);
}
TEST(screen_names) {
	Screen a, b;
	View v, w;
	auto same = [&](const char* x, const char* y) {
		v.name = x;
		w.name = y;
		a.draw(v);
		b.draw(w);
		return wave(a) == wave(b);
	};
	CHECK(same("\xC3\x9Cn\xC3\xAF.wav", "UNI.aiff")); // an accent is left out
	CHECK(same("U\xCC\x88ni\xCC\x88.wav", "uni.wav")); // also as macOS writes it
	CHECK(same("\xE5\x92\x8C" "a.wav", ".A.wav"));
	CHECK(!same("a.wav", "b.wav"));
}
// Every note that sounds is a dot on the envelope, wherever it is on it, and in the colour of its slice.
TEST(screen_every_note_is_on_the_envelope) {
	View v = viewOf(sound(4000, [](int) { return 0.; }));
	v.envelope = {.1f, .5f, .5f, .5f};
	v.cuts = {0, 1000, 2000, 3000, 4000};
	Screen s;
	auto dots = [&](Colour c) { // whole dots: a frame of sixteen pixels round a light middle
		const std::vector<Colour> w = wave(s);
		int n = 0;
		for (int y = 1; y + 5 <= layout::WAVE_H; y++)
			for (int x = 1; x + 5 < layout::WAVE_W; x++) {
				int frame = 0;
				for (int i = 0; i < 5; i++)
					for (int j = 0; j < 5; j++)
						frame += (!i || !j || i == 4 || j == 4) && w[(y + j) * layout::WAVE_W + x + i] == c;
				n += frame == 16;
			}
		return n;
	};
	v.name.clear();
	s.draw(v);
	CHECK_EQ(count(wave(s), s.colours().ink) > 300, true); // the line is always there
	const Envelope::Stage stages[] = {Envelope::ATTACK, Envelope::DECAY, Envelope::SUSTAIN, Envelope::RELEASE};
	for (int i = 0; i < 4; i++) {
		v.notes.push_back({.25f * i + .1f, .5f, i, i, stages[i], .5f});
		s.draw(v);
		for (int k = 0; k < 4; k++)
			CHECK_EQ(dots(s.colourOf({0.f, 0.f, k, k, Envelope::IDLE, 0.f})), k <= i ? 1 : 0);
	}
	v.cuts.clear(); // without slices every voice has a colour of its own
	for (View::Note& n : v.notes)
		n.slice = -1;
	s.draw(v);
	for (int k = 0; k < 4; k++)
		CHECK_EQ(dots(s.colourOf(v.notes[k])), 1);
	for (float sustain : {0.f, .5f, 1.f}) // the notes of a chord are all at one place: they are one dot on the line, as a single note there would be
		for (const Envelope::Stage stage : stages)
			for (int n : {3, 8}) {
				v.envelope.sustain = sustain;
				v.notes.clear();
				for (int k = 0; k < n; k++)
					v.notes.push_back({.3f, .5f, -1, k, stage, .5f});
				std::rotate(v.notes.begin(), v.notes.begin() + 1, v.notes.end()); // the one that was struck last is the last
				s.draw(v);
				for (int k = 0; k < n; k++)
					CHECK_EQ(dots(s.colourOf(v.notes[k])), k == n - 1 ? 1 : 0);
				const std::vector<Colour> chord = wave(s);
				v.notes.erase(v.notes.begin(), v.notes.end() - 1);
				s.draw(v);
				const std::vector<Colour> one = wave(s);
				int others = 0; // all that differs are the other notes' lines in the wave, each one column wide
				for (int y = 30; y < layout::WAVE_H; y++)
					for (int x = 0; x < layout::WAVE_W; x++)
						others += chord[y * layout::WAVE_W + x] != one[y * layout::WAVE_W + x];
				CHECK(others <= layout::WAVE_H);
			}
	v.envelope.sustain = .5f; // struck one after the other, they stand apart along it
	v.notes.clear();
	for (int k = 0; k < 4; k++)
		v.notes.push_back({.3f, .5f, -1, k, Envelope::DECAY, .2f + .2f * k});
	s.draw(v);
	for (int k = 0; k < 4; k++)
		CHECK_EQ(dots(s.colourOf(v.notes[k])), 1);
}
TEST(screen_the_dot_moves) { // through each stage, and on through the sustain
	View v = viewOf(sound(4000, [](int) { return 0.; }));
	v.envelope = {.1f, .5f, .5f, .5f};
	Screen s;
	auto place = [&](Envelope::Stage stage, float done) {
		v.notes = {{.5f, .5f, -1, 0, stage, done}};
		s.draw(v);
		const Colour c = s.colourOf(v.notes[0]);
		const std::vector<Colour> w = wave(s);
		for (int x = 0; x < layout::WAVE_W; x++)
			for (int y = 0; y < layout::WAVE_H; y++)
				if (w[y * layout::WAVE_W + x] == c)
					return x;
		return -1;
	};
	int before = -1;
	for (Envelope::Stage stage : {Envelope::ATTACK, Envelope::DECAY, Envelope::SUSTAIN, Envelope::RELEASE})
		for (float done : {.2f, .5f, .9f}) {
			const int x = place(stage, done);
			CHECK(x > before);
			before = x;
		}
	CHECK(place(Envelope::SUSTAIN, 600.f) < place(Envelope::RELEASE, .1f));
}
TEST(screen_controls) { // each says its own things in its own place, and what moves it
	View v, w;
	Screen a, b;
	v.controls[3].value = w.controls[3].value = "12";
	w.controls[3].from = "M";
	w.controls[3].amount = "+50";
	a.draw(v);
	b.draw(w);
	for (int k = 0; k < layout::kControls; k++)
		CHECK_EQ(control(a, k) == control(b, k), k != 3);
	CHECK(wave(a) == wave(b));
	CHECK_EQ(count(control(a, 3), a.colours().mark), 0);
	CHECK(count(control(b, 3), b.colours().mark) > 40); // the block and the amount
	w.controls[3].pointed = true;
	b.draw(w);
	CHECK_EQ(count(control(b, 3), b.colours().mark), 0);
}
TEST(screen_inputs) {
	enum { V_OCT, GATE, VEL, SLICE, ZHAMBA };
	View v;
	Screen nothing, s;
	nothing.draw(v);
	for (int k = 0; k < layout::kEntries; k++)
		CHECK_EQ(count(input(nothing, k), nothing.colours().ink), 0); // nothing comes in, and nothing is lit
	v.note = "C-4";
	v.velocity = "78";
	s.draw(v);
	CHECK(count(input(s, V_OCT), s.colours().ink) > 20);
	CHECK(count(input(s, VEL), s.colours().ink) > 20);
	CHECK(input(s, GATE) == input(nothing, GATE));
	v.gated = true;
	for (uint8_t& g : v.gate)
		g = View::LOW;
	s.draw(v);
	const int low = count(input(s, GATE), s.colours().ink);
	v.gate[9] = View::LOW | View::HIGH; // shorter than a pixel, and still to be seen
	s.draw(v);
	CHECK_EQ(count(input(s, GATE), s.colours().ink), low + 9);
	v.slice = 4;
	v.slices = 6;
	s.draw(v);
	const Colour five = s.colourOf({0.f, 0.f, 4, 0, Envelope::IDLE, 0.f});
	const int still = count(input(s, SLICE), five);
	v.sounds = true;
	s.draw(v);
	CHECK(still > 10 && count(input(s, SLICE), five) > 2 * still); // filled while it sounds
	v.zhamba.patched = true;
	v.zhamba.number = 4;
	v.zhamba.name = "SUB";
	s.draw(v);
	CHECK(count(input(s, ZHAMBA), s.colours().hue[4]) > 200); // the instrument's own colour
	CHECK_EQ(count(input(s, ZHAMBA), s.colours().hue[5]), 0);
	const std::vector<Colour> before = input(s, ZHAMBA);
	v.zhamba.volts[2] = 5.f;
	s.draw(v);
	CHECK(before != input(s, ZHAMBA));
}
TEST(screen_themes) { // another theme changes the colours and nothing else
	View v = viewOf(sine(4000, 200., .5));
	v.controls[3].value = "12";
	Screen s;
	std::vector<int> ink;
	for (v.theme = 0; v.theme < kThemes; v.theme++) {
		s.draw(v);
		ink.push_back(count(control(s, 3), s.colours().ink));
		CHECK(ink.back() > 10 && ink.back() == ink[0]);
		CHECK_EQ(count(control(s, 3), s.colours().bg) > 1000, true);
	}
	v.theme = 77; // from a later version
	s.draw(v);
	CHECK_EQ(s.colours().bg, palette(0).bg);
}
TEST(screen_of_anything) {
	std::mt19937 q(5);
	auto any = [&q] { return (q() % 1001) / 1000.f; };
	Screen s;
	for (int i = 0; i < 400; i++) {
		const int frames = q() % 4 ? 1 + q() % 4000 : 1 + q() % 3;
		View v = viewOf(sine(frames, 1000 * any(), 3. * any())); // also too loud
		if (q() % 8 == 0)
			v.sample.reset();
		for (int k = q() % 80; k > 0; k--)
			v.name += (char) q();
		v.busy = q() % 5 == 0;
		if (q() % 5 == 0)
			v.error = "CAN'T READ";
		v.start = any();
		v.end = any();
		for (int k = q() % 2 ? 1 + q() % 92 : 0, n = k; n && frames > k && k >= 0; k--)
			v.cuts.push_back((int) ((int64_t) frames * (n - k) / n));
		for (int k = q() % 18; k > 0; k--)
			v.notes.push_back({any() * 1.01f, any(), (int) (q() % 92) - 1, (int) (q() % kAllVoices), (Envelope::Stage) (q() % 5), 3.f * any()});
		v.envelope = {5.f * any(), 5.f * any(), any(), 5.f * any()};
		v.shape = 20.f * any() - 10.f;
		v.held = q() % 3;
		v.bending = q() % 2;
		v.theme = q() % kThemes;
		auto text = [&q]() -> std::string { return q() % 3 ? q() % 2 ? "12.5" : "-123456789012345678901234567890" : q() % 2 ? " \xC2\xB0%" : ""; };
		for (View::Control& c : v.controls) {
			c.value = text();
			c.unit = text();
			c.from = text();
			c.amount = text();
			c.touched = q() % 2;
			c.pointed = q() % 2;
		}
		v.note = text();
		v.velocity = text();
		v.gated = q() % 2;
		for (uint8_t& g : v.gate)
			g = (uint8_t) (q() % 4);
		v.slice = (int) (q() % 200) - 1;
		v.slices = q() % 200;
		v.sounds = q() % 2;
		v.zhamba.patched = q() % 2;
		v.zhamba.number = (int) (q() % 13) - 1;
		v.zhamba.name = text();
		for (int k = 0; k < 5; k++) {
			v.zhamba.volts[k] = 30.f * any() - 15.f;
			v.zhamba.both[k] = q() % 2;
			v.zhamba.used[k] = q() % 2;
		}
		s.draw(v);
		for (int y = 0; y < layout::SH; y++)
			for (int x = 0; x < layout::SW; x++) {
				auto in = [&](const layout::Rect& d) { return x + layout::SX >= d.x + layout::kInside && y + layout::SY >= d.y + layout::kInside && x + layout::SX < d.x + d.w - layout::kInside && y + layout::SY < d.y + d.h - layout::kInside; };
				bool display = in(layout::kWave);
				for (const layout::Rect& d : layout::kInputDisplays)
					display = display || in(d);
				for (const layout::Rect& d : layout::kControlDisplays)
					display = display || in(d);
				if (s.pixels()[y * layout::SW + x] >> 24 != (display ? 255u : 0u))
					return failed(__FILE__, __LINE__, display ? "a hole in a display" : "something beside the displays");
			}
	}
}
