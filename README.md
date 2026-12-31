# Zhamba

Zhamba is a tracker for VCV Rack 2. You enter notes and commands on eight tracks, and it plays the other modules in your patch. There are 12 instruments, and each has one polyphonic output with pitch, gate, velocity, a mod signal and four CCs.

![Zhamba and Zhamba Split playing a song](docs/zhamba.jpg)

If you've used an M8 or LSDJ, you'll know most of it already. A song is made of chains, a chain is made of phrases, and eight keys do everything. The [manual](docs/manual.md) starts with a first pattern and assumes you've never opened a tracker.

- A phrase has 16 steps. Each step takes a note, a velocity, an instrument and up to three commands.
- There are 27 commands, including retrigger, chance, arpeggio, slide, delay and random.
- Four CV inputs, A to D, can be used inside the pattern. A step can take its note from one, or play only while a gate is high.
- The X and Y knobs each pick a track or an input. Eight jacks then give you the lower note of the two, the higher one, AND, OR, XOR and so on.
- Every instrument has three modulators, each an envelope or an LFO, that go to its own outputs.
- It runs at its own tempo or follows a clock, with inputs for run and reset.
- You can play the keys from the computer keyboard, with the mouse, or from gates, which is how you connect a game controller.
- Songs are saved in the patch, and Rack's undo works on every edit.

The second module, Zhamba Split, takes one instrument's cable and gives you a jack for each signal in it.

Zhamba makes no sound itself, so you need an oscillator or a drum module to hear anything. It is free and open source.

## Installing

There is no release yet. For now you have to [build it](docs/building.md). `make install` puts it in Rack's plugins folder, and after a restart both modules are in the browser under Zhamba.

To remove it, open Rack's user folder from the Help menu and delete `Zhamba` from the plugins folder inside.

## Documentation

- [Manual](docs/manual.md): first pattern, keys, screens, commands, inputs and outputs, and what to check when something doesn't work.
- [Building](docs/building.md): compiling the plugin, running the tests, and how the panels are made.

Found a bug? [Open an issue](https://github.com/Reece4000/zhamba/issues) with your Rack version, your system and, if you can, the patch.

## Licence

GPL-3.0-or-later. See [LICENSE](LICENSE). The panel lettering is IBM Plex Sans, which has its own licence: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Zhamba isn't made or endorsed by the makers of the M8, LSDJ or VCV Rack.
