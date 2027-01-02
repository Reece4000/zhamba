#include "Drawing.hpp"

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

// Which of `size` pixels each of `pieces` covers, and how much of it each of them is, of 256.
static std::vector<Pixels::Cover> covers(int size, int pieces) {
	std::vector<Pixels::Cover> all(pieces);
	for (int i = 0; i < pieces; i++) {
		const double a = (double) i * size / pieces, b = (double) (i + 1) * size / pieces;
		Pixels::Cover& c = all[i];
		c.first = std::min((int) a, size - 1);
		const int n = math::clamp((int) std::ceil(b - 1e-9), c.first + 1, size) - c.first;
		uint32_t left = 256;
		for (int k = 0; k < n; k++) {
			const double here = std::min(b, c.first + k + 1.) - std::max(a, (double) c.first + k);
			const uint32_t part = k == n - 1 ? left : std::min(left, (uint32_t) std::lround(here / (b - a) * 256.));
			c.part.push_back(part);
			left -= part;
		}
	}
	return all;
}

// The same picture in another size. Smaller, each new pixel is the average of what it covers, so that no line of a letter is lost.
// Only what has changed is done again. Red and blue are added up together, in the two halves of one number.
void Pixels::scale(const Colour* pixels, bool all) {
	if (all) {
		columns = covers(w, across);
		rows = covers(h, down);
		wide.resize((size_t) across * h);
		scaled.resize((size_t) across * down);
	}
	const int times = across / w;
	std::vector<char> isNew(h);
	for (int y = 0; y < h; y++) {
		const Colour* from = pixels + (size_t) y * w;
		isNew[y] = all || !std::equal(from, from + w, &sent[(size_t) y * w]);
		if (!isNew[y])
			continue;
		Colour* to = &wide[(size_t) y * across];
		if (times * w == across) {
			for (int x = 0; x < w; x++)
				std::fill_n(to + x * times, times, from[x]);
			continue;
		}
		for (int x = 0; x < across; x++) {
			const Cover& c = columns[x];
			uint32_t rb = 0x800080, g = 0x80;
			for (size_t k = 0; k < c.part.size(); k++) {
				const uint32_t p = from[c.first + k];
				rb += (p & 0xff00ff) * c.part[k];
				g += (p >> 8 & 0xff) * c.part[k];
			}
			to[x] = 0xff000000 | (rb >> 8 & 0xff00ff) | (g & 0xff00);
		}
	}
	std::vector<uint32_t> rb(across), g(across);
	for (int y = 0; y < down; y++) {
		const Cover& c = rows[y];
		const int n = (int) c.part.size();
		if (!std::count(&isNew[c.first], &isNew[c.first] + n, 1))
			continue;
		Colour* to = &scaled[(size_t) y * across];
		if (n == 1) {
			std::copy_n(&wide[(size_t) c.first * across], across, to);
			continue;
		}
		std::fill(rb.begin(), rb.end(), 0x800080);
		std::fill(g.begin(), g.end(), 0x80);
		for (int k = 0; k < n; k++) {
			const Colour* from = &wide[(size_t) (c.first + k) * across];
			const uint32_t part = c.part[k];
			for (int x = 0; x < across; x++) {
				rb[x] += (from[x] & 0xff00ff) * part;
				g[x] += (from[x] >> 8 & 0xff) * part;
			}
		}
		for (int x = 0; x < across; x++)
			to[x] = 0xff000000 | (rb[x] >> 8 & 0xff00ff) | (g[x] & 0xff00);
	}
}

void Pixels::send(const Colour* pixels, int toAcross, int toDown, int flags) {
	NVGcontext* vg = APP->window->vg; // its images are shared with the context that Rack draws previews with
	const size_t size = (size_t) w * h;
	const bool isNew = image <= 0 || across != toAcross || down != toDown || owner != vg;
	if (!isNew && std::equal(sent.begin(), sent.end(), pixels))
		return;
	across = toAcross;
	down = toDown;
	const bool isScaled = across != w || down != h;
	if (isScaled)
		scale(pixels, isNew);
	sent.assign(pixels, pixels + size);
	const unsigned char* data = (const unsigned char*) (isScaled ? &scaled[0] : pixels);
	if (!isNew)
		return nvgUpdateImage(vg, image, data);
	forget();
	owner = vg;
	image = nvgCreateImageRGBA(vg, across, down, flags, data);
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

void Pixels::draw(NVGcontext* vg, const Colour* pixels, math::Vec at, float alpha) {
	float m[6];
	nvgCurrentTransform(vg, m); // to the window's own pixels
	const float zoom = m[0];
	if (!(zoom > 0.f))
		return;
	const bool isWhole = zoom > .5f && std::fabs(zoom - std::round(zoom)) < .001f;
	math::Rect over(at, math::Vec(w, h));
	if (isWhole || zoom < 1.f) { // a pixel of the picture on each of the window's, or on a square of them
		const int across = isWhole ? w : std::max(1, (int) std::round(w * zoom)), down = isWhole ? h : std::max(1, (int) std::round(h * zoom));
		send(pixels, across, down, NVG_IMAGE_NEAREST);
		if (!isWhole)
			over.size = math::Vec(across / zoom, down / zoom);
		over.pos.x += (std::round(m[0] * at.x + m[4]) - (m[0] * at.x + m[4])) / m[0];
		over.pos.y += (std::round(m[3] * at.y + m[5]) - (m[3] * at.y + m[5])) / m[3];
	}
	else {
		const int n = math::clamp((int) std::ceil(zoom), 2, 3);
		send(pixels, w * n, h * n, 0);
	}
	drawLight(vg, image, over, alpha);
}

void Pixels::drawGlow(NVGcontext* vg, const Colour* pixels, math::Rect over, float alpha) {
	send(pixels, w, h, 0);
	drawLight(vg, image, over, alpha);
}

void drawGlass(NVGcontext* vg, math::Rect d, Colour ground) {
	const float q = 1.2f, in = 4.f;
	nvgSave(vg);
	nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
	nvgFillColor(vg, toColor(ground));
	nvgBeginPath(vg);
	nvgRect(vg, d.pos.x + q, d.pos.y + q, d.size.x - 2 * q, d.size.y - 2 * q);
	nvgRect(vg, d.pos.x + in, d.pos.y + in, d.size.x - 2 * in, d.size.y - 2 * in);
	nvgPathWinding(vg, NVG_HOLE);
	nvgFill(vg);
	nvgRestore(vg);
}
