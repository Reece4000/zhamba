# Zhamba manual

Zhamba is an eight-track sequencer for VCV Rack. It sends pitch, gate, velocity and modulation to other modules and makes no sound itself.

This manual is for version 2.1.0. Version 2.0.0 doesn't have live mode, chords, the solo of several tracks or the fills.

[Your first pattern](#your-first-pattern) is an introduction to the module and to trackers. The other sections are reference.

- [The panel](#the-panel)
- [Your first pattern](#your-first-pattern)
- [How a song is put together](#how-a-song-is-put-together)
- [Keys](#keys)
- [Live mode](#live-mode)
- [Screens](#screens)
- [Commands](#commands)
- [Commands that use CV or another track](#commands-that-use-cv-or-another-track)
- [X, Y and the logic outputs](#x-y-and-the-logic-outputs)
- [Outputs and Zhamba Split](#outputs-and-zhamba-split)
- [Clock, run and reset](#clock-run-and-reset)
- [Recording from a keyboard](#recording-from-a-keyboard)
- [Using a game controller](#using-a-game-controller)
- [Patterns to try](#patterns-to-try)
- [Problems](#problems)

## The panel

![The panel with its parts labelled](img/panel.jpg)

| Part | What it's for |
| --- | --- |
| Main display, on the left | Shows and edits the song. It has eight screens, named along the top. Click a name to open that screen |
| Eight keys, below it | Move the cursor, change values and start playback. The computer keyboard does the same |
| Inputs A to D | CV and gates from other modules, for use in commands |
| X and Y, and the logic outputs | Compare two tracks and send out the result |
| CLK, RUN and RST | Clock, run and reset inputs, for synchronising with other modules |
| Instrument display, on the right | One row for each of the 12 instruments, with its most recent notes |
| Outputs | One for each instrument, at the end of its row |
| Zhamba Split | A second module. It has a separate jack for each signal in an instrument's output |

### The eight keys

<img src="img/keys.png" width="540" alt="The eight keys">

| On the panel | On your keyboard |
| --- | --- |
| <kbd>SHIFT</kbd> | Shift |
| <kbd>OPTION</kbd> | Z |
| <kbd>EDIT</kbd> | X |
| <kbd>PLAY</kbd> | Space |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>↑</kbd> <kbd>↓</kbd> | Arrow keys |

This manual uses the names on the panel. For <kbd>EDIT</kbd>, press X on the keyboard.

Click Zhamba before using the keyboard. Rack sends key presses to the last module you clicked.

## Your first pattern

Each picture shows the display after the steps below it. A blue number marks where to click in the step with that number.

### 1. Connect a sound

Add Zhamba, Zhamba Split, VCO, ADSR EG, VCA and AUDIO to the patch. VCO, ADSR EG and VCA are in VCV's free Fundamental plugin. AUDIO is part of Rack.

![The patch](img/patch.jpg)

| Cable | From | To |
| --- | --- | --- |
| Red | Zhamba, top output | Zhamba Split, IN |
| Yellow | Zhamba Split, V/OCT | VCO, V/OCT |
| Green | Zhamba Split, GATE | ADSR EG, GATE |
| Blue | VCO, SAW | VCA, IN |
| Purple | ADSR EG, ENV | VCA, the jack above IN |
| White | VCA, OUT | AUDIO, L/MON |

Select your sound card in the AUDIO module.

### 2. Play one note

<img src="img/first-note.png" width="540" alt="The PHRASE screen with one note">

1. Click **PHRASE** at the top of the display.
2. Click the first cell under **NOTE**.
3. Press <kbd>EDIT</kbd> (X on your keyboard). A note appears.
4. Press <kbd>PLAY</kbd> (Space).

The note plays, and repeats every two seconds.

The screen shows a phrase. A phrase has 16 steps, numbered 0 to 9 and A to F, which play from top to bottom and loop. The green triangle marks the step that is playing.

The first row reads `C-4 64 0`: note C-4, velocity 64, instrument 0.

### 3. Add two more notes

You can edit while the phrase plays.

<img src="img/first-notes.png" width="540" alt="Three notes in the phrase">

1. Click the NOTE cell in row 4.
2. Press <kbd>EDIT</kbd>. Another C-4 appears.
3. Hold <kbd>EDIT</kbd> and press <kbd>→</kbd> three times. The note goes up a semitone each time, to D#4.
4. Click the NOTE cell in row 8.
5. Press <kbd>EDIT</kbd>. D#4 appears, the last note entered.
6. Hold <kbd>EDIT</kbd> and press <kbd>↑</kbd> once. The note goes up an octave, to D#5.

To delete a note, click it, hold <kbd>EDIT</kbd> and press <kbd>OPTION</kbd>.

### 4. Turn a note into an arpeggio

A command changes how a step plays. Each step has three CMD columns. `ARP` is the command for an arpeggio.

<img src="img/first-arp.png" width="540" alt="ARP 37 on row 8">

1. Click the first CMD cell in row 8.
2. Press <kbd>EDIT</kbd>. `ARP 00` appears.
3. Click the `00`.
4. Hold <kbd>EDIT</kbd> and press <kbd>↑</kbd> three times. This raises the first digit: `30`.
5. Still holding <kbd>EDIT</kbd>, press <kbd>→</kbd> seven times. This raises the second digit: `37`.

Row 8 plays three notes in rapid sequence: the written note, 3 semitones above it, and 7 semitones above it. This is a minor chord.

To choose a different command, click `ARP`, hold <kbd>EDIT</kbd> and press <kbd>↓</kbd>. The list of commands opens. Select one with the arrows or click it, then release <kbd>EDIT</kbd>.

<img src="img/commands.png" width="540" alt="The list of commands">

### 5. Make the notes shorter

GATE, on the INST screen, sets the length of an instrument's notes. The default is `HOLD`: each note lasts until the next one starts.

<img src="img/first-gate.png" width="540" alt="The INST screen with GATE at 06">

1. Click **INST** at the top of the display.
2. Click `HOLD`, next to GATE.
3. Hold <kbd>EDIT</kbd> and press <kbd>→</kbd> six times. `HOLD` changes to `06`.

Each note ends before the next one starts.

GATE is measured in ticks. A step is 6 ticks long, so `06` makes each note one step long.

### 6. Put the phrase in a song

A song is made of chains, and a chain is made of phrases. Put the phrase into a chain first, then put the chain into the song.

<img src="img/first-chain.png" width="540" alt="The CHAIN screen">

1. Click **CHAIN** at the top of the display.
2. Click the first cell under PH (phrase).
3. Press <kbd>EDIT</kbd>. `00` appears. This is phrase 00, the one you wrote.

<img src="img/first-song.png" width="540" alt="The SONG screen">

1. Click **SONG** at the top of the display.
2. Click the first cell of track 0.
3. Press <kbd>EDIT</kbd>. `00` appears. This is chain 00.
4. Press <kbd>PLAY</kbd> to stop the phrase, then press it again to play the song.

<kbd>PLAY</kbd> plays the song on the SONG screen, the chain on the CHAIN screen and the phrase on the PHRASE screen.

### 7. Add a second track

The second track uses instrument 1. Its output is the second from the top, with the orange ring. Connect a second Zhamba Split and a second set of sound modules to it.

<img src="img/second-song.png" width="540" alt="Chain 01 on track 1">

1. Click **SONG** at the top of the display.
2. Click the first cell of track 1.
3. Press <kbd>EDIT</kbd> twice, quickly. The first press enters `00`. The second changes it to `01`, the next unused chain.

<img src="img/second-chain.png" width="540" alt="Phrase 01 in chain 01">

1. Click **CHAIN**. Chain 01 opens.
2. Click the first cell under PH.
3. Press <kbd>EDIT</kbd> twice, quickly. `01` appears, the next unused phrase.

<img src="img/second-phrase.png" width="540" alt="A note on instrument 1">

1. Click **PHRASE**. Phrase 01 opens.
2. Click the first cell under NOTE.
3. Press <kbd>EDIT</kbd>. A note appears.
4. Click the `0` under INST.
5. Hold <kbd>EDIT</kbd> and press <kbd>→</kbd> once. The `0` changes to `1`.

To hear both tracks, click **SONG**, press <kbd>PLAY</kbd> to stop, and press it again to start. A track added during playback is silent until playback restarts.

The song is saved in the Rack patch. Every edit can be undone with Rack's undo.

## How a song is put together

![A song contains chains, and a chain contains phrases](img/parts.png)

- **The song** has eight tracks, side by side. Each cell holds the number of a chain. Every track plays down its own column. When it gets to an empty cell, it goes back to the top and repeats.
- **A chain** is a list of up to 16 phrases, played one after another.
- **A phrase** has 16 steps, with the notes and commands.

In the picture, the first cell of the song says `00`, which means chain 00. The first line of chain 00 says `00`, which means phrase 00.

The same phrase or chain can be used in any number of places. Editing it changes all of them. To edit it in one place only, [clone it](#copy-paste-and-clone) first.

**Tracks and instruments are separate.** A track plays notes. The instrument of each note determines its output. Any track can use any instrument, and can use a different one on every step. If two tracks play the same instrument, the newer note replaces the older one, unless the instrument has more than one [voice](#chords).

### Numbers

Numbers are hexadecimal: 0 to 9, then A to F. `0A` is ten, `10` is sixteen and `FF` is 255.

Negative values count down from `FF`. `FF` is -1, `FE` is -2 and `F4` is -12, one octave down.

The line at the bottom of the display shows the meaning of the selected value, for example "Gate closes after 6 ticks".

## Keys

The keys respond to the computer keyboard, the mouse, and gates at the jacks above them.

To hold one key and press another with the mouse, do one of these:

- Press the first key and drag onto the second.
- Right-click the first key to hold it down. Right-click it again to release it.

An arrow repeats while it is held. To set the speed, right-click the panel and choose Repeat delay or Repeat interval.

In the tables below, <kbd>EDIT</kbd> + <kbd>→</kbd> means hold <kbd>EDIT</kbd> and press <kbd>→</kbd>.

### Move around

| To do this | Press |
| --- | --- |
| Move the cursor | An arrow, or click a cell |
| Open the next screen | <kbd>SHIFT</kbd> + an arrow, or click its name |
| Switch [live mode](#live-mode) on or off, on SONG | <kbd>SHIFT</kbd> + <kbd>←</kbd> |
| Go to the next track, on CHAIN and PHRASE | <kbd>OPTION</kbd> + <kbd>←</kbd> or <kbd>→</kbd> |
| Go to the next phrase of the chain, on PHRASE | <kbd>OPTION</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |
| Go to the next chain of the track, on CHAIN | <kbd>OPTION</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |
| Go to the next instrument, on INST and MODS | <kbd>OPTION</kbd> + <kbd>←</kbd> or <kbd>→</kbd> |
| Move 4 instruments, on INST and MODS | <kbd>OPTION</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |
| Go to the next table or groove, on TABLE and GROOVE | <kbd>OPTION</kbd> + <kbd>←</kbd> or <kbd>→</kbd> |
| Move 16 rows, on SONG | <kbd>OPTION</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |

The screens are arranged as their names are at the top of the display. PHRASE is to the right of CHAIN, and GROOVE is above PHRASE.

### Change things

| To do this | Press |
| --- | --- |
| Fill an empty cell with the last value you used | <kbd>EDIT</kbd> |
| Get the next unused chain, phrase or instrument | <kbd>EDIT</kbd> twice, quickly |
| Change a value a little | <kbd>EDIT</kbd> + <kbd>←</kbd> or <kbd>→</kbd> |
| Change a value a lot: a note by an octave, a number by 16, an instrument by 4, the tempo by 10 | <kbd>EDIT</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |
| Open the list of commands | <kbd>EDIT</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd>, on a command |
| Delete | <kbd>EDIT</kbd> + <kbd>OPTION</kbd> |
| End a note early, by writing `OFF` | <kbd>EDIT</kbd> + <kbd>OPTION</kbd>, on an empty NOTE cell |
| Set a setting back to its default | <kbd>EDIT</kbd> + <kbd>OPTION</kbd>, on INST, MODS and PROJECT |

While playback is stopped, holding <kbd>EDIT</kbd> on a step plays that step with its commands.

### Copy, paste and clone

To copy:

1. Move the cursor to the first cell.
2. Hold <kbd>SHIFT</kbd>, press <kbd>OPTION</kbd>, and release both. The cell is selected.
3. Extend the selection with the arrows.
4. Press <kbd>OPTION</kbd> to copy, or <kbd>EDIT</kbd> + <kbd>OPTION</kbd> to cut.
5. Move the cursor to the destination and press <kbd>SHIFT</kbd> + <kbd>EDIT</kbd> to paste.

To select the whole row in step 2, press <kbd>OPTION</kbd> a second time before releasing <kbd>SHIFT</kbd>. A third press selects the whole screen.

With cells selected:

| To do this | Press |
| --- | --- |
| Change every selected value a little | <kbd>EDIT</kbd> + <kbd>←</kbd> or <kbd>→</kbd> |
| Change every selected value a lot. Select cells of one column | <kbd>EDIT</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |
| Move the selected cells up or down. Select several columns, or use any selection on SONG | <kbd>EDIT</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |
| Fill in the values between the first and last row. Select at least three rows of one column | <kbd>SHIFT</kbd> + <kbd>EDIT</kbd> |
| Repeat the first note over the selection, on every step. Press again for every 2nd, 3rd, 4th, 6th and 8th step | <kbd>OPTION</kbd> + <kbd>←</kbd> |
| Write a random rhythm | <kbd>OPTION</kbd> + <kbd>→</kbd> |
| Give the notes random pitches | <kbd>OPTION</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |

The last three fill a selection in the NOTE or VEL column on PHRASE. You can press the arrows as often as you like while you hold <kbd>OPTION</kbd>, and they count as one step of undo.

- The rhythms use the selection's first note, with its velocity and instrument. Without a note in the selection, they use the last note you entered.
- Random pitches are up to an octave above or below the first note, in the scale set on PROJECT.
- With VEL in the selection too, a random rhythm also gets random velocities. With only VEL selected, <kbd>→</kbd> gives the notes random velocities and changes nothing else.

To clone a phrase, chain or instrument into a separate copy:

1. Move the cursor to a phrase number on CHAIN, a chain number on SONG, or an instrument number on PHRASE.
2. Hold <kbd>SHIFT</kbd>. Press <kbd>OPTION</kbd>, then <kbd>EDIT</kbd>.

The number in the cell changes to that of the copy.

A cloned chain still uses the same phrases. To clone the phrases too, press <kbd>EDIT</kbd> a second time before you release <kbd>SHIFT</kbd>.

To copy an instrument's settings, press <kbd>SHIFT</kbd> + <kbd>OPTION</kbd> on INST or MODS. Go to another instrument and press <kbd>SHIFT</kbd> + <kbd>EDIT</kbd> to paste them.

### Play, mute and solo

| To do this | Press |
| --- | --- |
| Start or stop what is on the screen: the song or the chain from the row the cursor is on, or the phrase | <kbd>PLAY</kbd> |
| Play the song from the row the cursor is on in SONG. On other screens than SONG and PROJECT, it starts at the phrase the cursor is on in CHAIN | <kbd>SHIFT</kbd> + <kbd>PLAY</kbd> |
| Mute this track while you hold the keys | <kbd>OPTION</kbd> + <kbd>SHIFT</kbd> |
| Mute this track and leave it muted | <kbd>OPTION</kbd> + <kbd>SHIFT</kbd>, then release <kbd>OPTION</kbd> first |
| Solo this track | <kbd>OPTION</kbd> + <kbd>PLAY</kbd>. Release <kbd>OPTION</kbd> first to keep it |
| Solo this track and all tracks to its left, on SONG. The same keys again unmute all | <kbd>OPTION</kbd> + <kbd>←</kbd> |
| Solo this track and all tracks to its right, on SONG | <kbd>OPTION</kbd> + <kbd>→</kbd> |
| Continue with the cursor's row on all tracks, on SONG | <kbd>←</kbd> + <kbd>PLAY</kbd> |
| Unmute all tracks | <kbd>SHIFT</kbd> + <kbd>OPTION</kbd> + <kbd>PLAY</kbd> |
| Play the instrument, on INST, MODS and TABLE | <kbd>EDIT</kbd> + <kbd>PLAY</kbd> |
| Start or stop [recording](#recording-from-a-keyboard), on the other screens | <kbd>EDIT</kbd> + <kbd>PLAY</kbd> |

When the song starts at a phrase further down a chain, every other track starts where it would be by then. A track with a shorter chain is already in its next one.

## Live mode

In live mode, each track plays on its own, and you choose what it plays next. Use it to try out sections or to arrange a song while it plays.

1. On SONG, press <kbd>SHIFT</kbd> + <kbd>←</kbd>. SONG at the top changes to LIVE.
2. Move the cursor to a chain and press <kbd>PLAY</kbd>. Its track starts.
3. Move to a chain on another track and press <kbd>PLAY</kbd>. It waits for the chain that plays now to end, and then starts. Until then a green triangle flashes beside it.

<img src="img/live.png" width="540" alt="Live mode, with chain 05 waiting on track 4">

In this picture, chain 05 on track 4 starts as soon as chain 06 ends.

To return to normal playback, press <kbd>SHIFT</kbd> + <kbd>←</kbd> again. What plays carries on from where it is.

| To do this | Press |
| --- | --- |
| Start a chain after the one that plays now | <kbd>PLAY</kbd> |
| Start it at the end of the phrase | <kbd>PLAY</kbd> twice |
| Start it at once | Select it and press <kbd>PLAY</kbd>. The selection can cover several tracks |
| Start a row on all tracks | <kbd>←</kbd> + <kbd>PLAY</kbd> |
| Stop a track when its chain ends | <kbd>SHIFT</kbd> + <kbd>PLAY</kbd>, or <kbd>PLAY</kbd> on an empty cell |
| Stop all tracks | <kbd>PLAY</kbd> on any other screen |

A track repeats the chains that stand directly below one another, so a chain with an empty cell above and below it loops by itself.

With <kbd>←</kbd> + <kbd>PLAY</kbd>, all tracks change together when the longest chain ends. Tracks with an empty cell in that row stop. These keys work outside live mode too.

LIVE QUANTIZE on PROJECT sets another moment for the change. `CHAIN` waits for the end of the chain. A number is a length in steps, counted from the start: with `10`, which is 16 steps, a chain starts at the next multiple of 16 steps.

A pulse at RST restarts each track's chain and starts everything that is waiting.

## Screens

### SONG

<img src="img/song.png" width="540" alt="The SONG screen">

There is one column for each track and room for 256 rows. A green triangle shows which row each track is playing. It is dimmer when the track is muted.

In this picture the first six tracks have four rows each. When a track finishes row 03, it goes back to row 00.

An empty row separates one section of the song from the next, and each section loops by itself. To play a section, move the cursor to its first row and press <kbd>SHIFT</kbd> + <kbd>PLAY</kbd>.

### CHAIN

<img src="img/chain.png" width="540" alt="The CHAIN screen">

- **PH** is the number of the phrase.
- **TSP** transposes that phrase, in semitones.
- **STEPS** is a small picture of the phrase. Each block is a note. Its colour shows the instrument and its height shows the velocity.

### PHRASE

<img src="img/phrase.png" width="540" alt="The PHRASE screen">

- **NOTE** is the pitch. `C-4` sends 0 V. `OFF` ends the note that is playing.
- **VEL** is the velocity, from `00` to `7F`.
- **INST** is the instrument, from `0` to `B`. It has the same colour as that instrument's output jack.
- **CMD** is a [command](#commands) and its value. Each step can have three, and they run from left to right.

A step with a note and no instrument changes the pitch without starting a new note (legato). A step with an instrument and no note plays the previous note again.

### INST

<img src="img/inst.png" width="540" alt="The INST screen">

The settings of one instrument. To open another instrument, click its row in the instrument display.

| Setting | What it does |
| --- | --- |
| NAME | Up to eight letters. Hold <kbd>EDIT</kbd> and press <kbd>←</kbd> or <kbd>→</kbd> for the next letter, <kbd>↑</kbd> or <kbd>↓</kbd> to move 8 letters |
| VOICES | How many notes this instrument can play at once. `AUTO` is as many as the song needs. See [Chords](#chords) |
| TRANSPOSE | Moves all notes of this instrument, in semitones |
| GATE | How long a note lasts, in ticks. `HOLD` means until the next note |
| TABLE | The [table](#table) that starts with every note |
| TABLE SPEED | How many ticks each row of the table lasts. With `00`, the table moves on one row with every note |
| ARP SPEED | How many ticks each note of an `ARP` lasts |
| VEL | What the velocity output does when a note ends. `HOLD` keeps the voltage. `GATE` drops it to 0 V |

The lower half shows the instrument's eight output signals and their current voltages. MOD and CC1 to CC4 are general-purpose modulation outputs, for example for a filter's cutoff. They have these settings:

- **NAME**: a label for the CC, up to six letters.
- **RANGE**: 0 to 10 V, or -5 to 5 V.
- **VALUE**: the voltage at the start of every note. Commands and modulators change it from there.

### MODS

<img src="img/mods.png" width="540" alt="The MODS screen">

Each instrument has three modulators. TYPE selects the kind of modulator, TO its destination and AMOUNT its depth. The destinations are the instrument's pitch, velocity, MOD and CC1 to CC4.

| Type | What it does |
| --- | --- |
| AHD | An envelope with attack, hold and decay. It runs to the end, even if the note is shorter |
| ADSR | An envelope with attack, decay, sustain and release. The release starts when the note ends |
| LFO | A repeating shape. STEPS is the length of one cycle, in steps |

Times are in ticks. An LFO also has a TRIG setting:

- `FREE` runs continuously.
- `RETR` restarts with every note.
- `ONCE` restarts with every note and stops after one cycle.

AMOUNT ranges from `-7F` to `+7F`. Its scale depends on the destination:

- On PITCH, `04` is one semitone.
- On MOD and the CCs, `7F` is 10 V for an envelope, and 5 V up and down for an LFO. It is added to the VALUE on the INST screen.
- On VEL, it shapes the velocity output. With VEL connected to a VCA, a modulator can replace an envelope module.

### TABLE

<img src="img/table.png" width="540" alt="The TABLE screen">

A table runs while a note plays. Each row can transpose the note, change its velocity and run commands. Instrument 0 uses table 00, instrument 1 uses table 01, and so on, unless you change TABLE on the INST screen.

In this example TABLE SPEED is `06`, so each row lasts one step:

- Row 0 plays the note as it is.
- Row 1 plays it 12 semitones higher.
- Rows 2 and 3 play the note, then the note 7 semitones higher.
- Row 4 jumps back to row 2 with `HOP 02`, so rows 2 and 3 repeat.

The VEL column lowers the velocity from row to row. The table stops when the note ends. Without a `HOP`, it returns to row 0 after row F.

### GROOVE

<img src="img/groove.png" width="540" alt="The GROOVE screen">

A groove sets how many ticks each step lasts. The normal length is 6.

For swing, enter `07` in row 0 and `05` in row 1. For more swing, use `08` and `04`. <kbd>EDIT</kbd> + <kbd>↑</kbd> on row 0 adds a tick to that row and removes one from the next.

The groove repeats from the first empty row. All tracks use groove 00 by default. The command `GRV` selects another groove for one track.

### PROJECT

<img src="img/project.png" width="540" alt="The PROJECT screen">

| Setting | What it does |
| --- | --- |
| TEMPO | 20 to 300 BPM |
| TRANSPOSE | Moves the whole song, in semitones |
| KEY | The key and the scale. Notes outside the scale play as the nearest note in it, and so do the notes of `ARP`. TRANSPOSE on INST, tables and modulators come after this and can leave the scale. `CHROMATIC` turns it off |
| LIVE QUANTIZE | When a waiting chain starts in [live mode](#live-mode): at the end of the `CHAIN`, or every so many steps |
| CLOCK IN | How many clock pulses there are in a quarter note: 4, 8, 12 or 24 |
| RUN IN | `TRIGGER`: each trigger starts or stops the song. `GATE`: the song plays while the gate is high |
| INPUTS | The voltage range of each input, A to D: 0 to 10 V, or -5 to 5 V |
| RECORD | The inputs that pitch, gate and velocity are recorded from |
| RECORD RANGE | `V/OCT` for a keyboard or sequencer. `1 OCT` to `5 OCT` spread the input's range over that many octaves, for an LFO or a knob |
| NOTE PREVIEW | Plays a step while <kbd>EDIT</kbd> is held on it |
| THEME | The colours of the display |
| NEW SONG | Clears the song. Press <kbd>EDIT</kbd> twice. It can be undone |

## Commands

Commands go in the CMD columns of a phrase or table. A command has three letters and a two-digit value.

In the tables below, `xx` is a value used as one number. `x` and `y` are the first and second digit of a value whose digits have separate functions. In `ARP 37`, `x` is 3 and `y` is 7.

### Pitch

| Command | What it does | Example |
| --- | --- | --- |
| `ARP xy` | Arpeggio. Plays the note, then `x` semitones above it, then `y` semitones above it, and repeats | `ARP 37` is a minor chord, `ARP 47` is major |
| `CHD xy` | Plays a chord on the note. `y` is the chord, and `x` from 0 to 3 is its inversion. See [Chords by name](#chords-by-name) | `CHD 07` is a minor 7, `CHD 17` its first inversion |
| `OFS xy` | Adds two notes, `x` and `y` semitones above this one. 0 adds none. Every `OFS` on a step adds its own | `OFS 37` is a minor chord, `OFS 47` is major |
| `SLD xx` | Slides from the previous note to this one in `xx` ticks | `SLD 06` takes one step |
| `VIB xy` | Vibrato. `x` is the speed and `y` is the depth | `VIB 54` goes half a semitone up and down, about 6 times a second at 120 BPM |
| `TSP xx` | Transposes the track by `xx` semitones, until the next `TSP` | `TSP 0C` is an octave up, `TSP F4` an octave down, `TSP 00` back to normal |

### Chords by name

<img src="img/chords.png" width="540" alt="A phrase with four chords">

| | Chord | Semitones | | Chord | Semitones |
| --- | --- | --- | --- | --- | --- |
| `CHD 00` | Major | 0 4 7 | `CHD 40` | Minor 9 | 0 3 7 10 14 |
| `CHD 01` | Minor | 0 3 7 | `CHD 41` | Dominant 9 | 0 4 7 10 14 |
| `CHD 02` | Diminished | 0 3 6 | `CHD 42` | 6/9 | 0 4 7 9 14 |
| `CHD 03` | Augmented | 0 4 8 | `CHD 43` | Minor 6/9 | 0 3 7 9 14 |
| `CHD 04` | Sus2 | 0 2 7 | `CHD 44` | Power | 0 7 12 |
| `CHD 05` | Sus4 | 0 5 7 | `CHD 45` | Minor 11 | 0 3 7 10 14 17 |
| `CHD 06` | Major 7 | 0 4 7 11 | `CHD 46` | 7 sus4 | 0 5 7 10 |
| `CHD 07` | Minor 7 | 0 3 7 10 | `CHD 47` | Minor major 7 | 0 3 7 11 |
| `CHD 08` | Dominant 7 | 0 4 7 10 | `CHD 48` | 7 ♭9 | 0 4 7 10 13 |
| `CHD 09` | Diminished 7 | 0 3 6 9 | `CHD 49` | 7 ♯9 | 0 4 7 10 15 |
| `CHD 0A` | Minor 7 ♭5 | 0 3 6 10 | `CHD 4A` | Major 7 ♯11 | 0 4 7 11 18 |
| `CHD 0B` | Add 9 | 0 4 7 14 | `CHD 4B` | 13 | 0 4 7 10 14 21 |
| `CHD 0C` | Minor add 9 | 0 3 7 14 | `CHD 4C` | Fourths | 0 5 10 15 |
| `CHD 0D` | 6 | 0 4 7 9 | `CHD 4D` | Fifths | 0 7 14 |
| `CHD 0E` | Minor 6 | 0 3 7 9 | `CHD 4E` | Octave | 0 12 |
| `CHD 0F` | Major 9 | 0 4 7 11 14 | `CHD 4F` | Two octaves | 0 12 24 |

The first digit is the inversion. `CHD 07` is the root position, and `CHD 17`, `CHD 27` and `CHD 37` are the three inversions. Each one raises the lowest note by an octave. The chords on the right do the same from `4` to `7`.

- <kbd>EDIT</kbd> + <kbd>←</kbd> or <kbd>→</kbd> on the value changes the chord, and <kbd>EDIT</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> the inversion. The line at the bottom of the display names it.
- `CHD` and `OFS` can be on the same step: `CHD 01` with `OFS E0` is a minor chord with a ninth.
- All notes of a chord are moved into the scale set on PROJECT.
- A chord lasts for its own note. The next note is single again.
- On a step without a note, `CHD` and `OFS` change the chord that is playing, without starting it again. `OFS 00` leaves only its lowest note.
- `RND` and `INP` to the right of `CHD` choose the chord at random, or from a voltage.

### Playing notes

| Command | What it does | Example |
| --- | --- | --- |
| `CHA xx` | Chance of playing the note and the commands to the left. `00` is never, `FF` is always | `CHA 80` plays half the time |
| `DEL xx` | Plays the step `xx` ticks late. If another note comes first, the late one is dropped | `DEL 03` is half a step late |
| `KIL xx` | Ends the note after `xx` ticks | `KIL 03` ends it after half a step |
| `RET xy` | Retrigger. Plays the note again every `y` ticks until the next note. `x` changes the velocity each time: 1 to 7 makes it quieter, 9 to F makes it louder. With `y` at 0, the note is played once more, after `x` ticks. `RET 00` ends it | `RET 03` plays twice in each step. `RET 23` does the same and fades out. `RET 30` plays one more note, after half a step |
| `REP xx` | Repeats the last command of this column on this step and every step after it, adding `xx` each time. `REP 00` ends it | `CC1 10`, then `REP 08` on the next step, gives `CC1 18`, `CC1 20`, `CC1 28` |
| `RND xy` | Random. Adds up to `x` to the first digit and up to `y` to the second digit of the command on its left. In the first CMD column it raises the note, by up to `x` octaves and `y` semitones | `RND 07` in the first column raises the note by 0 to 7 semitones |
| `INS xx` | Plays this step on another instrument. The next steps stay on it until one names an instrument | `INS 03` plays it on instrument 3 |

### Outputs

These commands set a voltage, which lasts until the instrument's next note. On a step without a note, they change the note that is playing.

| Command | What it does | Example |
| --- | --- | --- |
| `VEL xx` | The velocity output, `00` to `7F` | `VEL 40` is 5 V |
| `MOD xx` | The MOD output, `00` to `FF` | `MOD 80` is 5 V, if the range is 0 to 10 V |
| `CC1 xx` to `CC4 xx` | The outputs CC1 to CC4, `00` to `FF` | `CC1 FF` is the highest voltage |

### Song

| Command | What it does |
| --- | --- |
| `HOP 0y` | Ends the phrase here and goes to step `y` of the next one. `HOP 00` on step 8 makes a phrase 8 steps long |
| `HOP xy`, with `x` from 1 to E | Goes back to step `y`, `x` times. `HOP 24` on step 7 plays steps 4, 5 and 6 three times, then step 7 |
| `HOP FF` | Stops the track |
| `GRV xx` | Changes this track to groove `xx` |
| `TBL xx` | Runs table `xx` on this note |
| `TMP xx` | Sets the tempo in BPM. `TMP 78` is 120 |

In a table:

- `HOP 0y` goes to row `y` of the same table and keeps looping. On row `y` itself, it holds that row.
- `HOP xy` goes back to row `y`, `x` times, also if `x` is F.
- `DEL xx` makes the row last `xx` ticks longer.
- `CHD`, `GRV`, `INS`, `OFS` and `REP` do nothing.

## Commands that use CV or another track

Six commands read a voltage at the inputs A to D, another track, or a logic output.

Example: with a gate connected to input A, a step with `IFH A0` plays only while that gate is high. `IFH` stands for "if high", and `A` is the input.

The first digit of the value selects the source:

| First digit | Source |
| --- | --- |
| `A` to `D` | An input |
| `0` to `7` | A track |
| `8`, `9`, `E`, `F` | One of the [logic outputs](#x-y-and-the-logic-outputs) |

An input is high at 1 V and above. A track is high while one of its notes is playing.

| Command | What it does | Example |
| --- | --- | --- |
| `IFH xy` | Plays the note, and the commands to its left, only if `x` is high. If `y` is 1, only if `x` is low | `IFH A0` plays while input A is high. `IFH 01` plays while track 0 is silent |
| `NTE x0` | Plays the note from `x` in place of the written note | `NTE A0` takes it from a keyboard at input A. `NTE 30` plays the same note as track 3 |
| `NTE xy`, with `y` from 1 to 9 | Raises the written note by up to `y` octaves, in proportion to the level of `x` | `NTE A2` raises it by one octave with input A at half its range |
| `INP xy` | Scales the value of the command on its left by the level of `x`. If `y` is 1, the scaling is inverted | `RET 03` followed by `INP A0`: no retrigger at 0 V, full retrigger at 10 V |
| `JMP xy` | Jumps to one of the first `y` steps. The level of `x` selects the step. `y` at 0 means all 16 | `JMP A4` jumps to step 0, 1, 2 or 3 |
| `HLD xy` | Repeats this step while `x` is high. If `y` is 1, while it is low | `HLD A0` repeats the step while input A is high |
| `REV xy` | Plays backwards while `x` is high. If `y` is 1, while it is low | `REV A0` plays backwards while input A is high |

The level of an input is its position within the range set by INPUTS on PROJECT. The level of a track is the velocity of its note.

In the first CMD column, `INP` scales the velocity of the note.

A step that reads a track which starts a note on the same step gets the new note. The order of the tracks makes no difference.

The display beside each input shows its voltage. The letter lights up when a command reads the input.

## X, Y and the logic outputs

X and Y each select a track or an input. The jacks below them send out the result of comparing the two.

The display beside each jack says `TRK` and the number of the track, or `IN` and the letter of the input. These are tracks, not instruments. If track 2 plays instrument 0, select 2. The letter X or Y lights up in the colour of the instrument that the track is playing.

To make a voice that plays the higher note of two tracks:

<img src="img/logic.png" width="540" alt="X, Y and the logic outputs">

1. Turn X to the first track (4 in the picture).
2. Turn Y to the second track (3 in the picture).
3. Connect MAX to the V/OCT input of an oscillator.
4. Connect OR to the gate input of its envelope.

The numbers 0 to 7 around each knob are the tracks, and A to D are the inputs. Clicking a number also selects it. The lamps flash when a track or input plays.

The jacks on the left send a pitch:

| Jack | What it sends |
| --- | --- |
| MIN | The lower note of X and Y |
| MAX | The higher note of X and Y |
| DIFF | The pitch of X minus the pitch of Y, in volts |
| S&H | The note of X at the moment when Y last started a note. It stays there until Y starts another |

The jacks on the right send a gate:

| Jack | When the gate is high |
| --- | --- |
| AND | Both are playing |
| OR | At least one is playing |
| XOR | Exactly one is playing |
| X>Y | X is higher than Y |

Use AND as the gate for MIN, and OR as the gate for MAX. The gate for S&H is the gate of Y: connect S&H to a Zhamba Split and use the split's GATE jack.

The jack above each knob moves it with CV, one position per volt.

### Using the results in a pattern

The [commands that read a source](#commands-that-use-cv-or-another-track) can also read these results. `IFH`, `HLD` and `REV` read the gate. `NTE x0` reads the pitch. `NTE` with `y` from 1 to 9, `INP` and `JMP` read the velocity.

| First digit | Gate | Pitch |
| --- | --- | --- |
| `8` | AND | MIN |
| `9` | OR | MAX |
| `E` | XOR | DIFF |
| `F` | X>Y | S&H |

`IFH 80` plays a step only while X and Y both play. `NTE 90` plays the higher note of the two.

### Details

- **Muted tracks.** A muted or stopped track counts as silent.
- **Only one of two tracks is playing.** MAX, and commands that use MIN or MAX, follow the one that plays. The MIN jack keeps its last note until both play again, so the end of a voice on MIN and AND stays in tune.
- **Neither is playing.** MIN and MAX keep their last note.
- **Inputs.** An input is read as V/OCT, and it counts as playing from 1 V up. MIN and MAX always include it. An input with no cable is 0 V, which is C-4.
- **DIFF** uses the last note of a track that has stopped.
- **X>Y** is only high while one of the tracks is playing. If X and Y are both inputs, it compares them all the time.
- **New notes.** When X or Y starts a new note, an open gate closes for 1 ms so that envelopes start again. X>Y only does this for Y.
- **Slides, vibrato and modulators.** The jacks follow them. Commands use the note without them.

## Outputs and Zhamba Split

Every instrument has one output, which carries eight signals in one cable. Zhamba Split gives each signal its own jack, and its display shows which instrument it is connected to. Other polyphonic split modules work too.

| Channel | Signal | Voltage |
| --- | --- | --- |
| 1 | V/OCT | 0 V is C-4 |
| 2 | GATE | 0 or 10 V |
| 3 | VEL | 0 to 10 V |
| 4 | MOD | 0 to 10 V, or -5 to 5 V |
| 5 to 8 | CC1 to CC4 | 0 to 10 V, or -5 to 5 V |

You choose the range of MOD and the CCs on the INST screen.

If a note starts while the previous one is still held, the gate closes for 1 ms so that envelopes start again.

### Chords

There are two ways to play a chord:

- On one track, with `CHD` or `OFS` on the step. See [Chords by name](#chords-by-name).
- On several tracks, with one note on each and the same instrument on all of them.

To hear all of its notes:

1. Enter the chord.
2. Connect the instrument's output to [Antioch](../antioch/manual.md), or to a Zhamba Split.
3. From the split, connect V/OCT, GATE and VEL to a polyphonic synth.

V/OCT, GATE and VEL of the split have one channel for each voice. MOD and the CCs stay single, because they belong to the whole instrument.

VOICES on INST is how many notes the instrument can play at once. `AUTO` counts what the song needs: one for each track that uses the instrument, or more for a track with chords. The number after it is the result. To make tracks cut each other off, set VOICES to 1. Each track's next note or chord replaces its last one. If there are more notes than voices, a new note takes a silent voice, or else the oldest note's.

The cable itself carries only the newest note, and of a chord from one track the lowest. Split modules by others, and other modules connected directly to the output, get that one.

## Clock, run and reset

- **CLK.** Without a cable, Zhamba uses the tempo on PROJECT. With a clock connected, it follows the clock. Set CLOCK IN on PROJECT to match it: `4 PPQN` is one pulse per step.
- **RUN** starts and stops the song. Playback resumes from where it stopped.
- **RST** returns to where playback started, and ends every note.

A clock does not start the song. Press <kbd>PLAY</kbd> or use RUN.

If you bypass Zhamba in Rack, its outputs are silent and the song goes on.

## Recording from a keyboard

1. Connect V/OCT of Rack's MIDI to CV module to input A, and its GATE to input B.
2. On PROJECT, set RECORD to `A` for the pitch and `B` for the gate. To record velocity, connect it to another input and select that input.
3. Open the phrase to record into.
4. Press <kbd>PLAY</kbd> to start playback.
5. Press <kbd>EDIT</kbd> + <kbd>PLAY</kbd> to start recording. All notes are recorded with the instrument that the top of the display shows at that moment.
6. Press <kbd>EDIT</kbd> + <kbd>PLAY</kbd> again to stop recording.

Notes are moved to the nearest step and to the scale set on PROJECT. One undo removes the whole recording. If you edit something by hand in between, it is an undo step of its own.

If the instrument's GATE is `HOLD`, releasing a key records an `OFF`.

## Using a game controller

1. Add Rack's **MIDI to Gate** module.
2. In that module, choose Gamepad as the driver and then your controller.
3. Click a cell in its display and press a button on the controller. Do this for eight buttons.
4. Connect those eight outputs to the jacks above Zhamba's keys.

A MIDI pad controller works the same way, with your usual MIDI driver.

## Patterns to try

Each line is one step. The columns are the same as on the PHRASE screen: step, note, velocity, instrument, commands.

**A bass that follows the lead.** With the lead on track 0, enter this on another track. The bass plays the lead's note one octave lower.

```
0   C-4 64 3   NTE 00   TSP F4
8   C-4 64 3   NTE 00
C   C-4 64 3   NTE 00
```

**Hi-hat rolls from a button.** Connect a gate from a button to input A. The hats play single notes, and roll while the button is held.

```
0   C-4 64 2   RET 03   INP A0
4   C-4 64 2   RET 03   INP A0
```

**A part that fills the gaps.** These steps play only while track 0 is silent. Set the GATE of the instrument on track 0 to a short value such as `04`. With `HOLD`, the track is never silent.

```
0   E-4 64 1   IFH 01
2   E-4 64 1   IFH 01
4   E-4 64 1   IFH 01
6   E-4 64 1   IFH 01
```

**Random notes that stay in key.** Set a key and scale on PROJECT. This step plays a random note of the scale between C-4 and G-4.

```
0   C-4 64 0   RND 07
```

## Problems

**The keys do nothing.** Click Zhamba. Rack sends key presses to the last module you clicked.

**The song plays without sound.** Check the instrument display. If an instrument's row shows notes, check the cables from the output at the end of that row. If no row shows notes, check that the steps have an instrument number and that the track isn't muted.

**A new track is silent.** Stop and restart playback. A track added during playback joins at the next start.

**Notes don't end.** GATE on INST is set to `HOLD`. Set it to a number of ticks, or enter an `OFF` in the phrase.

**One part cuts off another.** Both use the same instrument. Set one of them to a different instrument, or set VOICES on INST to `AUTO`.

**Only one note of a chord plays.** Connect the instrument's output to a Zhamba Split or to Antioch, not directly to a synth. Check that VOICES on INST is `AUTO`.

**Notes that should cut each other off play together.** They are on different tracks. Set VOICES on INST to 1.

**Chains wait, or a track plays alone.** Live mode is on, and LIVE is at the top in place of SONG. Press <kbd>SHIFT</kbd> + <kbd>←</kbd> on SONG.

**A different note plays from the one written.** Check KEY on PROJECT. Then check each transposition: TRANSPOSE on PROJECT and INST, TSP on CHAIN, `TSP` commands, and the instrument's table.

**A step with `IFH` always plays, or never plays.** `IFH` reads whether the other track's note is held. With that instrument's GATE set to `HOLD`, there is no gap between its notes.

**A clock is connected and nothing plays.** Press <kbd>PLAY</kbd> or use RUN. If the speed is wrong, change CLOCK IN on PROJECT.

**The ends of notes are cut off.** If VEL controls a VCA, set VEL on INST to `HOLD`.

**The velocity voltage stays up after a note.** Set VEL on INST to `GATE`.
