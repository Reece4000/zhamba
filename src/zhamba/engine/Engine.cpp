#include "Engine.hpp"
#include <algorithm>
#include <cmath>

namespace zhamba {

static const Song kEmptySong;
static const int kForever = 1 << 30;
static const double kIdle = 1e9; // a modulator that was never triggered
static const double kSoon = 1e-6; // of a sample: a tick that is due but for rounding is due
static const double kTwoPi = 6.283185307179586;

template <typename T>
static T clamp(T v, T lo, T hi) { return v < lo ? lo : v > hi ? hi : v; }
static int roundInt(double v) { return (int) std::floor(v + .5); }
static Engine::Listen listen(int value, int written = 0) {
	Engine::Listen l;
	l.source = value >> 4 & 15;
	l.inverted = value & 1;
	l.written = (uint8_t) written;
	return l;
}

Engine::Engine() : song(&kEmptySong) {
	for (Voice& v : voices) {
		v = Voice();
		v.tableFresh = true;
		v.base = v.from = v.root = kMiddleC;
		v.vel = 100;
		v.velMul = 1.f;
		v.owner = v.table = -1;
		v.struck = INT64_MIN / 2;
		for (ModState& s : v.mod) {
			s.t = kIdle;
			s.rel = -1.;
		}
	}
	for (int64_t& t : struckAt)
		t = INT64_MIN / 2;
	for (Row& r : pending)
		r = Row();
	resetTracks();
	for (Track& t : tracks)
		t.on = false;
	loadDefaults();
}

void Engine::setSampleRate(float rate) {
	if (rate > 0.f)
		sampleRate = rate;
}

// What the song says about an instrument's CCs and about the tempo is taken over when it changes, also while playing.
void Engine::setSong(const Song* s, const uint8_t* voices) {
	song = s;
	uint8_t counted[kInstruments];
	if (!voices)
		s->countVoices(counted);
	countVoices(voices ? voices : counted);
	for (int i = 0; i < kInstruments; i++)
		for (int c = 0; c < kCcs; c++) {
			const uint8_t* now = b() + Song::cc(i, c, CC_RANGE);
			if (now[0] != seenCc[i][c][0] || now[1] != seenCc[i][c][1]) {
				seenCc[i][c][0] = now[0];
				seenCc[i][c][1] = now[1];
				setCc(i, c, song->ccVolts(i, c, now[1]));
			}
		}
	if (song->tempo() != seenTempo)
		bpm = seenTempo = song->tempo();
}

void Engine::loadDefaults() {
	for (int i = 0; i < kInstruments; i++)
		for (int c = 0; c < kCcs; c++) {
			const uint8_t* now = b() + Song::cc(i, c, CC_RANGE);
			seenCc[i][c][0] = now[0];
			seenCc[i][c][1] = now[1];
			setCc(i, c, song->ccVolts(i, c, now[1]));
		}
	bpm = seenTempo = song->tempo();
}

int Engine::takeRead() {
	const int r = reads;
	reads = 0;
	return r;
}

double Engine::random() {
	uint32_t& s = *dice;
	s ^= s << 13;
	s ^= s >> 17;
	s ^= s << 5;
	return s / 4294967296.;
}

// ---- The sources.

const Engine::Heard& Engine::read(int source) {
	reads |= 1 << source;
	return sources[source];
}

bool Engine::isHigh(const Listen& l) { return l.source >= 0 && read(l.source).on != l.inverted; }

float Engine::amount(const Listen& l) {
	const float a = read(l.source).level;
	return l.inverted ? 1.f - a : a;
}

// A track sounds while the gate of the note it played last is up. Then it is silent, as it is when it is muted or when another
// track has taken its instrument, and what stays is the note.
void Engine::hearTrack(int n) {
	Heard& h = heard[n];
	const int inst = tracks[n].inst;
	const Voice* v = inst < kInstruments ? voiceOf(inst, n) : nullptr;
	h.on = v && v->gate;
	h.level = h.on ? clamp(v->vel / 127.f * v->velMul, 0.f, 1.f) : 0.f;
	h.strikes = strikes[n];
	h.transposed = true;
	if (v) {
		h.note = v->base + v->tableTsp + v->tableCmdTsp + arpeggio(*v);
		h.pitch = kMiddleC + v->out[CH_PITCH] * 12.f;
	}
}

void Engine::hearInput(int k) {
	Heard& h = inputs[k];
	h.isInput = true;
	h.on = in.in[k] >= 1.f;
	h.note = h.pitch = kMiddleC + in.in[k] * 12.f;
	h.level = clamp(b()[Song::proj(PROJ_RANGE + k)] ? (in.in[k] + 5.f) / 10.f : in.in[k] / 10.f, 0.f, 1.f);
}

static bool struck(const Engine::Heard& now, const Engine::Heard& was) { return now.on && (!was.on || now.strikes != was.strikes); }

// What X and Y come to, from what they were at the end of the last tick and what they are now. It changes nothing, so that it
// doesn't matter how often anybody asks.
void Engine::results(const Heard& x, const Heard& y, Heard* to) const {
	for (int i = 0; i < kResults; i++)
		to[i] = logic.result[i];
	Heard &lower = to[RESULT_MIN], &higher = to[RESULT_MAX], &apart = to[RESULT_DIFF], &held = to[RESULT_HELD];
	const bool both = x.counts() && y.counts();
	if (x.counts() || y.counts()) { // a silent track is neither the lower nor the higher one
		lower = both ? (x.note <= y.note ? x : y) : x.counts() ? x : y;
		higher = both ? (x.note >= y.note ? x : y) : x.counts() ? x : y;
		if (both) {
			lower.pitch = std::min(x.pitch, y.pitch);
			higher.pitch = std::max(x.pitch, y.pitch);
			lower.level = std::min(x.level, y.level);
			higher.level = std::max(x.level, y.level);
		}
	}
	else
		lower.level = higher.level = 0.f;
	apart.note = kMiddleC + (x.note - y.note);
	apart.pitch = kMiddleC + (x.pitch - y.pitch);
	apart.level = std::fabs(x.level - y.level);
	if (struck(y, logic.was[1])) {
		held = x;
		held.pitch = x.note;
	}
	lower.on = x.on && y.on;
	higher.on = x.on || y.on;
	apart.on = x.on != y.on;
	// a comparison with a track in it lasts as long as a track sounds
	held.on = x.note > y.note + .01f && ((x.isInput && y.isInput) || (!x.isInput && x.on) || (!y.isInput && y.on));
	for (int i = 0; i < kResults; i++)
		to[i].isInput = false;
	apart.transposed = false;
}

void Engine::hearAll() {
	for (int n = 0; n < kTracks; n++)
		hearTrack(n);
	for (int k = 0; k < 4; k++)
		hearInput(k);
}

// Takes a picture of all the sources. Whoever reads them afterwards reads the same, whatever happens meanwhile.
void Engine::look() {
	hearAll();
	for (int k = 0; k < kSources; k++)
		if (isTrack(k) || isInput(k))
			sources[k] = heardNow(k);
	Heard r[kResults];
	results(sources[in.x], sources[in.y], r);
	for (int i = 0; i < kResults; i++)
		sources[sourceOf(i)] = r[i];
}

// X or Y is another source than a moment ago. That strikes nothing, unless a note began there within the last millisecond:
// a CV that comes with a note arrives a sample or two after it.
void Engine::chooseSources() {
	const int chosen[2] = {in.x, in.y};
	for (int i = 0; i < 2; i++) {
		const int k = chosen[i];
		if (logic.from[i] == k)
			continue;
		if (logic.from[i] >= 0) {
			if (isTrack(k))
				hearTrack(k);
			else
				hearInput(k - SOURCE_A);
			logic.was[i] = heardNow(k);
			if (samples - struckAt[k] <= gapLength())
				logic.was[i].on = false;
		}
		logic.from[i] = k;
	}
}

// The logic centre moves on: after every tick, and for every sample between them.
void Engine::compare() {
	const int from[2] = {in.x, in.y};
	Heard now[2];
	for (int i = 0; i < 2; i++) {
		if (isTrack(from[i]))
			hearTrack(from[i]);
		else
			hearInput(from[i] - SOURCE_A);
		now[i] = heardNow(from[i]);
	}
	const bool x = struck(now[0], logic.was[0]), y = struck(now[1], logic.was[1]);
	Heard r[kResults];
	results(now[0], now[1], r);
	for (int i = 0; i < kResults; i++) {
		const bool was = logic.result[i].on;
		if (r[i].on && (!was || (i == RESULT_HELD ? y : x || y))) {
			logic.strikes[i]++;
			if (logic.gate[i] > 0.f)
				logic.gap[i] = gapLength();
		}
		r[i].strikes = logic.strikes[i];
		logic.result[i] = r[i];
	}
	if (y && logic.heldGate > 0.f)
		logic.heldGap = gapLength();
	logic.was[0] = now[0];
	logic.was[1] = now[1];
}

void Engine::outputResults() {
	compare();
	for (int i = 0; i < kResults; i++) {
		const Heard& r = logic.result[i];
		// while one of its tracks is silent MIN waits, so that a voice patched to MIN and AND fades out on its own note
		if (i != RESULT_MIN || (logic.was[0].counts() && logic.was[1].counts()))
			logic.volts[i] = clamp((r.pitch - kMiddleC) / 12.f, -10.f, 10.f);
		const float gate = r.on && !logic.gap[i] ? 10.f : 0.f;
		if (gate > logic.gate[i])
			logic.rises[i]++;
		logic.gate[i] = gate;
		if (logic.gap[i])
			logic.gap[i]--;
	}
	logic.heldGate = logic.was[1].on && !logic.heldGap ? 10.f : 0.f;
	if (logic.heldGap)
		logic.heldGap--;
}

// How much of a command is left when an input gives it an amount: none of it at 0, what is written at 1.
// Below 0 the command doesn't happen at all.
int Engine::scaled(int cmd, int w, float a) const {
	const int x = w >> 4, y = w & 15;
	auto of = [a](int n) { return roundInt((double) n * a); };
	if (commandReadsSource(cmd))
		return w;
	switch (cmd) {
		case CMD_ARP:
		case CMD_OFS:
		case CMD_RND: return of(x) << 4 | of(y);
		case CMD_RET: return y ? x << 4 | of(y) : of(x) << 4; // the ticks, whichever digit they are in
		case CMD_CHD:
		case CMD_VIB: return x << 4 | of(y);
		case CMD_HOP:
			if (w == 255)
				return a >= .5f ? w : -1;
			return x ? (of(x) ? of(x) << 4 | y : -1) : of(y);
		case CMD_TSP: return of(s8((uint8_t) w)) & 255;
		case CMD_TMP: {
			const int own = clamp<int>(song->tempo(), kMinTempo, 255);
			return own + of(w - own);
		}
		case CMD_KIL: return w ? std::max(1, of(w)) : 0;
		default: return of(w);
	}
}

// ---- Transport.

int Engine::ticksPerPulse() const {
	static const int n[kClockRates] = {6, 3, 2, 1};
	return n[b()[Song::proj(PROJ_CLOCK)] % kClockRates];
}

// What cues wait for in live mode, in ticks, or 0: the end of a chain.
unsigned Engine::quantum() const { return live ? b()[Song::proj(PROJ_QUANTIZE)] * 6u : 0u; }

double Engine::tickLength() const {
	if (in.clockPatched && clockPeriod > 0.)
		return clockPeriod / ticksPerPulse();
	return sampleRate * 60. / (bpm * 24.);
}

void Engine::clearTrack(Track& t) {
	t = Track();
	t.chain = t.phrase = kNone;
	t.fresh = true;
	t.inst = kNone; // a track plays whatever its steps name
	t.note = kMiddleC;
	t.vel = 100;
	t.skip = -1;
}

// At a row of the song. A track that has no chain there is off.
void Engine::beginChain(Track& t, int row) {
	const int c = b()[Song::row(row, (int) (&t - tracks))];
	t.song = row;
	t.on = c != kNone;
	if (t.on)
		enterChain(t, c);
}

// All of them where the song was started, or each at a row of its own.
void Engine::resetTracks(const int* rows) {
	for (int i = 0; i < kTracks; i++) {
		Track& t = tracks[i];
		clearTrack(t);
		cues[i] = Cue();
		if (rows) {
			if (rows[i] >= 0)
				beginChain(t, rows[i]);
			continue;
		}
		if (start.mode != PLAY_SONG && i != start.track)
			continue;
		t.on = true;
		t.song = start.songRow;
		if (start.mode == PLAY_SONG) {
			beginChain(t, start.songRow);
			if (t.on && i == start.track && t.chain < kChains && b()[Song::chain(t.chain, start.at)] != kNone)
				enterChain(t, t.chain, start.at);
			else // where it would be by then, which is in a later chain if its own is shorter
				for (int k = 0; t.on && k < start.at; k++)
					nextInSong(t);
		}
		else if (start.mode == PLAY_CHAIN)
			enterChain(t, start.chain, start.at);
		else
			t.phrase = start.at;
	}
	songTicks = 0;
	leader = -1;
	left = false;
	// the song begins as if nothing had sounded, so that it is the same every time
	for (Voice& v : voices) {
		v.follows = false;
		v.vibPhase = 0.;
	}
	for (Heard& h : heard)
		h = Heard();
	for (Heard& r : logic.result) {
		const bool on = r.on;
		r = Heard();
		r.on = on;
	}
}

void Engine::play(PlayMode m, int track, int songRow, int chain, int at) {
	stop();
	start.mode = mode = m;
	start.track = clamp<int>(track, 0, kTracks - 1);
	start.songRow = clamp<int>(songRow, 0, kSongRows - 1);
	start.chain = clamp<int>(chain, 0, kChains - 1);
	start.at = clamp<int>(at, 0, (m == PLAY_PHRASE ? kPhrases : kSteps) - 1);
	loadDefaults();
	resetTracks();
	run();
}

void Engine::stop() {
	playing = false;
	for (Cue& q : cues)
		q = Cue();
	silence();
}

void Engine::cue(int bits, int row, bool atOnce) {
	row = clamp(row, (int) CUE_STOP, kSongRows - 1);
	if (!playing) {
		int rows[kTracks];
		bool any = false;
		for (int n = 0; n < kTracks; n++) {
			rows[n] = row >= 0 && (bits >> n & 1) && b()[Song::row(row, n)] != kNone ? row : -1;
			any = any || rows[n] >= 0;
		}
		if (!any)
			return;
		stop();
		toSong(row);
		loadDefaults();
		resetTracks(rows);
		return run();
	}
	const bool several = bits & (bits - 1);
	for (int n = 0; n < kTracks; n++) {
		if (!(bits >> n & 1))
			continue;
		const Cue was = cues[n];
		cues[n] = Cue();
		if (!tracks[n].on && (row < 0 || b()[Song::row(row, n)] == kNone))
			continue;
		cues[n].row = row;
		cues[n].together = several;
		cues[n].soon = was.row == row && was.together == several;
		if (atOnce)
			take(n);
	}
}

// From here on the song plays. With a row, that is where it begins from now on.
void Engine::toSong(int row) {
	if (start.mode != PLAY_SONG || row >= 0)
		start.at = 0;
	mode = start.mode = PLAY_SONG;
	if (row >= 0)
		start.songRow = row;
}

// A track goes where it was sent.
void Engine::take(int n) {
	Track& t = tracks[n];
	const Cue q = cues[n];
	cues[n] = Cue();
	toSong(q.together ? q.row : -1);
	if (!t.on)
		clearTrack(t);
	t.delay = t.wait = t.row = 0;
	t.reverse = t.hold = Listen();
	t.fresh = true;
	t.on = false;
	if (q.row >= 0)
		beginChain(t, q.row);
	if (t.on)
		return;
	left = true;
	for (Voice& v : voices) // all that it has left sounding
		if (v.owner == n)
			gateOff(v);
}

// Before the steps of a tick: who goes now. What a track does that has to wait for another one's chain depends on where that one's
// next step is, so that is found first. Returns that track, or -1.
int Engine::takeCues(Walk* walks) {
	bool any = false;
	for (const Cue& q : cues)
		any = any || q.isOn();
	if (!any) {
		leader = -1;
		return -1;
	}
	const unsigned grid = quantum();
	if (grid && songTicks % grid == 0)
		for (int n = 0; n < kTracks; n++)
			if (cues[n].isOn())
				take(n);
	auto waits = [&](int n) { return cues[n].isOn() && (cues[n].together || !tracks[n].on) && (cues[n].soon || !grid); };
	any = false;
	for (int n = 0; n < kTracks; n++)
		any = any || waits(n);
	if (!any)
		return -1;
	if (leader < 0 || !tracks[leader].on) { // the longest chain of those that play
		leader = -1;
		int longest = 0;
		for (int n = 0; n < kTracks; n++) {
			int length = 1;
			while (length < kSteps && tracks[n].chain < kChains && b()[Song::chain(tracks[n].chain, length)] != kNone)
				length++;
			if (tracks[n].on && length > longest) {
				longest = length;
				leader = n;
			}
		}
	}
	int found = -1;
	leaderEnds = leader < 0 ? ENDS_CHAIN : 0;
	if (leader >= 0 && tracks[leader].wait <= 0) {
		found = leader;
		if (tracks[found].delay && !--tracks[found].delay)
			runRow(found, pending[found]);
		ahead = found;
		hasStep = false;
		trackStep(found, walks[found], true);
		ahead = -1;
	}
	if (leaderEnds)
		for (int n = 0; n < kTracks; n++)
			if (waits(n) && (leaderEnds == ENDS_CHAIN || cues[n].soon))
				take(n);
	return found;
}

void Engine::silence() {
	for (Voice& v : voices) {
		gateOff(v);
		v.arpX = v.arpY = 0;
		v.table = -1;
	}
}

void Engine::run() {
	if (playing)
		return;
	bool any = false;
	for (const Track& t : tracks)
		any = any || t.on;
	if (!any) { // never started, or it has come to its end
		loadDefaults();
		resetTracks();
	}
	mode = start.mode;
	playing = true;
	phase = 0.;
	measureClock = false;
	// a clock that came just before the start is the start's own
	pulseNow = sinceClock <= sampleRate * .001;
}

void Engine::rewind() {
	silence();
	loadDefaults();
	// what is cued begins now, and in live mode every track stays at its own chain
	const bool inSong = mode == PLAY_SONG;
	int rows[kTracks];
	bool own = false;
	for (int n = 0; n < kTracks; n++) {
		const Cue& q = cues[n];
		rows[n] = q.isOn() ? q.row : inSong && tracks[n].on ? (live ? tracks[n].song : start.songRow) : -1;
		own = own || q.isOn() || (live && rows[n] >= 0);
		if (q.isOn())
			toSong(q.together ? q.row : -1);
	}
	if (own) // each at the top of its chain
		start.at = 0;
	resetTracks(own ? rows : nullptr);
	left = own; // if nothing is left to play
	phase = 0.;
	measureClock = false;
	pulseNow = playing;
	ignoreClock = (int) std::ceil(sampleRate * .001) + 2; // this sample, and up to a millisecond after it
}

void Engine::transport() {
	if (runIn.rise(in.run)) {
		if (playing && b()[Song::proj(PROJ_RUN)] == RUN_TRIGGER)
			stop();
		else
			run();
		runHeld = true;
	}
	else if (runHeld && !runIn.high) {
		runHeld = false;
		if (b()[Song::proj(PROJ_RUN)] == RUN_GATE)
			stop();
	}
	if (resetIn.rise(in.reset))
		rewind();

	const bool edge = clockIn.rise(in.clock) && in.clockPatched;
	bool pulse = false;
	sinceClock += 1.;
	if (ignoreClock > 0)
		ignoreClock--;
	if (edge) {
		if (!ignoreClock) {
			pulse = true;
			// two seconds without a clock is a pause, not a tempo
			if (measureClock && sinceClock < sampleRate * 2.)
				clockPeriod = sinceClock;
			measureClock = true;
		}
		else
			measureClock = true;
		sinceClock = 0.;
	}
	if (pulseNow) {
		pulse = true;
		pulseNow = false;
	}

	const double length = tickLength();
	if (playing && in.clockPatched) {
		// Every pulse falls on a whole number of pulses since the start. Between two of them the ticks are spread over the time
		// the last one took: if the next comes early, the ticks still owed are played at once, and if it is late, the song waits.
		const unsigned each = (unsigned) ticksPerPulse();
		if (pulse) {
			while (songTicks % each)
				tick();
			tick();
			phase = tickLength();
		}
		else if (phase <= kSoon && songTicks % each) {
			tick();
			phase += length;
		}
	}
	else if (phase <= kSoon) {
		tick();
		phase += tickLength();
	}
	phase -= 1.;
}

// ---- The song.

void Engine::enterChain(Track& t, int chain, int row) {
	t.chain = chain;
	t.chainRow = row && b()[Song::chain(chain, row)] != kNone ? row : 0; // an empty row has nothing to begin with
	setPhrase(t);
}

void Engine::setPhrase(Track& t) {
	t.phrase = kNone;
	t.chainTsp = 0;
	if (t.chain < kChains) {
		const uint8_t* c = b() + Song::chain(t.chain, t.chainRow);
		t.phrase = c[0];
		t.chainTsp = s8(c[1]);
	}
	std::memset(t.back, 0, sizeof t.back);
}

// On to the next phrase: of the chain, then of the song, and from the end of the song's block back to its start.
void Engine::nextPhrase(Track& t, int row) {
	const int n = (int) (&t - tracks);
	t.row = row;
	t.reverse = Listen();
	const bool last = mode == PLAY_PHRASE || t.chainRow + 1 >= kSteps || t.chain >= kChains || b()[Song::chain(t.chain, t.chainRow + 1)] == kNone;
	if (n == leader)
		leaderEnds = std::max<int>(leaderEnds, last ? ENDS_CHAIN : ENDS_PHRASE);
	const Cue& q = cues[n];
	if (q.isOn() && (!q.together || n == leader) && (q.soon || (last && !quantum()))) {
		const int delay = t.delay; // a step that is still to come
		take(n);
		t.fresh = false;
		t.delay = t.on ? delay : 0;
		return;
	}
	if (mode == PLAY_PHRASE) {
		std::memset(t.back, 0, sizeof t.back);
		return;
	}
	nextInSong(t);
}

// A phrase further in the chain, or in the song: after the end of its block comes the block's first row.
void Engine::nextInSong(Track& t) {
	const int n = (int) (&t - tracks);
	t.chainRow++;
	if (t.chainRow >= kSteps || t.chain >= kChains || b()[Song::chain(t.chain, t.chainRow)] == kNone) {
		t.chainRow = 0;
		if (mode == PLAY_SONG) {
			int r = t.song + 1;
			if (r >= kSongRows || b()[Song::row(r, n)] == kNone) {
				r = t.song;
				while (r > 0 && b()[Song::row(r - 1, n)] != kNone)
					r--;
			}
			t.song = r;
			if (b()[Song::row(r, n)] != kNone)
				t.chain = b()[Song::row(r, n)];
		}
	}
	setPhrase(t);
}

void Engine::advance(Track& t) {
	if (isHigh(t.reverse))
		t.row = (t.row + kSteps - 1) % kSteps;
	else if (++t.row >= kSteps)
		nextPhrase(t, 0);
}

// Reads the three commands at an offset and works out what they do to each other. A track's REPs are carried on; a table has none.
// By hand, a step is played while the song stands: then it can't hear other tracks, and chance and conditions don't keep it silent.
Engine::Row Engine::resolve(int off, Track* t, bool byHand) {
	Row r = Row();
	r.srcVel = -1.f;
	r.note = r.vel = r.inst = kNone;
	int source[kColumns];
	for (int j = 0; j < kColumns; j++) {
		int cmd = b()[off + j * 2], value = b()[off + j * 2 + 1];
		source[j] = value >> 4;
		if (t) {
			auto& rep = t->rep[j];
			auto& last = t->last[j];
			if (cmd == CMD_REP) {
				rep.on = value && last.cmd;
				rep.cmd = last.cmd;
				rep.value = last.value;
				rep.source = last.source;
				rep.add = (uint8_t) value;
				cmd = CMD_NONE;
			}
			else if (cmd) {
				rep.on = false;
				last.cmd = (uint8_t) cmd;
				last.value = (uint8_t) value;
				last.source = (uint8_t) source[j];
			}
			if (!cmd && rep.on) {
				rep.value = (uint8_t) (rep.value + rep.add);
				cmd = rep.cmd;
				value = std::min<int>(rep.value, commandMax(cmd));
				r.touched |= 1 << j;
				last.cmd = (uint8_t) cmd;
				last.value = (uint8_t) value;
				last.source = rep.source;
				source[j] = rep.source;
			}
		}
		r.cmd[j] = (uint8_t) cmd;
		r.value[j] = (uint8_t) value;
	}
	// first the two that change the command to their left
	for (int j = kColumns; j-- > 0;) { // from the right, so that each has been changed itself by then
		const int x = r.value[j] >> 4, y = r.value[j] & 15;
		if (r.cmd[j] == CMD_RND) {
			if (!j) {
				r.srcRandom = (int) (random() * (x + 1)) * 12;
				r.srcRandom += (int) (random() * (y + 1));
				r.touched |= 8;
			}
			else if (r.cmd[j - 1]) {
				uint8_t& v = r.value[j - 1];
				const int hi = std::min(15, (v >> 4) + (int) (random() * (x + 1)));
				const int lo = std::min(15, (v & 15) + (int) (random() * (y + 1)));
				v = (uint8_t) std::min<int>(hi << 4 | lo, commandMax(r.cmd[j - 1]));
				r.touched |= 1 << (j - 1);
			}
		}
		else if (r.cmd[j] == CMD_INP) {
			const int from = amongItsKind(source[j], r.value[j]);
			if (byHand && !isInput(from >> 4))
				continue;
			const Listen l = listen(from, j ? r.value[j - 1] : 0);
			const float a = amount(l);
			if (!j) {
				r.srcVel = a;
				r.touched |= 16;
			}
			else if (r.cmd[j - 1]) {
				const int v = scaled(r.cmd[j - 1], r.value[j - 1], a);
				if (v < 0)
					r.cmd[j - 1] = CMD_NONE;
				r.value[j - 1] = (uint8_t) std::max(0, v);
				r.live[j - 1] = l;
				r.touched |= 1 << (j - 1);
			}
		}
	}
	for (int j = 0; j < kColumns; j++)
		if (commandReadsSource(r.cmd[j]))
			r.value[j] = amongItsKind(source[j], r.value[j]);
	// then the two that decide whether what stands to their left happens
	for (int j = 0; j < kColumns && !byHand; j++) {
		if (r.cmd[j] == CMD_CHA) {
			if (r.value[j] != 255 && random() * 255. >= r.value[j])
				r.cut = j + 1;
		}
		else if (r.cmd[j] == CMD_IFH && !isHigh(listen(r.value[j])))
			r.cut = j + 1;
	}
	for (int j = 0; j < r.cut - 1; j++)
		r.cmd[j] = CMD_NONE;
	return r;
}

// Whether the row that a track has come to reads another track or a result.
bool Engine::readsSong(const Track& t) const {
	const uint8_t* c = b() + Song::step(t.phrase, t.row) + 3;
	for (int j = 0; j < kColumns; j++) {
		int cmd = c[j * 2], source = c[j * 2 + 1] >> 4;
		if (cmd == CMD_REP) {
			cmd = t.last[j].cmd;
			source = t.last[j].source;
		}
		else if (!cmd && t.rep[j].on) {
			cmd = t.rep[j].cmd;
			source = t.rep[j].source;
		}
		if (commandReadsSource(cmd) && !isInput(source))
			return true;
	}
	return false;
}

// Brings a track to its next step and plays it. A step that has to read a track or a result waits until the others have played:
// then this returns false, and goes on from there when it is called again after them.
bool Engine::trackStep(int n, Walk& w, bool afterOthers) {
	Track& t = tracks[n];
	if (w.at == Walk::LEAVE) {
		if (t.fresh) {
			t.fresh = false;
			w.at = Walk::ARRIVE;
		}
		else {
			if (!afterOthers && readsSong(t.hold))
				return false;
			w.at = isHigh(t.hold) ? Walk::ARRIVE : Walk::MOVE;
		}
	}
	// HOP, JMP and a groove's 00 move on without taking time, but not for ever.
	for (;;) {
		if (w.at == Walk::MOVE) {
			if (!afterOthers && readsSong(t.reverse))
				return false;
			advance(t);
			if (!t.on)
				return true;
			w.at = Walk::ARRIVE;
		}
		t.hold = Listen();
		if (t.phrase >= kPhrases) {
			const int ticks = b()[Song::groove(t.groove, t.row % song->grooveLength(t.groove))];
			t.wait = t.ticks = ticks && ticks != kNone ? ticks : 6;
			return true;
		}
		if (!afterOthers && readsSong(t))
			return false;
		const int off = Song::step(t.phrase, t.row);
		Row r = resolve(off + 3, &t);
		bool moved = false;
		for (int j = 0; j < kColumns && !moved; j++) {
			const int x = r.value[j] >> 4, y = r.value[j] & 15;
			switch (r.cmd[j]) {
				case CMD_HOP:
					if (r.value[j] == 255) {
						t.on = false;
						t.delay = 0;
						for (Voice& v : voices) // all that it has left sounding
							if (v.owner == n)
								gateOff(v);
						return true;
					}
					if (w.moves >= 32)
						break;
					w.moves++;
					if (!x) {
						nextPhrase(t, y);
						moved = true;
					}
					else if (t.back[t.row][j] < x) {
						t.back[t.row][j]++;
						t.row = y;
						moved = true;
					}
					else
						t.back[t.row][j] = 0;
					break;
				case CMD_JMP:
					if (!w.jumped) {
						w.jumped = true;
						const int to = std::min((y ? y : kSteps) - 1, (int) (read(x).level * (y ? y : kSteps)));
						moved = to != t.row;
						t.row = to;
					}
					break;
				case CMD_GRV: t.groove = r.value[j] % kGrooves; break;
				case CMD_HLD: t.hold = listen(r.value[j]); break;
				case CMD_REV: t.reverse = listen(r.value[j]); break;
			}
		}
		if (!t.on)
			return true;
		if (moved)
			continue;
		const int ticks = b()[Song::groove(t.groove, t.row % song->grooveLength(t.groove))];
		if (!ticks && w.moves < 32) {
			w.moves++;
			w.at = Walk::MOVE;
			continue;
		}
		t.wait = t.ticks = ticks && ticks != kNone ? ticks : 6;

		r.row = t.row;
		r.phrase = t.phrase;
		if (!r.cut) {
			r.note = b()[off];
			r.vel = b()[off + 1];
			r.inst = b()[off + 2];
		}
		int delay = 0;
		for (int j = 0; j < kColumns; j++)
			if (r.cmd[j] == CMD_DEL)
				delay = r.value[j];
		if (delay || r.note != kNone || r.inst != kNone) // a step that is still to come goes on through empty ones
			t.delay = delay;
		if (delay)
			pending[n] = r;
		else if (n == ahead) { // it is heard in its turn
			step = r;
			hasStep = true;
		}
		else
			runRow(n, r);
		return true;
	}
}

int Engine::transposed(const Track& t, int note) const {
	return clamp<int>(song->quantize((float) (note + t.tsp + t.chainTsp + s8(b()[Song::proj(PROJ_TRANSPOSE)]))), 0, kNotes - 1);
}

Engine::Struck Engine::strike(Track& t, Row& r, bool byHand) {
	Struck s = {r.note, r.vel, r.inst, 0, r.inst != kNone};
	for (int j = 0; j < kColumns; j++) {
		const int value = r.value[j], y = value & 15;
		switch (r.cmd[j]) {
			case CMD_TSP: t.tsp = s8((uint8_t) value); break;
			case CMD_TMP:
				if (!byHand)
					bpm = clamp<int>(value, kMinTempo, 255);
				break;
			case CMD_SLD: s.slide = value; break;
			case CMD_INS:
				s.trig = s.trig || s.note != kNone;
				s.inst = std::min(value, kInstruments - 1);
				break;
			case CMD_NTE: {
				if (byHand && !isInput(value >> 4))
					break;
				const Heard& from = read(value >> 4);
				const float want = clamp(y ? (s.note < kNotes ? s.note : t.note) + from.level * y * 12.f : from.note, -200.f, 400.f);
				if (!y && from.transposed) // a note that sounds is in the scale and the key already: the project mustn't move it twice
					s.note = clamp<int>(roundInt(want) - s8(b()[Song::proj(PROJ_TRANSPOSE)]), 0, kNotes - 1);
				else
					s.note = clamp<int>(song->quantize(want), 0, kNotes - 1);
				s.trig = true;
				r.touched |= 8;
				break;
			}
		}
	}
	if (s.inst != kNone)
		t.inst = s.inst;
	if (r.srcVel >= 0.f && (s.trig || s.note < kNotes || s.vel != kNone))
		s.vel = roundInt((s.vel == kNone ? 100 : s.vel) * (double) r.srcVel);
	if (s.note < kNotes && r.srcRandom)
		s.note = clamp<int>(song->quantize((float) (s.note + r.srcRandom)), 0, kNotes - 1);
	return s;
}

void Engine::runRow(int n, Row& r) {
	Track& t = tracks[n];
	StepShown show;
	show.track = (uint8_t) n;
	show.phrase = (uint8_t) r.phrase;
	show.row = (uint8_t) r.row;
	show.cut = (uint8_t) r.cut;
	show.note = show.vel = show.inst = kNone;
	std::memcpy(show.value, r.value, sizeof show.value);
	const Struck struck = strike(t, r, false);
	const int note = struck.note, vel = struck.vel;
	for (int j = 0; j < kColumns; j++)
		if (r.cmd[j] == CMD_INS)
			show.inst = (uint8_t) struck.inst;
	Voice* v = nullptr; // the track's own, or else the one with the newest note, which then belongs to another track
	if (t.inst < kInstruments && !(v = voiceOf(t.inst, n)))
		v = &voices[t.inst * kVoices + cables[t.inst].voice];
	show.touched = (uint8_t) r.touched;

	int above[kVoices];
	const int size = chordOf(r.cmd, r.value, above); // 0 if it says nothing about it
	if (note < kNotes) // also while it is muted: a later step may play it again
		t.note = note;
	if (vel != kNone)
		t.vel = vel;
	const bool skip = t.skip == r.row; // it was played by hand a moment ago
	t.skip = -1;
	if (skip)
		;
	else if (note == kOff) {
		endNote(n);
		if (!(muted >> n & 1))
			for (int j = 0; v && j < kColumns; j++)
				execAll(r, j, *v, n);
	}
	else if (!(muted >> n & 1)) {
		if (note != kNone && r.touched & 8)
			show.note = (uint8_t) note;
		if (r.touched & 16)
			show.vel = (uint8_t) vel;
		if (struck.trig) {
			if (vel == kNone)
				t.vel = 100;
			if (v) {
				t.root = transposed(t, t.note);
				v = &play(t.inst, n, t.root, t.vel, struck.slide, size, above);
			}
		}
		else if (v && v->owner == n) {
			if (note != kNone)
				t.root = transposed(t, t.note);
			for (Voice* o = &voices[t.inst * kVoices], *end = o + kVoices; o < end; o++)
				if (o->owner == n && note != kNone && !size) {
					o->root = chordNote(t.root, o->above);
					pitchTo(*o, (float) o->root, struck.slide);
				}
				else if (o->owner == n && note == kNone && vel != kNone)
					o->vel = vel;
			if (size)
				reshape(n, size, above, struck.slide);
		}
		for (int j = 0; v && j < kColumns; j++)
			execAll(r, j, *v, n);
	}
	if (listener)
		listener->onStep(show);
}

// ---- The instruments.

void Engine::startTable(Voice& v) {
	v.tableRow = v.tableWait = 0;
	v.tableFresh = true;
	v.tableHold = v.tableReverse = Listen();
	std::memset(v.hops, 0, sizeof v.hops);
}

Engine::Voice* Engine::voiceOf(int inst, int owner) {
	Voice* lowest = nullptr;
	for (int k = 0; k < cables[inst].voices; k++) {
		Voice& v = voices[inst * kVoices + k];
		if (v.owner == owner && (!lowest || v.part < lowest->part))
			lowest = &v;
	}
	return lowest;
}

// The voices for a track's next note, or for each of its chord's. A track keeps those it has, so its notes follow each other as in an
// instrument with a single voice. Otherwise it takes one that nobody has, or else the one that has been silent for the longest time,
// or else the oldest note's. There are as many voices as it asks for.
void Engine::findVoices(int inst, int owner, int size, Voice** to) {
	Voice* all = &voices[inst * kVoices];
	const int n = cables[inst].voices;
	bool taken[kVoices] = {};
	for (int i = 0; i < size; i++) {
		to[i] = nullptr;
		for (int k = 0; k < n && !to[i]; k++)
			if (!taken[k] && all[k].owner == owner && all[k].part == i) {
				to[i] = &all[k];
				taken[k] = true;
			}
	}
	auto rank = [](const Voice& v) { return v.sounds() ? 2 : v.owner >= 0 ? 1 : 0; };
	for (int i = 0; i < size; i++) {
		int best = -1;
		for (int k = 0; k < n && !to[i]; k++) {
			const Voice &v = all[k], &than = all[best < 0 ? k : best];
			if (!taken[k] && (best < 0 || rank(v) < rank(than) || (rank(v) == rank(than) && rank(v) && v.struck < than.struck)))
				best = k;
		}
		if (best >= 0) {
			to[i] = &all[best];
			taken[best] = true;
		}
	}
}

// A note of a chord, in the song's scale like those of ARP. A single note is where it is.
int Engine::chordNote(int root, int above) const { return above ? clamp<int>(song->quantize((float) (root + above)), 0, kNotes - 1) : root; }

// Strikes a note, or the chord that stands on it, and returns the voice that the instrument's cable gets: the lowest note's.
Engine::Voice& Engine::play(int inst, int owner, int note, int vel, int slide, int size, const int* above) {
	size = clamp(size, 1, cables[inst].voices);
	const Voice* before = voiceOf(inst, owner);
	const float from = before && before->follows && owner >= 0 ? slid(*before) : -1e9f;
	for (Voice* v = &voices[inst * kVoices], *end = v + kVoices; v < end; v++) // the last chord was larger
		if (v->owner == owner && v->part >= size) {
			gateOff(*v);
			v->part = 0;
			if (owner >= 0)
				v->owner = -1;
		}
	Voice* to[kVoices];
	findVoices(inst, owner, size, to);
	if (size > 1)
		random();
	const uint32_t common = seed;
	for (int i = 0; i < size; i++) {
		Voice& v = *to[i];
		const bool isNew = v.owner != owner || v.part != i;
		v.above = above && size > 1 ? above[i] : above ? above[0] : 0;
		trigger(v, owner, i, chordNote(note, v.above), vel, slide);
		if (isNew && i && slide && from > -1e8f) { // it comes from where the note before was
			v.from = from;
			v.slideLen = slide;
		}
		v.shares = size > 1;
		v.seed = common;
		if (i) { // what runs on from note to note runs as in the first
			v.vibPhase = to[0]->vibPhase;
			for (int k = 0; k < kMods; k++) {
				v.mod[k].phase = to[0]->mod[k].phase;
				v.mod[k].random = to[0]->mod[k].random;
			}
		}
	}
	return *to[0];
}

// The chord that a track holds becomes another one, and nothing is struck again. A note that comes in joins the others where they are.
void Engine::reshape(int n, int size, const int* above, int slide) {
	Track& t = tracks[n];
	const Voice* lead = voiceOf(t.inst, n);
	if (!lead || !lead->sounds())
		return;
	const Voice was = *lead;
	size = std::min(size, cables[t.inst].voices);
	for (Voice* v = &voices[t.inst * kVoices], *end = v + kVoices; v < end; v++)
		if (v->owner == n && v->part >= size) {
			gateOff(*v);
			v->part = 0;
			v->owner = -1;
		}
	Voice* to[kVoices];
	findVoices(t.inst, n, size, to);
	for (int i = 0; i < size; i++) {
		Voice& v = *to[i];
		if (v.owner != n || v.part != i) {
			const uint8_t trig = v.trig;
			const bool high = v.high;
			v = was;
			v.part = i;
			v.trig = (uint8_t) (trig + 1);
			v.high = high;
			v.gap = high ? gapLength() : 0;
			v.struck = samples;
		}
		v.shares = size > 1;
		v.above = above[i];
		v.root = chordNote(t.root, v.above);
		pitchTo(v, (float) v.root, slide);
	}
}

// A step's command, for every note of its chord.
void Engine::execAll(const Row& r, int j, Voice& v, int owner) {
	if (!r.cmd[j])
		return;
	if (v.owner != owner)
		return exec(v, r.cmd[j], r.value[j], false, r.live[j]);
	const int i = index(v);
	for (int k = 0; k < cables[i].voices; k++)
		if (isOf(voices[i * kVoices + k], owner))
			exec(voices[i * kVoices + k], r.cmd[j], r.value[j], true, r.live[j]);
}

// The song says how many voices an instrument has. One that is there no longer falls silent.
void Engine::countVoices(const uint8_t* of) {
	for (int i = 0; i < kInstruments; i++) {
		const int n = of[i];
		for (int k = n; k < cables[i].voices; k++) {
			Voice& v = voices[i * kVoices + k];
			gateOff(v);
			v.owner = -1;
			v.part = 0;
			v.high = false;
			v.level = v.out[CH_GATE] = v.out[CH_VEL] = 0.f;
		}
		cables[i].voices = n;
		if (cables[i].voice >= n)
			cables[i].voice = 0;
	}
}

void Engine::setCc(int inst, int c, float volts) {
	for (int k = 0; k < kVoices; k++)
		voices[inst * kVoices + k].cc[c] = volts;
}

void Engine::trigger(Voice& v, int owner, int part, int note, int vel, int slide) {
	const uint8_t* p = b() + Song::inst(index(v));
	for (Voice& o : voices) // a track's next note ends its roll, also one on another instrument
		if (o.owner == owner)
			stopRoll(o);
	if (!v.follows || (cables[index(v)].voices > 1 && (v.owner != owner || v.part != part))) // the first, or another track's was the last one here
		slide = 0;
	v.follows = true;
	v.owner = owner;
	v.part = part;
	v.vel = vel;
	v.velMul = 1.f;
	v.tableTsp = v.tableCmdTsp = 0;
	v.arpX = v.arpY = v.arpStep = v.arpCount = 0;
	v.vibDepth = 0;
	stopRoll(v);
	for (Listen& l : v.live)
		l = Listen();
	v.gateLen = p[INST_GATE];
	v.kill = 0;
	Cable& cable = cables[index(v)];
	if (cable.voices == 1 || cable.reset != samples) // what commands set belongs to the note before. A chord is one note: what its first step sets, stays
		for (int c = 0; c < kCcs; c++)
			setCc(index(v), c, song->ccVolts(index(v), c, p[INST_CC + c * CC_SIZE + CC_VALUE]));
	cable.reset = samples;
	v.root = note;
	pitchTo(v, (float) note, slide);
	fire(v);
	const int table = p[INST_TABLE] < kTables ? p[INST_TABLE] : -1;
	if (table != v.table || p[INST_TABLE_SPEED])
		startTable(v);
	v.table = table;
	v.tableWait = 0;
}

float Engine::slid(const Voice& v) const {
	return v.slideLen && v.slide < v.slideLen ? v.from + (v.base - v.from) * (float) (v.slide / v.slideLen) : v.base;
}

int Engine::arpeggio(const Voice& v) const {
	const int up = v.arpStep == 1 ? v.arpX : v.arpStep == 2 ? v.arpY : 0;
	const int note = roundInt(v.base) - s8(b()[Song::inst(index(v), INST_TRANSPOSE)]);
	return up ? song->quantize((float) (note + up)) - note : 0;
}

void Engine::pitchTo(Voice& v, float note, int slide) {
	const float from = slid(v);
	v.base = note + s8(b()[Song::inst(index(v), INST_TRANSPOSE)]);
	v.from = slide ? from : v.base;
	v.slide = 0.;
	v.slideLen = slide;
}

void Engine::fire(Voice& v) {
	if (v.high) // a gate that is still up falls for a millisecond, so that the next module sees it rise
		v.gap = gapLength();
	Cable& cable = cables[index(v)];
	const int k = (int) (&v - voices) % kVoices;
	if (k != cable.voice && !v.part) {
		if (voice(index(v)).high)
			cable.gap = gapLength();
		cable.voice = k;
	}
	v.gate = true;
	v.gateLeft = v.gateLen;
	v.trig++;
	v.struck = samples;
	if (v.owner >= 0 && !v.part) {
		strikes[v.owner]++;
		struckAt[v.owner] = samples;
	}
	for (ModState& s : v.mod) {
		s.t = 0.;
		s.rel = -1.;
	}
}

void Engine::closeGate(Voice& v) {
	if (v.gate)
		for (ModState& s : v.mod) {
			s.rel = 0.;
			s.level = s.value;
		}
	v.gate = false;
	v.gap = v.gateLeft = 0;
}

// The note is over, and nothing strikes it again.
void Engine::gateOff(Voice& v) {
	closeGate(v);
	stopRoll(v);
	v.kill = 0;
}

void Engine::stopRoll(Voice& v) {
	if (v.due) { // the strike of this tick doesn't happen
		v.due = false;
		v.vel = v.velWas;
		if (v.gateLen && !v.gateLeft)
			closeGate(v);
	}
	v.rolls = false;
	v.retEvery = 0;
	v.live[2] = Listen();
}

// OFF, and the end of a track: its instrument's note, and a roll that it may have left on another one.
void Engine::endNote(int n) {
	for (Voice& v : voices)
		if (v.owner == n && (v.rolls || index(v) == tracks[n].inst))
			gateOff(v);
}

// The rolls' strikes come after the steps of their tick, because a new note there ends the roll before it strikes once more.
void Engine::strikeAgain(const bool* waits) {
	for (Voice& v : voices)
		if (v.due && (v.owner < 0 || !waits[v.owner])) {
			v.due = false;
			fire(v);
			if (v.retOnce && !v.retEvery && v.live[2].source < 0) // that was the one
				v.rolls = false;
		}
}

// What a RET says: every y ticks, each strike adding to the velocity by x. With y at 0, once after x ticks, as on the M8.
struct Ret {
	bool once;
	int ticks, vel;
	Ret(int value, int written) : once(!(written & 15)), ticks(once ? value >> 4 : value & 15) {
		const int x = value >> 4;
		vel = once ? 0 : x < 8 ? -x * 8 : (x - 8) * 8;
	}
};

void Engine::exec(Voice& v, int cmd, int value, bool own, const Listen& live) {
	const int x = value >> 4, y = value & 15, i = index(v);
	switch (cmd) {
		case CMD_VEL:
			if (own || cables[i].voices == 1)
				v.vel = std::min(127, value);
			return;
		case CMD_MOD: setCc(i, 0, song->ccVolts(i, 0, value)); return;
		case CMD_CC1:
		case CMD_CC2:
		case CMD_CC3:
		case CMD_CC4: setCc(i, cmd - CMD_CC1 + 1, song->ccVolts(i, cmd - CMD_CC1 + 1, value)); return;
	}
	if (!own) // the rest belongs to a note, and another track has taken it over
		return;
	switch (cmd) {
		case CMD_ARP:
			v.arpX = x;
			v.arpY = y;
			v.arpStep = v.arpCount = 0;
			v.live[0] = live;
			break;
		case CMD_VIB:
			v.vibSpeed = x;
			v.vibDepth = y;
			v.live[1] = live;
			break;
		case CMD_RET: {
			if (!v.sounds()) // there is nothing to strike again
				break;
			const int written = live.source < 0 ? value : live.written;
			if (!written) {
				stopRoll(v);
				break;
			}
			const Ret ret(value, written);
			v.rolls = true;
			v.retOnce = ret.once;
			v.retEvery = ret.ticks;
			v.retCount = 0;
			v.retVel = ret.vel;
			v.live[2] = live;
			break;
		}
		case CMD_KIL:
			if (value)
				v.kill = value;
			else
				gateOff(v);
			break;
		case CMD_TBL:
			v.table = value % kTables;
			startTable(v);
			break;
	}
}

// A source goes on turning ARP, VIB and RET until the note is over.
void Engine::follow(Voice& v) {
	static const int cmds[3] = {CMD_ARP, CMD_VIB, CMD_RET};
	for (int k = 0; k < 3; k++) {
		if (v.live[k].source < 0)
			continue;
		const int value = scaled(cmds[k], v.live[k].written, amount(v.live[k]));
		if (k == 0) {
			v.arpX = value >> 4;
			v.arpY = value & 15;
		}
		else if (k == 1)
			v.vibDepth = value & 15;
		else
			v.retEvery = Ret(value, v.live[k].written).ticks;
	}
}

// Plays a table's row, and returns by how many ticks a DEL makes it longer.
int Engine::tableRow(Voice& v) {
	if (v.tableFresh)
		v.tableFresh = false;
	else if (!isHigh(v.tableHold))
		v.tableRow = (v.tableRow + (isHigh(v.tableReverse) ? kSteps - 1 : 1)) % kSteps;
	int hops = 0;
	bool jumped = false;
	const float before = slid(v) + v.tableTsp + v.tableCmdTsp;
	for (;;) {
		v.tableHold = Listen();
		const int off = Song::table(v.table, v.tableRow);
		Row r = resolve(off + 2, nullptr);
		bool moved = false, stays = false;
		int longer = 0;
		for (int j = 0; j < kColumns && !moved; j++) {
			const int x = r.value[j] >> 4, y = r.value[j] & 15;
			switch (r.cmd[j]) {
				case CMD_HOP:
					if (hops >= 32)
						break;
					hops++;
					if (!x) {
						moved = v.tableRow != y;
						stays = !moved;
						v.tableRow = y;
					}
					else if (v.hops[v.tableRow][j] < x) {
						v.hops[v.tableRow][j]++;
						v.tableRow = y;
						moved = true;
					}
					else
						v.hops[v.tableRow][j] = 0;
					break;
				case CMD_JMP:
					if (!jumped) {
						jumped = true;
						const int to = std::min((y ? y : kSteps) - 1, (int) (read(x).level * (y ? y : kSteps)));
						moved = to != v.tableRow;
						v.tableRow = to;
					}
					break;
				case CMD_DEL: longer = r.value[j]; break;
				case CMD_HLD: v.tableHold = listen(r.value[j]); break;
				case CMD_REV: v.tableReverse = listen(r.value[j]); break;
			}
		}
		if (moved)
			continue;
		if (!r.cut) {
			const int vel = b()[off + 1];
			v.tableTsp = s8(b()[off]) + r.srcRandom;
			if (vel != kNone)
				v.velMul = vel / 127.f;
			if (r.srcVel >= 0.f)
				v.velMul = r.srcVel * (vel == kNone ? 1.f : vel / 127.f);
		}
		v.tableShown = v.tableRow;
		v.tableFresh = stays;
		int slide = -1;
		for (int j = 0; j < kColumns; j++) {
			const int value = r.value[j], y = value & 15;
			switch (r.cmd[j]) {
				case CMD_NONE: break;
				case CMD_TSP: v.tableCmdTsp = s8((uint8_t) value); break;
				case CMD_TMP: bpm = clamp<int>(value, kMinTempo, 255); break;
				case CMD_SLD:
					slide = value;
					break;
				case CMD_NTE: {
					const Heard& from = read(value >> 4);
					pitchTo(v, (float) song->quantize(clamp(y ? v.root + from.level * y * 12.f : from.note + v.above, -200.f, 400.f)), 0);
					break;
				}
				case CMD_ARP:
					if (r.live[j].source < 0 && v.live[0].source < 0 && value >> 4 == v.arpX && y == v.arpY)
						break; // it runs already
					exec(v, r.cmd[j], value, true, r.live[j]);
					break;
				case CMD_RET: {
					const Ret ret(value, value);
					if (r.live[j].source < 0 && v.live[2].source < 0 && v.rolls && ret.once == v.retOnce && ret.ticks == v.retEvery && ret.vel == v.retVel)
						break;
					exec(v, r.cmd[j], value, true, r.live[j]);
					break;
				}
				case CMD_KIL:
					if (!v.kill || value < v.kill) // the sooner end stands
						exec(v, r.cmd[j], value, true, r.live[j]);
					break;
				default: exec(v, r.cmd[j], value, true, r.live[j]);
			}
		}
		if (slide >= 0) { // from what sounded before this row to what it comes to, whichever columns say so
			v.from = before - v.tableTsp - v.tableCmdTsp;
			v.slide = 0.;
			v.slideLen = slide;
		}
		return longer;
	}
}

// In a tick everything has its turn, and nothing depends on which track or instrument comes first: what a command reads was
// there before its turn began.
void Engine::stepTable(Voice& v) {
	if (v.table < 0 || !v.sounds())
		return;
	dice = v.shares ? &v.seed : &seed; // so that a table does the same to all notes of a chord
	if (v.tableWait <= 0) {
		const int speed = b()[Song::inst(index(v), INST_TABLE_SPEED)];
		const int longer = tableRow(v);
		v.tableWait = speed ? speed + longer : kForever; // with no speed, a row for every note
	}
	v.tableWait--;
	dice = &seed;
}

void Engine::tick() {
	look();
	for (Voice& v : voices) {
		if (v.sounds())
			follow(v);
		if (v.kill && !--v.kill)
			gateOff(v);
		if (v.retEvery && v.sounds() && ++v.retCount >= v.retEvery) {
			v.retCount = 0;
			if (v.retOnce) {
				v.retEvery = 0;
				v.live[2] = Listen();
			}
			v.velWas = v.vel;
			const int vel = std::min(127, v.vel + v.retVel);
			if (vel > 0) {
				v.vel = vel;
				v.due = true;
			}
			else // it has faded out. VEL stays where it was, for the last strike's release
				gateOff(v);
		}
		// the instrument's GATE: a KIL takes its place, and in a roll it is the length of every strike
		if (v.gateLeft && !--v.gateLeft && !v.due) {
			if (v.rolls)
				closeGate(v);
			else if (!v.kill)
				gateOff(v);
		}
		if ((v.arpX || v.arpY) && ++v.arpCount >= std::max<int>(1, b()[Song::inst(index(v), INST_ARP_SPEED)])) {
			v.arpCount = 0;
			v.arpStep = (v.arpStep + 1) % (v.arpY ? 3 : 2);
		}
	}
	bool waits[kTracks] = {};
	if (playing) {
		Walk walks[kTracks];
		bool any = false;
		const int found = takeCues(walks);
		for (int n = 0; n < kTracks; n++) {
			Track& t = tracks[n];
			if (!t.on)
				continue;
			if (n == found) {
				if (hasStep)
					runRow(n, step);
				t.wait--;
				continue;
			}
			const bool late = t.delay && !--t.delay;
			if (t.wait <= 0) {
				if (late)
					runRow(n, pending[n]);
				waits[n] = !trackStep(n, walks[n], false);
			}
			else if (late) {
				for (int j = 0; j < kColumns; j++) // the other commands that read have read already
					waits[n] = waits[n] || (pending[n].cmd[j] == CMD_NTE && !isInput(pending[n].value[j] >> 4));
				if (!waits[n])
					runRow(n, pending[n]);
			}
			any = any || waits[n];
			if (!waits[n])
				t.wait--;
		}
		strikeAgain(waits);
		if (any) { // now the steps that read a track or a result: they hear what the others have just played
			look();
			for (int n = 0; n < kTracks; n++) {
				if (!waits[n])
					continue;
				Track& t = tracks[n];
				if (t.wait <= 0)
					trackStep(n, walks[n], true);
				else
					runRow(n, pending[n]);
				t.wait--;
				waits[n] = false;
			}
		}
		songTicks++;
		if (left) { // when the last track was stopped, so is the song
			left = false;
			bool some = false;
			for (const Track& t : tracks)
				some = some || t.on;
			if (!some)
				stop();
		}
	}
	strikeAgain(waits);
	look();
	for (Voice& v : voices)
		stepTable(v);
	for (int n = 0; n < kTracks; n++) // another hand may take the instrument before the next tick
		hearTrack(n);
	compare();
}

// ---- By hand.

void Engine::setMute(int bits) {
	muted = bits;
	for (Voice& v : voices)
		if (v.owner >= 0 && (bits >> v.owner & 1))
			gateOff(v);
}

void Engine::setArmed(int track, int inst) {
	Voice* held = armed >= 0 && recPhrase >= 0 ? voiceOf(recInst, armed) : nullptr;
	if (held && !b()[Song::inst(recInst, INST_GATE)])
		gateOff(*held); // nobody hears the key go up any more
	armed = track >= 0 && track < kTracks ? track : -1;
	recInst = clamp(inst, 0, kInstruments - 1);
	recIn.high = true; // a gate that is up already is not a note
	recPhrase = -1;
}

// A note that is played while the song stands: its table's first row belongs to it, and the next tick is a whole one later.
void Engine::soundNow(Voice& v) {
	if (playing)
		return;
	for (int k = 0, i = index(v); k < cables[i].voices; k++)
		if (isOf(voices[i * kVoices + k], v.owner))
			stepTable(voices[i * kVoices + k]);
	if (!in.clockPatched)
		phase = tickLength();
}

void Engine::preview(int i, int note, int vel) {
	if (i < 0 || i >= kInstruments)
		return;
	Voice& v = play(i, -1, clamp<int>(note, 0, kNotes - 1), clamp(vel, 0, 127), 0);
	v.gateLen = v.gateLeft = 0; // it lasts until the key is let go
	soundNow(v);
}

// A step by itself, as the song would play it: with its commands and its instrument's gate and table, and with what the rows
// above it leave to it, which is their instrument, TSP and REP.
void Engine::previewStep(int phrase, int row, int inst) {
	if (playing || phrase < 0 || phrase >= kPhrases || row < 0 || row >= kSteps)
		return;
	Track t = Track();
	t.inst = clamp(inst, 0, kInstruments - 1);
	t.note = kMiddleC;
	const int before = reads;
	for (int k = 0; k <= row; k++) {
		const int off = Song::step(phrase, k);
		reads = before; // only what the step itself reads is shown
		Row r = resolve(off + 3, &t, true);
		r.note = b()[off];
		r.vel = b()[off + 1];
		r.inst = b()[off + 2];
		const Struck s = strike(t, r, true);
		if (s.note < kNotes)
			t.note = s.note;
		if (k < row || s.note == kOff || (!s.trig && s.note == kNone))
			continue;
		int above[kVoices];
		const int size = chordOf(r.cmd, r.value, above);
		Voice& v = play(t.inst, -1, transposed(t, t.note), s.vel == kNone ? 100 : s.vel, s.slide, size, above);
		for (int j = 0; j < kColumns; j++)
			execAll(r, j, v, -1);
		soundNow(v);
	}
}

void Engine::previewOff() {
	for (Voice& v : voices)
		if (v.owner < 0)
			gateOff(v);
}

// A gate at the recording input plays a note at once and sends it off to be written at the nearest step.
void Engine::record() {
	const uint8_t* j = b() + Song::PROJ;
	const bool was = recIn.high, rise = recIn.rise(in.in[j[PROJ_REC_GATE] & 3]);
	const bool fall = was && !recIn.high;
	Track& t = tracks[armed];
	if (!playing || !t.on || t.phrase >= kPhrases || !(rise || fall))
		return;
	const bool late = t.wait * 2 < t.ticks; // nearer to the next step
	int phraseNo = t.phrase, row = t.row;
	if (late) { // look where the track will be then
		const Track kept = t;
		if (++t.row >= kSteps)
			nextPhrase(t, 0);
		for (int j = 0; j < kColumns && t.phrase < kPhrases; j++) {
			const uint8_t* c = b() + Song::step(t.phrase, t.row) + 3 + j * 2;
			if (c[0] == CMD_HOP && c[1] < 16) {
				nextPhrase(t, c[1]);
				break;
			}
		}
		phraseNo = t.phrase;
		row = t.row;
		t = kept;
	}
	if (fall) {
		if (recPhrase < 0)
			return;
		Voice* v = voiceOf(recInst, armed);
		if (v && !b()[Song::inst(recInst, INST_GATE)]) {
			gateOff(*v);
			// let go: the note ends at the nearest step after its own
			if (phraseNo == recPhrase && row == recRow)
				row++;
			if (row < kSteps && phraseNo < kPhrases && listener) {
				const Recorded r = {(uint8_t) phraseNo, (uint8_t) row, kOff, kNone, kNone};
				listener->onRecorded(r);
			}
		}
		recPhrase = -1;
		return;
	}
	if (phraseNo >= kPhrases)
		return;
	const int octaves = j[PROJ_REC_RANGE];
	hearAll();
	const Heard& pitch = inputs[j[PROJ_REC_PITCH] & 3];
	const float want = octaves ? kMiddleC + pitch.level * octaves * 12.f : pitch.note;
	reads |= 1 << (SOURCE_A + (j[PROJ_REC_PITCH] & 3));
	if (j[PROJ_REC_VEL] != kNone)
		reads |= 1 << (SOURCE_A + (j[PROJ_REC_VEL] & 3));
	const int note = clamp<int>(song->quantize(clamp(want, -200.f, 400.f)), 0, kNotes - 1);
	const int vel = j[PROJ_REC_VEL] == kNone ? 100 : roundInt(inputs[j[PROJ_REC_VEL] & 3].level * 127.);
	const Recorded r = {(uint8_t) phraseNo, (uint8_t) row, (uint8_t) note, (uint8_t) vel, (uint8_t) recInst};
	if (listener)
		listener->onRecorded(r);
	recPhrase = phraseNo;
	recRow = row;
	t.note = note;
	t.inst = recInst;
	if (late)
		t.skip = row;
	t.root = transposed(t, note);
	play(recInst, armed, t.root, vel, 0);
}

// ---- Volts.

float Engine::modulator(ModState& s, const uint8_t* m, double dt) {
	auto square = [](double v) { return v * v; };
	double a = 0.;
	s.t += dt;
	if (s.rel >= 0.)
		s.rel += dt;
	switch (m[0]) {
		case MOD_AHD: {
			const double attack = m[3], hold = m[4], decay = m[5];
			if (s.t < attack)
				a = s.t / attack;
			else if (s.t < attack + hold)
				a = 1.;
			else if (s.t < attack + hold + decay)
				a = square(1. - (s.t - attack - hold) / decay);
			break;
		}
		case MOD_ADSR: {
			const double attack = m[3], decay = m[4], sustain = m[5] / 255., release = m[6];
			if (s.rel >= 0.)
				a = s.rel < release ? s.level * square(1. - s.rel / release) : 0.;
			else if (s.t >= kIdle)
				a = 0.;
			else if (s.t < attack)
				a = s.t / attack;
			else if (s.t < attack + decay)
				a = sustain + (1. - sustain) * square(1. - (s.t - attack) / decay);
			else
				a = sustain;
			break;
		}
		case MOD_LFO: {
			s.phase += dt / (std::max<int>(1, m[4]) * 6.);
			if (m[5] != LFO_FREE && s.t <= dt) {
				s.phase = 0.;
				s.random = (float) (random() * 2. - 1.);
			}
			if (m[5] == LFO_ONCE && s.t >= kIdle) // no note yet
				s.phase = 1.;
			if (s.phase >= 1.) {
				if (m[5] == LFO_ONCE)
					s.phase = 1.;
				else {
					s.phase -= std::floor(s.phase);
					s.random = (float) (random() * 2. - 1.);
				}
			}
			const double p = s.phase;
			switch (m[3]) {
				case LFO_SIN: a = std::sin(p * kTwoPi); break;
				case LFO_TRI: a = p < .25 ? p * 4. : p < .75 ? 2. - p * 4. : p * 4. - 4.; break;
				case LFO_DOWN: a = 1. - 2. * p; break;
				case LFO_UP: a = 2. * p - 1.; break;
				case LFO_SQR: a = p < .5 ? 1. : -1.; break;
				case LFO_RND: a = s.random; break;
			}
			break;
		}
	}
	return s.value = (float) a;
}

void Engine::render(Voice& v, double dt) {
	const int i = index(v);
	const uint8_t* p = b() + Song::inst(i);
	float pitch = slid(v);
	if (v.slideLen) {
		v.slide += dt;
		if (v.slide >= v.slideLen)
			v.slideLen = 0;
	}
	pitch += v.tableTsp + v.tableCmdTsp + arpeggio(v);
	if (v.vibDepth) {
		v.vibPhase += dt * (v.vibSpeed + 1) / 48.;
		if (v.vibPhase > 1.)
			v.vibPhase -= 1.;
		pitch += (float) std::sin(v.vibPhase * kTwoPi) * v.vibDepth * .125f;
	}
	float vel = v.vel / 127.f * v.velMul, extra[kCcs] = {};
	bool shaped = false; // the velocity has an envelope, so that it goes on after the gate
	for (int k = 0; k < kMods; k++) {
		const uint8_t* m = p + INST_MODS + k * MOD_SIZE;
		if (m[0] == MOD_OFF)
			continue;
		dice = v.shares ? &v.seed : &seed;
		const float a = modulator(v.mod[k], m, dt), depth = s8(m[2]) / 127.f;
		if (m[1] == DEST_PITCH)
			pitch += a * depth * 31.75f;
		else if (m[1] == DEST_VEL) {
			const float u = m[0] == MOD_LFO ? .5f + .5f * a : a;
			vel *= depth >= 0.f ? 1.f - depth + depth * u : 1.f + depth * u;
			shaped = true;
		}
		else
			extra[m[1] - DEST_MOD] += a * depth * (m[0] == MOD_LFO ? 5.f : 10.f);
	}
	dice = &seed;
	v.out[CH_PITCH] = clamp((pitch - kMiddleC) / 12.f, -10.f, 10.f);
	if (v.gap > 0) {
		v.gap--;
		v.out[CH_GATE] = 0.f;
	}
	else
		v.out[CH_GATE] = v.gate ? 10.f : 0.f;
	v.high = v.out[CH_GATE] > 0.f;
	v.out[CH_VEL] = v.gate || !p[INST_VEL] ? clamp(vel, 0.f, 1.f) * 10.f : 0.f; // it holds, so that a release can fade out, or it goes with the gate
	v.level = v.gate || shaped ? v.out[CH_VEL] / 10.f : 0.f;
	for (int c = 0; c < kCcs; c++) {
		const bool both = p[INST_CC + c * CC_SIZE + CC_RANGE];
		v.out[CH_MOD + c] = clamp(v.cc[c] + extra[c], both ? -5.f : 0.f, both ? 5.f : 10.f);
	}
}

void Engine::process(const Inputs& inputs) {
	in = inputs;
	for (float& v : in.in)
		if (!std::isfinite(v))
			v = 0.f;
	if (!isTrack(in.x) && !isInput(in.x))
		in.x = kFirstX;
	if (!isTrack(in.y) && !isInput(in.y))
		in.y = kFirstY;
	samples++;
	for (int k = 0; k < 4; k++) {
		const bool high = in.in[k] >= 1.f;
		if (high && !inputHigh[k])
			struckAt[SOURCE_A + k] = samples;
		inputHigh[k] = high;
	}
	chooseSources();
	if (armed >= 0)
		record();
	const double length = tickLength();
	transport();
	for (int i = 0; i < kInstruments; i++) {
		if ((cables[i].low = cables[i].gap > 0))
			cables[i].gap--;
		for (int k = 0; k < cables[i].voices; k++)
			render(voices[i * kVoices + k], 1. / length);
	}
	outputResults();

	lanePhase -= 1.;
	if (lanePhase <= 0.) {
		lanePhase += length / 2.;
		LaneRow row;
		bool any = playing || (isInput(in.x) && in.patched[in.x - SOURCE_A]) || (isInput(in.y) && in.patched[in.y - SOURCE_A]);
		for (int i = 0; i < kInstruments; i++) {
			for (int k = 0; k < kVoices; k++) {
				const Voice& v = voice(i, k);
				LaneRow::Note& n = row.notes[i][k];
				n.level = v.level;
				n.pitch = v.out[CH_PITCH];
				n.trig = v.trig;
				n.gate = v.gate;
				any = any || v.level > .01f;
			}
		}
		for (int i = 0; i < 2; i++) {
			const Heard& h = logic.was[i];
			row.compared[i].note = h.pitch;
			row.compared[i].counts = h.counts();
			row.compared[i].strikes = h.strikes;
			row.compared[i].source = (uint8_t) logic.from[i];
			row.compared[i].inst = (uint8_t) (isTrack(logic.from[i]) ? tracks[logic.from[i]].inst : kNone);
		}
		for (int i = 0; i < kResults; i++) {
			row.strikes[i] = logic.strikes[i];
			row.on[i] = logic.result[i].on;
		}
		if (any && listener)
			listener->onLane(row);
	}
}

} // namespace zhamba
