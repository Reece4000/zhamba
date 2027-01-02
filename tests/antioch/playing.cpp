// What is played, and when.
#include "rig.hpp"

static std::vector<float> from(const Rig& r, int i) { return std::vector<float>(r.left.begin() + i, r.left.end()); }

TEST(play_as_it_is) { // at its own speed every frame comes out as it went in, up to the fade at the end
	std::shared_ptr<Sample> s = sine(4800, 440);
	Rig r(s);
	const int at = r.strike();
	r.run(4800);
	const std::vector<float> x = from(r, at - 1);
	for (int i = 0; i < 4800 - 150; i++)
		if (std::fabs(x[i] - s->left[i]) > 1e-6f)
			return failed(__FILE__, __LINE__, "differs at " + show(i));
}
TEST(play_waits_for_the_voltage_that_comes_with_the_gate) {
	Rig r(ramp(48000));
	r.k.note = 0;
	r.gate[0] = true;
	r.tick();
	CHECK(!r.e.shownNow(0));
	r.k.note = 12; // V/OCT, a sample late
	r.run(1000);
	const float speed = r.left[900] - r.left[899];
	CHECK_NEAR(speed, .002f, 1e-5);
	CHECK(r.strike() == 1);
	for (float rate : {44100.f, 48000.f, 96000.f, 192000.f}) { // and never longer than a fifth of a millisecond
		Rig q(ramp(48000));
		q.e.setRate(rate);
		const int wait = q.strike();
		CHECK(wait >= 2 && wait / rate < .0002f);
	}
}
TEST(play_pitch) {
	Rig r(ramp(480000));
	for (float semitones : {-48.f, -12.f, 0.f, 7.f, 12.f, 48.f}) {
		r.gate[0] = false;
		r.run(1000);
		r.k.tune = semitones / 2;
		r.k.note = semitones / 2;
		r.strike();
		r.run(1000);
		const size_t n = r.left.size();
		CHECK_NEAR((r.left[n - 1] - r.left[n - 501]) / 500., .001 * std::pow(2., semitones / 12.), 2e-5 * std::pow(2., semitones / 12.));
	}
}
TEST(play_rate_of_the_file) {
	std::shared_ptr<Sample> s = ramp(48000);
	s->rate = 24000.;
	Rig r(s);
	r.strike();
	r.run(1000);
	CHECK_NEAR(r.left[900] - r.left[899], .0005, 1e-6);
}
TEST(play_start_end) {
	Rig r(ramp(10000));
	r.k.start = .25f;
	r.k.end = .5f;
	const int at = r.strike();
	r.run(4000);
	const std::vector<float> x = from(r, at - 1);
	CHECK_NEAR(x[100], 2.6, 1e-4); // after the fade in, a tenth of a second and a bit in
	CHECK_NEAR(x[2300], 4.8, 1e-4);
	CHECK(Rig::peak(x, 2510) < 1e-3f);
}
TEST(play_end_cannot_pass_start) {
	Rig r(ramp(10000));
	r.set.loop = true;
	r.k.start = .5f;
	r.k.end = .1f;
	r.strike();
	r.clear();
	r.run(20000);
	float low = 99.f;
	for (size_t i = 100; i < r.left.size(); i++)
		low = std::min(low, r.left[i]);
	CHECK(low > 4.8f); // it stays by the START
	CHECK(Rig::peak(r.left) < 5.6f);
}
TEST(play_reverse) {
	Rig r(ramp(10000));
	r.set.direction = REVERSE;
	r.k.start = .2f;
	r.k.end = .5f;
	const int at = r.strike();
	r.run(4000);
	const std::vector<float> x = from(r, at - 1);
	CHECK_NEAR(x[100], 4.899, 1e-4);
	CHECK_NEAR(x[2500], 2.499, 1e-4);
	CHECK(Rig::peak(x, 3010) < 1e-3f);
}
TEST(play_pingpong) {
	Rig r(ramp(10000));
	r.set.direction = PINGPONG;
	r.set.loop = true;
	r.k.end = .4f;
	const int at = r.strike();
	r.run(40000);
	const std::vector<float> x = from(r, at - 1);
	// from frame 0 to 3999 and back again, to the sample, for as long as it lasts
	for (int k = 0; k < 4; k++) {
		CHECK_NEAR(x[7998 * k + 1000], 1.000, 1e-4);
		CHECK_NEAR(x[7998 * k + 3000], 3.000, 1e-4);
		CHECK_NEAR(x[7998 * k + 6998], 1.000, .0011); // it turns within a frame of the end
	}
	CHECK(Rig::step(x) < .00105f);
	r.set.loop = false; // there and back once
	r.gate[0] = false;
	r.run(1000);
	r.clear();
	r.strike();
	r.run(7000);
	CHECK(Rig::peak(r.left) > 3.9f);
	CHECK(r.e.shownNow(0));
	r.run(1100);
	CHECK(!r.e.shownNow(0));
}

