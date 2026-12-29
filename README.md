# Zhamba

A free tracker for VCV Rack 2, inspired by LSDJ and the Dirtywave M8: eight tracks, twelve instruments, eight keys. It makes no sound of its own. Each instrument is one polyphonic cable with pitch, gate, velocity, mod and four CCs, and four inputs can be read by the commands in a pattern.

**In development.** The sequencer, the editor and their tests are here. The panels and the plugin itself follow, so there is nothing to install yet.

Zhamba is not made or endorsed by the makers of the M8, LSDJ or VCV Rack.

## The two modules

- **Zhamba** is the tracker: a screen, eight keys, the inputs, and an output for each instrument.
- **Zhamba Split** takes one instrument's cable and gives each of its signals a jack of its own.

## A song

- A **song** has eight tracks, 0 to 7. Each row of a track names a chain.
- A **chain** is up to 16 phrases, each with a transpose.
- A **phrase** is 16 steps. A step has a note, a velocity, an instrument (0 to B) and three commands.
- A **table** is 16 rows of transpose, velocity and commands that run while a note sounds. Every instrument can start one with each note.
- A **groove** says how many ticks each step lasts. There are 24 ticks to a quarter note, so a plain step has 6.

The instrument decides which output plays: instrument 0 plays output 0, and so on up to B. The outputs belong to the instruments, not to the tracks: any track can play any instrument, and as many of them as you like, one after the other. A track has none of its own, so a note sounds only once a step has named one. If two tracks play the same one, the last note wins.

Values are hexadecimal, as in most trackers.

## Keys

| Key | Computer keyboard |
| --- | --- |
| Up, down, left, right | Arrows |
| SHIFT | Shift |
| OPTION | Z |
| EDIT | X |
| PLAY | Space |

They work with the mouse, from the computer keyboard while the module has the focus, and from gates at the eight key inputs. In the tables below, hold the first key and press the next.

**Moving about**

| Keys | What they do |
| --- | --- |
| Arrows | Move the cursor |
| SHIFT + arrows | Go to another screen: SONG, CHAIN, PHRASE, INST and TABLE from left to right, with PROJECT, GROOVE and MODS above them |
| OPTION + up, down | On SONG, 16 rows. On CHAIN, the track's next chain. On PHRASE, the chain's next phrase |
| OPTION + left, right | On CHAIN and PHRASE, the next track. On INST and MODS, the next instrument. On TABLE and GROOVE, the next table or groove; up and down go 16 at once |

**Editing**

| Keys | What they do |
| --- | --- |
| EDIT | Insert what was last used. On a note, hear it |
| EDIT twice | On a chain or a phrase: the next one that is unused. The same on the value of TBL and GRV |
| EDIT + left, right | Change by a small step. Notes follow the song's scale |
| EDIT + up, down | Change by a large step: an octave, 16, or 10 BPM |
| EDIT + up, down on a command | The list of all commands. Pick one with the arrows and let go of EDIT |
| EDIT + up, down on a groove | Swing: take ticks from the neighbouring row |
| EDIT + OPTION | Delete. On an empty note: a note off |

**Selecting**

| Keys | What they do |
| --- | --- |
| SHIFT + OPTION | Start a selection. Again: the whole row. Again: everything |
| Arrows | Make it larger or smaller |
| OPTION | Copy |
| EDIT + OPTION | Cut |
| SHIFT + EDIT | Paste. With a selection in one column: fill in the values between the first and the last |
| EDIT + left, right | Change all the values in it |
| EDIT + up, down | Move it |
| SHIFT + OPTION, then EDIT with SHIFT still held | Clone the chain or phrase under the cursor. The same on the value of TBL and GRV |

**Playing**

| Keys | What they do |
| --- | --- |
| PLAY | Play or stop: the song on SONG and PROJECT, the chain on CHAIN, elsewhere the phrase |
| SHIFT + PLAY | Play the song from the cursor's row |
| OPTION + SHIFT | Mute the track while held. Let go of OPTION first to keep it muted |
| OPTION + PLAY | Solo the track while held. Let go of OPTION first to keep it |
| SHIFT + OPTION + PLAY | All tracks on |
| EDIT + PLAY | On SONG, CHAIN, PHRASE, GROOVE and PROJECT: record into the track. On INST, MODS and TABLE: hear the instrument |

## Commands

`x` and `y` are a value's two digits, `xx` both of them together.

**Six commands read the inputs.** `x` is the input, `A` to `D`. An input is high from 1 V up. Set each input's range, 0 to 10 V or -5 to 5 V, on PROJECT.

