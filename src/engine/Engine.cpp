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
	l.input = ((value >> 4) - 10) & 3;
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
		for (ModState& s : v.mod) {
			s.t = kIdle;
			s.rel = -1.;
		}
	}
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
void Engine::setSong(const Song* s) {
	song = s;
	for (int i = 0; i < kInstruments; i++)
		for (int c = 0; c < kCcs; c++) {
			const uint8_t* now = b() + Song::cc(i, c, CC_RANGE);
			if (now[0] != seenCc[i][c][0] || now[1] != seenCc[i][c][1]) {
				seenCc[i][c][0] = now[0];
				seenCc[i][c][1] = now[1];
				voices[i].cc[c] = song->ccVolts(i, c, now[1]);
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
			voices[i].cc[c] = song->ccVolts(i, c, now[1]);
		}
	bpm = seenTempo = song->tempo();
}

int Engine::takeRead() {
	const int r = reads;
	reads = 0;
	return r;
}

double Engine::random() {
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	return seed / 4294967296.;
}

float Engine::input01(int k) {
	reads |= 1 << k;
	return clamp(b()[Song::proj(PROJ_RANGE + k)] ? (in.in[k] + 5.f) / 10.f : in.in[k] / 10.f, 0.f, 1.f);
}
float Engine::inputVolts(int k) {
	reads |= 1 << k;
	return in.in[k];
}

bool Engine::isHigh(const Listen& l) { return l.input >= 0 && (inputVolts(l.input) >= 1.f) != l.inverted; }

float Engine::amount(const Listen& l) {
	const float a = input01(l.input);
	return l.inverted ? 1.f - a : a;
}

// How much of a command is left when an input gives it an amount: none of it at 0, what is written at 1.
// Below 0 the command doesn't happen at all.
int Engine::scaled(int cmd, int w, float a) const {
	const int x = w >> 4, y = w & 15;
	auto of = [a](int n) { return roundInt((double) n * a); };
	if (commandReadsInput(cmd))
		return w;
	switch (cmd) {
		case CMD_ARP:
		case CMD_RND: return of(x) << 4 | of(y);
		case CMD_RET:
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

double Engine::tickLength() const {
	if (in.clockPatched && clockPeriod > 0.)
		return clockPeriod / ticksPerPulse();
	return sampleRate * 60. / (bpm * 24.);
}

void Engine::resetTracks() {
	for (int i = 0; i < kTracks; i++) {
		Track& t = tracks[i];
		t = Track();
		t.chain = t.phrase = kNone;
		t.fresh = true;
		t.inst = kNone; // a track plays whatever its steps name
		t.note = kMiddleC;
		t.vel = 100;
		t.skip = -1;
		if (start.mode != PLAY_SONG && i != start.track)
			continue;
		t.on = true;
		t.song = start.songRow;
		if (start.mode == PLAY_SONG) {
			const int c = b()[Song::row(t.song, i)];
			t.on = c != kNone;
			if (t.on)
				enterChain(t, c);
		}
		else if (start.mode == PLAY_CHAIN)
			enterChain(t, start.chain);
		else
			t.phrase = start.phrase;
	}
	songTicks = 0;
}

void Engine::play(PlayMode m, int track, int songRow, int chain, int phraseNo) {
	stop();
	start.mode = mode = m;
	start.track = clamp<int>(track, 0, kTracks - 1);
	start.songRow = clamp<int>(songRow, 0, kSongRows - 1);
	start.chain = clamp<int>(chain, 0, kChains - 1);
	start.phrase = clamp<int>(phraseNo, 0, kPhrases - 1);
	loadDefaults();
	resetTracks();
	run();
}

void Engine::stop() {
	playing = false;
	for (Voice& v : voices) {
		gateOff(v);
		v.retEvery = v.arpX = v.arpY = v.kill = 0;
		v.table = -1;
	}
}

void Engine::run() {
	if (playing)
		return;
	bool any = false;
	for (const Track& t : tracks)
		any = any || t.on;
	if (!any) // never started, or it has come to its end
		resetTracks();
	mode = start.mode;
	playing = true;
	phase = 0.;
	measureClock = false;
	// a clock that came just before the start is the start's own
	pulseNow = sinceClock <= sampleRate * .001;
}

void Engine::rewind() {
	if (playing)
		loadDefaults();
	resetTracks();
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
		phase += length;
	}
	phase -= 1.;
}

// ---- The song.

void Engine::enterChain(Track& t, int chain) {
	t.chain = chain;
	t.chainRow = 0;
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
	if (mode == PLAY_PHRASE)
		return;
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
Engine::Row Engine::resolve(int off, Track* t) {
	Row r = Row();
	r.srcVel = -1.f;
	r.note = r.vel = r.inst = kNone;
	for (int j = 0; j < kColumns; j++) {
		int cmd = b()[off + j * 2], value = b()[off + j * 2 + 1];
		if (t) {
			auto& rep = t->rep[j];
			auto& last = t->last[j];
			if (cmd == CMD_REP) {
				rep.on = value && last.cmd;
				rep.cmd = last.cmd;
				rep.value = last.value;
				rep.add = (uint8_t) value;
				cmd = CMD_NONE;
			}
			else if (cmd) {
				rep.on = false;
				last.cmd = (uint8_t) cmd;
				last.value = (uint8_t) value;
			}
			if (!cmd && rep.on) {
				rep.value = (uint8_t) (rep.value + rep.add);
				cmd = rep.cmd;
				value = std::min<int>(rep.value, commandMax(cmd));
				r.touched |= 1 << j;
				last.cmd = (uint8_t) cmd;
				last.value = (uint8_t) value;
			}
		}
		r.cmd[j] = (uint8_t) cmd;
		r.value[j] = (uint8_t) value;
	}
	// first the two that change the command to their left
	for (int j = 0; j < kColumns; j++) {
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
			const Listen l = listen(r.value[j], j ? r.value[j - 1] : 0);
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
	// then the two that decide whether what stands to their left happens
	for (int j = 0; j < kColumns; j++) {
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

void Engine::trackStep(int n) {
	Track& t = tracks[n];
	if (t.fresh)
		t.fresh = false;
	else if (!isHigh(t.hold))
		advance(t);

	// HOP, JMP and a groove's 00 move on without taking time, but not for ever.
	int moves = 0;
	bool jumped = false;
	for (;;) {
		t.hold = Listen();
		if (t.phrase >= kPhrases) {
			const int ticks = b()[Song::groove(t.groove, t.row % song->grooveLength(t.groove))];
			t.wait = ticks && ticks != kNone ? ticks : 6;
			return;
		}
		const int off = Song::step(t.phrase, t.row);
		Row r = resolve(off + 3, &t);
		bool moved = false;
		for (int j = 0; j < kColumns && !moved; j++) {
			const int x = r.value[j] >> 4, y = r.value[j] & 15;
			switch (r.cmd[j]) {
				case CMD_HOP:
					if (r.value[j] == 255) {
						t.on = false;
						if (t.inst < kInstruments && voices[t.inst].owner == n)
							gateOff(voices[t.inst]);
						return;
					}
					if (moves >= 32)
						break;
					moves++;
					if (!x) {
						nextPhrase(t, y);
						moved = true;
					}
					else if (t.back[t.row] < x) {
						t.back[t.row]++;
						t.row = y;
						moved = true;
					}
					else
						t.back[t.row] = 0;
					break;
				case CMD_JMP:
					if (!jumped) {
						jumped = true;
						const int to = std::min<int>(kSteps - 1, (int) (input01(listen(r.value[j]).input) * (y ? y : kSteps)));
						moved = to != t.row;
						t.row = to;
					}
					break;
				case CMD_GRV: t.groove = r.value[j] % kGrooves; break;
				case CMD_HLD: t.hold = listen(r.value[j]); break;
				case CMD_REV: t.reverse = listen(r.value[j]); break;
			}
		}
		if (moved)
			continue;
		const int ticks = b()[Song::groove(t.groove, t.row % song->grooveLength(t.groove))];
		if (!ticks && moves < 32) {
			moves++;
			advance(t);
			continue;
		}
		t.wait = ticks && ticks != kNone ? ticks : 6;

		r.row = t.row;
		r.phrase = t.phrase;
		if (!r.cut) {
			r.note = b()[off];
			r.vel = b()[off + 1];
			r.inst = b()[off + 2];
		}
		t.delay = 0;
		for (int j = 0; j < kColumns; j++)
			if (r.cmd[j] == CMD_DEL)
				t.delay = r.value[j];
		if (t.delay)
			pending[n] = r;
		else
			runRow(n, r);
		return;
	}
}

int Engine::transposed(const Track& t, int note) const {
	return clamp<int>(song->quantize((float) (note + t.tsp + t.chainTsp + s8(b()[Song::proj(PROJ_TRANSPOSE)]))), 0, kNotes - 1);
}

void Engine::runRow(int n, Row& r) {
	Track& t = tracks[n];
	int note = r.note, inst = r.inst, vel = r.vel, slide = 0;
	bool trig = inst != kNone;
	StepShown show;
	show.track = (uint8_t) n;
	show.phrase = (uint8_t) r.phrase;
	show.row = (uint8_t) r.row;
	show.cut = (uint8_t) r.cut;
	show.note = show.vel = show.inst = kNone;
	std::memcpy(show.value, r.value, sizeof show.value);
	for (int j = 0; j < kColumns; j++) {
		const int value = r.value[j], y = value & 15;
		switch (r.cmd[j]) {
			case CMD_TSP: t.tsp = s8((uint8_t) value); break;
			case CMD_TMP: bpm = clamp<int>(value, kMinTempo, 255); break;
			case CMD_SLD: slide = value; break;
			case CMD_INS:
				trig = trig || note != kNone;
				inst = std::min(value, kInstruments - 1);
				show.inst = (uint8_t) inst;
				break;
			case CMD_NTE: {
				const int k = listen(value).input;
				const float want = y ? (note < kNotes ? note : t.note) + input01(k) * y * 12.f : kMiddleC + inputVolts(k) * 12.f;
				note = clamp<int>(song->quantize(clamp(want, -200.f, 400.f)), 0, kNotes - 1);
				trig = true;
				r.touched |= 8;
				break;
			}
		}
	}
	if (inst != kNone)
		t.inst = inst;
	Voice* v = t.inst < kInstruments ? &voices[t.inst] : nullptr;
	if (r.srcVel >= 0.f && (trig || note < kNotes || vel != kNone))
		vel = roundInt((vel == kNone ? 100 : vel) * (double) r.srcVel);
	show.touched = (uint8_t) r.touched;

	if (t.skip == r.row) // it was played by hand a moment ago
		t.skip = -1;
	else if (note == kOff) {
		if (v && v->owner == n)
			gateOff(*v);
	}
	else if (!(muted >> n & 1)) {
		if (note != kNone) {
			if (r.srcRandom)
				note = clamp<int>(song->quantize((float) (note + r.srcRandom)), 0, kNotes - 1);
			t.note = note;
			if (r.touched & 8)
				show.note = (uint8_t) note;
		}
		if (vel != kNone)
			t.vel = vel;
		if (r.touched & 16)
			show.vel = (uint8_t) vel;
		if (trig) {
			if (vel == kNone)
				t.vel = 100;
			if (v)
				trigger(*v, n, transposed(t, t.note), t.vel, slide);
		}
		else if (v && note != kNone && v->owner == n) {
			v->root = transposed(t, t.note);
			pitchTo(*v, (float) v->root, slide);
		}
		else if (v && vel != kNone && v->owner == n)
			v->vel = vel;
		for (int j = 0; v && j < kColumns; j++)
			if (r.cmd[j])
				exec(*v, r.cmd[j], r.value[j], v->owner == n, r.live[j]);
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

void Engine::trigger(Voice& v, int owner, int note, int vel, int slide) {
	const uint8_t* p = b() + Song::inst(index(v));
	v.owner = owner;
	v.vel = vel;
	v.velMul = 1.f;
	v.tableTsp = v.tableCmdTsp = 0;
	v.arpX = v.arpY = v.arpStep = v.arpCount = 0;
	v.vibDepth = 0;
	v.retEvery = 0;
	for (Listen& l : v.live)
		l = Listen();
	v.kill = p[INST_GATE];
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

void Engine::pitchTo(Voice& v, float note, int slide) {
	const float from = slid(v);
	v.base = note + s8(b()[Song::inst(index(v), INST_TRANSPOSE)]);
	v.from = slide ? from : v.base;
	v.slide = 0.;
	v.slideLen = slide;
}

void Engine::fire(Voice& v) {
	if (v.high) // a gate that is still up falls for a millisecond, so that the next module sees it rise
		v.gap = std::max(1, roundInt(sampleRate * .001));
	v.gate = true;
	v.trig++;
	for (ModState& s : v.mod) {
		s.t = 0.;
		s.rel = -1.;
	}
}

void Engine::gateOff(Voice& v) {
	if (v.gate)
		for (ModState& s : v.mod) {
			s.rel = 0.;
			s.level = s.value;
		}
	v.gate = false;
	v.gap = 0;
}

void Engine::exec(Voice& v, int cmd, int value, bool own, const Listen& live) {
	const int x = value >> 4, y = value & 15, i = index(v);
	switch (cmd) {
		case CMD_VEL: v.vel = std::min(127, value); return;
		case CMD_MOD: v.cc[0] = song->ccVolts(i, 0, value); return;
		case CMD_CC1:
		case CMD_CC2:
		case CMD_CC3:
		case CMD_CC4: v.cc[cmd - CMD_CC1 + 1] = song->ccVolts(i, cmd - CMD_CC1 + 1, value); return;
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
		case CMD_RET:
			v.retEvery = y;
			v.retCount = 0;
			v.retVel = x < 8 ? -x * 8 : (x - 8) * 8;
			v.live[2] = live;
			break;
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

// An input goes on turning ARP, VIB and RET while the note sounds.
void Engine::follow(Voice& v) {
	static const int cmds[3] = {CMD_ARP, CMD_VIB, CMD_RET};
	for (int k = 0; k < 3; k++) {
		if (v.live[k].input < 0)
			continue;
		const int value = scaled(cmds[k], v.live[k].written, amount(v.live[k]));
		if (k == 0) {
			v.arpX = value >> 4;
			v.arpY = value & 15;
		}
		else
			(k == 1 ? v.vibDepth : v.retEvery) = value & 15;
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
	for (;;) {
		v.tableHold = Listen();
		const int off = Song::table(v.table, v.tableRow);
		Row r = resolve(off + 2, nullptr);
		bool moved = false;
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
						v.tableRow = y;
					}
					else if (v.hops[v.tableRow] < x) {
						v.hops[v.tableRow]++;
						v.tableRow = y;
						moved = true;
					}
					else
						v.hops[v.tableRow] = 0;
					break;
				case CMD_JMP:
					if (!jumped) {
						jumped = true;
						const int to = std::min<int>(kSteps - 1, (int) (input01(listen(r.value[j]).input) * (y ? y : kSteps)));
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
		for (int j = 0; j < kColumns; j++) {
			const int value = r.value[j], y = value & 15;
			switch (r.cmd[j]) {
				case CMD_NONE: break;
				case CMD_TSP: v.tableCmdTsp = s8((uint8_t) value); break;
				case CMD_TMP: bpm = clamp<int>(value, kMinTempo, 255); break;
				case CMD_SLD:
					v.from = slid(v);
					v.slide = 0.;
					v.slideLen = value;
					break;
				case CMD_NTE: {
					const int k = listen(value).input;
					const float want = y ? v.root + input01(k) * y * 12.f : kMiddleC + inputVolts(k) * 12.f;
					pitchTo(v, (float) song->quantize(clamp(want, -200.f, 400.f)), 0);
					break;
				}
				default: exec(v, r.cmd[j], value, true, r.live[j]);
			}
		}
		return longer;
	}
}

void Engine::tick() {
	for (Voice& v : voices) {
		if (v.gate)
			follow(v);
		if (v.kill && !--v.kill)
			gateOff(v);
		if (v.retEvery && v.gate && ++v.retCount >= v.retEvery) {
			v.retCount = 0;
			v.vel = clamp(v.vel + v.retVel, 0, 127);
			fire(v);
		}
		if ((v.arpX || v.arpY) && ++v.arpCount >= std::max<int>(1, b()[Song::inst(index(v), INST_ARP_SPEED)])) {
			v.arpCount = 0;
			v.arpStep = (v.arpStep + 1) % (v.arpY ? 3 : 2);
		}
	}
	if (playing) {
		for (int n = 0; n < kTracks; n++) {
			Track& t = tracks[n];
			if (!t.on)
				continue;
			if (t.wait <= 0) {
				t.delay = 0;
				trackStep(n);
			}
			else if (t.delay && !--t.delay)
				runRow(n, pending[n]);
			t.wait--;
		}
		songTicks++;
	}
	for (Voice& v : voices) {
		if (v.table < 0 || !v.gate)
			continue;
		if (v.tableWait <= 0) {
			const int speed = b()[Song::inst(index(v), INST_TABLE_SPEED)];
			const int longer = tableRow(v);
			v.tableWait = speed ? speed + longer : kForever; // with no speed, a row for every note
		}
		v.tableWait--;
	}
}

// ---- By hand.

void Engine::setMute(int bits) {
	muted = bits;
	for (Voice& v : voices)
		if (v.owner >= 0 && (bits >> v.owner & 1))
			gateOff(v);
}

void Engine::setArmed(int track, int inst) {
	armed = track >= 0 && track < kTracks ? track : -1;
	recInst = clamp(inst, 0, kInstruments - 1);
	recIn.high = true; // a gate that is up already is not a note
	recPhrase = -1;
}

void Engine::preview(int i, int note, int vel) {
	if (i < 0 || i >= kInstruments)
		return;
	Voice& v = voices[i];
	trigger(v, -1, clamp<int>(note, 0, kNotes - 1), clamp(vel, 0, 127), 0);
	v.kill = 0;
	if (!playing)
		for (int c = 0; c < kCcs; c++)
			v.cc[c] = song->ccVolts(i, c, b()[Song::cc(i, c, CC_VALUE)]);
}

void Engine::previewOff(int i) {
	if (i >= 0 && i < kInstruments && voices[i].owner < 0)
		gateOff(voices[i]);
}

// A gate at the recording input plays a note at once and sends it off to be written at the nearest step.
void Engine::record() {
	const uint8_t* j = b() + Song::PROJ;
	const bool was = recIn.high, rise = recIn.rise(in.in[j[PROJ_REC_GATE] & 3]);
	const bool fall = was && !recIn.high;
	Track& t = tracks[armed];
	if (!playing || !t.on || t.phrase >= kPhrases || !(rise || fall))
		return;
	const int ticks = b()[Song::groove(t.groove, t.row % song->grooveLength(t.groove))];
	const bool late = t.wait * 2 < ticks; // nearer to the next step
	int phraseNo = t.phrase, row = t.row;
	if (late && ++row >= kSteps) {
		row = 0;
		if (mode != PLAY_PHRASE) { // look where the track will be then
			const Track kept = t;
			nextPhrase(t, 0);
			phraseNo = t.phrase;
			t = kept;
		}
	}
	Voice& v = voices[recInst];
	if (fall) {
		if (recPhrase < 0)
			return;
		if (v.owner == armed && !b()[Song::inst(recInst, INST_GATE)]) {
			gateOff(v);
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
	const int k = j[PROJ_REC_PITCH] & 3, octaves = j[PROJ_REC_RANGE];
	const float want = kMiddleC + (octaves ? input01(k) * octaves : inputVolts(k)) * 12.f;
	const int note = clamp<int>(song->quantize(clamp(want, -200.f, 400.f)), 0, kNotes - 1);
	const int vel = j[PROJ_REC_VEL] == kNone ? 100 : roundInt(input01(j[PROJ_REC_VEL] & 3) * 127.);
	const Recorded r = {(uint8_t) phraseNo, (uint8_t) row, (uint8_t) note, (uint8_t) vel, (uint8_t) recInst};
	if (listener)
		listener->onRecorded(r);
	recPhrase = phraseNo;
	recRow = row;
	t.note = note;
	t.inst = recInst;
	if (late)
		t.skip = row;
	trigger(v, armed, transposed(t, note), vel, 0);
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
			if (m[5] != LFO_FREE && s.t <= dt)
				s.phase = 0.;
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
	pitch += v.tableTsp + v.tableCmdTsp + (v.arpStep == 1 ? v.arpX : v.arpStep == 2 ? v.arpY : 0);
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
	v.out[CH_PITCH] = clamp((pitch - kMiddleC) / 12.f, -10.f, 10.f);
	if (v.gap > 0) {
		v.gap--;
		v.out[CH_GATE] = 0.f;
	}
	else
		v.out[CH_GATE] = v.gate ? 10.f : 0.f;
	v.high = v.out[CH_GATE] > 0.f;
	v.out[CH_VEL] = clamp(vel, 0.f, 1.f) * 10.f;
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
	if (armed >= 0)
		record();
	const double length = tickLength();
	transport();
	for (Voice& v : voices)
		render(v, 1. / length);

	lanePhase -= 1.;
	if (lanePhase <= 0.) {
		lanePhase += length / 2.;
		LaneRow row;
		bool any = playing;
		for (int i = 0; i < kInstruments; i++) {
			row.level[i] = voices[i].level;
			row.pitch[i] = voices[i].out[CH_PITCH];
			row.trig[i] = voices[i].trig;
			row.gate[i] = voices[i].gate;
			any = any || voices[i].level > .01f;
		}
		if (any && listener)
			listener->onLane(row);
	}
}

} // namespace zhamba
