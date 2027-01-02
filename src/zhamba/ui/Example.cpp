#include "Example.hpp"
#include "../engine/Player.hpp"
#include <cmath>
#include <memory>

namespace zhamba {

static const char* const kExample[] = {
	"ZHAMBA 1", "TEMPO 120", "PROJECT 00 02 02 00 00 00 00 00 00 03 01 FF 01 00 02", "SONG 00 00 02 03 04 05 07 06 --", "SONG 01 00 02 03 04 05 07 06 --",
	"SONG 02 00 02 03 04 05 07 06 --", "SONG 03 00 02 03 04 05 07 06 --", "CHAIN 00 00 00 00", "CHAIN 00 01 01 00", "CHAIN 02 00 02 00", "CHAIN 02 01 02 00",
	"CHAIN 03 00 03 00", "CHAIN 03 01 04 00", "CHAIN 04 00 05 00", "CHAIN 04 01 06 00", "CHAIN 05 00 07 00", "CHAIN 05 01 07 00", "CHAIN 06 00 08 00",
	"CHAIN 06 01 08 00", "CHAIN 07 00 09 00", "CHAIN 07 01 0A 00", "PHRASE 00 00 D-3 7F 00", "PHRASE 00 04 D-4 74 01", "PHRASE 00 07 D-4 2C 01 CHA 60",
	"PHRASE 00 08 D-3 7F 00", "PHRASE 00 09 D-5 40 09 CHA 90", "PHRASE 00 0A D-3 60 00 CHA 70", "PHRASE 00 0B D-5 34 09", "PHRASE 00 0C D-4 78 01",
	"PHRASE 00 0F D-4 30 01 IFH B0 RET 03", "PHRASE 01 00 D-3 7F 00", "PHRASE 01 03 D-3 50 00 CHA 80", "PHRASE 01 04 D-4 74 01", "PHRASE 01 08 D-3 7F 00",
	"PHRASE 01 0C D-4 78 01", "PHRASE 01 0D G-3 58 08", "PHRASE 01 0E D-3 60 08", "PHRASE 01 0F A-2 64 08", "PHRASE 02 00 C-5 30 02", "PHRASE 02 02 C-5 6C 02",
	"PHRASE 02 03 C-5 24 02 CHA A0", "PHRASE 02 04 C-5 30 02", "PHRASE 02 06 C-5 70 02 CC1 90", "PHRASE 02 08 C-5 30 02 CC1 28", "PHRASE 02 0A C-5 6C 02",
	"PHRASE 02 0B C-5 28 02 RET 03 IFH B0", "PHRASE 02 0C C-5 30 02", "PHRASE 02 0E C-5 6E 02 CC1 80 HLD B0", "PHRASE 02 0F C-5 28 02 CC1 28 RET 06 INP A0",
	"PHRASE 03 00 D-2 74 03", "PHRASE 03 03 D-3 50 03 KIL 04", "PHRASE 03 04 D-2 60 03", "PHRASE 03 06 F-2 6C 03 SLD 05", "PHRASE 03 07 D-2 48 03 CHA B0",
	"PHRASE 03 09 C-3 64 03 KIL 03", "PHRASE 03 0A D-2 70 03", "PHRASE 03 0C A-2 6A 03 SLD 08", "PHRASE 03 0E C-3 5C 03 RND 05 CHA A0", "PHRASE 03 0F D-2 50 03",
	"PHRASE 04 00 A#1 74 03", "PHRASE 04 03 A#2 50 03 KIL 04", "PHRASE 04 04 A#1 60 03", "PHRASE 04 06 D-2 6C 03 SLD 05", "PHRASE 04 09 A-2 64 03 KIL 03",
	"PHRASE 04 0A C-2 70 03", "PHRASE 04 0C G-2 6A 03 SLD 08", "PHRASE 04 0E A-2 5C 03 RET 16 INP A0", "PHRASE 04 0F C-3 50 03", "PHRASE 05 00 F-4 5C 04 ARP 47",
	"PHRASE 05 03 F-4 40 04 ARP 47 CC1 80", "PHRASE 05 06 A-4 58 04 ARP 37", "PHRASE 05 0B F-4 48 04 ARP 47 DEL 03", "PHRASE 05 0E C-5 40 04 ARP 47 CC1 50",
	"PHRASE 06 00 D-4 5C 04 ARP 37", "PHRASE 06 03 D-4 40 04 ARP 37 CC1 80", "PHRASE 06 06 F-4 58 04 ARP 47", "PHRASE 06 0B E-4 48 04 ARP 38 DEL 03",
	"PHRASE 06 0E G-4 40 04 ARP 37 CC1 50", "PHRASE 07 00 D-5 58 05 NTE D2 VIB 42", "PHRASE 07 02 --- -- -- NTE D2 CHA FF INP A0", "PHRASE 07 05 A-4 50 05 NTE D2",
	"PHRASE 07 08 D-5 5A 05 NTE D2 RET 06 INP A0", "PHRASE 07 0A A-5 48 0A RND 07", "PHRASE 07 0B --- -- -- NTE D1 IFH B0", "PHRASE 07 0C D-6 40 0A",
	"PHRASE 07 0D F-5 44 05 NTE D2 REV B0", "PHRASE 08 03 A-5 50 06 RND 07", "PHRASE 08 06 D-6 3C 0B CHA 90", "PHRASE 08 0A F-5 48 06 RND 0C DEL 02",
	"PHRASE 08 0D C-6 34 06 RET 44", "PHRASE 09 00 D-4 60 07", "PHRASE 0A 00 A#3 60 07", "TABLE 06 00 00 7F", "TABLE 06 01 0C 67", "TABLE 06 02 00 4F",
	"TABLE 06 03 07 37", "TABLE 06 04 00 -- HOP 02", "GROOVE 00 07 05 -- -- -- -- -- -- -- -- -- -- -- -- -- --", "INST 0 \"KICK    \" 00 04 00 01 01",
	"INST 1 \"SNARE   \" 00 03 01 01 01", "INST 2 \"HAT     \" 00 02 02 01 01", "INST 3 \"BASS    \" 00 00 03 01 01", "MOD 3 0 01 01 7F 00 04 28 00 00",
	"MOD 3 1 01 03 26 00 00 0E 00 00", "INST 4 \"KEYS    \" 00 09 04 01 01", "MOD 4 0 02 01 7F 00 0E 5A 14 00", "MOD 4 1 03 03 1E 00 20 00 00 00",
	"INST 5 \"LEAD    \" 00 00 05 01 01", "MOD 5 0 01 01 7F 01 02 1E 00 00", "INST 6 \"BELL    \" 00 00 06 06 01", "MOD 6 0 01 01 7F 00 00 48 00 00",
	"INST 7 \"PAD     \" 00 00 07 01 01", "MOD 7 0 02 01 7F 1E 28 AA 3C 00", "MOD 7 1 03 03 28 01 40 00 00 00", "INST 8 \"TOM     \" 00 05 08 01 01",
	"INST 9 \"RIM     \" 00 02 09 01 01", "INST A \"PLUCK   \" 00 05 0A 01 01", "MOD A 0 01 01 7F 00 01 18 00 00", "INST B \"CHIME   \" 00 00 0B 01 01",
	"MOD B 0 01 01 7F 00 00 5A 00 00",
};

Example::Example(Screen& screen) {
	// slow is enough: the engine counts in seconds, and nobody listens
	enum { RATE = 4500, FRAMES = 75, COUNT = 13 * FRAMES + 45 }; // here every instrument's row has notes in it
	Song song;
	song.load(std::vector<std::string>(std::begin(kExample), std::end(kExample)));
	doc.load(song);
	editor.go(SCREEN_PHRASE);
	editor.track = 4;
	editor.chain = 5;
	editor.phrase = 7;
	editor.inst = editor.table = 5;
	editor.sourceX = 4;
	editor.sourceY = 3;
	const std::unique_ptr<Player> player(new Player);
	player->setSampleRate(RATE);
	player->setSong(song);
	player->send(Message::PLAY, PLAY_SONG);
	Inputs in;
	in.patched[0] = in.patched[1] = true;
	in.x = (uint8_t) editor.sourceX;
	in.y = (uint8_t) editor.sourceY;
	uint32_t dice = 5;
	for (int i = 0; i < COUNT; i++) {
		in.in[0] = 5.f + 5.f * std::sin(i * .11f); // a slow wave, and steps that chance has made
		if (i % 9 == 0)
			in.in[1] = ((dice = dice * 1664525u + 1013904223u) >> 16) / 6553.6f;
		for (int k = 0; k < RATE / FRAMES; k++)
			player->process(in);
		StepShown s;
		while (player->nextStep(s))
			screen.step(s);
		LaneRow l;
		while (player->nextLane(l))
			screen.lane(l);
		view = player->view();
		screen.trace(view);
	}
	editor.setPlaying(view.playing, view.mode);
}

} // namespace zhamba
