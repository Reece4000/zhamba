# Zhamba

A free 8-track tracker sequencer for VCV Rack 2, inspired by LSDJ and the Dirtywave M8. It plays other modules: each of its 12 instruments has a polyphonic output with pitch, gate, velocity, mod and four CCs.

![The tracker and the splitter beside each other, playing a song](docs/zhamba.jpg)

**In development.** Both modules work, but there is no release yet: to use them now, [build the plugin](#building) yourself.

Zhamba is not made or endorsed by the makers of the M8, LSDJ or VCV Rack.

## The two modules

- **Zhamba** is the tracker: a screen, eight keys, the inputs, the logic centre, and an output for each instrument.
- **Zhamba Split** takes one instrument's cable and gives each of its signals a jack of its own. It also takes a cable from the logic centre.

## Installing

Until there is a release, follow [Building](#building): `make install` puts the plugin where Rack looks for it. After Rack has started again, both modules are in its browser under Zhamba. To remove the plugin, delete the folder `Zhamba` from the plugins folder in Rack's user folder (**Help > Open user folder** in Rack).

A new Zhamba has an empty song. The song is saved with the patch, a duplicated module takes its song along, and every edit is one step in Rack's own undo.

To hear something quickly: click the screen and press X, which puts chain 00 into the song. Shift + right goes to CHAIN, and X puts in phrase 00. Shift + right goes to PHRASE, and X puts in a note. Space plays. Patch output 0 into Zhamba Split, and from there V/OCT into an oscillator and GATE into an envelope.

## A song

- A **song** has eight tracks, 0 to 7. Each row of a track names a chain.
- A **chain** is up to 16 phrases, each with a transpose.
- A **phrase** is 16 steps. A step has a note, a velocity, an instrument (0 to B) and three commands.
- A **table** is 16 rows of transpose, velocity and commands that run while a note sounds. Every instrument can start one with each note.
- A **groove** says how many ticks each step lasts. There are 24 ticks to a quarter note, so a plain step has 6.

The instrument decides which output plays: instrument 0 plays output 0, and so on up to B. The outputs belong to the instruments, not to the tracks: any track can play any instrument, and as many of them as you like, one after the other. A track has none of its own, so a note sounds only once a step has named one. If two tracks play the same one, the last note wins.

Values are hexadecimal, as in most trackers.

## The logic centre

Two knobs, **X** and **Y**, each choose a track, 0 to 7, or an input, A to D. Turn a knob, or click one of the numbers around it. Eight jacks give what comes of the two, and the commands below can listen to the same results.

The input beside each knob's display adds a CV to the knob: 1 V per number. With the knob on 0, 0 to 7 V are the tracks and 8 to 11 V the inputs A to D. After D it starts again at 0, and below 0 it goes on from D. The display and the lamps show the place that X or Y really has.

| Jack | What it gives | In a command |
| --- | --- | --- |
| MIN | V/OCT: the lower of X and Y | `8`, as a note |
| MAX | V/OCT: the higher of X and Y | `9`, as a note |
| DIFF | V/OCT: X minus Y, 0 V when they are the same | `E`, as a note |
| S&H | V/OCT: X, held each time Y strikes | `F`, as a note |
| AND | Gate: X and Y both play | `8`, as a gate |
| OR | Gate: X or Y plays | `9`, as a gate |
| XOR | Gate: only one of X and Y plays | `E`, as a gate |
| X>Y | Gate: X is higher than Y | `F`, as a gate |

The jacks are in pairs: patch MAX and OR, say, into one voice, and it plays the higher of two tracks whenever either of them plays. The display shows the last sixteen steps of both. The lamps around a knob flash with every track and input, so you can see which are busy before you choose. The lamp beside a jack shows what the jack sends: it is brighter the more volts there are, blue below 0 V, and flashes when the voltage changes or the gate goes high.

A cable from one of these jacks also goes into Zhamba Split, which makes a whole voice of it. A gate comes out of GATE. A pitch comes out of V/OCT with a gate of its own: MIN has the gate of AND, MAX and DIFF have that of OR, and S&H that of Y. VEL is 10 V while the gate is high. To move an instrument's voice over to the logic centre, pull its plug out of the instrument's jack and put it into MAX, for example.

What counts, exactly:

- **A track plays** while the gate of its last note is up. Between notes, when it is muted or stopped, and when another track has taken its instrument, it is silent. It keeps its last note, a C-4 at the start of a song.
- **An input** is a V/OCT pitch, and it plays while it is at 1 V or more. It always counts for MIN and MAX. With nothing patched it is 0 V, a C-4.
- **MIN and MAX** leave a silent track out: with one track silent, both are the other's note. When neither plays they stay where they were. The MIN jack also waits while either track is silent, so that a voice on MIN and AND fades out on its own note.
- **DIFF** uses a silent track's last note.
- **X>Y** is high only while one of its tracks plays. Two inputs are compared all the time.
- **When X and Y are the same**, MIN, MAX and S&H are its note, AND and OR its gate, DIFF is 0 V, and XOR and X>Y are never high.
- **A result strikes** when X or Y starts a note, and X>Y when Y does: its gate closes for 1 ms, as an instrument's does. Turning a knob strikes nothing, and neither does its CV, unless a note starts there within the same 1 ms.
- The jacks follow slides, vibrato and modulators. Commands go by the note itself.

## Keys

| Key | Computer keyboard |
| --- | --- |
| Up, down, left, right | Arrows |
| SHIFT | Shift |
| OPTION | Z |
| EDIT | X |
| PLAY | Space |

They work in three ways, and all three can be mixed:

- **From the computer keyboard**, while the module has the focus: click it once. A click anywhere else gives the keyboard back to Rack.
- **With the mouse.** To hold two keys, press the first and slide on to the second. A click with the right button keeps a key held until you click it so again.
- **From gates** at the eight key inputs, each over its key. A gate holds the key for as long as it is high, so arrows repeat and combinations work; a trigger is one short press. Rack's own keyboard driver, as in MIDI to Gate, sends only the keys of its piano layout: not Space, Shift or the arrows. Those work directly, while Zhamba has the focus.

A green triangle points at every row that plays: beside the row's number on PHRASE, CHAIN and TABLE, and beside each track's cell on SONG. It is dimmer on a muted track.

A click on the pattern puts the cursor there. A click on a name at the top opens that screen, and one on an instrument's row opens the instrument. In the tables below, hold the first key and press the next.

A held arrow repeats. Right-click the module to set how long it waits first (**Repeat delay**) and how fast it goes then (**Repeat interval**). Double-click a slider for its default. Rack keeps both for all patches.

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
| EDIT | Insert what was last used. While it is held, the step sounds with its commands and its table, unless something plays |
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

**Six commands listen.** `x` says to what: `0` to `7` is a track, `A` to `D` an input, and `8`, `9`, `E` and `F` are the results of [the logic centre](#the-logic-centre). A track is high while it plays, an input from 1 V up. Set each input's range, 0 to 10 V or -5 to 5 V, on PROJECT; a track's level is its velocity, and 0 while it is silent. MIN and MAX have the lower and the higher level of X and Y, DIFF the difference, and S&H the level that X had.

| Command | What it does |
| --- | --- |
| `NTE xy` | Take the note from `x`, in the song's scale. `y` 0: the track's note, or an input's V/OCT. `y` 1 to 9: up from the step's own note by the level of `x`, all of it being that many octaves |
| `INP xy` | The level of `x` sets how much there is of the command to its left: none at the bottom, all of it at the top. In the first column it sets the velocity. `y` 1: inverted. RET, ARP and VIB go on following it until the note is over |
| `IFH xy` | Play what is to the left only if `x` is high. `y` 1: only if it is low |
| `JMP xy` | Jump to the row that the level of `x` points at. `y` limits it to the first rows; 0 is all 16 |
| `HLD xy` | Repeat this step while `x` is high. `y` 1: while it is low |
| `REV xy` | Play backwards while `x` is high. `y` 1: while it is low |

For example, `NTE 30` plays what track 3 plays, `NTE 90` the higher of X and Y, and `IFH 21` plays only in the gaps of track 2.

The order of the tracks makes no difference. In each tick the steps that listen to no track and no result play first, and then those that do: these hear the notes just played. What one of them plays itself is heard from the next tick on. So a step that asks for MIN while its own track is X gets the MIN from before its own note, and two tracks that ask for each other's note at once change places.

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
| `RET xy` | Retrigger every `y` ticks until the track's next note, OFF or `KIL`. Each time lasts as long as the instrument's GATE. `x` 1 to 7: quieter each time, and it stops when the velocity gets to 0. `x` 9 to F: louder |
| `REP xx` | Repeat the column's last command on every step, adding `xx` each time. `00` ends it |
| `RND xy` | Add up to `x` and up to `y` to the two digits of the command to the left. A track stays a track, an input an input and a result a result. In the first column: up to `x` octaves and `y` semitones to the note |
| `INS xx` | Play this step on instrument `xx`, 00 to 0B |

**Outputs**

| Command | What it does |
| --- | --- |
| `VEL xx` | Velocity, `00` to `7F` |
| `MOD xx` | Mod, over its whole range |
| `CC1 xx` to `CC4 xx` | The four CCs, over their whole range |

What they set lasts until the instrument's next note. Every new note starts from the values on INST, and then its own commands apply. On a step without a note they change the note that sounds.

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

The range of MOD and of each CC is set on INST. So is what VEL does when the gate closes: with HOLD it stays, so that an envelope's release isn't cut off, and with GATE it goes to 0 V. A note that starts while the gate is still open closes it for 1 ms, so that envelopes start again.

The eight jacks of [the logic centre](#the-logic-centre) are mono: four voltages from -10 to 10 V and four gates of 0 or 10 V.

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

You need the [Rack 2 SDK](https://vcvrack.com/downloads) for your computer and the tools that VCV's [plugin development tutorial](https://vcvrack.com/manual/PluginDevelopmentTutorial) lists for it. Unpack the SDK beside this folder, or say where it is:

```
make RACK_DIR=/path/to/Rack-SDK
make install RACK_DIR=/path/to/Rack-SDK
```

`make install` copies the plugin into Rack's user folder. Close Rack first. So far the plugin has been built and run only on a Mac with Apple silicon.

**Tests.** The sequencer, the editor and what the displays show are plain C++11 without Rack's headers. Their tests need a compiler and nothing else:

```
make -C tests
make -C tests SAN=address,undefined
make -C tests SAN=thread
```

**The panels** are rendered in Blender from the model in `art/scene.py`. Every place on them, for the picture, the jacks, the keys and what is drawn on the displays, comes from `art/layout.js`. One script makes everything from it: the lettering, both renders, the pictures in `res/` and the headers in `src/ui/`. It takes about two minutes and needs Node, Chrome, Blender 5 and Python with Pillow:

```
python3 art/panel.py            everything
python3 art/panel.py --draft    a quick look, into build/art only
```

Its results are part of the repository, so that building the plugin needs none of this.

## Licence

GPL-3.0-or-later. See [LICENSE](LICENSE). The typeface for the lettering has a licence of its own: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
