// What the eight keys do: moving about, editing, selecting, playing. It knows nothing of drawing, of Rack or of where a key
// press comes from. It runs in the screen's thread.
#pragma once
#include "Document.hpp"
#include <string>

namespace zhamba {

enum Key { KEY_LEFT, KEY_DOWN, KEY_UP, KEY_RIGHT, KEY_SHIFT, KEY_OPTION, KEY_EDIT, KEY_PLAY, kKeys };
enum ScreenId { SCREEN_SONG, SCREEN_CHAIN, SCREEN_PHRASE, SCREEN_INST, SCREEN_TABLE, SCREEN_PROJECT, SCREEN_GROOVE, SCREEN_MODS, kScreens };
enum { kThemes = 6 };
extern const char* const kThemeNames[kThemes];

// Characters of the screen's small typeface that ASCII doesn't have.
#define ZH_LEFT "\1"
#define ZH_RIGHT "\2"
#define ZH_UP "\3"
#define ZH_DOWN "\4"
#define ZH_PLUSMINUS "\5"

class Editor {
public:
	enum Kind { CHAIN, PHRASE, NOTE, VEL, INST, CMD, VALUE, TSP, TICKS, kKinds };
	struct Cell {
		int off;
		Kind kind;
	};
	// A value on INST, MODS or PROJECT.
	struct Field {
		enum Type { CHAR, TRANSPOSE, GATE, TABLE, NUMBER, LIST, TEMPO, AMOUNT, REC_VEL, QUANTIZE, NEW_SONG };
		int off;
		Type type;
		const char* label;
		int x; // where it is on the screen, so that up and down go to the nearest
		int min, max, def;
		const char* const* list;
		int cc; // of a CC's field, or -1
	};
	typedef std::vector<std::vector<Field>> Fields;
	struct Cursor {
		int row = 0, col = 0;
	};
	struct Box {
		int r0, c0, r1, c1;
	};

	Document& doc;
	// Takes the messages to the player. The song has to be handed over first (Document::sync).
	std::function<void(const Message&)> send;

	explicit Editor(Document& d) : doc(d) {}

	// ---- Keys. The time is in seconds, from any start.
	void keyDown(Key k, double now);
	void keyUp(Key k);
	void keyRepeat(Key k); // an arrow that is still down
	void releaseAll();
	bool isHeld(Key k) const { return held >> k & 1; }

	// ---- From outside.
	void setPlaying(bool isPlaying, PlayMode m) {
		playing = isPlaying;
		mode = m;
	}
	void write(const Recorded& r) { doc.write(r); }
	void songReplaced();                   // after undo, redo, or opening a patch
	void putCursor(ScreenId s, int row, int col); // where it was when the patch was saved
	void reset();                          // back to the first cell of the first screen
	void go(ScreenId to);
	void clickCell(int row, int col);
	void clickInstrument(int i);

	// ---- For the screen.
	ScreenId screen = SCREEN_SONG;
	Cursor cursors[kScreens];
	int songTop = 0;
	int track = 0, chain = 0, phrase = 0, inst = 0, table = 0, groove = 0;
	int muted = 0, armed = -1;
	bool live = false; // on SONG, PLAY starts and stops single tracks
	uint32_t seed = 1; // for what is filled in at random
	int sourceX = kFirstX, sourceY = kFirstY; // where the logic centre's knobs are
	bool picking = false;
	int pickX = 0, pickY = 0;

