// How Zhamba's pictures and displays get onto Rack's window. What is common to all modules is in ../common/Drawing.hpp.
#pragma once
#include "../common/Drawing.hpp"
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
inline math::Rect toRect(const zhamba::layout::Rect& r) { return math::Rect(r.x, r.y, r.w, r.h); }
// A jack that is part of the rendered panel.
struct Jack : app::PortWidget {
	Jack() { box.size = math::Vec(2 * zhamba::layout::kJack, 2 * zhamba::layout::kJack); }
};
inline math::Vec toVec(const zhamba::layout::Point& p) { return math::Vec(p.x, p.y); }
