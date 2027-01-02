#include "Song.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace zhamba {

static const char* const kNames[kCommands] = {"---", "ARP", "CC1", "CC2", "CC3", "CC4", "CHA", "CHD", "DEL", "GRV", "HLD", "HOP", "IFH", "INP", "INS", "JMP",
	"KIL", "MOD", "NTE", "OFS", "REP", "RET", "REV", "RND", "SLD", "TBL", "TMP", "TSP", "VEL", "VIB"};
static const char* const kNoteNames[12] = {"C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"};

const Scale kScaleList[kScales] = {{"CHROMATIC", 0xfff}, {"MAJOR", 0xab5}, {"MINOR", 0x5ad}, {"DORIAN", 0x6ad}, {"PHRYGIAN", 0x5ab}, {"LYDIAN", 0xad5},
	{"MIXOLYDIAN", 0x6b5}, {"LOCRIAN", 0x56b}, {"HARM MINOR", 0x9ad}, {"MELO MINOR", 0xaad}, {"PENTA MAJOR", 0x295}, {"PENTA MINOR", 0x4a9}, {"BLUES", 0x4e9},
	{"WHOLE TONE", 0x555}};

const char* commandName(int c) { return kNames[c >= 0 && c < kCommands ? c : 0]; }
int commandByName(const std::string& name) {
	for (int i = 1; i < kCommands; i++)
		if (name == kNames[i])
			return i;
	return 0;
}
uint8_t commandMax(int c) {
	switch (c) {
		case CMD_VEL:
		case CMD_CHD: return 127;
		case CMD_INS: return kInstruments - 1;
		case CMD_TBL: return kTables - 1;
		case CMD_GRV: return kGrooves - 1;
		default: return 255;
	}
}
bool commandReadsSource(int c) { return c == CMD_HLD || c == CMD_IFH || c == CMD_INP || c == CMD_JMP || c == CMD_NTE || c == CMD_REV; }
uint8_t commandDigitMax(int c) { return c == CMD_NTE ? 9 : c == CMD_JMP ? 15 : 1; }

uint8_t amongItsKind(int from, int turned) {
	const int by = (turned >> 4) - from;
	const int to = isTrack(from) ? (from + by) & (kTracks - 1) : isInput(from) ? SOURCE_A + ((from - SOURCE_A + by) & 3) : sourceOf((resultOf(from) + by) & (kResults - 1));
	return (uint8_t) (to << 4 | (turned & 15));
}

// The chords of CHD: those of Lodo in its order, and eleven more. The first digit has two bits for the inversion and one for the second
// list of sixteen.
static const struct {
	const char* name;
	signed char notes[6];
} kChords[32] = {
	{"major", {0, 4, 7}}, {"minor", {0, 3, 7}}, {"diminished", {0, 3, 6}}, {"augmented", {0, 4, 8}}, {"sus2", {0, 2, 7}}, {"sus4", {0, 5, 7}},
	{"major 7", {0, 4, 7, 11}}, {"minor 7", {0, 3, 7, 10}}, {"dominant 7", {0, 4, 7, 10}}, {"diminished 7", {0, 3, 6, 9}}, {"minor 7 b5", {0, 3, 6, 10}},
	{"add 9", {0, 4, 7, 14}}, {"minor add 9", {0, 3, 7, 14}}, {"6", {0, 4, 7, 9}}, {"minor 6", {0, 3, 7, 9}}, {"major 9", {0, 4, 7, 11, 14}},
	{"minor 9", {0, 3, 7, 10, 14}}, {"dominant 9", {0, 4, 7, 10, 14}}, {"6/9", {0, 4, 7, 9, 14}}, {"minor 6/9", {0, 3, 7, 9, 14}}, {"power", {0, 7, 12}},
	{"minor 11", {0, 3, 7, 10, 14, 17}}, {"7 sus4", {0, 5, 7, 10}}, {"minor major 7", {0, 3, 7, 11}}, {"7 b9", {0, 4, 7, 10, 13}}, {"7 #9", {0, 4, 7, 10, 15}},
	{"major 7 #11", {0, 4, 7, 11, 18}}, {"13", {0, 4, 7, 10, 14, 21}}, {"fourths", {0, 5, 10, 15}}, {"fifths", {0, 7, 14}}, {"octave", {0, 12}}, {"two octaves", {0, 12, 24}},
};
static int chordIndex(int value) { return (value & 15) + (value >> 2 & 16); }
const char* chordName(int value) { return kChords[chordIndex(value)].name; }

