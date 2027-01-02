#include "Player.hpp"

namespace antioch {

static const float kCut = .005f; // seconds: how long the note before fades out under a new one, as in Lodo
static const float kJoin = .005f; // the two ends of a loop
static const float kEdge = .003f; // before the end of a part, as between Lodo's slices
static const float kBegin = .001f; // where a part begins in the middle of a loud sound; less where it is softer
static const float kTurn = .002f; // from one direction to the other
static const float kFar = .02f; // ping-pong plays back to an END that is nearer than this, and jumps to one that isn't
static const float kShort = .004f; // a release that is shorter than this is a fade of kCut
static const float kLeast = .01f; // of the sound: the smallest part, unless the slice is smaller. A loop of less is a buzz
static const int kCycle = 4096; // a file no longer than this, looped as a whole, is one cycle of a wave

static float clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// Between two frames, by a curve through the four around it. Outside of the sound its first and last frames stand still. In a
// loop whose ends fit, [low, high) goes round.
static float read(const float* x, int n, double at, int low = 0, int high = 0) {
	const double whole = std::floor(at);
	const int i = (int) whole;
	const float t = (float) (at - whole);
	float a, b, c, d;
	if (high ? i > low && i + 2 < high : i >= 1 && i + 2 < n) {
		a = x[i - 1];
		b = x[i];
		c = x[i + 1];
		d = x[i + 2];
	}
	else {
		auto get = [=](int k) {
			if (high && k >= high)
				k = low + (k - high) % (high - low);
			else if (high && k < low)
				k = high - 1 - (low - 1 - k) % (high - low);
			return x[k < 0 ? 0 : k >= n ? n - 1 : k];
		};
		a = get(i - 1);
		b = get(i);
		c = get(i + 1);
		d = get(i + 2);
	}
	const float p = .5f * (c - a), q = a - 2.5f * b + 2.f * c - .5f * d, r = .5f * (d - a) + 1.5f * (b - c);
	return ((r * t + q) * t + p) * t + b;
}

// Does the sound run on from the end of a loop into its beginning as if there were no seam?
static bool fits(const Sample& s, int low, int high) {
	if (low == 0 && high == s.frames() && high <= kCycle)
		return true;
	if (high - low < 8)
		return false;
	for (int c = 0; c < (s.stereo() ? 2 : 1); c++) {
		const float* x = s.channel(c);
		float most = 0.f;
		for (int i = 0; i < 4; i++)
			most = std::max(most, std::max(std::fabs(x[low + i + 1] - x[low + i]), std::fabs(x[high - 1 - i] - x[high - 2 - i])));
		const float over = x[low] - x[high - 1], in = x[high - 1] - x[high - 2], out = x[low + 1] - x[low];
		if (std::fabs(over) > 1.5f * most + 1e-4f || std::fabs(over - in) > .3f * most + 1e-4f || std::fabs(out - over) > .3f * most + 1e-4f)
			return false;
	}
	return true;
}

// How far the sound is from silence here: that is how big a step it makes to begin with it.
static float away(const Sample& s, int i) {
	return std::max(std::fabs(s.left[i]), s.stereo() ? std::fabs(s.right[i]) : 0.f);
}

// ---- One voice.

void Voice::setRate(float r) {
	rate = r;
	sampleTime = 1.f / r;
	for (Smooth* s : {&sustain, &shape, &level, &pan})
		s->rate(sampleTime);
	restBy = std::exp(-sampleTime / .001f);
	stepFor = nullptr;
}

bool Voice::sounding() const {
	if (sample || shownLevel > 0.f || std::fabs(restLeft) + std::fabs(restRight) > 1e-7f)
		return true;
	for (const Tail& t : tails)
		if (t.sample)
			return true;
	return false;
}

bool Voice::uses(const Sample* s) const {
	if (sample == s)
		return true;
	for (const Tail& t : tails)
		if (t.sample == s)
			return true;
	return false;
}

// What is heard now goes on from where it is and fades out, over so many samples.
void Voice::tail(float gain, bool follows, float frames) {
	Tail* t = nullptr;
	for (Tail& q : tails)
		if (!q.sample)
			t = &q;
	if (!t) { // none is free: the softest stops, and what it last said fades on its own
		t = &tails[0];
		for (Tail& q : tails)
			if (std::fabs(q.left) + std::fabs(q.right) < std::fabs(t->left) + std::fabs(t->right))
				t = &q;
		restLeft += t->left;
		restRight += t->right;
	}
	t->sample = sample;
	t->at = at;
	t->step = way * step;
	t->fade = 1.f;
	t->by = 1.f / std::max(1.f, frames);
	t->gain = gain;
	t->follows = follows;
	t->left = t->right = 0.f;
}

void Voice::cutOff() {
	for (Tail& t : tails) // those of this note stop following it
		if (t.sample && t.follows) {
			t.follows = false;
			t.gain *= envelope.level();
		}
	if (sample && envelope.level() * heard() > 0.f)
		tail(envelope.level() * heard(), false, kCut * rate);
	sample = nullptr;
	envelope.stop();
}

void Voice::strike(const Sample& s, int first, int last, int number, bool isPitched, const Settings& set, const Knobs& k, float v) {
	const bool was = sample;
	cutOff();
	if (!sounding())
		settled = false;
	sample = &s;
	from = first;
	to = last;
	sliceNumber = number;
	pitched = isPitched;
	velocity = v;
	pitchTo = k.tune + (pitched ? k.note : 0.f);
	pitchBy = 0.f;
	if (was && k.glide > 0.f)
		pitchBy = (pitchTo - pitch) / (k.glide * rate);
	else
		pitch = pitchTo;
	setStep();

	going = set.direction == REVERSE ? -1 : 1;
	way = (float) going;
	part.of = nullptr;
	findPart(k);
	at = going > 0 ? part.low : part.high - 1;
	fade = 1.f;
	// Only as long as it needs: most sounds and slices begin close to 0, and then nothing is taken from their attack.
	const float in = kBegin * rate * std::min(1.f, away(s, (int) at) * 1.25f);
	swell = in < 1.f ? 1.f : 0.f;
	swellBy = 1.f / std::max(1.f, in);
	sustain.snap(k.envelope.sustain);
	shape.snap(k.shape);
	envelope.on(k.envelope);
}

void Voice::letGo(const Knobs& k) {
	if (!sample || released())
		return;
	if (k.envelope.release < kShort)
		cutOff();
	else
		envelope.off();
}

void Voice::setStep() {
	stepOf = pitch;
	stepFor = sample;
	step = sample->rate / rate * std::exp2(clamp(pitch, -120.f, 96.f) / 12.f);
}

void Voice::glide(const Knobs& k) {
	const float want = k.tune + (pitched ? k.note : 0.f);
	if (k.glide <= 0.f)
		pitch = pitchTo = want;
	else {
		if (want != pitchTo) { // it gets there in the time that GLIDE says, from wherever it is
			pitchTo = want;
			pitchBy = (pitchTo - pitch) / (k.glide * rate);
		}
		if (pitch != pitchTo) {
			pitch += pitchBy;
			if (pitchBy == 0.f || (pitchBy > 0.f) == (pitch > pitchTo))
				pitch = pitchTo;
		}
	}
	if (pitch != stepOf || sample != stepFor)
		setStep();
}

// START and END, in frames. The END can't get past the START, and there is always something between them.
void Voice::findPart(const Knobs& k) {
	const int all = to - from, least = std::min((int) std::lround(kLeast * sample->rate), all);
	const int low = std::min(from + (int) std::lround((double) clamp(k.start, 0.f, 1.f) * all), to - least);
	const int high = std::max(low + least, from + (int) std::lround((double) clamp(k.end, 0.f, 1.f) * all));
	if (part.of == sample && part.low == low && part.high == high)
		return;
	part.low = low;
	part.high = high;
	part.fits = fits(*sample, low, high);
	part.of = sample;
}

// The note goes on somewhere else, and where it was fades out.
void Voice::jump(int to) {
	tail(heard(), true, kJoin * rate);
	at = to;
	fade = 1.f;
	swell = 0.f;
	swellBy = 1.f / (kJoin * rate);
}

// From one end of the loop to the other, so early that the crossing is over when the end is reached. The loop is exactly as long
// as it says, and its beginning is heard in full.
void Voice::wrap(float join) {
	tail(heard(), true, join);
	at -= (double) going * (part.high - part.low);
	fade = 0.f;
	rise = 1.f / join;
}

void Voice::turnRound(const Settings& set) {
	const int length = part.high - part.low;
	// It begins to slow down before the end, so that it is back at the same place at the same time as if it had been thrown back there.
	const float turn = clamp((float) (length / (2. * step)), 1.f, kTurn * rate);
	const double room = step * turn / 2., far = room + step * kFar * rate;
	if (going > 0 && at >= part.high - 1 - room) {
		going = -1;
		turning = 2.f / turn;
		if (at > part.high + far) // the END is somewhere else now
			jump(part.high - 1);
	}
	else if (going < 0 && set.loop && at <= part.low + room) {
		going = 1;
		turning = 2.f / turn;
	}
	else if (going < 0 && at > part.high + far)
		jump(part.high - 1);
}

void Voice::move(const Settings& set) {
	if (set.direction == PINGPONG)
		turnRound(set);
	else {
		const int to = set.direction == REVERSE ? -1 : 1;
		if (to != going) {
			going = to;
			turning = 2.f / (kTurn * rate);
		}
	}
	if (way != going)
		way = going > 0 ? std::min(1.f, way + turning) : std::max(-1.f, way - turning);
	at += way * step;
	swell = std::min(1.f, swell + swellBy);

	const int length = part.high - part.low;
	const double left = going > 0 ? part.high - 1 - at : at - part.low; // frames until the end of its part
	const float lasts = (float) (length / step); // samples
	float want = 1.f;
	if (!set.loop && (set.direction != PINGPONG || going < 0)) {
		const float edge = clamp(lasts / 4.f, kBegin * rate, kEdge * rate);
		want = clamp((float) (left / (step * edge)), 0.f, 1.f);
		if (want < fade - 2.f / edge || left <= 0.) { // the end was put here just now, or it is over
			cutOff();
			return;
		}
		fade = std::min(fade, want);
	}
	else if (set.loop && set.direction != PINGPONG && way == going) {
		const double past = going > 0 ? at - part.high : part.low - at;
		const float join = clamp(lasts / 4.f, 1.f, kJoin * rate);
		if (past > step)
			jump(going > 0 ? part.low : part.high - 1);
		else if (part.fits) {
			if (past >= 0.)
				at = part.low + std::fmod(at - part.low + length, (double) length);
		}
		else if (left < step * join && fade >= 1.f && left >= 0.)
			wrap(join);
	}
	if (fade < want)
		fade = std::min(want, fade + rise);
	else if (fade >= 1.f)
		rise = 1.f / (kEdge * rate);
}

void Voice::next(const Settings& set, const Knobs& k, float& outLeft, float& outRight) {
	float l = restLeft, r = restRight;
	restLeft *= restBy;
	restRight *= restBy;
	if (sample) {
		const float bend = shape.next(k.shape);
		if (bend != curveOf)
			curve.set(curveOf = bend);
		Envelope::Times t = k.envelope;
		t.sustain = sustain.next(clamp(t.sustain, 0.f, 1.f));
		envelope.next(t, curve, sampleTime);
		if (envelope.at() == Envelope::IDLE)
			cutOff();
	}
	// The tails come before the note, because the note may leave another one behind: that one begins with the next sample.
	for (Tail& t : tails) {
		if (!t.sample)
			continue;
		const float g = ease(t.fade) * t.gain * (t.follows ? envelope.level() : 1.f);
		const int n = t.sample->frames();
		t.left = read(t.sample->channel(0), n, t.at) * g;
		t.right = t.sample->stereo() ? read(t.sample->channel(1), n, t.at) * g : t.left;
		l += t.left;
		r += t.right;
		t.at += t.step;
		t.fade -= t.by;
		if (t.fade <= 0.f)
			t.sample = nullptr;
	}
	if (sample) {
		glide(k);
		findPart(k);
		const int round = set.loop && set.direction != PINGPONG && part.fits && at >= part.low ? part.high : 0, n = sample->frames();
		const float g = envelope.level() * heard(), one = read(sample->channel(0), n, at, part.low, round) * g;
		l += one;
		r += sample->stereo() ? read(sample->channel(1), n, at, part.low, round) * g : one;
		move(set);
	}

	if (!settled) {
		level.snap(k.level);
		pan.snap(k.pan);
		settled = true;
	}
	const float v = level.next(k.level), p = pan.next(k.pan);
	outLeft += l * v * std::min(1.f, 1.f - p);
	outRight += r * v * std::min(1.f, 1.f + p);

	// a voltage that opens something else shouldn't make that click either: a millisecond up, three down
	const float to = sample ? envelope.level() : 0.f;
	shownLevel = to > shownLevel ? std::min(to, shownLevel + sampleTime / .001f) : std::max(to, shownLevel - sampleTime / .003f);
}

// ---- All of them.

void Player::setRate(float r) {
	for (Voice& v : voices)
		v.setRate(r);
	mono.rate(1.f / r);
	patience = std::max(1, (int) std::lround(r * .0001f));
}

// Another sample. The one before is kept until nothing of it is heard any more.
void Player::change() {
	if (before) {
		for (const Voice& v : voices)
			if (v.uses(before))
				return;
		before = nullptr;
		samples.open(1 - hand);
	}
	if (samples.look() == now)
		return;
	for (Voice& v : voices)
		v.cutOff();
	before = now;
	hand = 1 - hand;
	now = samples.take(hand);
	countSlices();
}

void Player::countSlices() {
	int n = 0;
	if (now && set.slicing) {
		n = set.slices;
		if (!n) {
			const Cuts* c = cuts.take(0);
			if (c && c->of.get() == now)
				n = (int) c->at.size() - 1;
			cuts.open(0);
		}
		if (n < 2 || n > now->frames())
			n = 0;
	}
	count = n;
	slicesNow.store(n, std::memory_order_relaxed);
}

void Player::begin(const Settings& s) {
	set = s;
	if (before || samples.look() != now)
		change();
	if (ticks++ % 16 == 0)
		countSlices();
	if (ticks % 256 == 0)
		tell();
}

void Player::strike(int i, float velocity, const Knobs& k) {
	if (!now)
		return;
	countSlices();
	if (set.legato && !count && voices[i].playing())
		return voices[i].tie();
	int from = 0, to = now->frames(), slice = -1;
	bool pitched = true;
	if (count) {
		int n = count;
		const int clicked = i == PREVIEW ? previewSlice.load(std::memory_order_relaxed) : -1;
		if (clicked >= 0)
			slice = clicked;
		else if (k.slice >= 0.f) // the jack chooses, and V/OCT is the pitch
			slice = (int) (k.slice * n);
		else
			slice = (int) std::lround(k.note) - firstNote;
		pitched = clicked < 0 && k.slice >= 0.f;
		if (set.slices) {
			slice = std::max(0, std::min(n - 1, slice));
			from = (int) ((int64_t) to * slice / n);
			to = (int) ((int64_t) to * (slice + 1) / n);
		}
		else {
			const Cuts* c = cuts.take(0);
			if (c && c->of.get() == now && c->at.size() > 1) {
				n = (int) c->at.size() - 1;
				slice = std::max(0, std::min(n - 1, slice));
				from = c->at[slice];
				to = c->at[slice + 1];
			}
			cuts.open(0);
		}
	}
	voices[i].strike(*now, from, to, slice, pitched, set, k, velocity);
	latest.store(i, std::memory_order_relaxed);
}

void Player::play(int i, bool gate, float velocity, const Knobs& k) {
	Gate& g = gates[i];
	Voice& v = voices[i];
	// A gate often comes a sample or two before the voltage that belongs to it, one for every module on its way: so a tenth of a
	// millisecond goes by before the note looks at what it is to play.
	if (gate && !g.was)
		g.wait = patience;
	g.was = gate;
	if (g.wait && !--g.wait)
		strike(i, velocity, k);
	else if (!gate && !g.wait && v.playing() && !(set.oneShot && !set.loop))
		v.letGo(k);
	heard[i].left = heard[i].right = 0.f;
	if (v.sounding())
		v.next(set, k, heard[i].left, heard[i].right);
}

Player::Out Player::out() {
	Out o = {0.f, 0.f};
	for (const Out& h : heard) {
		o.left += h.left;
		o.right += h.right;
	}
	o.left += mono.next(set.mono ? 1.f : 0.f) * .5f * (o.right - o.left);
	return o;
}

int Player::channels() const {
	for (int i = kVoices; i > 0; i--)
		if (voices[i - 1].sounding())
			return i;
	return 0;
}

void Player::tell() {
	for (int i = 0; i < kAllVoices; i++) {
		const Voice& v = voices[i];
		Shown& s = shown[i];
		s.place.store(v.place(), std::memory_order_relaxed);
		s.level.store(v.envelopeOut(), std::memory_order_relaxed);
		s.slice.store(v.slice(), std::memory_order_relaxed);
		s.stage.store(v.env().at(), std::memory_order_relaxed);
		s.done.store(v.env().done(), std::memory_order_relaxed);
	}
}

} // namespace antioch
