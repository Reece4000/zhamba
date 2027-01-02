# Antioch manual

Antioch is a sampler for VCV Rack with eight voices. It plays a whole sound, or cuts it into slices. It comes with version 2.1.0 of the plugin.

<img src="img/panel.jpg" width="675" alt="Antioch, with a drum loop cut into six slices">

## Files

Drop a file anywhere on the module, or press LOAD. WAV, AIFF, FLAC, MP3 and Ogg Vorbis can be read, mono or stereo, at any sample rate. A sample that is replaced while it plays fades out.

The patch stores the path of the file and not the sound. If the file isn't there when the patch is opened, the display says MISSING with its name.

Loading and removing a sample can be undone.

## Display

The display shows the sound. Each slice has a colour and a number, and lights up while it plays.

The line over the sound is the envelope. Every note that sounds is a dot on it, in the colour of its slice (notes at the same point share one dot), and a line in the sound shows where the note is playing.

- Without SLICE, drag START and END. Hold Ctrl (Cmd on Mac) for small steps.
- Hold the mouse button on a slice, or on the sound, to hear it.

## Keys

| Key | |
| --- | --- |
| LOAD | Opens a file |
| PLAY | Plays while it is held, as a gate does |
| ▶ ◀ ◀▶ | Forward, reverse, ping-pong |
| LOOP | Repeats from START to END |
| SLICE | Plays slices |
| 1-SHOT | Plays to the end, however short the gate is. It has no effect while LOOP is on |
| LEGATO | A note that comes while the one before still sounds changes its pitch without starting over. Slices always start over |

## Controls

The display beside each knob shows its name and value, and the lamps round the knob show where it stands. Hold Ctrl (Cmd on Mac) for small steps. A double-click resets it, and a right-click lets you type a number.

The jack to the left of a knob is its CV input. When something moves a control, its display also shows what it is and by how much:

- **CV**: its own jack.
- **M**, **1** to **4**: a signal from Zhamba, see [Zhamba](#zhamba).

The number below that is the CV amount, from −100 to 100 %. Drag the display up or to the right to raise it, and down or to the left to lower it. Below 0 the voltage works the other way round. A white lamp at the knob shows where the voltage takes it.

At an amount of 100 %, 10 V covers the whole range. TUNE, FINE, SHAPE, LEVEL and PAN are different, as noted.

| Control | Range | CV at 100 % |
| --- | --- | --- |
| TUNE | ±48 semitones | 1 V/octave |
| START, END | 0 to 100 % of the sound, or of each slice | |
| SLICES | Auto, or 2 to 32 equal slices | |
| SENS | 0.25 to 4: how readily Auto cuts | |
| FINE | ±100 cents | ±5 V is the range |
| GLIDE | 0 to 5 s: how long a voice takes to reach a new pitch | |
| ATTACK, DECAY, RELEASE | 0 to 5 s | |
| SUSTAIN | 0 to 100 % | |
| SHAPE | −10 to 10: below 0 the stages begin slowly, above 0 quickly | ±5 V is the range |
| LEVEL | 0 to 200 % | multiplies the level, 10 V is all of it |
| PAN | left to right | ±5 V is the range |

A note that plays follows END at once, and START when it comes round to it. END can't pass START: at least 10 ms of sound stay between them.

## Inputs

| Input | |
| --- | --- |
| V/OCT | Pitch. 0 V is C4, at which the sound plays at its own speed |
| GATE | Starts a note at 1 V and releases it at 0 V |
| VEL | 0 to 10 V, how loud the note is. 100 % if nothing is patched |
| SLICE | 0 to 10 V chooses from all slices |

With SLICE on, V/OCT chooses the slice: C2 (−2 V) is the first and every semitone the next one. If nothing is patched into V/OCT, it plays the first. Past the last it stays on the last. The slices keep their pitch. *First slice* in the module's menu moves the first slice to C3 or C4.

If something is patched into the SLICE input, that chooses the slice, and V/OCT is the pitch.

V/OCT and GATE take polyphonic cables. SLICES and SENS use the first channel only, because all voices share the slices.

## Zhamba

Connect an instrument's output on [Zhamba](../zhamba/manual.md) to the ZHAMBA input. That one cable carries the pitch, the gate, the velocity, MOD and CC1 to CC4. The display shows the instrument's number and name, and the levels of the five free signals.

These move the following controls at first. They do nothing at 0 V:

| Signal | Moves |
| --- | --- |
| MOD | START |
| CC1 | ATTACK |
| CC2 | RELEASE |
| CC3 | SHAPE |
| CC4 | PAN. Set its range on Zhamba to -5 to 5 V to reach both sides |

To change that, right-click a knob or its jack, and choose the signal under *From Zhamba*. The SLICE jack has this menu as well. With a signal on SLICE, the note sets the pitch of the slice.

A cable in a jack of its own comes before the signal from Zhamba, also at V/OCT, GATE and VEL.

Antioch plays all notes of a [chord](../zhamba/manual.md#chords) from the one cable, up to eight at once. MOD and the CCs are the same for all of them.

## Outputs

| Output | |
| --- | --- |
| ENV | The envelope, 0 to 10 V, one channel for each voice |
| L, R | The sound, ±5 V at 100 %. L carries both channels if nothing is patched into R |

*Polyphonic L and R* in the module's menu gives every voice a channel of its own.

## Theme

*Theme* in the module's menu changes the colours of the displays: Wine, Navy, Lagoon, Amber, Paper or Mono, as in Zhamba. The patch stores it.
