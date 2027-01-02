// tests [part/parts] [word]: those of one part, with this word in their name.
#include "test.hpp"
#include <chrono>
#include <cstring>

int main(int n, char** args) {
	int part = 1, parts = 1;
	const char* word = "";
	for (int i = 1; i < n; i++)
		if (std::sscanf(args[i], "%d/%d", &part, &parts) != 2)
			word = args[i];
	int ran = 0;
	const std::vector<Test>& all = Test::all();
	for (size_t i = 0; i < all.size(); i++) {
		if ((int) (i % parts) != part - 1 || !std::strstr(all[i].name, word))
			continue;
		const int before = Test::failures();
		const std::chrono::steady_clock::time_point from = std::chrono::steady_clock::now();
		all[i].run();
		const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count();
		ran++;
		if (Test::failures() != before || took > 5.)
			std::printf("%s %s (%.1f s)\n", Test::failures() != before ? "FAILED" : "slow", all[i].name, took);
	}
	std::printf("part %d: %d tests, %d failures\n", part, ran, Test::failures());
	return Test::failures() ? 1 : 0;
}
