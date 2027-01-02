// The song as the screen's thread sees it, and its edits. Everything that changes the song is a list of changed bytes, so one
// edit is one undo step however much it touches, and playing, saving and undoing need nothing of their own.
#pragma once
#include "Player.hpp"
#include <algorithm>
#include <functional>
#include <vector>

namespace zhamba {

struct Change {
	uint16_t offset;
	uint8_t before, after;
};
typedef std::vector<Change> Edit;
static_assert(Song::SIZE <= 65536, "an offset fits in two bytes");

class Document {
public:
	// Called with every finished edit: the plugin puts it into Rack's own history. A recorded note is an edit of its own, and joins the
	// one before it there.
	std::function<void(const Edit&, bool recorded)> onEdit;

	const Song& song() const { return current; }
	uint8_t get(int offset) const { return current.b[offset]; }
	void set(int offset, uint8_t value);
	void write(const Recorded& note);
	void replace(const Song& song); // as one edit
	void finish();                  // what was set since the last call is one edit
	bool isOpen() const { return !open.empty(); }
	void takeBack(size_t length); // undoes the open edit down to its first changes
	size_t openLength() const { return open.size(); }
	Edit since(size_t length) const { return Edit(open.begin() + std::min(length, open.size()), open.end()); }

	// Redo and undo. An edit that is still open is taken back first, and onEdit isn't called: the history is busy.
	void apply(const Edit& edit, bool forward);
	void load(const Song& song);                // a patch was opened: not an edit

	// Hands the song to the player if it has changed. Call it once a frame, and before a message that depends on an edit.
	void sync(Player& player);

private:
	void close(bool recorded);

	Song current;
	Edit open;
	bool dirty = true;
};

} // namespace zhamba
