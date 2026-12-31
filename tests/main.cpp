#include "test.hpp"
#include <cstdlib>
#include <cstring>

// tests [part/parts] [names...]
int main(int argc, char** argv) {
	int ran = 0, bad = 0, part = 0, parts = 1, n = 0;
	if (argc > 1 && std::strchr(argv[1], '/')) {
		part = std::atoi(argv[1]) - 1;
		parts = std::atoi(std::strchr(argv[1], '/') + 1);
		argc--;
		argv++;
	}
	for (const Test& t : Test::all()) {
		bool wanted = argc < 2;
		for (int i = 1; i < argc; i++)
			wanted = wanted || std::strstr(t.name, argv[i]);
		if (!wanted || n++ % parts != part)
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
	return bad || (!ran && parts == 1);
}