	Cursor& cursor() { return cursors[screen]; }
	const Cursor& cursor() const { return cursors[screen]; }
	bool isGrid() const { return isGrid(screen); }
	static bool isGrid(ScreenId s) { return s != SCREEN_INST && s != SCREEN_MODS && s != SCREEN_PROJECT; }
	int rows() const;
	int columns() const;
	Cell cell(int row, int col) const;
	Fields fields() const;
	Field field() const;
	bool hasSelection() const { return selecting; }
	Box selection() const;
	static int leadsTo(ScreenId from, Key arrow); // where Shift and an arrow go, or -1
	static int pickColumns();
	static const char* const* pickColumn(int x); // its heading, then its commands, then null
	std::string info() const;                    // the line at the foot: what the cursor is on, or what the keys do now
	std::string place() const;                   // the track, where nothing else on the screen tells it
	std::string fieldText(const Field& f) const;

private:
	int held = 0;
	bool playing = false;
	PlayMode mode = PLAY_SONG;
	bool selecting = false, selFresh = false;
	bool cloned = false, copied = false; // since Shift went down
	std::vector<uint8_t> instrument;     // the one that was copied
	int selMode = 0;
	bool leaving = false;      // Option is down and has copied the selection, which ends when it comes up
	struct Filling {           // what Option and the arrows do to a selection of notes
		bool on = false;       // it has begun: what was there is in the clipboard
		int spacing = -1;      // in kSpacings
		uint8_t note = kMiddleC, vel = 100, inst = 0; // that it is filled with
		uint8_t notes[kSteps]; // that are moved up and down at random
	} filling;
	int leftFrom = -1;         // the track that Left has moved away from
	bool rowSent = false;      // and Play has come: it moves no further
	Box sel = {0, 0, 0, 0};
	struct Copied {
		Kind kind;
		uint8_t value;
	};
	std::vector<std::vector<Copied>> clipboard;
	bool fresh = false; // Edit has just filled an empty cell: with Option it becomes a note off
	size_t freshAt = 0;
	Edit filled; // what that changed
	int last[kKinds] = {0, 0, kMiddleC, 100, 0, CMD_ARP, 0, 0, 6}; // what was used last, by kind
	int lastOf = CMD_ARP; // the command that the last value was for
	bool muteHeld = false;
	int muteBefore = 0, soloBefore = -1, solo = -1;
	int pickOff = 0, pickWas = 0;
	bool previewing = false;
	bool wiping = false;
	double now = 0., tapped = -1e9;
	int tapCell = -1;

	uint8_t at(int off) const { return doc.get(off); }
	void set(int off, int v) { doc.set(off, (uint8_t) v); }
	void message(Message::Type t, int a = 0, int b = 0, int c = 0, int d = 0, int e = 0);
	void press(Key k);
	void arrow(Key k, bool repeated);
	void move(int dx, int dy);
	void scroll();
	void follow();
	void pointInst();
	void jump(int dx, int dy);
	void edit();
	void fill();
	void unfresh();
	void insertCommand(int off);
	void fit(int off, int was = -1);
	int stepped(const Cell& c, int dx, int dy) const;
	void swing(int row, int dy);
	void insertNote(int off);
	void change(int dx, int dy);
	void changeField(int dx, int dy);
	void cut();
	void clear(const Cell& c);
	void mendGroove();
	void select();
	void copy(const Box& b);
	void copy() { copy(selection()); }
	void paste();
	bool movesSelection() const;
	void shift(int dx, int dy);
	void interpolate();
	bool canFill() const;
	void fillSelection(int dx, int dy);
	int any(int n); // 0 to n - 1
	void endSelection();
	void soloSide(int dx);
	void toggleLive();
	void playRow();
	void clone();
	void cloneDeeper();
	void cloneInstrument(int from, int to);
	void newSong();
	void startAfresh();
	int unused(Kind k, int off) const;
	bool isEmpty(int off, int size) const;
	void copyBytes(int from, int to, int n);
	void preview();
	void previewStep();
	void stopPreview();
	void sendMute() { message(Message::MUTE, muted); }
	void play(bool song);
	void toggleArm();
	void startPick(int off, int cmd);
	void movePick(int dx, int dy);
	void endPick();
	std::string describe(int cmd, int value) const;
	std::string sourceName(int source) const;
	std::string sourceIs(int source, bool inverted, const char* when, const char* unless) const;
	std::string instName(int i) const;
	std::string ccName(int c) const;
};

} // namespace zhamba
