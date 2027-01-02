#include "Drawing.hpp"

static std::weak_ptr<Pictures> known;

Pictures::Pictures(NVGcontext* vg) : vg(vg) {
	auto load = [vg](const char* name) { return nvgCreateImage(vg, asset::plugin(pluginInstance, std::string("res/") + name).c_str(), NVG_IMAGE_GENERATE_MIPMAPS); };
	tracker = load("Zhamba.jpg");
	splitter = load("ZhambaSplit.jpg");
	keysDown = load("ZhambaKeysDown.jpg");
}
Pictures::~Pictures() {
	for (int i : {tracker, splitter, keysDown})
		if (i > 0)
			nvgDeleteImage(vg, i);
}
std::shared_ptr<Pictures> Pictures::get() {
	std::shared_ptr<Pictures> p = known.lock();
	if (!p || p->vg != APP->window->vg)
		known = p = std::make_shared<Pictures>(APP->window->vg);
	return p;
}
