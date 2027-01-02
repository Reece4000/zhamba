// Songs of random notes and commands.
#pragma once
#include "../../src/zhamba/engine/Song.hpp"

struct Random {
	uint32_t seed;
	explicit Random(uint32_t s) : seed(s * 2654435761u + 1u) {}
	int operator()(int n) {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return (int) (seed % (uint32_t) n);
	}
};

inline void randomCommands(Random& r, uint8_t* c) {
	for (int j = 0; j < zhamba::kColumns; j++, c += 2)
		if (r(10) < 4) {
			c[0] = (uint8_t) (1 + r(zhamba::kCommands - 1));
			c[1] = (uint8_t) r(256);
		}
}

inline zhamba::Song randomSong(uint32_t seed) {
	using namespace zhamba;
	Random r(seed);
	Song s;
	for (int i = 0; i < 4 * kTracks; i++)
		s.b[Song::SONG + i] = (uint8_t) r(8);
	for (int c = 0; c < 8; c++)
		for (int i = 0, n = 1 + r(3); i < n; i++) {
			s.b[Song::chain(c, i)] = (uint8_t) r(12);
			s.b[Song::chain(c, i) + 1] = (uint8_t) (r(25) - 12);
		}
	for (int p = 0; p < 12; p++)
		for (int i = 0; i < kSteps; i++) {
			uint8_t* o = s.b + Song::step(p, i);
			if (r(2)) {
				o[0] = (uint8_t) (r(12) ? r(kNotes) : kOff);
				o[1] = (uint8_t) (r(2) ? r(128) : kNone);
				o[2] = (uint8_t) (r(4) ? r(kInstruments) : kNone);
			}
			randomCommands(r, o + 3);
		}
	for (int t = 0; t < kTables; t += 1 + r(4))
		for (int i = 0; i < kSteps; i++) {
			s.b[Song::table(t, i)] = (uint8_t) (r(25) - 12);
			randomCommands(r, s.b + Song::table(t, i) + 2);
		}
	for (int g = 0; g < 4; g++)
		for (int i = 0, n = 1 + r(6); i < n; i++)
			s.b[Song::groove(g, i)] = (uint8_t) r(12);
	for (int i = 0; i < kInstruments * kInstrumentSize; i++)
		if (!r(3))
			s.b[Song::INST + i] = (uint8_t) r(256);
	for (int i = 0; i < PROJ_REC_RANGE + 1; i++)
		s.b[Song::PROJ + i] = (uint8_t) r(256);
	s.sanitize();
	return s;
}
