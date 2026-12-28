#include "test.hpp"
#include <cstring>

int main(int argc, char** argv) {
	int ran = 0, bad = 0;
	for (const Test& t : Test::all()) {
		bool wanted = argc < 2;
		for (int i = 1; i < argc; i++)
			wanted = wanted || std::strstr(t.name, argv[i]);
		if (!wanted)
			continue;
		const int before = Test::failures();
		t.run();
		ran++;
		if (Test::failures() != before) {
			bad++;
			std::printf("FAILED %s\n", t.name);
		}
	}
	std::printf("%d of %d tests passed\n", ran - bad, ran);
	return bad || !ran;
}