// ---- Loops.
TEST(loop_is_exactly_as_long_as_it_says) { // after a hundred times round it is still at the same place
	for (int reverse = 0; reverse < 2; reverse++) {
		Rig r(ramp(10000));
		r.set.loop = true;
		r.set.direction = reverse ? REVERSE : FORWARD;
		r.k.start = .1f;
		r.k.end = .4f;
		const int at = r.strike();
		r.run(3000 * 100 + 100);
		const std::vector<float> x = from(r, at - 1);
		for (int k : {1, 2, 50, 99})
			CHECK_NEAR(x[3000 * k + 1000], x[1000], 1e-4);
	}
}
TEST(loop_hears_its_beginning_in_full) {
	// a click of one frame at START: it is there every time round, as loud as it is
	std::shared_ptr<Sample> s = sound(10000, [](int i) { return i == 2000 ? 1. : 0.; });
	Rig r(s);
	r.set.loop = true;
	r.k.start = .2f;
	r.k.end = .5f;
	const int at = r.strike();
	r.run(10000);
	const std::vector<float> x = from(r, at - 1);
	CHECK_NEAR(x[3000], 1., 1e-6);
	CHECK_NEAR(x[6000], 1., 1e-6);
}
TEST(loop_of_one_cycle_has_no_join) { // a wave of 600 frames, once: it must come out as an endless sine
	Rig r(sine(600, 80));
	r.set.loop = true;
	r.k.tune = 7.f;
	r.strike();
	r.run(200);
	r.clear();
	r.run(48000);
	// a sine is the only wave that satisfies x[i+1] + x[i-1] = c * x[i]
	const double c = 2. * std::cos(2. * kPi * 80. * std::pow(2., 7. / 12.) / 48000.);
	double most = 0.;
	for (size_t i = 1; i + 1 < r.left.size(); i++)
		most = std::max(most, std::fabs((double) r.left[i + 1] + r.left[i - 1] - c * r.left[i]));
	if (!(most < 2e-5))
		failed(__FILE__, __LINE__, "off by " + show(most));
}
TEST(loop_turned_off_plays_on_to_the_end) {
	Rig r(ramp(10000));
	r.set.loop = true;
	r.k.end = .9f;
	r.strike();
	r.run(12000);
	CHECK(r.e.shownNow(0));
	r.set.loop = false;
	r.run(9000);
	CHECK(!r.e.shownNow(0));
}

