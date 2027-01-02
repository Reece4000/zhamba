// How Antioch's pictures, displays and lamps get onto Rack's window. What is common to all modules is in ../common/Drawing.hpp.
#pragma once
#include "../common/Drawing.hpp"
#include "ui/Layout.hpp"
#include "ui/Screen.hpp"

namespace antioch {

// The rendered panel, once for each window, however many modules there are.
struct Pictures {
	NVGcontext* vg;
	int panel, keysDown;
	explicit Pictures(NVGcontext* vg);
	~Pictures();
	static std::shared_ptr<Pictures> get();
};

// The light that the displays throw on what is around them: their picture made very small and soft, and drawn large again.
class Halo {
public:
	void draw(NVGcontext* vg, const Screen& screen);
	void forget() { pixels.forget(); }

private:
	enum { X = layout::SX, Y = layout::SY, W = layout::SW, H = layout::SH, DOT = 12, GW = (W + DOT - 1) / DOT, GH = (H + DOT - 1) / DOT, PAD = 7, WIDE = GW + 2 * PAD, TALL = GH + 2 * PAD };
	Pixels pixels{WIDE, TALL};
	std::vector<Colour> light;
	std::vector<float> a, b;
};

// A small lamp that is lit, from 0 to 1. size: 1 for those on the keys. glow: how much of it falls on what is around it.
void drawLamp(NVGcontext* vg, math::Vec at, Colour colour, float light = 1.f, float size = 1.f, float glow = .6f);

inline math::Vec toVec(const layout::Point& p) { return math::Vec(p.x, p.y); }
inline math::Rect toRect(const layout::Rect& r) { return math::Rect(r.x, r.y, r.w, r.h); }

} // namespace antioch
