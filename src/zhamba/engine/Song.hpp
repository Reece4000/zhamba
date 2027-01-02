// The song: one flat block of bytes, so that an edit, an undo step and a message to the audio
// thread are all the same thing: some bytes at an offset. Nothing in here knows about Rack.
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace zhamba {

enum {
	kTracks = 8,
	kInstruments = 12,
	kSongRows = 256,
	kChains = 255,
	kPhrases = 255,
	kTables = 32,
	kGrooves = 32,
	kSteps = 16,
	kColumns = 3,  // commands on a step
	kCcs = 5,      // MOD, then CC1 to CC4
	kMods = 3,
	kVoices = 8,   // of an instrument: as many as there are tracks
	kNotes = 120,  // C-0 to B-9
	kMiddleC = 48, // C-4, 0 V
};

const uint8_t kNone = 255;
const uint8_t kOff = 254; // in the note column: note off

// Ids are stored in memory only: a saved song has the commands' names.
enum Command : uint8_t {
	CMD_NONE, CMD_ARP, CMD_CC1, CMD_CC2, CMD_CC3, CMD_CC4, CMD_CHA, CMD_CHD, CMD_DEL, CMD_GRV, CMD_HLD, CMD_HOP, CMD_IFH, CMD_INP, CMD_INS, CMD_JMP,
	CMD_KIL, CMD_MOD, CMD_NTE, CMD_OFS, CMD_REP, CMD_RET, CMD_REV, CMD_RND, CMD_SLD, CMD_TBL, CMD_TMP, CMD_TSP, CMD_VEL, CMD_VIB,
	kCommands
};
const char* commandName(int command);
int commandByName(const std::string& name); // 0 if there is none
uint8_t commandMax(int command);            // the largest value it takes
bool commandReadsSource(int command);       // its first digit is a source
uint8_t commandDigitMax(int command);       // and this is the largest second digit of such a command

// The chord that a step's commands make of its note: CHD names one, and every OFS adds up to two notes. Returns how many notes there
// are, and how far each is above the written one, lowest first; 0 if the step says nothing about it. There is room for kVoices.
int chordOf(const uint8_t* commands, const uint8_t* values, int* above);
const char* chordName(int value); // of a CHD, without its inversion
inline int chordInversion(int value) { return value >> 4 & 3; }

// The sources, by the digit that a command calls them by: 0 to 7 are the tracks and A to D the inputs. The other four are what
// the logic centre makes of X and Y, two sources that its knobs choose.
enum Source : uint8_t { SOURCE_MIN = 8, SOURCE_MAX = 9, SOURCE_A = 10, SOURCE_DIFF = 14, SOURCE_HELD = 15, kSources = 16 };
enum Result : uint8_t { RESULT_MIN, RESULT_MAX, RESULT_DIFF, RESULT_HELD, kResults };
enum { kFirstX = 4, kFirstY = 0 }; // what X and Y are at first: in most songs a melody and the kick
inline bool isTrack(int source) { return source < kTracks; }
inline bool isInput(int source) { return source >= SOURCE_A && source < SOURCE_A + 4; }
inline int resultOf(int source) { return source < SOURCE_A ? source - SOURCE_MIN : source - SOURCE_DIFF + RESULT_DIFF; }
inline int sourceOf(int result) { return result < RESULT_DIFF ? SOURCE_MIN + result : SOURCE_DIFF + result - RESULT_DIFF; }
// RND and REP turn the digit too: from a track to other tracks, from an input to other inputs, from a result to other results.
uint8_t amongItsKind(int written, int turned); // the digit that was written, the whole value as it is now

struct Scale {
	const char* name;
	uint16_t mask; // bit 0 is the key
};
enum { kScales = 14 };
extern const Scale kScaleList[kScales];

enum ModType : uint8_t { MOD_OFF, MOD_AHD, MOD_ADSR, MOD_LFO, kModTypes };
enum ModDest : uint8_t { DEST_PITCH, DEST_VEL, DEST_MOD, DEST_CC1, DEST_CC2, DEST_CC3, DEST_CC4, kModDests };
enum LfoShape : uint8_t { LFO_SIN, LFO_TRI, LFO_DOWN, LFO_UP, LFO_SQR, LFO_RND, kLfoShapes };
enum LfoTrig : uint8_t { LFO_FREE, LFO_RETRIG, LFO_ONCE, kLfoTrigs };
enum ClockRate : uint8_t { CLOCK_4, CLOCK_8, CLOCK_12, CLOCK_24, kClockRates }; // pulses a quarter note
enum RunMode : uint8_t { RUN_TRIGGER, RUN_GATE, kRunModes };

// Bytes of an instrument.
enum {
	INST_NAME = 0, // 8 characters
	INST_TRANSPOSE = 8,
	INST_GATE = 9, // ticks, 0 holds until the next note
	INST_TABLE = 10,
	INST_TABLE_SPEED = 11, // ticks a row, 0 is one row a note
	INST_ARP_SPEED = 12,
	INST_VEL = 13, // what VEL does after the gate: 0 holds, 1 is 0 V
	INST_VOICES = 14, // how many notes sound at once, or 0: as many as there are tracks that play it
	INST_LAST = INST_VOICES,
	INST_CC = 16, // five times: name (6), range, value
	CC_SIZE = 8,
	CC_RANGE = 6,
	CC_VALUE = 7,
	INST_MODS = 56, // three times: type, destination, amount, four values
	MOD_SIZE = 8,
	kInstrumentSize = 96,
};
// Bytes of the project.
enum {
	PROJ_TEMPO = 0, // two bytes, high first
	PROJ_TRANSPOSE = 2,
	PROJ_KEY = 3,
	PROJ_SCALE = 4,
	PROJ_CLOCK = 5,
	PROJ_RUN = 6,
	PROJ_RANGE = 7, // four inputs: 0 is 0 to 10 V, 1 is -5 to 5 V
	PROJ_REC_PITCH = 11,
	PROJ_REC_GATE = 12,
	PROJ_REC_VEL = 13,
	PROJ_PREVIEW = 14,
	PROJ_THEME = 15,
	PROJ_REC_RANGE = 16, // 0 is V/OCT, or octaves over the input's range
	PROJ_QUANTIZE = 17,  // what a cued chain waits for in live mode: 0 is the end of the chain that plays, or a number of steps
	PROJ_LAST = PROJ_QUANTIZE,
	kProjectSize = 32,
};
enum { kMinTempo = 20, kMaxTempo = 300 };

extern const char kNameCharacters[44]; // what the names of instruments and CCs are made of

struct Song {
	enum {
		SONG = 0,
		CHAIN = SONG + kSongRows * kTracks,
		PHRASE = CHAIN + kChains * kSteps * 2,
		TABLE = PHRASE + kPhrases * kSteps * 9,
		GROOVE = TABLE + kTables * kSteps * 8,
		INST = GROOVE + kGrooves * kSteps,
		PROJ = INST + kInstruments * kInstrumentSize,
		SIZE = PROJ + kProjectSize,
	};
	uint8_t b[SIZE];

	Song() { clear(); }
	void clear();
	bool operator==(const Song& o) const { return std::memcmp(b, o.b, SIZE) == 0; }

	// Where things are.
	static int row(int row, int track) { return SONG + row * kTracks + track; }
	static int chain(int chain, int row) { return CHAIN + (chain * kSteps + row) * 2; } // phrase, transpose
	static int step(int phrase, int row) { return PHRASE + (phrase * kSteps + row) * 9; } // note, velocity, instrument, three commands
	static int table(int table, int row) { return TABLE + (table * kSteps + row) * 8; } // transpose, velocity, three commands
	static int groove(int groove, int row) { return GROOVE + groove * kSteps + row; }
	static int inst(int i, int field = 0) { return INST + i * kInstrumentSize + field; }
	void countVoices(uint8_t* of) const; // how many each instrument has
	static int cc(int i, int c, int field) { return inst(i, INST_CC + c * CC_SIZE + field); }
	static int mod(int i, int k, int field) { return inst(i, INST_MODS + k * MOD_SIZE + field); }
	static int proj(int field) { return PROJ + field; }

	int tempo() const { return b[PROJ] * 256 + b[PROJ + 1]; }
	void setTempo(int bpm) { b[PROJ] = (uint8_t) (bpm >> 8); b[PROJ + 1] = (uint8_t) bpm; }
	int grooveLength(int groove) const;
	float ccVolts(int inst, int cc, int value) const;
	int quantize(float note) const; // to the nearest note of the song's scale, the lower one of two

	// Brings every byte into its range, so that nothing read from a file can surprise the engine.
	void sanitize();

	// A saved song is text, a line for each thing that isn't empty.
	std::vector<std::string> save() const;
	bool load(const std::vector<std::string>& lines); // false, and the song untouched, if it isn't a song
};

inline int s8(uint8_t v) { return (int8_t) v; }
std::string noteName(uint8_t note);

} // namespace zhamba