// ---- Slices.
TEST(slices_equal) {
	Rig r(ramp(16000));
	r.set.slicing = true;
	r.set.slices = 8;
	for (int i = -3; i < 12; i++) {
		r.k.note = i;
		r.clear();
		const int at = r.strike();
		const int want = std::max(0, std::min(7, i));
		r.run(400);
		CHECK_NEAR(r.left[at - 1 + 300], want * 2.f + .3f, 1e-3); // V/OCT chooses, and doesn't tune
		CHECK_EQ(r.e.slicesNow.load(), 8);
		r.run(2000);
		CHECK(!r.e.shownNow(0)); // it ends with its slice
		r.gate[0] = false;
		r.run(300);
	}
}
TEST(slices_found) {
	std::shared_ptr<Sample> s = ramp(16000);
	Rig r(s);
	std::shared_ptr<Cuts> c = std::make_shared<Cuts>();
	c->of = s;
	c->at = {0, 3000, 9000, 16000};
	r.e.cuts.give(c);
	r.set.slicing = true;
	r.e.setFirstNote(-24); // as in Lodo
	r.k.note = -23;
	r.set.loop = true;
	r.k.start = .5f; // START and END are of the slice
	r.k.end = .75f;
	int at = r.strike();
	r.run(4000);
	CHECK_EQ(r.e.slicesNow.load(), 3);
	CHECK_NEAR(r.left[at - 1 + 200], 6.2, 1e-3);
	CHECK_NEAR(r.left[at - 1 + 1700], 6.2, 1e-3);
	r.gate[0] = false;
	r.run(1000);
	r.k.start = 0.f;
	r.k.end = 1.f;
	r.k.slice = 1.f; // the jack chooses, 10 V is the last
	r.k.note = 12.f; // and now V/OCT is the pitch
	r.clear();
	at = r.strike();
	r.run(2000);
	CHECK_NEAR(r.left[at - 1 + 1000], 11., 1e-3);
	r.e.samples.give(ramp(5000)); // the cuts aren't for this one: it is played as a whole
	r.k.slice = -1.f;
	r.k.note = 0.f;
	r.run(1000);
	r.gate[0] = false;
	r.run(1000);
	r.clear();
	at = r.strike();
	r.run(3000);
	CHECK_EQ(r.e.slicesNow.load(), 0);
	CHECK_NEAR(r.left[at - 1 + 2500], 2.5, 1e-3);
}
TEST(slice_that_was_clicked) {
	Rig r(ramp(16000));
	r.set.slicing = true;
	r.set.slices = 4;
	r.e.previewSlice = 2;
	r.gate[PREVIEW] = true;
	r.run(1000);
	CHECK(r.left[900] > 8.f && r.left[900] < 9.f);
}
TEST(slices_take_the_envelope) {
	Rig r(flat(48000, 1.));
	r.set.slicing = true;
	r.set.slices = 4;
	r.k.note = 2;
	r.k.envelope = {.05f, .05f, .5f, .1f};
	const int at = r.strike();
	r.run(2400);
	CHECK_NEAR(r.left[at - 1 + 1200], .5, .01);
	r.run(4800);
	CHECK_NEAR(r.left.back(), .5, .001);
}

