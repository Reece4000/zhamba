# Lodoseq

Modules for [VCV Rack 2](https://vcvrack.com/). One plugin, `Lodoseq`, holds them all.

| Module | | |
| --- | --- | --- |
| [Zhamba](#zhamba) | 8-track tracker sequencer, based on LSDJ | [Manual](docs/zhamba/manual.md) |
| [Zhamba Split](#zhamba-split) | Separate jacks for a Zhamba output | [Manual](docs/zhamba/manual.md#outputs-and-zhamba-split) |
| [Antioch](#antioch) | Sampler with slicing and a shaped envelope | [Manual](docs/antioch/manual.md) |

## Zhamba

![Zhamba and Zhamba Split](docs/zhamba/zhamba.jpg)

- 8 tracks and 12 instruments. Any track can play any instrument.
- Songs of up to 256 rows, built from 255 chains and 255 phrases of 16 steps.
- A note, velocity, instrument and three commands on every step.
- 29 commands, including arpeggio, chord, slide, vibrato, chance, retrigger, delay and random.
- Chords of up to eight voices, from one step or from several tracks.
- Live mode: start chains on each track by hand, in time with what plays.
- One output per instrument, with V/OCT, gate, velocity, MOD and four CCs in one cable.
- Three modulators per instrument: AHD, ADSR or LFO.
- 32 tables and 32 grooves.
- Four CV inputs that commands can read. A step can take its note from an input, or play only while a gate is high.
- A logic section that compares two tracks or inputs, with outputs for MIN, MAX, DIFF, S&H, AND, OR, XOR and X>Y.
- Clock, run and reset inputs.
- Note recording from CV and gate.
- Control from the computer keyboard, the mouse, or a gate input for each key.

## Zhamba Split

Separate jacks for the eight signals of an instrument output. V/OCT, gate and velocity are polyphonic.

## Antioch

![Antioch](docs/antioch/img/panel.jpg)

- Eight voices.
- Files by drag and drop: WAV, AIFF, FLAC, MP3 and Ogg Vorbis.
- Slices, found automatically or in equal parts, played from C2 up.
- An envelope with a shape control, for the whole sound or for each slice, with its own output.
- Forward, reverse and ping-pong, with loop, one-shot and legato.
- A CV input for every knob.
- One cable from Zhamba for notes, chords, velocity and modulation.

## Installation

Add Lodoseq from the [VCV Library](https://library.vcvrack.com/Lodoseq). The version there is 2.0.0, with Zhamba and Zhamba Split. Antioch, chords and live mode come with 2.1.0. Until then, [build the plugin from source](docs/building.md).

## The repository

Each module has a folder of its own in `src`, `tests`, `art` and `docs`.

| Folder | |
| --- | --- |
| `src/zhamba`, `src/antioch` | The modules |
| `src/common` | What they share |
| `res` | The panels' pictures |
| `art` | The sources of the panels |
| `tests` | Tests, which need only a compiler |
| `docs` | Manuals, and [how to build](docs/building.md) |

## Bug reports

Report bugs under [Issues](https://github.com/Reece4000/lodoseq-rack/issues). Include the module, the Rack version, the operating system and, if possible, the patch.

## Licence

GPL-3.0-or-later, see [LICENSE](LICENSE). Third-party material is listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
