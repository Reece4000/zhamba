// How the panels' pictures and the displays' pixels get onto Rack's window.
#pragma once
#include "plugin.hpp"
#include "ui/Layout.hpp"
#include "ui/Screen.hpp"

// The rendered panels, once for each window, however many modules there are.
struct Pictures {
	NVGcontext* vg;
	int tracker, splitter, keysDown;
	explicit Pictures(NVGcontext* vg);
	~Pictures();
	static std::shared_ptr<Pictures> get();
};
// Lays a picture over a rectangle. What is drawn of it is what `part` covers.
void drawPicture(NVGcontext* vg, int picture, math::Rect whole, math::Rect part);

// A display's pixels, drawn as light onto the black glass. At a whole number of the window's pixels to one of ours they are
// copied; at any other zoom they are first made larger by a whole number and then drawn smoothly, so that every line of a
// letter keeps the same weight.
class Pixels {
public:
	Pixels(int w, int h) : w(w), h(h) {}
	~Pixels() { forget(); }
	void draw(NVGcontext* vg, const zhamba::Colour* pixels, math::Vec at, float alpha = 1.f);
	void drawGlow(NVGcontext* vg, const zhamba::Colour* pixels, math::Rect over, float alpha); // stretched and soft
	void forget(); // the window is closing

private:
	const int w, h;
	NVGcontext* owner = nullptr;
	int image = -1, times = 0;
	std::vector<zhamba::Colour> sent, larger;
	void send(const zhamba::Colour* pixels, int times, int flags);
};

inline NVGcolor toColor(zhamba::Colour c) { return nvgRGB(c & 255, c >> 8 & 255, c >> 16 & 255); }
// The glass from the pixels out to its edge, in the ground's colour.
void drawGlass(NVGcontext* vg, const zhamba::layout::Rect& display, zhamba::Colour ground);

// A jack that is part of the rendered panel.
struct Jack : app::PortWidget {
	Jack() { box.size = math::Vec(2 * zhamba::layout::kJack, 2 * zhamba::layout::kJack); }
};
inline math::Vec toVec(const zhamba::layout::Point& p) { return math::Vec(p.x, p.y); }
