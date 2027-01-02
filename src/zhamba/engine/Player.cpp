#include "Player.hpp"

namespace zhamba {

void Player::takeSong() {
	const Counted* s = &songs.read();
	if (s != playingFrom) {
		playingFrom = s;
		engine.setSong(&s->song, s->voices);
	}
}

void Player::process(const Inputs& in) {
	Message m;
	while (messages.pop(m)) {
		takeSong(); // the song as it was when the key was pressed, or later
		switch (m.type) {
			case Message::PLAY: engine.play((PlayMode) m.a, m.b, m.c, m.d, m.e); break;
			case Message::STOP: engine.stop(); break;
			case Message::PREVIEW: engine.preview(m.a, m.b, m.c); break;
			case Message::PREVIEW_STEP: engine.previewStep(m.a, m.b, m.c); break;
			case Message::PREVIEW_OFF: engine.previewOff(); break;
			case Message::MUTE: engine.setMute(m.a); break;
			case Message::ARM: engine.setArmed(m.a, m.b); break;
			case Message::LIVE: engine.setLive(m.a); break;
			case Message::CUE: engine.cue(m.a, m.b, m.c); break;
		}
	}
	takeSong();
	engine.process(in);
	if (--viewIn <= 0) {
		viewIn = viewEvery;
		writeView(in);
	}
}

void Player::writeView(const Inputs& in) {
	View& w = views.writing();
	w.playing = engine.isPlaying();
	w.mode = engine.playMode();
	w.tempo = engine.shownTempo();
	const int reads = engine.takeRead();
	engine.hearAll();
	for (int k = 0; k < 4; k++) {
		w.in[k] = in.in[k];
		w.patched[k] = in.patched[k];
	}
	for (int k = 0; k < kSources; k++) {
		if (reads >> k & 1)
			readCount[k]++;
		w.readCount[k] = readCount[k];
		const Engine::Heard& h = engine.heardNow(k);
		View::SourceView& v = w.sources[k];
		v.note = h.note;
		v.pitch = h.pitch;
		v.level = h.level;
		v.on = h.on;
		v.strikes = h.strikes;
		v.inst = (uint8_t) (isTrack(k) ? engine.track(k).inst : kNone);
	}
	for (int r = 0; r < kResults; r++) {
		w.volts[r] = engine.resultVolts(r);
		w.gate[r] = engine.resultGate(r);
		w.rises[r] = engine.resultRises(r);
	}
	for (int i = 0; i < kTracks; i++) {
		const Engine::Track& t = engine.track(i);
		View::TrackView& v = w.tracks[i];
		v.on = t.on && w.playing;
		v.song = (uint8_t) t.song;
		v.chain = (uint8_t) t.chain;
		v.chainRow = (uint8_t) t.chainRow;
		v.phrase = (uint8_t) t.phrase;
		v.row = (uint8_t) t.row;
		v.inst = (uint8_t) t.inst;
		v.cue = (int16_t) engine.cued(i);
	}
	for (int i = 0; i < kInstruments; i++) {
		const Engine::Voice& e = engine.voice(i);
		View::VoiceView& v = w.voices[i];
		for (int c = 0; c < kChannels; c++)
			v.out[c] = e.out[c];
		v.voices = (uint8_t) engine.voicesOf(i);
		v.level = 0.f;
		v.gate = false;
		for (int k = 0; k < engine.voicesOf(i); k++) { // the instrument sounds while any of its notes does
			v.level = std::max(v.level, engine.voice(i, k).level);
			v.gate = v.gate || engine.voice(i, k).gate;
		}
		v.table = (int8_t) (e.gate ? e.table : -1);
		v.tableRow = (int8_t) e.tableShown;
		v.trig = e.trig;
		for (int k = 0; k < kMods; k++) {
			v.mod[k].time = (float) e.mod[k].t;
			v.mod[k].released = (float) e.mod[k].rel;
			v.mod[k].phase = (float) e.mod[k].phase;
			v.mod[k].value = e.mod[k].value;
		}
	}
	views.publish();
}

} // namespace zhamba
