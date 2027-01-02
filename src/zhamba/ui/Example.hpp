// What the displays show where there is no module: in Rack's browser, and in the VCV Library's picture, which is made the same way.
#pragma once
#include "Screen.hpp"

namespace zhamba {

// A song that has been playing for some seconds, with something at inputs A and B.
struct Example {
	Document doc;
	Editor editor{doc};
	View view;
	explicit Example(Screen& screen);
};

} // namespace zhamba
