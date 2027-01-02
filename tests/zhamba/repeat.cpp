// Arrows that are held: which one repeats, and when.
#include "../../src/zhamba/engine/Repeat.hpp"
#include "test.hpp"
#include <string>
using namespace zhamba;

namespace {

struct Held {
	RepeatTimes times;
	Repeat repeat{times};
	double now = 10.;
	// What counts again within these seconds, looked at 100 times a second: one letter for each.
	std::string wait(double seconds) {
		std::string s;
		for (const double end = now + seconds; now < end; now += .01) {
			const int k = repeat.due(now);
			if (k >= 0)
				s += "LDUR"[k];
		}
		return s;
	}
	void press(Key k) { repeat.press(k, now); }
	void release(Key k) { repeat.release(k, now); }
	static bool only(const std::string& s, char c) { return s.size() > 3 && s.find_first_not_of(c) == std::string::npos; }
};

}

TEST(repeat_one_arrow) {
	Held h;
	CHECK_EQ(h.wait(1.), std::string());
	h.press(KEY_DOWN);
	CHECK_EQ(h.wait(.26), std::string()); // a tap is one step
	CHECK(Held::only(h.wait(.6), 'D'));
	h.release(KEY_DOWN);
	CHECK_EQ(h.wait(1.), std::string());
}

TEST(repeat_other_keys_never_do) {
	Held h;
	for (Key k : {KEY_SHIFT, KEY_OPTION, KEY_EDIT, KEY_PLAY})
		h.press(k);
	CHECK_EQ(h.wait(1.), std::string());
	h.press(KEY_UP);
	h.release(KEY_EDIT);
	CHECK(Held::only(h.wait(.6), 'U'));
}

TEST(repeat_goes_back_to_an_arrow_still_held) {
	const Key all[] = {KEY_LEFT, KEY_DOWN, KEY_UP, KEY_RIGHT};
	for (Key a : all)
		for (Key b : all) {
			if (a == b)
				continue;
			for (int firstOut = 0; firstOut < 2; firstOut++) {
				Held h;
				h.press(a);
				CHECK(Held::only(h.wait(.6), "LDUR"[a]));
				h.press(b);
				CHECK(Held::only(h.wait(.6), "LDUR"[b])); // the last one pressed
				h.release(firstOut ? a : b);
				CHECK(Held::only(h.wait(.6), "LDUR"[firstOut ? b : a])); // the one that is left
				h.release(firstOut ? b : a);
				CHECK_EQ(h.wait(1.), std::string());
			}
		}
}

TEST(repeat_letting_go_of_both_takes_no_step_more) {
	Held h;
	h.press(KEY_RIGHT);
	h.wait(.5);
	h.press(KEY_DOWN);
	h.wait(.5);
	h.release(KEY_DOWN);
	CHECK_EQ(h.wait(.1), std::string()); // fingers never leave at the same moment
	h.release(KEY_RIGHT);
	CHECK_EQ(h.wait(1.), std::string());
}

TEST(repeat_four_arrows_let_go_one_by_one) {
	Held h;
	for (Key k : {KEY_LEFT, KEY_DOWN, KEY_UP, KEY_RIGHT, KEY_DOWN}) // the second press of DOWN makes it the last
		h.press(k);
	for (Key k : {KEY_DOWN, KEY_RIGHT, KEY_UP, KEY_LEFT}) {
		CHECK(Held::only(h.wait(.6), "LDUR"[k]));
		h.release(k);
	}
	CHECK_EQ(h.wait(1.), std::string());
}

// The delay and the interval that are set, at any number of pictures a second.
TEST(repeat_keeps_the_times_that_are_set) {
	for (float delay : {.1f, .27f, 1.f})
		for (float interval : {.02f, .06f, .3f})
			for (double picture : {1 / 144., 1 / 60., 1 / 30.}) {
				RepeatTimes times;
				times.setDelay(delay);
				times.setInterval(interval);
				Repeat repeat(times);
				repeat.press(KEY_UP, 0.);
				double first = -1.;
				int n = 0;
				for (int i = 0; i * picture < delay + 6.; i++)
					if (repeat.due(i * picture) >= 0) {
						first = first < 0. ? i * picture : first;
						n++;
					}
				CHECK(first >= delay - 1e-6 && first <= delay + picture + 1e-6);
				CHECK_NEAR(n, 6. / std::max<double>(interval, picture), 2.); // at most one for each picture
			}
}

TEST(repeat_does_not_catch_up_after_a_halt) {
	Held h;
	h.press(KEY_UP);
	h.wait(.5);
	h.now += 2.; // no picture for two seconds
	CHECK(h.wait(.3).size() <= 7);
}

TEST(repeat_times_stay_in_range) {
	RepeatTimes t;
	t.setDelay(-1.f);
	t.setInterval(0.f);
	CHECK_EQ(t.delay, RepeatTimes::delayMin());
	CHECK_EQ(t.interval, RepeatTimes::intervalMin());
	t.setDelay(99.f);
	t.setInterval(99.f);
	CHECK_EQ(t.delay, RepeatTimes::delayMax());
	CHECK_EQ(t.interval, RepeatTimes::intervalMax());
}
