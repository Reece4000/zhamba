# Zhamba manual

- [The panel](#the-panel)
- [Your first pattern](#your-first-pattern)
- [How a song fits together](#how-a-song-fits-together)
- [Keys](#keys)
- [Screens](#screens)
- [Commands](#commands)
- [Inputs A to D](#inputs-a-to-d)
- [The logic centre](#the-logic-centre)
- [Outputs and Zhamba Split](#outputs-and-zhamba-split)
- [Clock, run and reset](#clock-run-and-reset)
- [Recording notes](#recording-notes)
- [Using a game controller](#using-a-game-controller)
- [Things to try](#things-to-try)
- [When something doesn't work](#when-something-doesnt-work)

## The panel

![The panel with its parts labelled](img/panel.jpg)

The large screen on the left is where you write. The window on the right shows roughly the last bar of all 12 instruments, and each instrument's output jack is at the end of its row.

Click a name at the top of the screen to open that screen, click a cell to put the cursor there, or click an instrument's row to open its settings.

## Your first pattern

You need Zhamba, Zhamba Split and a basic voice. VCO, ADSR EG and VCA are in VCV's Fundamental set, which is free.

| From | To |
| --- | --- |
| Zhamba, output 0 (the red jack at the top) | Zhamba Split, IN |
| Zhamba Split, V/OCT | VCO, V/OCT |
| Zhamba Split, GATE | ADSR EG, GATE |
| VCO, SAW | VCA, input |
| ADSR EG, ENV | VCA, CV |
| VCA, output | your audio module |

Click the top left cell on Zhamba's screen, under track 0. From now on your keyboard plays the module: the arrows move, **X** is EDIT, **Z** is OPTION, **Shift** is SHIFT and **Space** is PLAY.

1. Press X. Chain `00` is now in the song.
2. Hold Shift and press Right to open that chain. Press X, and phrase `00` is in it.
3. Shift and Right again opens the phrase. Press X for a note: `C-4`, velocity `64`, instrument `0`.
4. Press Space. The phrase loops and you hear the note.
5. Go down four steps and press X. You get the same note again. Hold X and press Right three times to take it up to `D#4`.
6. Go down four more, press X, then hold X and press Up. That's an octave.
7. Press Right three times to reach the first CMD column, and press X. `ARP 00` appears. Press Right once more to get to its value. Hold X, press Up three times and Right seven times. It now says `ARP 37`, and the note plays as a minor chord, one note at a time.

<img src="img/first-pattern.png" width="540" alt="The phrase after step 7">

To pick another command, put the cursor on `ARP`, hold X and press Up or Down. The whole list opens. Choose with the arrows and let go of X.

<img src="img/commands.png" width="540" alt="The list of commands">

The notes run into each other because each one holds until the next. To shorten them, press Shift and Right to open INST, press Down and then Right to get to GATE, hold X and press Right three times. The gate now closes after 3 ticks, which is half a step.

For a second track:

1. Go back to SONG with Shift and Left, and move Right to track 1.
2. Press X twice, quickly. The second press swaps the chain for one that isn't used yet, so you get `01`.
3. Open the chain with Shift and Right, and press X twice again for a new phrase.
4. Open the phrase. The cursor is still where you left it, so move it back to the NOTE column first. Press X for a note.
5. Go to the INST column, hold X and press Right. The note now plays instrument 1, which comes out of the second output. Notes you add below it use instrument 1 too.

Press Space on SONG to hear both tracks. The song is saved with your patch.

## How a song fits together

**Song.** Eight tracks side by side. Each cell holds the number of a chain. A track plays down its own column, and when it reaches an empty cell it goes back to the top of that block. Tracks can be different lengths.

**Chain.** Up to 16 phrases in a row, each with its own transpose.

**Phrase.** 16 steps. The same phrase can be in many chains, and the same chain can be in the song many times. Change it once and it changes everywhere. To change only one of them, clone it first.

**Instrument.** Decides which output a note comes from: instrument 0 plays output 0, and so on up to B. Any track can play any instrument, and one track can switch instrument on every step. If two tracks play the same instrument, the later note cuts off the earlier one.

**Table.** 16 rows of transpose, velocity and commands that run while a note plays. Instrument 0 starts table 00 with every note, instrument 1 starts table 01, and so on. An empty table does nothing.

**Groove.** How many ticks each step lasts. There are 24 ticks in a quarter note, so a normal step is 6.

Numbers are hexadecimal: after 9 come A to F, `10` is 16, and `FF` is 255. In a transpose, `FF` is -1, `FE` is -2, and `F4` is -12, an octave down. When the cursor is on a value, the line at the bottom of the screen usually says what it comes to in volts, ticks or semitones.

## Keys

| Key | Computer keyboard |
| --- | --- |
| Arrows | Arrows |
| SHIFT | Shift |
| OPTION | Z |
| EDIT | X |
| PLAY | Space |

There are three ways to press them, and you can mix them:

- **Keyboard.** Click the module once so that it has the focus. Click anywhere else and the keyboard goes back to Rack. Shortcuts with Ctrl, Cmd or Alt always go to Rack.
- **Mouse.** Click the keys on the panel. To hold two, press the first and slide onto the second. Right-click a key to keep it held, and right-click it again to let go.
- **Gates.** Each key has an input above it. The key is down for as long as the gate is high.

Held arrows repeat. Right-click the panel to set how soon that starts (Repeat delay) and how fast it goes (Repeat interval). Rack keeps those two settings for every patch.

In these tables, hold the first key and press the second.

### Moving around

| Keys | What happens |
| --- | --- |
| Arrows | Move the cursor |
| SHIFT + arrows | Go to the next screen. SONG, CHAIN, PHRASE, INST and TABLE are in a row, with PROJECT, GROOVE and MODS above |
| OPTION + left or right | Previous or next track on CHAIN and PHRASE, instrument on INST and MODS, table on TABLE, groove on GROOVE |
| OPTION + up or down | 16 rows on SONG, the track's next chain on CHAIN, the chain's next phrase on PHRASE, 16 numbers on TABLE and GROOVE |

### Editing

| Keys | What happens |
| --- | --- |
| EDIT on an empty cell | Puts in whatever you used last |
| EDIT twice, quickly | On a chain or phrase number: the next unused one. This also works on the values of TBL and GRV |
| EDIT + left or right | Small change: 1, or the next note in the song's scale |
| EDIT + up or down | Large change: 16, an octave, or 10 BPM |
| EDIT + up or down on a command | Opens the list of commands |
| EDIT + up or down on GROOVE | Swing: moves ticks between this row and the one next to it |
| EDIT + OPTION | Deletes. On an empty note it puts in `OFF`, which ends the note before it. On INST, MODS and PROJECT it sets the value back to its default |

While you hold EDIT on a step you hear that step, with its commands, unless the song is playing. You can switch this off with NOTE PREVIEW on PROJECT.

### Selecting and copying

| Keys | What happens |
| --- | --- |
| SHIFT + OPTION | Starts a selection. With SHIFT still down, press OPTION again for the whole row, and once more for everything |
| Arrows | Change the size of the selection |
| OPTION | Copy |
| EDIT + OPTION | Cut |
| SHIFT + EDIT | Paste |
| EDIT + left or right | Change every value in the selection |
| EDIT + up or down | Move the selection |
| SHIFT + EDIT, with three or more rows of one column selected | Fill in the values between the first and the last |
| SHIFT + OPTION, then EDIT while SHIFT is still down | Clone: copy the chain or phrase under the cursor to an unused number and use that one here. This also works on the values of TBL and GRV |

### Playing

| Keys | What happens |
| --- | --- |
| PLAY | Start or stop. On SONG and PROJECT it plays the song, on CHAIN the chain, and on the other screens the phrase |
| SHIFT + PLAY | Play the song from the cursor's row, from any screen |
| OPTION + SHIFT | Mute the track for as long as you hold it. Let go of OPTION first and it stays muted |
| OPTION + PLAY | The same for solo |
| SHIFT + OPTION + PLAY | Unmute everything |
| EDIT + PLAY | Start or stop [recording](#recording-notes). On INST, MODS and TABLE it plays the instrument instead |

A green triangle marks every row that is playing. It is dimmer if the track is muted.

## Screens

### SONG

<img src="img/song.png" width="540" alt="The SONG screen">

One column for each track, 256 rows. Here all six tracks are filled down to row 03, so each one loops over those four rows.

### CHAIN

<img src="img/chain.png" width="540" alt="The CHAIN screen">

PH is the phrase and TSP its transpose in semitones. STEPS shows what is in each phrase: one block for each note, in the colour of its instrument, and taller when it is louder.

### PHRASE

<img src="img/phrase.png" width="540" alt="The PHRASE screen">

- **NOTE.** `C-4` is 0 V. `OFF` ends the note.
- **VEL.** `00` to `7F`. A note without one plays at `64`.
- **INST.** `0` to `B`. The colour is the same as the output jack's.
- **CMD.** Three commands, run from left to right.

A note needs an instrument to open the gate. If you delete the number in the INST column, the note only changes the pitch, which is how you play legato. An instrument number with no note plays the track's last note again.

### INST

<img src="img/inst.png" width="540" alt="The INST screen">

| Setting | What it does |
| --- | --- |
| NAME | Up to eight characters. EDIT and an arrow changes the letter |
| TRANSPOSE | In semitones |
| GATE | How many ticks the gate stays open. HOLD keeps it open until the next note |
| TABLE | The table that starts with each note, or none |
| TABLE SPEED | Ticks for each table row. `00` moves one row for each note |
| ARP SPEED | Ticks for each note of an `ARP` |
| VEL | What velocity does when the gate closes. HOLD keeps it, so a release isn't cut short. GATE takes it to 0 V |

Below that are the instrument's eight signals with their voltages now. For MOD and the CCs you set the range, 0 to 10 V or -5 to 5 V, and the value that every new note starts from. You can name the CCs after what you've patched them to.

### MODS

<img src="img/mods.png" width="540" alt="The MODS screen">

Three modulators for each instrument. Each goes to PITCH, VEL, MOD or one of the CCs of that instrument.

| Type | Settings |
| --- | --- |
| AHD | Attack, hold and decay in ticks. It runs once with every note, and the gate doesn't matter |
| ADSR | Attack, decay and release in ticks, and sustain as a level. The release starts when the gate closes |
| LFO | Shape, and how many steps one cycle takes. FREE keeps running, RETR restarts with every note, ONCE plays one cycle and stops |

AMOUNT goes from `-7F` to `+7F`. On PITCH, `04` is one semitone. On MOD and the CCs, `7F` is 10 V for an envelope and 5 V either way for an LFO, added to the value on INST. On VEL, the modulator shapes the velocity output, so you can patch VEL straight into a VCA and leave out the envelope module.

### TABLE

<img src="img/table.png" width="540" alt="The TABLE screen">

This one plays the note, then the octave above, then goes back and forth between the note and a fifth above, because `HOP 02` in row 4 returns to row 2. The VEL column makes the later notes quieter. The instrument's TABLE SPEED is `06` here, so each row is one step long.

After row F a table starts again from row 0. It stops when the gate closes.

### GROOVE

<img src="img/groove.png" width="540" alt="The GROOVE screen">

Ticks for each step, repeated from the first empty row on. `07` and `05` swing the song a little, and `08` and `04` swing it more. `00` skips the step. Every track starts on groove 00, and `GRV` puts one track on another.

### PROJECT

<img src="img/project.png" width="540" alt="The PROJECT screen">

| Setting | What it does |
| --- | --- |
| TEMPO | 20 to 300 BPM |
| TRANSPOSE | Moves the whole song, in semitones |
| KEY | A key and a scale. Notes move to the nearest note in the scale as they play. CHROMATIC leaves them alone |
| CLOCK IN | Clock pulses in a quarter note: 4, 8, 12 or 24 |
| RUN IN | TRIGGER starts and stops with each trigger. GATE plays while the gate is high |
| INPUTS | The range of A to D: 0 to 10 V or -5 to 5 V |
| RECORD | Which inputs pitch, gate and velocity come from |
| RECORD RANGE | V/OCT, or 1 to 5 octaves over the input's range, for recording from an LFO or a knob |
| NOTE PREVIEW | Hear a step while you hold EDIT on it |
| THEME | Colours of the screen: WINE, NAVY, LAGOON, AMBER, PAPER or MONO |
| NEW SONG | Press EDIT twice to clear the song. You can undo it |

## Commands

`x` and `y` are the two digits of the value, and `xx` is both together.

### Pitch

| Command | What it does |
| --- | --- |
| `ARP xy` | Arpeggio: the note, `x` semitones up, `y` semitones up |
| `SLD xx` | Slide to this note over `xx` ticks |
| `VIB xy` | Vibrato with speed `x` and depth `y` |
| `TSP xx` | Transpose the track by `xx` semitones, until the next `TSP`. `F4` is an octave down |

### Playing

| Command | What it does |
| --- | --- |
| `CHA xx` | Chance of playing the note and the commands to the left. `80` is half the time, `FF` is always |
| `DEL xx` | Play the step `xx` ticks late |
| `KIL xx` | End the note after `xx` ticks |
| `RET xy` | Play the note again every `y` ticks until the track's next note, an `OFF` or a `KIL`. Each one lasts as long as the instrument's GATE. `x` from 1 to 7 makes each one quieter and stops at silence. `x` from 9 to F makes each one louder |
| `REP xx` | Repeat this column's last command on the steps below, adding `xx` each time. `REP 00` ends it |
| `RND xy` | Add up to `x` and up to `y` to the two digits of the command on its left. In the first column it changes the note: up to `x` octaves and `y` semitones higher |
| `INS xx` | Play this step on instrument `xx`, `00` to `0B` |

### Outputs

| Command | What it does |
| --- | --- |
| `VEL xx` | Velocity, `00` to `7F` |
| `MOD xx` | The MOD signal, over its whole range |
| `CC1 xx` to `CC4 xx` | The CCs, over their whole range |

These last until the instrument's next note, which goes back to the values on INST. On a step without a note they change the note that is playing.

### Song

| Command | What it does |
| --- | --- |
| `HOP xy` | With `x` at 0, go to step `y` of the next phrase. `HOP 00` on step 8 makes a phrase eight steps long. With `x` from 1 to E, go back to step `y`, `x` times. `HOP FF` stops the track. In a table, `x` at 0 loops to row `y` for as long as the note lasts |
| `GRV xx` | Put this track on groove `xx` |
| `TBL xx` | Run table `xx` on this note |
| `TMP xx` | Tempo in BPM, `14` to `FF`. `78` is 120 |

### Commands that listen

These six read a track, an input or a result of the logic centre. The first digit says which:

| First digit | What it reads |
| --- | --- |
| `0` to `7` | A track. It is high while a note plays, and its level is the velocity |
| `A` to `D` | An input. It is high from 1 V up, and its level is where it is in the range set on PROJECT |
| `8` `9` `E` `F` | MIN, MAX, DIFF and S&H of the [logic centre](#the-logic-centre), or AND, OR, XOR and X>Y where a command wants a gate |

So `NTE 30` plays the note of track 3, and `IFH B0` needs a gate at input B.

| Command | What it does |
| --- | --- |
| `NTE xy` | Take the note from `x`, in the song's scale. With `y` at 0, that's the note the track is playing, or the input's V/OCT. With `y` from 1 to 9, the step's note goes up by the level of `x`, over a range of `y` octaves |
| `INP xy` | The level of `x` turns the command on its left down: nothing at the bottom, the whole value at the top. In the first column it turns down the velocity. `y` at 1 reverses it: the whole value at the bottom, nothing at the top |
| `IFH xy` | Play the note and the commands to the left only if `x` is high. `y` at 1: only if it is low |
| `JMP xy` | Jump to the step that the level of `x` points at, out of the first `y` steps. `y` at 0 means all 16 |
| `HLD xy` | Stay on this step while `x` is high. `y` at 1: while it is low |
| `REV xy` | Play backwards while `x` is high. `y` at 1: while it is low |

After `INP`, a `RET`, `ARP` or `VIB` keeps following the input until the note ends.

A step that reads another track hears the note that track plays at the same moment, and it doesn't matter which track comes first. If the track you read is itself reading another one on that step, you get its previous note.

## Inputs A to D

These four do nothing by themselves. Commands read them, X and Y can be set to them, and recording uses them. The display next to each jack shows the voltage, and its letter lights up when a command reads it.

Some uses:

- A gate from a button or a sequencer, to let extra steps through with `IFH`.
- An LFO, to change how strong a command is with `INP`.
- V/OCT from a keyboard or another sequencer, for notes with `NTE`.

## The logic centre

The logic centre is the strip in the middle, with the knobs X and Y. Each knob chooses something to listen to: a track, 0 to 7, or an input, A to D. Turn it or click a number around it. The lights around the knobs flash with every track and input, so you can see what is playing before you choose.

The jacks below compare the two:

| Jack | What it gives you | In a command |
| --- | --- | --- |
| MIN | V/OCT of the lower one | `8`, for a note or level |
| MAX | V/OCT of the higher one | `9`, for a note or level |
| DIFF | X minus Y in volts | `E`, for a note or level |
| S&H | V/OCT of X, held each time Y plays a note | `F`, for a note or level |
| AND | Gate while both play | `8`, for a gate |
| OR | Gate while either plays | `9`, for a gate |
| XOR | Gate while only one plays | `E`, for a gate |
| X>Y | Gate while X is higher | `F`, for a gate |

The gates go straight into a drum or an envelope. For a voice that plays the lower of two tracks, patch MIN to its V/OCT and AND to its gate. For the higher one, use MAX and OR.

S&H is the only one whose gate has no jack here, because it is the gate of Y. Patch S&H into a Zhamba Split and you get it there. The other seven work in a splitter too.

The jacks above the knobs move X and Y with CV, one place for each volt. With the knob at 0, 0 to 7 V choose the tracks and 8 to 11 V the inputs, and then it starts over.

The details, for when you need them:

- A track counts as playing while the gate of its last note is open. A track that is muted or stopped isn't playing, and neither is one whose instrument was taken by another track.
- An input is read as V/OCT, and counts as playing from 1 V up. MIN and MAX always include it. An input with nothing in it is 0 V, which is `C-4`.
- If only one of the two tracks plays, MIN and MAX both follow that one. The MIN jack is the exception: it waits until both play again, so that a voice on MIN and AND finishes its release on the right note. If neither plays, both stay where they were.
- DIFF uses the last note of a track that isn't playing.
- X>Y is only high while one of its tracks plays. With an input on both X and Y it compares all the time.
- When X or Y starts a new note, open gates close for 1 ms so that envelopes restart. On X>Y only Y does this. Turning a knob doesn't restart anything.
- The jacks follow slides, vibrato and modulators. Commands read the plain note.

## Outputs and Zhamba Split

Each instrument's jack is one polyphonic cable with eight channels:

| Channel | Signal | Range |
| --- | --- | --- |
| 1 | V/OCT | 0 V is `C-4` |
| 2 | GATE | 0 or 10 V |
| 3 | VEL | 0 to 10 V |
| 4 | MOD | 0 to 10 V or -5 to 5 V, set on INST |
| 5 to 8 | CC1 to CC4 | 0 to 10 V or -5 to 5 V, set on INST |

Zhamba Split gives each channel its own jack and shows which instrument it is connected to. Any other polyphonic split module works as well.

If a note starts while the gate is still open, the gate closes for 1 ms so that envelopes restart.

The jacks of the logic centre each carry a single voltage, from -10 to 10 V, or 0 or 10 V for the gates.

## Clock, run and reset

With nothing in CLK, Zhamba uses the tempo on PROJECT. With a clock patched, it follows the clock. Set CLOCK IN to match: `4 PPQN` is one pulse for each step.

A clock alone doesn't start the song. Press PLAY, or patch RUN. When RUN stops the song and starts it again, it goes on from where it was. RST goes back to where playback started.

## Recording notes

1. Patch a pitch and a gate into two of the inputs, for example V/OCT and GATE of MIDI to CV into A and B.
2. On PROJECT, choose those inputs under RECORD. You can add one for velocity.
3. Open the phrase and make sure the screen's top line shows the instrument you want.
4. Press PLAY, then EDIT + PLAY to start recording. EDIT + PLAY again stops it.

Each note goes to the nearest step, in the song's scale. If the instrument's GATE is on HOLD, letting go of the key records an `OFF`. One undo takes back the whole recording.

## Using a game controller

1. Add **MIDI to Gate**, which comes with Rack. Choose Gamepad as its driver and your controller as its device.
2. Click a cell in its display and press a button on the controller. Do that for all eight keys.
3. Patch those eight outputs into the inputs above Zhamba's keys.

A MIDI pad controller works the same way with your usual MIDI driver.

Rack's own computer keyboard driver only sends its piano keys, so you can't use it for Space, Shift or the arrows. Click Zhamba and type instead.

## Things to try

**A bass that follows the lead.** With the lead on track 0, write this for the bass on another track. It plays whatever note the lead is on, an octave lower.

```
0   C-4 64 3   NTE 00   TSP F4
8   C-4 64 3   NTE 00
C   C-4 64 3   NTE 00
```

**Hat rolls from a button.** Patch a gate into A. The hats play normally, and roll while the gate is high.

```
0   C-4 64 2   RET 03   INP A0
4   C-4 64 2   RET 03   INP A0
```

**An answer in the gaps.** This track only plays while track 0 is silent. Give track 0's instrument a short GATE, such as `04`, because with HOLD it is never silent.

```
0   E-4 64 1   IFH 01
2   E-4 64 1   IFH 01
4   E-4 64 1   IFH 01
6   E-4 64 1   IFH 01
```

**Random notes in key.** Choose a scale on PROJECT. Each time this step plays, it is a note of the scale between `C-4` and the fifth above.

```
0   C-4 64 0   RND 07
```

**A voice made of two tracks.** Set X and Y to two melodic tracks. Patch MAX and OR to a third voice, and it plays the higher of the two whenever either one plays.

## When something doesn't work

**The keys do nothing.** Click Zhamba first. Rack gives the keyboard to whatever you clicked last.

**The song plays but I hear nothing.** Look at the window on the right. If an instrument's row moves, the notes are leaving through the jack at the end of that row, so check the cable and the split. If nothing moves, the steps probably have no number in the INST column, or the track is muted.

**Notes don't stop.** GATE on INST is on HOLD, which is the default. Give it a number of ticks, or put an `OFF` in the pattern.

**One track cuts another off.** They're playing the same instrument.

**A step with `IFH` never plays, or always does.** It listens to whether the other track's gate is open. If that instrument's GATE is on HOLD, the gate never closes between notes.

**I hear a different note from the one I wrote.** A scale is set under KEY on PROJECT, or something is transposing: PROJECT, the chain, a `TSP`, the instrument or its table.

**The clock is patched but nothing plays.** Press PLAY or patch RUN. If the song runs too fast or too slow, change CLOCK IN on PROJECT.

**The end of a sound is cut off.** If VEL opens your VCA, check that VEL on INST is on HOLD.

**VEL stays up after the note.** That is HOLD on INST. Change it to GATE if you want it to drop to 0 V.
