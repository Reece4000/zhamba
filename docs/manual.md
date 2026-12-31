# Zhamba manual

Zhamba is a sequencer. It makes no sound itself. It sends pitch, gate, velocity and modulation to the other modules in your patch.

If you've never used a tracker, start with [Your first pattern](#your-first-pattern). If you know the M8 or LSDJ, you can go straight to [Keys](#keys) and [Commands](#commands).

- [The panel](#the-panel)
- [Your first pattern](#your-first-pattern)
- [How a song is put together](#how-a-song-is-put-together)
- [Keys](#keys)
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
| Main display, on the left | You write the song here. It has eight screens, and their names are always at the top. Click a name to open that screen |
| Eight keys, below it | They move the cursor and change values. Your computer keyboard can do the same |
| Inputs A to D | For CV and gates from other modules, which your patterns can react to |
| X and Y, and the logic outputs | They compare two tracks and send out the result |
| CLK, RUN and RST | For keeping time with other modules |
| Instrument display, on the right | One row for each of the 12 instruments, showing the notes it has just played |
| Outputs | One for each instrument, at the end of its row |
| Zhamba Split | A second module. It turns one output into separate jacks for pitch, gate, velocity and so on |

### The eight keys

<img src="img/keys.png" width="540" alt="The eight keys">

| On the panel | On your keyboard |
| --- | --- |
| <kbd>SHIFT</kbd> | Shift |
| <kbd>OPTION</kbd> | Z |
| <kbd>EDIT</kbd> | X |
| <kbd>PLAY</kbd> | Space |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>↑</kbd> <kbd>↓</kbd> | Arrow keys |

This manual uses the names on the panel. When it says <kbd>EDIT</kbd>, press X.

Click Zhamba before you type. Rack sends the keyboard to the module you clicked last.

## Your first pattern

Each picture shows the display as it looks when you've finished the steps below it. The blue numbers mark where to click in the step with the same number.

### 1. Connect a sound

You need Zhamba, Zhamba Split, and four modules that you probably have already. VCO, ADSR EG and VCA are in VCV's free Fundamental collection, and AUDIO comes with Rack.

![The patch](img/patch.jpg)

| Cable | From | To |
| --- | --- | --- |
| Red | Zhamba, top output | Zhamba Split, IN |
| Yellow | Zhamba Split, V/OCT | VCO, V/OCT |
| Green | Zhamba Split, GATE | ADSR EG, GATE |
| Blue | VCO, SAW | VCA, IN |
| Purple | ADSR EG, ENV | VCA, the jack above IN |
| White | VCA, OUT | AUDIO, L/MON |

Choose your sound card in the AUDIO module if you haven't yet.

### 2. Play one note

<img src="img/first-note.png" width="540" alt="The PHRASE screen with one note">

1. Click **PHRASE** at the top of the display.
2. Click the first cell under **NOTE**.
3. Press <kbd>EDIT</kbd> (X on your keyboard). A note appears.
4. Press <kbd>PLAY</kbd> (Space).

You should hear a steady note that starts again every two seconds.

The screen shows a phrase, which is 16 steps long. The steps are numbered 0 to 9 and then A to F. They play from top to bottom, then from the top again, and the green triangle shows which one is playing.

The first row now says `C-4 64 0`. That is the note C-4, played at velocity 64 by instrument 0.

### 3. Add two more notes

You can leave it playing while you do this.

<img src="img/first-notes.png" width="540" alt="Three notes in the phrase">

1. Click the NOTE cell in row 4.
2. Press <kbd>EDIT</kbd>. You get another C-4.
3. Hold <kbd>EDIT</kbd> and press <kbd>→</kbd> three times. The note goes up a semitone each time, to D#4.
4. Click the NOTE cell in row 8.
5. Press <kbd>EDIT</kbd>. You get D#4, because that was the last note you used.
6. Hold <kbd>EDIT</kbd> and press <kbd>↑</kbd> once. The note goes up an octave, to D#5.

To delete a note, click it, hold <kbd>EDIT</kbd> and press <kbd>OPTION</kbd>.

### 4. Turn a note into an arpeggio

A command changes how a step plays. There is room for three on every step, in the columns called CMD. This one is ARP, for arpeggio.

<img src="img/first-arp.png" width="540" alt="ARP 37 on row 8">

1. Click the first CMD cell in row 8.
2. Press <kbd>EDIT</kbd>. `ARP 00` appears.
3. Click the `00`.
4. Hold <kbd>EDIT</kbd> and press <kbd>↑</kbd> three times. This raises the first digit: `30`.
5. Still holding <kbd>EDIT</kbd>, press <kbd>→</kbd> seven times. This raises the second digit: `37`.

Row 8 now jumps quickly between three notes: the one you wrote, the one 3 semitones above it, and the one 7 semitones above it. Together they make a minor chord.

To use a different command, click `ARP`, hold <kbd>EDIT</kbd> and press <kbd>↓</kbd>. A list of all the commands opens. Move to the one you want with the arrows, then let go of <kbd>EDIT</kbd>.

<img src="img/commands.png" width="540" alt="The list of commands">

### 5. Make the notes shorter

At the moment every note lasts until the next one starts. The length of a note is a setting of the instrument, so you change it on the INST screen.

<img src="img/first-gate.png" width="540" alt="The INST screen with GATE at 06">

1. Click **INST** at the top of the display.
2. Next to GATE it says `HOLD`. Click that.
3. Hold <kbd>EDIT</kbd> and press <kbd>→</kbd> six times. `HOLD` changes to `06`.

There is now silence between the notes.

The 6 is a number of ticks. Zhamba counts time in ticks, and one step lasts 6 of them, so each note is now one step long.

### 6. Put the phrase in a song

So far you've been looping one phrase. To build a song, you put phrases into a chain, and chains into the song.

<img src="img/first-chain.png" width="540" alt="The CHAIN screen">

1. Click **CHAIN** at the top of the display.
2. Click the first cell under PH, which is short for phrase.
3. Press <kbd>EDIT</kbd>. `00` appears. That is the phrase you just wrote.

<img src="img/first-song.png" width="540" alt="The SONG screen">

1. Click **SONG** at the top of the display.
2. Click the first cell of track 0.
3. Press <kbd>EDIT</kbd>. `00` appears. That is the chain you just made.
4. Press <kbd>PLAY</kbd> to stop, and again to start.

It sounds the same as before, but you are now playing the song and not only the phrase. <kbd>PLAY</kbd> starts whatever screen you are on.

### 7. Add a second track

The second track uses instrument 1, which has its own output: the orange one, second from the top. Connect another Zhamba Split and another sound to it.

<img src="img/second-song.png" width="540" alt="Chain 01 on track 1">

1. Click **SONG** at the top of the display.
2. Click the first cell of track 1.
3. Press <kbd>EDIT</kbd> twice, quickly. The first press puts in chain `00` again. The second changes it to `01`, a chain you haven't used yet.

<img src="img/second-chain.png" width="540" alt="Phrase 01 in chain 01">

1. Click **CHAIN**. The top of the display now says CHAIN 01.
2. Click the first cell under PH.
3. Press <kbd>EDIT</kbd> twice, quickly. You get `01`, an empty phrase.

<img src="img/second-phrase.png" width="540" alt="A note on instrument 1">

1. Click **PHRASE**. The top of the display now says PHRASE 01.
2. Click the first cell under NOTE.
3. Press <kbd>EDIT</kbd>. A note appears.
4. Click the `0` under INST.
5. Hold <kbd>EDIT</kbd> and press <kbd>→</kbd> once. The `0` changes to `1`, so this note now goes to instrument 1.

To hear both tracks, go back to **SONG**, stop, and press <kbd>PLAY</kbd> again. A track that you add while the song is playing only joins in after you stop and start.

Zhamba saves the song with your Rack patch. Rack's undo works on every change you make.

## How a song is put together

![A song contains chains, and a chain contains phrases](img/parts.png)

- **The song** has eight tracks, side by side. Each cell holds the number of a chain. Every track plays down its own column. When it gets to an empty cell, it goes back to the top and repeats.
- **A chain** is a list of up to 16 phrases, played one after another.
- **A phrase** has 16 steps, with the notes and commands.

In the picture, the first cell of the song says `00`, which means chain 00. The first line of chain 00 says `00`, which means phrase 00.

You can use the same phrase or chain in as many places as you like. When you change it, it changes in all of them. To change it in only one place, [clone it](#copy-paste-and-clone) first.

**Tracks and instruments are different things.** A track plays the notes. An instrument decides which output they come from. Any track can use any instrument, and it can change instrument on every step. If two tracks use the same instrument at once, the newer note replaces the older one.

### About the numbers

Zhamba counts in hexadecimal, like most trackers. After 9 come A, B, C, D, E and F, and then 10. So `0A` is ten, `10` is sixteen, and `FF` is 255.

When a value can go below zero, it counts back from `FF`. So `FF` is -1, `FE` is -2, and `F4` is -12, which is one octave down.

You rarely have to work it out. The line at the bottom of the display tells you what most values mean, such as "Gate closes after 6 ticks".

## Keys

You can press the keys on your keyboard, with the mouse, or by sending a gate to the jack above each key.

With the mouse, there are two ways to hold one key while you press another:

- Press the first key, keep the mouse button down, and slide onto the second.
- Right-click the first key. It stays down until you right-click it again.

If you hold an arrow, it repeats. To change how quickly, right-click the panel and choose Repeat delay or Repeat interval.

In the tables below, <kbd>EDIT</kbd> + <kbd>→</kbd> means hold <kbd>EDIT</kbd> and press <kbd>→</kbd>.

### Move around

| To do this | Press |
| --- | --- |
| Move the cursor | An arrow, or click a cell |
| Open the next screen | <kbd>SHIFT</kbd> + an arrow, or click its name |
| Go to the next track, on CHAIN and PHRASE | <kbd>OPTION</kbd> + <kbd>←</kbd> or <kbd>→</kbd> |
| Go to the next phrase of the chain, on PHRASE | <kbd>OPTION</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |
| Go to the next chain of the track, on CHAIN | <kbd>OPTION</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |
| Go to the next instrument, on INST and MODS | <kbd>OPTION</kbd> + <kbd>←</kbd> or <kbd>→</kbd> |
| Go to the next table or groove, on TABLE and GROOVE | <kbd>OPTION</kbd> + <kbd>←</kbd> or <kbd>→</kbd> |
| Move 16 rows, on SONG | <kbd>OPTION</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |

<kbd>SHIFT</kbd> and the arrows follow the names at the top of the display. PHRASE is to the right of CHAIN, and GROOVE is above PHRASE.

### Change things

| To do this | Press |
| --- | --- |
| Fill an empty cell with the last value you used | <kbd>EDIT</kbd> |
| Get the next unused chain or phrase | <kbd>EDIT</kbd> twice, quickly |
| Change a value a little | <kbd>EDIT</kbd> + <kbd>←</kbd> or <kbd>→</kbd> |
| Change a value a lot: a note by an octave, a number by 16, the tempo by 10 | <kbd>EDIT</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |
| Open the list of commands | <kbd>EDIT</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd>, on a command |
| Delete | <kbd>EDIT</kbd> + <kbd>OPTION</kbd> |
| End a note early, by writing `OFF` | <kbd>EDIT</kbd> + <kbd>OPTION</kbd>, on an empty NOTE cell |
| Set a setting back to its default | <kbd>EDIT</kbd> + <kbd>OPTION</kbd>, on INST, MODS and PROJECT |

When the song is stopped and you hold <kbd>EDIT</kbd> on a step, you hear that step with its commands.

### Copy, paste and clone

To copy:

1. Put the cursor where you want to start.
2. Hold <kbd>SHIFT</kbd> and press <kbd>OPTION</kbd>. Let go of both. You have now selected one cell.
3. Make the selection larger with the arrows.
4. Press <kbd>OPTION</kbd> to copy it. To cut it, press <kbd>EDIT</kbd> + <kbd>OPTION</kbd>.
5. Move the cursor to the new place and press <kbd>SHIFT</kbd> + <kbd>EDIT</kbd> to paste.

In step 2 you can keep <kbd>SHIFT</kbd> down and press <kbd>OPTION</kbd> again to select the whole row, and a third time to select everything.

While something is selected, you can also do this:

| To do this | Press |
| --- | --- |
| Raise or lower every selected value | <kbd>EDIT</kbd> + <kbd>←</kbd> or <kbd>→</kbd> |
| Move the selected cells up or down | <kbd>EDIT</kbd> + <kbd>↑</kbd> or <kbd>↓</kbd> |
| Fill in the values between the first and last row. Select at least three rows of one column | <kbd>SHIFT</kbd> + <kbd>EDIT</kbd> |

Cloning makes a separate copy of a phrase or chain, so that you can change one without changing the other:

1. Put the cursor on a phrase number on CHAIN, or on a chain number on SONG.
2. Hold <kbd>SHIFT</kbd>. Press <kbd>OPTION</kbd>, then <kbd>EDIT</kbd>.

The number in the cell changes. It is now the number of the copy.

### Play, mute and solo

| To do this | Press |
| --- | --- |
| Start or stop what is on the screen: the song, the chain or the phrase | <kbd>PLAY</kbd> |
| Play the song from the row the cursor is on in SONG | <kbd>SHIFT</kbd> + <kbd>PLAY</kbd> |
| Mute this track while you hold the keys | <kbd>OPTION</kbd> + <kbd>SHIFT</kbd> |
| Mute this track and leave it muted | The same, but let go of <kbd>OPTION</kbd> first |
| Solo this track | <kbd>OPTION</kbd> + <kbd>PLAY</kbd>. It works like mute |
| Unmute all tracks | <kbd>SHIFT</kbd> + <kbd>OPTION</kbd> + <kbd>PLAY</kbd> |
| Hear the instrument, on INST, MODS and TABLE | <kbd>EDIT</kbd> + <kbd>PLAY</kbd> |
| Start or stop [recording](#recording-from-a-keyboard), on the other screens | <kbd>EDIT</kbd> + <kbd>PLAY</kbd> |

## Screens

### SONG

<img src="img/song.png" width="540" alt="The SONG screen">

There is one column for each track and room for 256 rows. A green triangle shows which row each track is playing. It is dimmer when the track is muted.

In this picture the first six tracks have four rows each. When a track finishes row 03, it goes back to row 00.

You can keep a second part of the song further down, below an empty row. Put the cursor on its first row and press <kbd>SHIFT</kbd> + <kbd>PLAY</kbd> to play it. It repeats by itself, separately from the part above.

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

If you delete the number under INST, the step changes the pitch without starting a new note. Use this for legato. If you delete the note and keep the number under INST, the step plays the previous note again.

### INST

<img src="img/inst.png" width="540" alt="The INST screen">

These are the settings of one instrument. To see another one, click its row in the instrument display on the right.

| Setting | What it does |
| --- | --- |
| NAME | Up to eight letters. Hold <kbd>EDIT</kbd> and press an arrow to change a letter |
| TRANSPOSE | Moves all notes of this instrument, in semitones |
| GATE | How long a note lasts, in ticks. `HOLD` means until the next note |
| TABLE | The [table](#table) that starts with every note |
| TABLE SPEED | How many ticks each row of the table lasts. With `00`, the table moves on one row with every note |
| ARP SPEED | How many ticks each note of an `ARP` lasts |
| VEL | What the velocity output does when a note ends. `HOLD` keeps the voltage. `GATE` drops it to 0 V |

The lower half shows the eight signals this instrument sends out, with the voltage of each one now. MOD and CC1 to CC4 are extra outputs that you can use for anything, such as the cutoff of a filter:

- **NAME** is a reminder of what you connected it to.
- **RANGE** is 0 to 10 V, or -5 to 5 V.
- **VALUE** is where the voltage starts with every new note. Commands and modulators move it from there.

### MODS

<img src="img/mods.png" width="540" alt="The MODS screen">

Each instrument has three modulators. Set the type of each one, where it goes (TO) and how strong it is (AMOUNT). It can go to the instrument's own pitch, velocity, MOD or CC1 to CC4.

| Type | What it does |
| --- | --- |
| AHD | An envelope with attack, hold and decay. It runs to the end, even if the note is shorter |
| ADSR | An envelope with attack, decay, sustain and release. The release starts when the note ends |
| LFO | A repeating shape. STEPS is the length of one cycle, in steps |

Times are in ticks. An LFO also has a TRIG setting:

- `FREE` keeps running from note to note.
- `RETR` starts again with every note.
- `ONCE` runs through one cycle and stops.

AMOUNT goes from `-7F` to `+7F`. What that comes to depends on where it goes:

- On PITCH, `04` is one semitone.
- On MOD and the CCs, `7F` is 10 V for an envelope, and 5 V up and down for an LFO. It is added to the VALUE on the INST screen.
- On VEL, it shapes the velocity output. You can connect VEL to a VCA and use this in place of an envelope module.

### TABLE

<img src="img/table.png" width="540" alt="The TABLE screen">

A table is a list of small changes that runs while a note plays. Every row can transpose the note, change its velocity and run commands. Instrument 0 uses table 00, instrument 1 uses table 01, and so on, unless you change TABLE on the INST screen.

This one belongs to an instrument with TABLE SPEED at `06`, so each row lasts one step:

- Row 0 plays the note as it is.
- Row 1 plays it 12 semitones higher.
- Rows 2 and 3 play the note, then the note 7 semitones higher.
- Row 4 isn't played. `HOP 02` sends the table straight back to row 2, so rows 2 and 3 keep repeating.

The numbers under VEL get smaller, so the note fades. The table stops when the note ends. If you don't use `HOP`, it goes back to the top after row F.

### GROOVE

<img src="img/groove.png" width="540" alt="The GROOVE screen">

A groove sets how many ticks each step lasts. The normal length is 6.

To swing the song, make every second step late: write `07` in row 0 and `05` in row 1. For more swing, use `08` and `04`. The quickest way is to put the cursor on row 0, hold <kbd>EDIT</kbd> and press <kbd>↑</kbd>. That adds a tick to this row and takes one from the next.

The groove repeats when it gets to an empty row. All tracks use groove 00 at first. You can give one track a different groove with the command `GRV`.

### PROJECT

<img src="img/project.png" width="540" alt="The PROJECT screen">

| Setting | What it does |
| --- | --- |
| TEMPO | 20 to 300 BPM |
| TRANSPOSE | Moves the whole song, in semitones |
| KEY | The key and the scale. When a note isn't in the scale, Zhamba plays the nearest one that is. `CHROMATIC` turns this off |
| CLOCK IN | How many clock pulses there are in a quarter note: 4, 8, 12 or 24 |
| RUN IN | With `TRIGGER`, each trigger starts or stops the song. With `GATE`, the song plays while the gate is high |
| INPUTS | The voltage range of each input, A to D: 0 to 10 V, or -5 to 5 V |
| RECORD | Which inputs to record the pitch, gate and velocity from |
| RECORD RANGE | `V/OCT` for a keyboard or a sequencer. With `1 OCT` to `5 OCT`, the whole range of the input covers that many octaves, which suits an LFO or a knob |
| NOTE PREVIEW | Whether you hear a step while you hold <kbd>EDIT</kbd> on it |
| THEME | The colours of the display |
| NEW SONG | Press <kbd>EDIT</kbd> twice to clear the song. You can undo it |

## Commands

You write commands in the CMD columns of a phrase or a table. A command has three letters and a two-digit value.

Some commands use the value as one number. The tables below write that as `xx`. Others use each digit for something different, written as `x` and `y`. In `ARP 37`, for example, `x` is 3 and `y` is 7.

### Pitch

| Command | What it does | Example |
| --- | --- | --- |
| `ARP xy` | Arpeggio. Plays the note, then `x` semitones above it, then `y` semitones above it, and repeats | `ARP 37` is a minor chord, `ARP 47` is major |
| `SLD xx` | Slides from the previous note to this one in `xx` ticks | `SLD 06` takes one step |
| `VIB xy` | Vibrato. `x` is the speed and `y` is the depth | `VIB 54` goes half a semitone up and down, about 6 times a second at 120 BPM |
| `TSP xx` | Transposes the track by `xx` semitones, until the next `TSP` | `TSP 0C` is an octave up, `TSP F4` an octave down, `TSP 00` back to normal |

### Playing notes

| Command | What it does | Example |
| --- | --- | --- |
| `CHA xx` | Chance. Sometimes leaves out the note and any commands to the left of this one | `CHA 80` plays it half the time |
| `DEL xx` | Plays the step `xx` ticks late | `DEL 03` is half a step late |
| `KIL xx` | Ends the note after `xx` ticks | `KIL 03` ends it after half a step |
| `RET xy` | Retrigger. Plays the note again every `y` ticks until the next note. `x` changes the velocity each time: 1 to 7 makes it quieter, 9 to F makes it louder | `RET 03` plays twice in each step. `RET 23` does the same and fades out |
| `REP xx` | Repeats the last command of this column on every step from here on, and adds `xx` each time. `REP 00` ends it | `CC1 10`, then `REP 08` on the next step, gives 18, 20, 28 and so on |
| `RND xy` | Random. Adds up to `x` to the first digit and up to `y` to the second digit of the command on its left. In the first CMD column it raises the note, by up to `x` octaves and `y` semitones | `RND 07` in the first column raises the note by 0 to 7 semitones |
| `INS xx` | Plays this step on another instrument | `INS 03` plays it on instrument 3 |

### Outputs

These set a voltage. It lasts until the instrument's next note. On a step without a note, they change the note that is already playing.

| Command | What it does | Example |
| --- | --- | --- |
| `VEL xx` | The velocity output, `00` to `7F` | `VEL 40` is 5 V |
| `MOD xx` | The MOD output, `00` to `FF` | `MOD 80` is 5 V, if the range is 0 to 10 V |
| `CC1 xx` to `CC4 xx` | The outputs CC1 to CC4, `00` to `FF` | `CC1 FF` is the highest voltage |

### Song

| Command | What it does |
| --- | --- |
| `HOP 0y` | Ends the phrase here and goes to step `y` of the next one. `HOP 00` on step 8 makes a phrase 8 steps long |
| `HOP xy`, with `x` from 1 to E | Goes back to step `y`, `x` times. `HOP 24` on step 7 plays steps 4, 5 and 6 three times, then carries on |
| `HOP FF` | Stops the track |
| `GRV xx` | Changes this track to groove `xx` |
| `TBL xx` | Runs table `xx` on this note |
| `TMP xx` | Sets the tempo in BPM. `TMP 78` is 120 |

In a table, `HOP 0y` goes back to row `y` of the same table and keeps looping.

## Commands that use CV or another track

Six commands depend on something outside the step: a voltage at one of the inputs A to D, or what another track is playing.

Say you connect a button that sends a gate to input A. Write `IFH A0` on a step, and that step only plays while you hold the button. `IFH` means "if high" and the `A` is the input.

The first digit always says what the command looks at:

| First digit | What it looks at |
| --- | --- |
| `A` to `D` | An input |
| `0` to `7` | A track |
| `8`, `9`, `E`, `F` | One of the [logic outputs](#x-y-and-the-logic-outputs) |

An input is high when it gets 1 V or more. A track is high while one of its notes is playing.

| Command | What it does | Example |
| --- | --- | --- |
| `IFH xy` | Plays the note, and the commands to its left, only if `x` is high. If `y` is 1, only if `x` is low | `IFH A0` plays while input A is high. `IFH 01` plays while track 0 is silent |
| `NTE x0` | Uses the note from `x` in place of the one you wrote | `NTE A0` takes it from a keyboard at input A. `NTE 30` plays the same note as track 3 |
| `NTE xy`, with `y` from 1 to 9 | Raises the note you wrote by up to `y` octaves, depending on the voltage | `NTE A2` raises it by an octave when input A is halfway up |
| `INP xy` | Lets `x` control how strong the command on its left is. If `y` is 1, it works the other way round | `RET 03` followed by `INP A0`: no retrigger at 0 V, full retrigger at 10 V |
| `JMP xy` | Jumps to one of the first `y` steps. The voltage chooses which one. `y` at 0 means all 16 | `JMP A4` jumps to step 0, 1, 2 or 3 |
| `HLD xy` | Repeats this step while `x` is high. If `y` is 1, while it is low | `HLD A0` stays on the step until you let go of a button at input A |
| `REV xy` | Plays backwards while `x` is high. If `y` is 1, while it is low | `REV A0` plays backwards while you hold a button at input A |

`INP`, `JMP` and `NTE` with `y` from 1 to 9 use how high the voltage is, within the range you set for that input on PROJECT. When they look at a track, they use the velocity of its note.

`INP` in the first CMD column controls the velocity of the note, because there is no command on its left.

If a step looks at a track that starts a note at the same moment, it gets that new note. It makes no difference which track is further to the left.

The small display beside each input shows its voltage. The letter lights up when a command uses that input.

## X, Y and the logic outputs

This section compares two tracks and sends out the result. For example, you can make a third voice that always plays the higher note of two melodies:

<img src="img/logic.png" width="540" alt="X, Y and the logic outputs">

1. Turn X to the first melody's track. Here it is track 4.
2. Turn Y to the second melody's track. Here it is track 3.
3. Connect MAX to V/OCT of an oscillator.
4. Connect OR to the gate of its envelope.

You can also click a number around a knob. The numbers 0 to 7 are the tracks and A to D are the inputs. The lights beside the numbers flash when a track plays, so you can see which ones are busy.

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

For a voice from MIN, use AND as its gate. For MAX, use OR. For S&H you need the gate of Y: connect S&H to a Zhamba Split, and the split's GATE jack gives you that.

The jack above each knob changes it with CV, one position for each volt.

### Using the results in a pattern

The [commands above](#commands-that-use-cv-or-another-track) can look at these results too. `IFH`, `HLD` and `REV` use the gate, and the others use the pitch.

| First digit | Gate | Pitch |
| --- | --- | --- |
| `8` | AND | MIN |
| `9` | OR | MAX |
| `E` | XOR | DIFF |
| `F` | X>Y | S&H |

So `IFH 80` plays a step only while X and Y both play, and `NTE 90` plays the higher note of the two.

### Exactly how it behaves

- **Muted tracks.** A muted or stopped track counts as silent.
- **Only one of two tracks is playing.** MAX, and commands that use MIN or MAX, follow the one that plays. The MIN jack keeps its last note until both play again, so the end of a voice on MIN and AND stays in tune.
- **Neither is playing.** MIN and MAX keep their last note.
- **Inputs.** An input is read as V/OCT, and it counts as playing from 1 V up. MIN and MAX always include it. An input with no cable is 0 V, which is C-4.
- **DIFF** uses the last note of a track that has stopped.
- **X>Y** is only high while one of the tracks is playing. If X and Y are both inputs, it compares them all the time.
- **New notes.** When X or Y starts a new note, an open gate closes for 1 ms so that envelopes start again. X>Y only does this for Y.
- **Slides, vibrato and modulators.** The jacks follow them. Commands use the note without them.

## Outputs and Zhamba Split

Every instrument has one output, which carries eight signals in one polyphonic cable. Zhamba Split gives each signal its own jack, and its display shows which instrument it is connected to. Other polyphonic split modules work too.

| Channel | Signal | Voltage |
| --- | --- | --- |
| 1 | V/OCT | 0 V is C-4 |
| 2 | GATE | 0 or 10 V |
| 3 | VEL | 0 to 10 V |
| 4 | MOD | 0 to 10 V, or -5 to 5 V |
| 5 to 8 | CC1 to CC4 | 0 to 10 V, or -5 to 5 V |

You choose the range of MOD and the CCs on the INST screen.

If a note starts while the previous one is still held, the gate closes for 1 ms so that envelopes start again.

## Clock, run and reset

- **CLK.** Without a cable, Zhamba uses the tempo on PROJECT. With a clock connected, it follows that. Set CLOCK IN on PROJECT to match your clock. If the clock sends one pulse for each step, choose `4 PPQN`.
- **RUN** starts and stops the song. When it starts again, it goes on from where it stopped.
- **RST** goes back to where playback started.

A clock doesn't start the song by itself. Press <kbd>PLAY</kbd> or use RUN.

## Recording from a keyboard

1. Connect V/OCT of Rack's MIDI to CV module to input A, and its GATE to input B.
2. On PROJECT, check that RECORD has `A` for the pitch and `B` for the gate. If you want velocity too, connect it to another input and choose that one.
3. Open the phrase you want to record into. The instrument at the top of the display is the one it will record.
4. Press <kbd>PLAY</kbd>, then <kbd>EDIT</kbd> + <kbd>PLAY</kbd> to start recording.
5. Play. Press <kbd>EDIT</kbd> + <kbd>PLAY</kbd> again when you're finished.

Zhamba moves every note to the nearest step and to the scale you chose on PROJECT. One undo removes the whole recording.

If the instrument's GATE is on `HOLD`, Zhamba also writes an `OFF` when you let go of a key.

## Using a game controller

1. Add Rack's **MIDI to Gate** module.
2. In that module, choose Gamepad as the driver and then your controller.
3. Click a cell in its display and press a button on the controller. Do this for eight buttons.
4. Connect those eight outputs to the jacks above Zhamba's keys.

A MIDI pad controller works the same way, with your usual MIDI driver.

## Patterns to try

Each line is one step. The columns are the same as on the PHRASE screen: step, note, velocity, instrument, commands.

**A bass that follows the lead.** Write a lead on track 0 and put this on another track. The bass plays whatever note the lead is playing, one octave lower.

```
0   C-4 64 3   NTE 00   TSP F4
8   C-4 64 3   NTE 00
C   C-4 64 3   NTE 00
```

**Hi-hat rolls from a button.** Connect a button that sends a gate to input A. The hats play normally, and roll while you hold it.

```
0   C-4 64 2   RET 03   INP A0
4   C-4 64 2   RET 03   INP A0
```

**A part that fills the gaps.** This plays only while track 0 is silent. The instrument on track 0 needs a short GATE, such as `04`. With `HOLD` it is never silent.

```
0   E-4 64 1   IFH 01
2   E-4 64 1   IFH 01
4   E-4 64 1   IFH 01
6   E-4 64 1   IFH 01
```

**Random notes that stay in key.** Choose a key and a scale on PROJECT. This step then plays a different note of the scale each time, from C-4 up to G-4.

```
0   C-4 64 0   RND 07
```

## Problems

**The keys do nothing.** Click Zhamba first. Rack sends the keyboard to the module you clicked last.

**The song plays, but there is no sound.** Look at the instrument display on the right. If you see notes moving in a row, they are leaving through the output at the end of that row, so check the cable from there. If you see nothing, check that the steps have a number under INST and that the track isn't muted.

**The new track is silent.** Stop the song and start it again.

**Notes never end.** GATE on the INST screen is on `HOLD`. Give it a number, or write `OFF` in the phrase.

**One part cuts off another.** They use the same instrument. Give one of them another instrument.

**It plays a different note from the one I wrote.** Check KEY on PROJECT first. Then check whether something transposes the note: TRANSPOSE on PROJECT or INST, TSP on CHAIN, a `TSP` command, or the instrument's table.

**A step with `IFH` always plays, or never does.** It looks at whether the other track's note is still held. If that instrument's GATE is on `HOLD`, there is no gap between its notes.

**I connected a clock and nothing plays.** Press <kbd>PLAY</kbd> or use RUN. If the speed is wrong, change CLOCK IN on PROJECT.

**The ends of notes are cut off.** This happens if VEL controls your VCA and VEL on the INST screen is on `GATE`. Set it to `HOLD`.

**The velocity voltage stays up after a note.** VEL on the INST screen is on `HOLD`. Set it to `GATE`.
