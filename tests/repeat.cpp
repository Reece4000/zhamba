// Arrows that are held: which one repeats, and when.
#include "../src/engine/Repeat.hpp"
#include "test.hpp"
#include <string>
using namespace zhamba;

namespace {

struct Held {
	Repeat repeat;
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
