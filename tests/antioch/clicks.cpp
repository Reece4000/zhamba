// Nothing clicks. A click is a step: so the biggest step between two samples is measured while things are moved, and it may not be
// bigger than what the sound itself and the quickest fade there is can make together.
//
// The sounds are the worst there are for this. `flat` stands still at .8, so every step in what is heard was made by the
// player; cut off, it would step by .8. The sine of 100 Hz moves by .0105 a sample at most.
#include "rig.hpp"

static const float kFade = .8f * 1.5f / 48.f; // the steepest step of a fade of 1 ms, the quickest there is
static const float kSlow = .8f * 1.5f / 144.f; // and of 3 ms

TEST(click_strike_in_the_middle_of_a_sound) {
	Rig r(flat(48000));
	r.run(10);
	r.note(4800, 4800);
	CHECK(r.step() < kFade * 1.05f);
	CHECK(Rig::peak(r.left) > .79f);
	CHECK(Rig::peak(r.left, 9000) == 0.f);
}

TEST(click_gate_off_with_no_release) {
	Rig r(flat(48000));
	r.note(2400, 0);
	r.clear();
	r.run(2400);
	CHECK(r.step() < kSlow);
	CHECK(Rig::peak(r.left, 300) == 0.f); // and it is quick: 5 ms
}

TEST(click_end_of_the_sound) {
	Rig r(flat(4800));
	r.gate[0] = true;
	r.run(9600);
	CHECK(r.step() < kFade * 1.05f);
	CHECK(Rig::peak(r.left, 4820) < .001f);
	CHECK(Rig::peak(r.env, 5200) == 0.f); // the envelope out falls with it
	CHECK(Rig::step(r.env) < 1.05f / 48.f);
}

TEST(click_same_note_again_and_again) {
	Rig r(flat(48000));
	for (int i = 0; i < 40; i++)
		r.note(200 + i * 37, 30 + i * 11);
	CHECK(r.step() < 2.f * kFade);
	CHECK(Rig::peak(r.left) < 1.7f);
}

TEST(click_strikes_faster_than_the_fades) {
	Rig r(sine(48000, 100));
	r.k.envelope.attack = .002f;
	for (int i = 0; i < 400; i++)
		r.note(20, 20);
	CHECK(r.step() < .1f);
	CHECK(Rig::peak(r.left) < 2.f);
}

TEST(click_more_fades_than_there_is_room_for) { // loud within 12 samples, struck again after 14, and each leaves a fade of 240
	Rig r(sound(48000, [](int i) { const double t = std::min(1., i / 12.); return .8 * t * t * (3. - 2. * t); }));
	for (int i = 0; i < 400; i++) {
		r.gate[0] = false;
		r.run(1);
		r.gate[0] = true;
		r.run(17);
	}
	CHECK(r.step() < .25f);
	CHECK(Rig::peak(r.left) > 1.6f); // so they did pile up
}

// ---- Each control on its own, thrown from one value to another every few milliseconds while a note sounds.
static float thrown(std::shared_ptr<Sample> s, Settings set, std::function<void(Rig&, std::mt19937&)> move, int every = 701) {
	Rig r(s);
	r.set = set;
	r.k.envelope = {.0f, .1f, .8f, .2f};
	std::mt19937 dice(7);
	r.gate[0] = true;
	for (int i = 0; i < 400; i++) {
		move(r, dice);
		r.run(every);
		if (!r.e.shownNow(0)) { // it came to its end
			r.gate[0] = false;
			r.run(2);
			r.gate[0] = true;
		}
	}
	CHECK(Rig::peak(r.left) > .3f);
	return r.step();
}
static float any(std::mt19937& d) { return (d() % 10001) / 10000.f; }
static Settings looped(Direction d = FORWARD) {
	Settings s;
	s.loop = true;
	s.direction = d;
	return s;
}