int chordOf(const uint8_t* commands, const uint8_t* values, int* above) {
	int n = 0;
	bool says = false;
	auto add = [&](int note) {
		if (n < kVoices && std::find(above, above + n, note) == above + n)
			above[n++] = note;
	};
	for (int j = 0; j < kColumns; j++)
		if (commands[j] == CMD_CHD) { // of two, the one further right
			const signed char* notes = kChords[chordIndex(values[j])].notes;
			for (n = 0; n < 6 && (!n || notes[n]); n++)
				above[n] = notes[n];
			for (int i = chordInversion(values[j]); i > 0; i--) { // the lowest note goes up an octave
				above[0] += 12;
				std::sort(above, above + n);
			}
			says = true;
		}
	if (!n)
		above[n++] = 0;
	for (int j = 0; j < kColumns; j++)
		if (commands[j] == CMD_OFS) {
			if (values[j] >> 4)
				add(values[j] >> 4);
			if (values[j] & 15)
				add(values[j] & 15);
			says = true;
		}
	std::sort(above, above + n);
	n = (int) (std::unique(above, above + n) - above); // an inversion can lift an octave onto another
	return says ? n : 0;
}

std::string noteName(uint8_t n) {
	if (n == kOff)
		return "OFF";
	if (n >= kNotes)
		return "---";
	return kNoteNames[n % 12] + std::to_string(n / 12);
}

void Song::clear() {
	std::memset(b, 0, SIZE);
	std::memset(b + SONG, kNone, kSongRows * kTracks);
	for (int i = 0; i < kChains * kSteps; i++)
		b[CHAIN + i * 2] = kNone;
	for (int i = 0; i < kPhrases * kSteps; i++)
		std::memset(b + PHRASE + i * 9, kNone, 3);
	for (int i = 0; i < kTables * kSteps; i++)
		b[TABLE + i * 8 + 1] = kNone;
	std::memset(b + GROOVE, kNone, kGrooves * kSteps);
	for (int g = 0; g < kGrooves; g++)
		b[groove(g, 0)] = b[groove(g, 1)] = 6;
	for (int i = 0; i < kInstruments; i++) {
		std::memset(b + inst(i, INST_NAME), ' ', 8);
		b[inst(i, INST_TABLE)] = (uint8_t) i;
		b[inst(i, INST_TABLE_SPEED)] = b[inst(i, INST_ARP_SPEED)] = 1;
		for (int c = 0; c < kCcs; c++)
			std::memset(b + cc(i, c, 0), ' ', 6);
		for (int k = 0; k < kMods; k++) {
			b[mod(i, k, 1)] = (uint8_t) k;
			b[mod(i, k, 2)] = 127;
		}
	}
	setTempo(120);
	b[proj(PROJ_REC_GATE)] = 1;
	b[proj(PROJ_REC_VEL)] = kNone;
	b[proj(PROJ_PREVIEW)] = 1;
}

int Song::grooveLength(int g) const {
	int n = 0;
	while (n < kSteps && b[groove(g, n)] != kNone)
		n++;
	return n ? n : 1;
}

float Song::ccVolts(int i, int c, int value) const { return value / 255.f * 10.f - (b[cc(i, c, CC_RANGE)] ? 5.f : 0.f); }

int Song::quantize(float note) const {
	const int mask = kScaleList[b[proj(PROJ_SCALE)] % kScales].mask, key = b[proj(PROJ_KEY)];
	const int n = (int) std::floor(note + .5f);
	for (int d = 0; d < 12; d++)
		for (int s = -1; s <= 1; s += 2)
			if (mask >> ((((n + s * d - key) % 12) + 12) % 12) & 1)
				return n + s * d;
	return n;
}

