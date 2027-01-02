// How a panel's picture and the pixels of a display get onto Rack's window.
#pragma once
#include "../plugin.hpp"

typedef uint32_t Colour; // red in the lowest byte

// Lays a picture over a rectangle. What is drawn of it is what `part` covers.
void drawPicture(NVGcontext* vg, int picture, math::Rect whole, math::Rect part);

// A display's pixels, drawn as light onto the black glass. At a whole number of the window's pixels to one of ours they are
// copied; at any other zoom they are first made larger by a whole number and then drawn smoothly, so that every line of a
// letter keeps the same weight.
class Pixels {
public:
	Pixels(int w, int h) : w(w), h(h) {}
	~Pixels() { forget(); }
	void draw(NVGcontext* vg, const Colour* pixels, math::Vec at, float alpha = 1.f);
	void drawGlow(NVGcontext* vg, const Colour* pixels, math::Rect over, float alpha); // stretched and soft
	void forget(); // the window is closing
	struct Cover {
		int first;
		std::vector<uint32_t> part;
	};

private:
	const int w, h;
	NVGcontext* owner = nullptr;
	int image = -1, across = 0, down = 0; // its size
	std::vector<Colour> sent, wide, scaled; // as it was last, with its rows scaled, and with its columns too
	std::vector<Cover> columns, rows;
	void scale(const Colour* pixels, bool all);
	void send(const Colour* pixels, int across, int down, int flags);
};

inline NVGcolor toColor(Colour c) { return nvgRGB(c & 255, c >> 8 & 255, c >> 16 & 255); }
// The glass from the pixels out to its edge, in the ground's colour.
void drawGlass(NVGcontext* vg, math::Rect display, Colour ground);
