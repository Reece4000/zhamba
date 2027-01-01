# Zhamba

An 8-track tracker sequencer for VCV Rack 2, based on LSDJ.

![Zhamba and Zhamba Split](docs/zhamba.jpg)

## Zhamba

- 8 tracks and 12 instruments. Any track can play any instrument.
- Songs of up to 256 rows, built from 255 chains and 255 phrases of 16 steps.
- A note, velocity, instrument and three commands on every step.
- 27 commands, including arpeggio, slide, vibrato, chance, retrigger, delay and random.
- One polyphonic output per instrument, with V/OCT, gate, velocity, MOD and four CCs.
- Three modulators per instrument: AHD, ADSR or LFO.
- 32 tables and 32 grooves.
- Four CV inputs that commands can read. A step can take its note from an input, or play only while a gate is high.
- A logic section that compares two tracks or inputs, with outputs for MIN, MAX, DIFF, S&H, AND, OR, XOR and X>Y.
- Clock, run and reset inputs.
- Note recording from CV and gate.
- Control from the computer keyboard, the mouse, or a gate input for each key.

## Zhamba Split

Separate jacks for the eight signals of an instrument output.

## Installation

Add Zhamba and Zhamba Split from the [VCV Library](https://library.vcvrack.com/Lodoseq), or [build them from source](docs/building.md).

## Documentation

- [Website](https://lodoseq.com/zhamba)
- [Manual](docs/manual.md)
- [Building, tests and panel artwork](docs/building.md)

## Bug reports

Report bugs under [Issues](https://github.com/Reece4000/zhamba/issues). Include the Rack version, the operating system and, if possible, the patch.

## Licence

GPL-3.0-or-later, see [LICENSE](LICENSE). Third-party material is listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