| Command | What it does |
| --- | --- |
| `NTE xy` | Take the note from the input, in the song's scale. `y` 0: V/OCT. `y` 1 to 9: the input's range covers that many octaves |
| `INP xy` | The input sets how much there is of the command to its left: none at the bottom of its range, all of it at the top. In the first column it sets the velocity. `y` 1: inverted. RET, ARP and VIB go on following the input while the note sounds |
| `IFH xy` | Play what is to the left only if the input is high. `y` 1: only if it is low |
| `JMP xy` | Jump to the row the input points at. `y` limits it to the first rows; 0 is all 16 |
| `HLD xy` | Repeat this step while the input is high. `y` 1: while it is low |
| `REV xy` | Play backwards while the input is high. `y` 1: while it is low |

**Pitch**

| Command | What it does |
| --- | --- |
| `ARP xy` | Arpeggio: the note, `x` semitones above it, `y` semitones above it |
| `SLD xx` | Slide to this note over `xx` ticks |
| `VIB xy` | Vibrato with speed `x` and depth `y` |
| `TSP xx` | Transpose the track by `xx` semitones. `F4` is an octave down |

**Playing**

| Command | What it does |
| --- | --- |
| `CHA xx` | Chance that what is to the left plays. `FF` is always |
| `DEL xx` | Delay the step by `xx` ticks |
| `KIL xx` | End the note after `xx` ticks |
| `RET xy` | Retrigger every `y` ticks. `x` 1 to 7: quieter each time. `x` 9 to F: louder |
| `REP xx` | Repeat the column's last command on every step, adding `xx` each time. `00` ends it |
| `RND xy` | Add up to `x` and up to `y` to the two digits of the command to the left. In the first column: up to `x` octaves and `y` semitones to the note |
| `INS xx` | Play this step on instrument `xx`, 00 to 0B |

**Outputs**

| Command | What it does |
| --- | --- |
| `VEL xx` | Velocity, `00` to `7F` |
| `MOD xx` | Mod, over its whole range |
| `CC1 xx` to `CC4 xx` | The four CCs, over their whole range |

**Song**

| Command | What it does |
| --- | --- |
| `HOP xy` | `x` 0: go to row `y` of the next phrase. `x` 1 to E: go back to row `y`, `x` times. `FF`: stop the track. In a table: go to row `y`, `x` times, with 0 for ever |
| `GRV xx` | Use groove `xx` on this track |
| `TBL xx` | Run table `xx` on this note |
| `TMP xx` | Tempo in BPM: `78` is 120 |

## Outputs

Each instrument's jack is one polyphonic cable. Zhamba Split, or any other polyphonic split module, takes it apart.

| Channel | Signal | Range |
| --- | --- | --- |
| 1 | V/OCT | 1 V an octave, 0 V is C4 |
| 2 | GATE | 0 or 10 V |
| 3 | VEL | 0 to 10 V |
| 4 | MOD | 0 to 10 V, or -5 to 5 V |
| 5 to 8 | CC1 to CC4 | 0 to 10 V, or -5 to 5 V |

The range of MOD and of each CC is set on INST. A note that starts while the gate is still open closes it for 1 ms, so that envelopes start again.

## Clock

With nothing in CLK, Zhamba plays at the song's own tempo. With a clock patched, it follows that. PROJECT has the clock's rate, from 4 to 24 pulses to a quarter note, and whether RUN takes triggers that start and stop, or a gate that plays while it is high. RST starts again from the top; a clock pulse within 1 ms of it isn't counted.

## Recording

Patch a pitch and a gate into two of the inputs A to D and choose them under RECORD on PROJECT, with a velocity if you have one. EDIT + PLAY on PHRASE starts and ends recording. While the track plays, every gate writes a note to the nearest step, in the song's scale, with the instrument that INST shows at the top of the screen. The whole recording is one undo step.

## A game controller

Zhamba's keys can be played from a game controller, through a module that comes with Rack:

1. Add **MIDI to Gate** and choose **Gamepad** as its driver, then your controller as its device.
2. Click a cell in its display and press a button on the controller. Do this for all eight keys.
3. Patch those eight outputs into the eight key inputs.

The same works with a pad controller, using your usual MIDI driver.

## Building

The sequencer and the editor are plain C++11 without Rack's headers. Their tests need a compiler and nothing else:

```
make -C tests
make -C tests SAN=address,undefined
make -C tests SAN=thread
```

## Licence

GPL-3.0-or-later. See [LICENSE](LICENSE).
