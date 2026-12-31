// A very small test harness: TEST(name) { CHECK(...); } and a program that runs those whose name contains its argument.
#pragma once
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

typedef std::vector<int> Ints;

struct Test {
	const char* name;
	void (*run)();
	static std::vector<Test>& all() {
		static std::vector<Test> tests;
		return tests;
	}
	static int& failures() {
		static int n = 0;
		return n;
	}
	Test(const char* n, void (*r)()) : name(n), run(r) { all().push_back(*this); }
};

inline void failed(const char* file, int line, const std::string& what) {
	Test::failures()++;
	std::printf("  %s:%d: %s\n", file, line, what.c_str());
}
inline std::string show(const std::string& v) { return v; }
inline std::string show(double v) {
	std::ostringstream s;
	s << v;
	return s.str();
}
template <typename T>
std::string show(const std::vector<T>& v) {
	std::ostringstream s;
	for (size_t i = 0; i < v.size() && i < 24; i++)
		s << (i ? " " : "") << v[i];
	return "[" + s.str() + (v.size() > 24 ? " ...]" : "]");
}

#define TEST(name) \
	static void test_##name(); \
	static Test register_##name(#name, test_##name); \
	static void test_##name()
#define CHECK(ok) \
	do { \
		if (!(ok)) \
			failed(__FILE__, __LINE__, #ok); \
	} while (0)
#define CHECK_EQ(a, b) \
	do { \
		const auto got_ = a; \
		const decltype(got_) want_ = b; \
		if (!(got_ == want_)) \
			failed(__FILE__, __LINE__, std::string(#a) + " is " + show(got_) + ", not " + show(want_)); \
	} while (0)
#define CHECK_NEAR(a, b, d) \
	do { \
		const double got_ = a, want_ = b; \
		if (!(std::fabs(got_ - want_) <= (d))) \
			failed(__FILE__, __LINE__, std::string(#a) + " is " + show(got_) + ", not " + show(want_)); \
	} while (0)
