# MIDI: notes, knobs, tempo {#midi}

MIDI carries notes, knob turns and tempo. There is no sound in it: it is how instruments tell each other what to play. The FM-1 listens from three sides at once. Plug in a big keyboard and it plays the selected track. Plug in a computer and your DAW (the program you record and arrange in) gets eight instruments on eight channels. And the FM-1's sequencer can play somebody else's synth.

## Three ways in, two ways out {#midi-ports}

| Socket | In | Out | Worth knowing |
| --- | --- | --- | --- |
| USB-C | yes | yes | The port is called Terykons FM-1, no driver needed |
| MIDI IN, TRS minijack | yes | no | For a keyboard or a drum machine without a computer |
| Bluetooth | yes | yes | Off until you switch it on: [its own chapter](#bluetooth) |

All three inputs work together. Whatever the FM-1 sends goes to USB and to Bluetooth at the same time. The box has no MIDI OUT socket, and it passes nothing from its input to its output.

![Where each message ends up, and where the outgoing ones come from](diagram:37-midi-routing)

## The MIDI page {#midi-page}

Tap [[GLO]] until `MIDI` is lit at the top (twice, right after switching on). Under the tabs are the channels of all eight tracks, the selected one lit.

{{params MIDI}}

[[K1]] changes the channel of the track picked with [[SELECT]]. A new FM-1 has [[S1]]–[[S4]] on channels 1–4 and [[D1]]–[[D4]] on 5–8.

## Who plays a note that comes in {#midi-in}

![The last note from the computer, at the bottom: the port USB and three bytes](screen:midi-in-note)

`IN` on the `MIDI` page has two settings.

**`SELECTED`**: every channel plays the selected track. That suits one keyboard: turn [[SELECT]] and there is another sound under your hands. You can forget about channels.

**`CHANNELS`**: each track listens to its own channel. That is the way to work with a DAW: eight MIDI tracks there, eight sounds here. A channel that belongs to no track plays the selected one. Two tracks on the same channel play together.

The last message shows at the bottom of the screen: the port (`USB`, `BLE` or `TRS`) and three numbers. `90 3C 64` reads: a note, middle C, velocity 100. If that line stays empty, nothing has reached the FM-1, so look at the cable or the program.

Drums play from MIDI too, and the pitch counts: the kick has its own voice at C2 (note 36) and sounds an octave up at C3. [[D2]] has its own note at G3, [[D3]] and [[D4]] at C4.

![D1 listens to channel 10, the others stay where they were](screen:midi-channels)

::: example A drum pad on channel 10
1. Turn [[SELECT]] to [[D1]].
2. Open [[GLO]], the `MIDI` page. [[K1]] right to `10`: the screen says `D1 CHANNEL 10`.
3. [[K2]] right: `CHANNELS`.
4. A hit on channel 10 now plays the kick, whichever track is selected. The other channels play their own tracks.
:::

While you record ([[REC]] and [[PLAY]]), notes from MIDI land in the pattern like notes from the FM-1's keys, as long as they play the selected track.

## What the FM-1 sends {#midi-out}

- **The keys.** A note goes out on the selected track's channel with its velocity (how hard you hit it), then with the pressure while your finger is down.
- **The sequencer and the arpeggiator.** Each track plays on its own channel. An arpeggio leaves as the single notes it is made of.
- **The tempo.** Start, 24 clocks a quarter note and Stop, when `CLOCK` is at `OUT` or `IN+OUT`.

`CHANNEL` at `OFF` is silence for MIDI only: the track sounds and sends nothing. A mute in the mixer stops both the sound and the notes.

## Somebody else's knobs: CC {#midi-cc}

A CC (control change) says "the knob with this number now stands here". The numbers are fixed and the FM-1 cannot reassign them, so set up the controller instead:

{{cc}}

Values 0–127 become 0–100 on the knob. A CC moves the track that a note on its channel would play. An asterisk by the preset's name says the sound has changed.

::: example Open the filter from outside and record it
1. Select [[S1]], put in a few steps, tap [[HOME]].
2. Tap [[REC]], then [[PLAY]]: the screen says `REC LIVE`.
3. Turn CC 74 on your controller. Each step that plays gets its own `CUTOFF` lock.
4. [[PLAY]], then [[REC]]. The `CUTOFF` knob on its page is where it was, and the movement lives in the steps.
:::

When you are not recording, the same CC turns the knob itself, as your hand would.

## Velocity, pressure, bend, pedal {#midi-expression}

| Message | What it does |
| --- | --- |
| Velocity | How hard the note is. It reaches the filter through `VEL` on the `FLT MOD` page |
| Pressure (aftertouch), channel or per key | Opens a synth track's filter by up to two octaves |
| Pitch bend | Bends the pitch by ±2 semitones |
| CC 64, the pedal | At 64 and over it holds the notes you let go |
| CC 121 | Puts bend, pressure and pedal back |
| CC 120, 123 | Lets go of every note |

With the filter wide open, pressure has nothing left to open: bring `CUTOFF` down to 60 and try again.

## Patterns from the computer {#midi-program}

![Program change 3 came in: the pattern waits for the current one to end](screen:midi-program)

A program change picks a pattern: the first sixteen programs are patterns 1–16. The channel does not matter. With the sequencer stopped, the change is immediate. While it plays, the screen says `NEXT PATTERN 3` and `>3` appears by the number: the pattern comes in when the current one has finished. A running chain or song stops there, and you are in charge.

Programs count differently: some start at 1, some at 0. If you get the pattern next door, shift the number by one.

## Tempo: who leads {#midi-clock}

![The tempo, 115, is lit: an outside clock leads](screen:midi-clock)

There is always one leader, in this order:

1. **Ableton Link**, when it is on and connected ([the Link chapter](#link)).
2. **MIDI clock** from any input, when `CLOCK` is at `IN` or `IN+OUT`.
3. **The FM-1's own `TEMPO`**.

While an outside clock leads, the tempo figure is lit in the theme's colour and the FM-1 sends no clock of its own. Start, Stop and Continue are followed. The swing stays yours: the FM-1 takes the grid from the other machine and shifts the steps itself. If the clock goes missing for half a second, the FM-1 plays on at its own tempo and does not stop.

::: warning Two conductors
Does your DAW send clock and follow the FM-1's as well? Set `CLOCK` to `IN` or to `OUT` so that the roles are clear. `IN+OUT` sorts itself out, but when something drifts, start looking here.
:::

## What the FM-1 does not send {#midi-limits}

Turning its knobs sends no CC. Locks, bend, program changes and the song position stay inside too. To keep a filter movement in the DAW, record [the sound over USB](#usb-audio).

From a note to its sound it takes 12–17 ms. The sequencer's MIDI notes leave 6–17 ms before the FM-1's own sound. Another synth usually spends some milliseconds of its own, so together they sit close; if you hear two attacks, shift the track in the DAW.

## Other hardware {#midi-gear}

**A keyboard or a drum machine plays the FM-1.** Run its MIDI OUT into the MIDI IN socket. No computer needed.

**The FM-1 plays another synth.** There is no MIDI OUT socket, so the way leads through a computer: in the DAW, make a MIDI track with Terykons FM-1 as its input and the synth as its output.

![S4 drives an outside synth: volume 0, the notes still go out](screen:midi-only-track)

::: example An outside synth in place of S4
1. [[SELECT]] to [[S4]], on the `MIDI` page [[K1]] to your synth's channel.
2. Tap [[SEL]] and turn [[K1]] (`VOL`) down to 0.
3. Put in steps as usual. The FM-1 is silent on this track and its notes go out: steps 1 and 9 send two notes a bar.
:::

Do not mute such a track: a mute stops the notes as well. As an on/off switch for the outside synth in mid-set, it is exactly what you want.