TEST(click_start_thrown_in_a_loop) {
	for (int d = 0; d < kDirections; d++)
		CHECK(thrown(flat(48000), looped((Direction) d), [](Rig& r, std::mt19937& q) { r.k.start = any(q) * .9f; }) < 2.f * kFade);
}
TEST(click_end_thrown_in_a_loop) {
	for (int d = 0; d < kDirections; d++)
		CHECK(thrown(flat(48000), looped((Direction) d), [](Rig& r, std::mt19937& q) { r.k.end = .05f + .95f * any(q); }) < 2.f * kFade);
}
TEST(click_end_thrown_without_a_loop) {
	for (int d = 0; d < kDirections; d++)
		CHECK(thrown(flat(48000), [d] { Settings s; s.direction = (Direction) d; return s; }(), [](Rig& r, std::mt19937& q) { r.k.end = any(q); }) < 2.f * kFade);
}
TEST(click_direction_thrown) {
	CHECK(thrown(sine(48000, 100), looped(), [](Rig& r, std::mt19937& q) { r.set.direction = (Direction) (q() % 3); }) < .05f);
}
TEST(click_loop_thrown) {
	CHECK(thrown(flat(6000), looped(), [](Rig& r, std::mt19937& q) { r.set.loop = q() % 2; }) < 2.f * kFade);
}
TEST(click_level_pan_sustain_shape_thrown) {
	CHECK(thrown(flat(48000), looped(), [](Rig& r, std::mt19937& q) { r.k.level = 2.f * any(q); }) < .02f + kFade);
	CHECK(thrown(flat(48000), looped(), [](Rig& r, std::mt19937& q) { r.k.pan = 2.f * any(q) - 1.f; }) < .01f + kFade);
	CHECK(thrown(flat(48000), looped(), [](Rig& r, std::mt19937& q) { r.k.envelope.sustain = any(q); }) < .01f + kFade);
	CHECK(thrown(flat(48000), looped(), [](Rig& r, std::mt19937& q) { r.k.shape = 20.f * any(q) - 10.f; }) < .01f + kFade);
}
TEST(click_envelope_times_thrown) {
	CHECK(thrown(flat(48000), looped(), [](Rig& r, std::mt19937& q) {
		r.k.envelope.attack = .1f * any(q);
		r.k.envelope.decay = .1f * any(q);
		r.k.envelope.release = .1f * any(q);
		r.gate[0] = q() % 3;
	}) < 2.f * kFade);
}
TEST(click_pitch_thrown) { // the wave gets steeper when it is played faster: 2 octaves up, four times
	CHECK(thrown(sine(48000, 100, .8), looped(), [](Rig& r, std::mt19937& q) { r.k.tune = 48.f * any(q) - 24.f; }) < .0105f * 4.f + kFade);
}
TEST(click_slices_thrown) {
	Settings s = looped();
	s.slicing = true;
	s.slices = 8;
	CHECK(thrown(flat(48000), s, [](Rig& r, std::mt19937& q) {
		r.set.slices = 2 + q() % 31;
		r.set.slicing = q() % 4;
		r.k.note = q() % 32;
		r.gate[0] = q() % 2;
	}) < 2.f * kFade);
}

TEST(click_sample_thrown_out) {
	Rig r(flat(48000, .8));
	r.set.loop = true;
	r.gate[0] = true;
	r.run(3000);
	r.clear();
	for (int i = 0; i < 30; i++) {
		r.e.samples.give(flat(48000, i % 2 ? .8 : -.8));
		r.run(100 + i * 53);
		r.gate[0] = false;
		r.run(3);
		r.gate[0] = true;
	}
	CHECK(r.step() < 3.f * kFade);
	r.e.samples.give(nullptr);
	r.run(3000);
	CHECK(r.step() < 3.f * kFade);
	CHECK(Rig::peak(r.left, r.left.size() - 1000) == 0.f);
	r.e.samples.tidy();
	CHECK_EQ((int) r.e.samples.alive(), 0); // all of them are gone from memory
}

// ---- All of it at once, by chance.
static void storm(unsigned seed) {
	std::mt19937 q(seed);
	Rig r(q() % 2 ? flat(3000 + q() % 90000) : sine(3000 + q() % 90000, 100, .8, 1.));
	r.velocity = 1.f;
	r.k.envelope = {0.f, .05f, .9f, .01f};
	const int parts = 1 + q() % 2;
	for (int i = 0; i < 5000; i++) {
		switch (q() % 15) {
			case 0: r.k.start = any(q); break;
			case 1: r.k.end = any(q); break;
			case 2: r.set.loop = q() % 3; break;
			case 3: r.set.direction = (Direction) (q() % 3); break;
			case 4: r.set.slicing = q() % parts; break;
			case 5: r.set.slices = 2 + q() % 30; break;
			case 6: r.k.note = (int) (q() % 24) - 12; break;
			case 7: r.k.level = any(q); break;
			case 8: r.k.pan = 2.f * any(q) - 1.f; break;
			case 9: r.k.envelope.sustain = any(q); break;
			case 10: r.k.glide = q() % 2 ? any(q) * .1f : 0.f; break;
			case 11: r.k.envelope.attack = q() % 2 ? any(q) * .02f : 0.f; break;
			case 12: r.k.envelope.release = q() % 2 ? any(q) * .02f : 0.f; break;
			case 14: r.set.legato = q() % 2; break;
			case 13: r.k.slice = q() % 2 ? any(q) : -1.f; break;
		}
		if (q() % 3 == 0)
			r.gate[0] = !r.gate[0];
		r.run(1 + q() % 900);
	}
	const float step = r.step();
	// Up to three sounds fade at once: what goes, what comes, and the join of a loop.
	if (!(step < 4.f * kFade)) {
		size_t at = 1;
		while (std::max(std::fabs(r.left[at] - r.left[at - 1]), std::fabs(r.right[at] - r.right[at - 1])) < step)
			at++;
		failed(__FILE__, __LINE__, "storm " + show(seed) + " steps by " + show(step) + " at " + show((double) at) + " of " + show((double) r.left.size()));
	}
	for (float x : r.left)
		if (!std::isfinite(x))
			return failed(__FILE__, __LINE__, "not a number");
}
TEST(click_storm_1) { for (unsigned i = 0; i < 4; i++) storm(i); }
TEST(click_storm_2) { for (unsigned i = 4; i < 8; i++) storm(i); }
TEST(click_storm_3) { for (unsigned i = 8; i < 12; i++) storm(i); }
TEST(click_storm_4) { for (unsigned i = 12; i < 16; i++) storm(i); }
TEST(click_storm_5) { for (unsigned i = 16; i < 20; i++) storm(i); }
TEST(click_storm_6) { for (unsigned i = 20; i < 24; i++) storm(i); }