// ---- The envelope, and its voltage.
TEST(envelope_times_and_shape) {
	for (float shape : {-10.f, -3.f, 0.f, 4.f, 10.f}) {
		Rig r(flat(96000, 1.));
		r.k.envelope = {.1f, .2f, .25f, .3f};
		r.k.shape = shape;
		const int at = r.strike() - 1;
		r.run(24000);
		const double bend = shape * .6, half = std::fabs(bend) < 1e-3 ? .5 : (1. - std::exp(-bend / 2.)) / (1. - std::exp(-bend)); // Lodo's curve
		CHECK_NEAR(r.env[at + 2400], half, .003);
		CHECK_NEAR(r.env[at + 4800], 1., .003);
		CHECK_NEAR(r.env[at + 4800 + 4800], 1. - .75 * half, .003);
		CHECK_NEAR(r.env[at + 4800 + 9600], .25, .003);
		r.gate[0] = false;
		r.clear();
		r.run(15000);
		CHECK_NEAR(r.env[7200], .25 * (1. - half), .003);
		CHECK(r.env[14300] > 0.f || shape > 0.f);
		CHECK(r.env[14500] == 0.f);
		for (size_t i = 0; i < 14500; i++) // what is heard is what it says
			if (std::fabs(r.env[i] - r.left[i]) > .03f)
				return failed(__FILE__, __LINE__, "the sound and the envelope differ at " + show((double) i));
	}
}
TEST(envelope_released_early) {
	Rig r(flat(96000, 1.));
	r.k.envelope = {1.f, 0.f, 1.f, .1f};
	r.strike();
	r.run(24000);
	const float was = r.env.back();
	CHECK_NEAR(was, .5, .01);
	r.gate[0] = false;
	r.run(2400);
	CHECK_NEAR(r.env.back(), was / 2, .01);
}
TEST(one_shot) {
	Rig r(ramp(9600));
	r.set.oneShot = true;
	r.note(20, 9000);
	CHECK(r.left.back() > 8.f);
	r.run(1000);
	CHECK(!r.e.shownNow(0));
	r.set.loop = true; // a loop would never end, so there the gate counts
	r.note(20, 1000);
	CHECK(!r.e.shownNow(0));
}
TEST(velocity_level_pan) {
	Rig r(flat(480000, 1.));
	r.velocity = .5f;
	r.k.level = 1.5f;
	r.k.pan = -.5f;
	r.strike();
	r.run(4800);
	CHECK_NEAR(r.left.back(), .75, 1e-4);
	CHECK_NEAR(r.right.back(), .375, 1e-4);
	r.set.mono = true;
	r.run(4800);
	CHECK_NEAR(r.left.back(), .5625, 1e-4);
}
TEST(stereo) {
	Rig r(sound(48000, [](int i) { return i * .001; }, [](int i) { return -i * .002; }));
	const int at = r.strike();
	r.run(1000);
	CHECK_NEAR(r.left[at - 1 + 900], .9, 1e-4);
	CHECK_NEAR(r.right[at - 1 + 900], -1.8, 1e-4);
}
TEST(glide) {
	Rig r(ramp(480000));
	r.k.glide = .1f;
	r.strike();
	r.run(1000);
	r.k.note = 12.f; // while the gate stays: it slides
	r.run(2400);
	size_t n = r.left.size();
	CHECK_NEAR((r.left[n - 1] - r.left[n - 2]) / .001, std::sqrt(2.), .02);
	r.run(2500);
	n = r.left.size();
	CHECK_NEAR((r.left[n - 1] - r.left[n - 2]) / .001, 2., .01);
}
TEST(legato) {
	Rig r(ramp(480000));
	r.set.legato = true;
	r.k.envelope = {.02f, 0.f, 1.f, .2f};
	r.strike();
	r.run(4000);
	r.gate[0] = false;
	r.run(4800); // half way out
	const float low = r.env.back();
	CHECK_NEAR(low, .5, .01);
	r.k.note = 12.f;
	r.clear();
	r.gate[0] = true;
	r.run(1500);
	CHECK_NEAR(r.env.back(), 1., 1e-3); // up from there
	for (float e : r.env)
		CHECK(e > low - .01f);
	CHECK_NEAR(r.left[1499], 8.805 + 1.5 * 2, .05); // it plays on from where it was, an octave higher
	r.set.slicing = true; // but a slice is struck
	r.set.slices = 2;
	r.k.note = 0.f;
	r.gate[0] = false;
	r.run(10);
	r.gate[0] = true;
	r.run(1500);
	CHECK_NEAR(r.left.back(), 1.5, .05);
}
TEST(sixteen_voices) {
	Rig r(ramp(480000));
	for (int i = 0; i < kVoices; i++) {
		r.gate[i] = true;
		r.run(1);
	}
	r.run(1000);
	CHECK_EQ(r.e.channels(), 16);
	float sum = 0.f;
	for (int i = 0; i < kVoices; i++)
		sum += r.e.out(i).left;
	CHECK_NEAR(r.left.back(), sum, 1e-3);
	CHECK(r.e.out(0).left > r.e.out(15).left); // each where it is
	for (int i = 3; i < kVoices; i++)
		r.gate[i] = false;
	r.run(1000);
	CHECK_EQ(r.e.channels(), 3);
}
TEST(nothing_loaded) {
	Rig r;
	r.set.slicing = true;
	r.note(1000, 1000);
	CHECK(Rig::peak(r.left) == 0.f);
}
TEST(sounds_of_one_and_two_frames) {
	for (int frames : {1, 2, 3, 5, 33})
		for (int d = 0; d < kDirections; d++)
			for (int loop = 0; loop < 2; loop++)
				for (int slices : {0, 2, 32}) {
					Rig r(sine(frames, 1000, .5, .7));
					r.set.direction = (Direction) d;
					r.set.loop = loop;
					r.set.slicing = slices;
					r.set.slices = slices;
					for (float tune : {-48.f, 0.f, 48.f}) {
						r.k.tune = tune;
						r.note(500, 500);
					}
					CHECK(Rig::peak(r.left) < 1.1f); // and nothing is read outside of it
				}
}
TEST(attack_is_left_alone) { // a hit that begins at 0 and is loud a moment later
	std::shared_ptr<Sample> s = sound(9600, [](int i) { return std::sin(i * .8) * std::exp(-i / 800.); });
	Rig r(s);
	const int at = r.strike();
	r.run(100);
	for (int i = 0; i < 100; i++)
		if (std::fabs(r.left[at - 1 + i] - s->left[i]) > 1e-6f)
			return failed(__FILE__, __LINE__, "differs at " + show(i));
}
