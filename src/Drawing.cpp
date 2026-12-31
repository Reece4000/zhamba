#include "Drawing.hpp"

static std::weak_ptr<Pictures> known;

Pictures::Pictures(NVGcontext* vg) : vg(vg) {
	auto load = [vg](const char* name) { return nvgCreateImage(vg, asset::plugin(pluginInstance, std::string("res/") + name).c_str(), NVG_IMAGE_GENERATE_MIPMAPS); };
	tracker = load("Zhamba.jpg");
	splitter = load("ZhambaSplit.jpg");
	keysDown = load("KeysDown.jpg");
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

void drawPicture(NVGcontext* vg, int picture, math::Rect whole, math::Rect part) {
	nvgBeginPath(vg);
	nvgRect(vg, part.pos.x, part.pos.y, part.size.x, part.size.y);
	nvgFillPaint(vg, nvgImagePattern(vg, whole.pos.x, whole.pos.y, whole.size.x, whole.size.y, 0.f, picture, 1.f));
	nvgFill(vg);
}

void Pixels::forget() {
	if (image > 0)
		nvgDeleteImage(owner, image);
	image = -1;
}

void Pixels::send(const zhamba::Colour* pixels, int n, int flags) {
	NVGcontext* vg = APP->window->vg; // its images are shared with the context that Rack draws previews with
	const size_t size = (size_t) w * h;
	const bool isNew = image <= 0 || times != n || owner != vg;
	if (!isNew && std::equal(sent.begin(), sent.end(), pixels))
		return;
	sent.assign(pixels, pixels + size);
	const zhamba::Colour* data = pixels;
	if (n > 1) {
		larger.resize(size * n * n);
		for (int y = 0; y < h; y++) {
			zhamba::Colour* row = &larger[(size_t) y * n * w * n];
			for (int x = 0; x < w; x++)
				std::fill_n(row + x * n, n, pixels[y * w + x]);
			for (int k = 1; k < n; k++)
				std::copy_n(row, w * n, row + k * w * n);
		}
		data = &larger[0];
	}
	if (!isNew)
		return nvgUpdateImage(vg, image, (const unsigned char*) data);
	forget();
	owner = vg;
	times = n;
	image = nvgCreateImageRGBA(vg, w * n, h * n, flags, (const unsigned char*) data);
}

static void drawLight(NVGcontext* vg, int image, math::Rect r, float alpha) {
	nvgSave(vg);
	nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
	nvgBeginPath(vg);
	nvgRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y);
	nvgFillPaint(vg, nvgImagePattern(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, 0.f, image, alpha));
	nvgFill(vg);
	nvgRestore(vg);
}

void Pixels::draw(NVGcontext* vg, const zhamba::Colour* pixels, math::Vec at, float alpha) {
	float m[6];
	nvgCurrentTransform(vg, m); // to the window's own pixels
	const float zoom = m[0], whole = std::round(zoom);
	if (whole >= 1.f && std::fabs(zoom - whole) < .001f) {
		send(pixels, 1, NVG_IMAGE_NEAREST);
		at.x += (std::round(m[0] * at.x + m[4]) - (m[0] * at.x + m[4])) / m[0];
		at.y += (std::round(m[3] * at.y + m[5]) - (m[3] * at.y + m[5])) / m[3];
	}
	else
		send(pixels, math::clamp((int) std::ceil(zoom), 2, 3), 0);
	drawLight(vg, image, math::Rect(at, math::Vec(w, h)), alpha);
}

void Pixels::drawGlow(NVGcontext* vg, const zhamba::Colour* pixels, math::Rect over, float alpha) {
	send(pixels, 1, 0);
	drawLight(vg, image, over, alpha);
}

void drawGlass(NVGcontext* vg, const zhamba::layout::Rect& d, zhamba::Colour ground) {
	const float q = 1.2f, in = zhamba::layout::kInside;
	nvgSave(vg);
	nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
	nvgFillColor(vg, toColor(ground));
	nvgBeginPath(vg);
	nvgRect(vg, d.x + q, d.y + q, d.w - 2 * q, d.h - 2 * q);
	nvgRect(vg, d.x + in, d.y + in, d.w - 2 * in, d.h - 2 * in);
	nvgPathWinding(vg, NVG_HOLE);
	nvgFill(vg);
	nvgRestore(vg);
}