static void cap(uint8_t& v, int max) {
	if (v > max)
		v = (uint8_t) max;
}
static void sanitizeCommands(uint8_t* c) {
	for (int j = 0; j < kColumns; j++, c += 2) {
		if (!c[0] || c[0] >= kCommands)
			c[0] = c[1] = 0;
		cap(c[1], commandMax(c[0]));
		if (commandReadsSource(c[0]) && (c[1] & 15) > commandDigitMax(c[0]))
			c[1] &= 0xf0;
	}
}
const char kNameCharacters[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+#./&";
static void sanitizeText(uint8_t* t, int n) {
	for (int i = 0; i < n; i++)
		if (t[i] >= 'a' && t[i] <= 'z')
			t[i] = (uint8_t) (t[i] - 32);
		else if (!t[i] || !std::strchr(kNameCharacters, t[i]))
			t[i] = ' ';
}

void Song::sanitize() {
	for (int i = 0; i < kPhrases * kSteps; i++) {
		uint8_t* s = b + PHRASE + i * 9;
		if (s[0] >= kNotes && s[0] != kOff)
			s[0] = kNone;
		if (s[1] > 127)
			s[1] = kNone;
		if (s[2] >= kInstruments)
			s[2] = kNone;
		sanitizeCommands(s + 3);
	}
	for (int i = 0; i < kTables * kSteps; i++) {
		if (b[TABLE + i * 8 + 1] > 127)
			b[TABLE + i * 8 + 1] = kNone;
		sanitizeCommands(b + TABLE + i * 8 + 2);
	}
	for (int g = 0; g < kGrooves; g++) {
		// a groove of nothing but zeros would never let time pass
		bool moves = false;
		for (int r = 0, n = grooveLength(g); r < n; r++)
			moves = moves || (b[groove(g, r)] && b[groove(g, r)] != kNone);
		if (!moves)
			b[groove(g, 0)] = 6;
	}
	for (int i = 0; i < kInstruments; i++) {
		uint8_t* p = b + inst(i);
		std::memset(p + INST_LAST + 1, 0, INST_CC - INST_LAST - 1); // not used yet
		cap(p[INST_VEL], 1);
		cap(p[INST_VOICES], kVoices);
		std::memset(p + INST_MODS + kMods * MOD_SIZE, 0, kInstrumentSize - INST_MODS - kMods * MOD_SIZE);
		sanitizeText(p + INST_NAME, 8);
		if (p[INST_TABLE] >= kTables)
			p[INST_TABLE] = kNone;
		if (!p[INST_ARP_SPEED])
			p[INST_ARP_SPEED] = 1;
		for (int c = 0; c < kCcs; c++) {
			sanitizeText(b + cc(i, c, 0), 6);
			cap(b[cc(i, c, CC_RANGE)], 1);
		}
		for (int k = 0; k < kMods; k++) {
			uint8_t* m = b + mod(i, k, 0);
			cap(m[0], kModTypes - 1);
			cap(m[1], kModDests - 1);
			if (m[2] == 128)
				m[2] = 129;
			if (m[0] == MOD_LFO) {
				cap(m[3], kLfoShapes - 1);
				if (!m[4])
					m[4] = 1;
				cap(m[5], kLfoTrigs - 1);
			}
		}
	}
	uint8_t* j = b + PROJ;
	setTempo(std::max<int>(kMinTempo, std::min<int>(kMaxTempo, tempo())));
	cap(j[PROJ_KEY], 11);
	cap(j[PROJ_SCALE], kScales - 1);
	cap(j[PROJ_CLOCK], kClockRates - 1);
	cap(j[PROJ_RUN], kRunModes - 1);
	for (int k = 0; k < 4; k++)
		cap(j[PROJ_RANGE + k], 1);
	cap(j[PROJ_REC_PITCH], 3);
	cap(j[PROJ_REC_GATE], 3);
	if (j[PROJ_REC_VEL] > 3)
		j[PROJ_REC_VEL] = kNone;
	cap(j[PROJ_PREVIEW], 1);
	cap(j[PROJ_REC_RANGE], 5);
	std::memset(j + PROJ_LAST + 1, 0, kProjectSize - PROJ_LAST - 1);
}

// The most notes that a step can have. What another command makes of CHD isn't known before it plays.
static int mostNotes(const uint8_t* c) {
	uint8_t commands[kColumns], values[kColumns];
	int above[kVoices], turned = 0;
	for (int j = 0; j < kColumns; j++) {
		commands[j] = c[j * 2];
		values[j] = c[j * 2 + 1];
		if ((commands[j] == CMD_RND || commands[j] == CMD_INP) && j && commands[j - 1] == CMD_CHD)
			turned = 6;
	}
	return std::max(1, std::max(turned, chordOf(commands, values, above)));
}

// An instrument whose VOICES is AUTO has one for each track that names it somewhere in the song, or as many as the largest chord has
// that the track plays. A step that names no instrument may be for any that its track has.
void Song::countVoices(uint8_t* of) const {
	struct Notes {
		uint8_t of[kInstruments], any;
	};
	std::vector<Notes> phrases(kPhrases);
	std::vector<bool> looked(kPhrases);
	int sum[kInstruments] = {};
	for (int t = 0; t < kTracks; t++) {
		Notes most = Notes();
		bool seen[256] = {};
		seen[kNone] = true;
		for (int r = 0; r < kSongRows; r++) {
			const int c = b[row(r, t)];
			if (seen[c])
				continue;
			seen[c] = true;
			for (int k = 0; k < kSteps && b[chain(c, k)] != kNone; k++) {
				const int p = b[chain(c, k)];
				Notes& in = phrases[p];
				if (!looked[p]) {
					looked[p] = true;
					bool chords[kColumns] = {};
					for (const uint8_t *s = b + step(p, 0), *end = s + kSteps * 9; s < end; s += 9) {
						int n = mostNotes(s + 3), inst = s[2];
						for (int j = 0; j < kColumns; j++) {
							chords[j] = chords[j] || s[3 + j * 2] == CMD_CHD;
							if (chords[j] && s[3 + j * 2] == CMD_REP) // it goes through them
								in.any = 6;
							if (s[3 + j * 2] == CMD_INS)
								inst = s[4 + j * 2];
						}
						uint8_t& to = inst < kInstruments ? in.of[inst] : in.any;
						if (inst < kInstruments || n > 1)
							to = (uint8_t) std::max<int>(to, n);
						if (s[2] < kInstruments) // INS hasn't been there for every note, when a condition cuts it off
							in.of[s[2]] = std::max<uint8_t>(in.of[s[2]], 1);
					}
				}
				for (int i = 0; i < kInstruments; i++)
					most.of[i] = std::max(most.of[i], in.of[i]);
				most.any = std::max(most.any, in.any);
			}
		}
		for (int i = 0; i < kInstruments; i++)
			if (most.of[i])
				sum[i] += std::max(most.of[i], most.any);
	}
	for (int i = 0; i < kInstruments; i++) {
		const int fixed = b[inst(i, INST_VOICES)];
		of[i] = (uint8_t) std::max(1, std::min<int>(fixed ? fixed : sum[i], kVoices));
	}
}

// ---- Text.

static std::string hex(uint8_t v) {
	char s[4];
	std::snprintf(s, sizeof s, "%02X", v);
	return s;
}
static std::string digit(int v) { return std::string(1, "0123456789ABCDEF"[v & 15]); }
static std::string hexOr(uint8_t v) { return v == kNone ? "--" : hex(v); }
static bool readHex(const std::string& s, uint8_t& v) {
	if (s == "--") {
		v = kNone;
		return true;
	}
	if (s.empty() || s.size() > 2 || s.find_first_not_of("0123456789ABCDEFabcdef") != std::string::npos)
		return false;
	v = (uint8_t) std::strtol(s.c_str(), nullptr, 16);
	return true;
}
static bool readNote(const std::string& s, uint8_t& v) {
	v = kNone;
	if (s == "---")
		return true;
	if (s == "OFF") {
		v = kOff;
		return true;
	}
	if (s.size() != 3 || s[2] < '0' || s[2] > '9')
		return false;
	for (int i = 0; i < 12; i++)
		if (s.compare(0, 2, kNoteNames[i]) == 0) {
			v = (uint8_t) (i + 12 * (s[2] - '0'));
			return true;
		}
	return false;
}
static std::string commandsText(const uint8_t* c) {
	int last = kColumns - 1;
	while (last >= 0 && !c[last * 2])
		last--;
	std::string s;
	for (int j = 0; j <= last; j++)
		s += std::string(" ") + commandName(c[j * 2]) + " " + hex(c[j * 2 + 1]);
	return s;
}
static void readCommands(std::istringstream& in, uint8_t* c) {
	std::string name, value;
	for (int j = 0; j < kColumns && in >> name >> value; j++) {
		uint8_t v = 0;
		readHex(value, v);
		const int k = commandByName(name); // one that this version doesn't know is left out
		c[j * 2] = (uint8_t) k;
		c[j * 2 + 1] = k ? v : 0;
	}
}
static std::string text(const uint8_t* t, int n) { return "\"" + std::string((const char*) t, n) + "\""; }
// Reads "text" into n characters, filled up with spaces.
static bool readText(std::istringstream& in, uint8_t* t, int n) {
	std::string s;
	in >> std::ws;
	if (in.get() != '"' || !std::getline(in, s, '"'))
		return false;
	s.resize(n, ' ');
	std::memcpy(t, s.data(), n);
	return true;
}

std::vector<std::string> Song::save() const {
	static const Song blank;
	std::vector<std::string> out;
	auto differs = [&](int off, int n) { return std::memcmp(b + off, blank.b + off, n) != 0; };
	auto bytes = [&](int off, int n) {
		std::string s;
		for (int i = 0; i < n; i++)
			s += " " + hex(b[off + i]);
		return s;
	};
	out.push_back("ZHAMBA 1");
	out.push_back("TEMPO " + std::to_string(tempo()));
	out.push_back("PROJECT" + bytes(PROJ + PROJ_TRANSPOSE, PROJ_LAST + 1 - PROJ_TRANSPOSE));
	for (int r = 0; r < kSongRows; r++)
		if (differs(row(r, 0), kTracks)) {
			std::string s = "SONG " + hex((uint8_t) r);
			for (int t = 0; t < kTracks; t++)
				s += " " + hexOr(b[row(r, t)]);
			out.push_back(s);
		}
	for (int c = 0; c < kChains; c++)
		for (int r = 0; r < kSteps; r++)
			if (differs(chain(c, r), 2))
				out.push_back("CHAIN " + hex((uint8_t) c) + " " + hex((uint8_t) r) + " " + hexOr(b[chain(c, r)]) + " " + hex(b[chain(c, r) + 1]));
	for (int p = 0; p < kPhrases; p++)
		for (int r = 0; r < kSteps; r++)
			if (differs(step(p, r), 9)) {
				const uint8_t* s = b + step(p, r);
				out.push_back("PHRASE " + hex((uint8_t) p) + " " + hex((uint8_t) r) + " " + noteName(s[0]) + " " + hexOr(s[1]) + " " + hexOr(s[2]) + commandsText(s + 3));
			}
	for (int t = 0; t < kTables; t++)
		for (int r = 0; r < kSteps; r++)
			if (differs(table(t, r), 8)) {
				const uint8_t* s = b + table(t, r);
				out.push_back("TABLE " + hex((uint8_t) t) + " " + hex((uint8_t) r) + " " + hex(s[0]) + " " + hexOr(s[1]) + commandsText(s + 2));
			}
	for (int g = 0; g < kGrooves; g++)
		if (differs(groove(g, 0), kSteps)) {
			std::string s = "GROOVE " + hex((uint8_t) g);
			for (int r = 0; r < kSteps; r++)
				s += " " + hexOr(b[groove(g, r)]);
			out.push_back(s);
		}
	for (int i = 0; i < kInstruments; i++) {
		const std::string n = " " + digit(i) + " ";
		if (differs(inst(i, 0), INST_LAST + 1))
			out.push_back("INST" + n + text(b + inst(i, INST_NAME), 8) + bytes(inst(i, INST_TRANSPOSE), INST_LAST + 1 - INST_TRANSPOSE));
		for (int c = 0; c < kCcs; c++)
			if (differs(cc(i, c, 0), CC_SIZE))
				out.push_back("CC" + n + digit(c) + " " + text(b + cc(i, c, 0), 6) + bytes(cc(i, c, CC_RANGE), 2));
		for (int k = 0; k < kMods; k++)
			if (differs(mod(i, k, 0), MOD_SIZE))
				out.push_back("MOD" + n + digit(k) + bytes(mod(i, k, 0), MOD_SIZE));
	}
	return out;
}

bool Song::load(const std::vector<std::string>& lines) {
	if (lines.empty() || lines[0].compare(0, 7, "ZHAMBA ") != 0)
		return false;
	Song s;
	for (size_t i = 1; i < lines.size(); i++) {
		std::istringstream in(lines[i]);
		std::string kind, w;
		in >> kind;
		// numbers follow in hexadecimal; a line that makes no sense is left out
		auto index = [&](int count) {
			uint8_t v;
			return in >> w && w != "--" && readHex(w, v) && v < count ? (int) v : -1;
		};
		auto bytes = [&](int off, int n) {
			uint8_t v;
			for (int k = 0; k < n && in >> w; k++)
				if (readHex(w, v))
					s.b[off + k] = v;
		};
		if (kind == "TEMPO") {
			int bpm;
			if (in >> bpm)
				s.setTempo(std::max<int>(kMinTempo, std::min<int>(kMaxTempo, bpm)));
		}
		else if (kind == "PROJECT")
			bytes(PROJ + PROJ_TRANSPOSE, kProjectSize - PROJ_TRANSPOSE);
		else if (kind == "SONG") {
			const int r = index(kSongRows);
			if (r >= 0)
				bytes(row(r, 0), kTracks);
		}
		else if (kind == "CHAIN") {
			const int c = index(kChains), r = index(kSteps);
			if (c >= 0 && r >= 0)
				bytes(chain(c, r), 2);
		}
		else if (kind == "PHRASE") {
			const int p = index(kPhrases), r = index(kSteps);
			uint8_t n;
			if (p >= 0 && r >= 0 && in >> w && readNote(w, n)) {
				s.b[step(p, r)] = n;
				bytes(step(p, r) + 1, 2);
				readCommands(in, s.b + step(p, r) + 3);
			}
		}
		else if (kind == "TABLE") {
			const int t = index(kTables), r = index(kSteps);
			if (t >= 0 && r >= 0) {
				bytes(table(t, r), 2);
				readCommands(in, s.b + table(t, r) + 2);
			}
		}
		else if (kind == "GROOVE") {
			const int g = index(kGrooves);
			if (g >= 0)
				bytes(groove(g, 0), kSteps);
		}
		else if (kind == "INST") {
			const int n = index(kInstruments);
			if (n >= 0 && readText(in, s.b + inst(n, INST_NAME), 8))
				bytes(inst(n, INST_TRANSPOSE), INST_LAST + 1 - INST_TRANSPOSE);
		}
		else if (kind == "CC") {
			const int n = index(kInstruments), c = index(kCcs);
			if (n >= 0 && c >= 0 && readText(in, s.b + cc(n, c, 0), 6))
				bytes(cc(n, c, CC_RANGE), 2);
		}
		else if (kind == "MOD") {
			const int n = index(kInstruments), k = index(kMods);
			if (n >= 0 && k >= 0)
				bytes(mod(n, k, 0), MOD_SIZE);
		}
	}
	s.sanitize();
	*this = s;
	return true;
}

} // namespace zhamba
