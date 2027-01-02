#include "Drawing.hpp"

namespace antioch {

static std::weak_ptr<Pictures> known;

Pictures::Pictures(NVGcontext* vg) : vg(vg) {
	auto load = [vg](const char* name) { return nvgCreateImage(vg, asset::plugin(pluginInstance, std::string("res/") + name).c_str(), NVG_IMAGE_GENERATE_MIPMAPS); };
	panel = load("Antioch.jpg");
	keysDown = load("AntiochKeysDown.jpg");
}
Pictures::~Pictures() {
	for (int i : {panel, keysDown})
		if (i > 0)
			nvgDeleteImage(vg, i);
}
std::shared_ptr<Pictures> Pictures::get() {
	std::shared_ptr<Pictures> p = known.lock();
	if (!p || p->vg != APP->window->vg)
		known = p = std::make_shared<Pictures>(APP->window->vg);
	return p;
}

void Halo::draw(NVGcontext* vg, const Screen& screen) {
	const float alpha = settings::haloBrightness * (.24f + 1.36f * (1.f - settings::rackBrightness)) * ((screen.colours().bg & 255) > 128 ? .3f : 1.f); // less from a light screen
	if (alpha < .004f)
		return;
	auto at = [&screen](int x, int y) -> Colour { return x < W && y < H ? screen.pixels()[y * W + x] : 0; };
	// with a margin of two rows all round, so that no neighbour is missing
	enum { M = 2, AW = WIDE + 2 * M, AH = TALL + 2 * M, SIZE = AW * AH * 3 };
	a.assign(SIZE, 0.f);
	b.assign(SIZE, 0.f);
	light.resize(WIDE * TALL);
	for (int y = 0; y < GH; y++)
		for (int x = 0; x < GW; x++) {
			float* to = &a[((y + PAD + M) * AW + x + PAD + M) * 3];
			for (int j = 1; j < DOT; j += 3)
				for (int i = 1; i < DOT; i += 3) {
					const Colour c = at(x * DOT + i, y * DOT + j);
					for (int k = 0; k < 3; k++)
						to[k] += (c >> k * 8 & 255) / 16.f;
				}
		}
	for (int n = 0; n < 6; n++) {
		const int d = n % 2 ? AW * 3 : 3;
		const float* from = a.data();
		float* to = b.data();
		for (int i = AW * 3 * M; i < SIZE - AW * 3 * M; i++)
			to[i] = from[i] * .4f + (from[i - d] + from[i + d]) * .2f + (from[i - 2 * d] + from[i + 2 * d]) * .1f;
		a.swap(b);
	}
	for (int y = 0; y < TALL; y++)
		for (int x = 0; x < WIDE; x++) {
			const float* c = &a[((y + M) * AW + x + M) * 3];
			light[y * WIDE + x] = 0xff000000 | (Colour) c[0] | (Colour) c[1] << 8 | (Colour) c[2] << 16;
		}
	pixels.drawGlow(vg, &light[0], math::Rect(X - PAD * DOT, Y - PAD * DOT, WIDE * DOT, TALL * DOT), alpha);
}

void drawLamp(NVGcontext* vg, math::Vec p, Colour colour, float light, float size, float around) {
	light = math::clamp(light, 0.f, 1.f);
	if (light < .02f)
		return;
	const NVGcolor c = toColor(colour);
	const float glow = std::min(1.f, 2.6f * settings::haloBrightness) * light;
	nvgSave(vg);
	nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
	auto disc = [&](float radius) {
		nvgBeginPath(vg);
		nvgCircle(vg, p.x, p.y, radius * size);
	};
	if (glow > 0.f) {
		disc(9.f);
		nvgFillPaint(vg, nvgRadialGradient(vg, p.x, p.y, size, 9.f * size, nvgTransRGBAf(c, around * glow), nvgTransRGBAf(c, 0.f)));
		nvgFill(vg);
	}
	disc(1.9f);
	nvgFillColor(vg, nvgTransRGBAf(c, light));
	nvgFill(vg);
	disc(.9f);
	nvgFillColor(vg, nvgRGBAf(1.f, 1.f, 1.f, .6f * light));
	nvgFill(vg);
	nvgRestore(vg);
}

} // namespace antioch
