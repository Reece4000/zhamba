#include "Document.hpp"

namespace zhamba {

void Document::set(int offset, uint8_t value) {
	if (offset < 0 || offset >= Song::SIZE || current.b[offset] == value)
		return;
	const Change c = {(uint16_t) offset, current.b[offset], value};
	open.push_back(c);
	current.b[offset] = value;
	dirty = true;
}

void Document::write(const Recorded& r) {
	if (r.phrase >= kPhrases || r.row >= kSteps)
		return;
	const int o = Song::step(r.phrase, r.row);
	if (r.note == kOff && current.b[o] != kNone) // the end of a note doesn't wipe out another
		return;
	finish();
	set(o, r.note);
	if (r.note != kOff) {
		set(o + 1, r.vel);
		set(o + 2, r.inst);
	}
	close(true);
}

void Document::replace(const Song& song) {
	for (int i = 0; i < Song::SIZE; i++)
		set(i, song.b[i]);
}

void Document::finish() { close(false); }

void Document::close(bool recorded) {
	if (open.empty())
		return;
	// one change for each byte, from what it was at first to what it is now
	std::vector<int32_t> at(Song::SIZE, -1);
	Edit edit;
	for (const Change& c : open) {
		int32_t& k = at[c.offset];
		if (k < 0) {
			k = (int32_t) edit.size();
			edit.push_back(c);
		}
		else
			edit[k].after = c.after;
	}
	open.clear();
	Edit kept;
	for (const Change& c : edit)
		if (c.before != c.after)
			kept.push_back(c);
	if (!kept.empty() && onEdit)
		onEdit(kept, recorded);
}

void Document::takeBack(size_t length) {
	while (open.size() > length) {
		current.b[open.back().offset] = open.back().before;
		open.pop_back();
		dirty = true;
	}
}

void Document::apply(const Edit& edit, bool forward) {
	takeBack(0);
	if (forward)
		for (const Change& c : edit)
			current.b[c.offset] = c.after;
	else // from the last: a recording may have changed a byte more than once
		for (size_t k = edit.size(); k--;)
			current.b[edit[k].offset] = edit[k].before;
	dirty = true;
}

void Document::load(const Song& song) {
	open.clear();
	current = song;
	dirty = true;
}

void Document::sync(Player& player) {
	if (!dirty)
		return;
	dirty = false;
	player.setSong(current);
}

} // namespace zhamba
