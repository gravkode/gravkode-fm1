# The processor and its load {#cpu}

Every 5.8 milliseconds the FM-1 has to have the next piece of sound ready: 256 samples. If it makes it, all is well. If not, you hear a click. The `CPU` figure at the bottom of the screen says how much of that time is taken. Most patterns live comfortably, and you will need this chapter when you want everything at once.

## The letters beside CPU {#cpu-marks}

| What it says | What happened | What to do |
| --- | --- | --- |
| `CPU 62%` | The average load | Nothing |
| `PK` yellow | The heaviest block went over 90 % | Nothing is lost yet. Better not add voices |
| `SH` orange | The FM-1 dropped a voice to keep up | Lighten the pattern |
| `XR` red | A block was late, there was a click | Lighten the pattern |

The mark stays until you clear it: [[GLO]], the `DEBUG` page, [[K2]]. So you can see what happened even if you were looking at the keys at the time.

In the browser emulator it always says 0 % and the track's card shows no figure: there is nothing there to measure the FM-1's time with. If you made a heavy pattern in the browser, try it on a real FM-1 before the show.

## Two cores {#cpu-cores}

![One block of sound: what each core does and when you hear it](diagram:36-two-cores)

The FM-1 has two processor cores. The first reads the keys, MIDI and Link, runs the sequencer, computes some of the voices and keeps the last limiter. The second computes the other voices, the mix, `HALL` and `ECHO`, and prepares the sound for USB. The voices are shared out by their measured cost: the dearest goes to the core with more room.

The sound is made one block ahead. If a single block turns out heavy, a chord and four drums on one step for instance, that reserve covers it.

The screen, the buttons and saving are done in the time left over. So the picture may slow down, and the sound does not.

## How the FM-1 saves itself {#cpu-shed}

When the average load goes over 90 %, or the blocks fall behind, the FM-1 takes a voice away. A synth voice first, a drum last. One whose key is already up first, the quietest of them; then the oldest of the held. It fades in 3 ms without a click, and the last voice sounding is never taken. To the ear it is a shorter tail of a pad, somewhere deep in the mix.

## What costs how much {#cpu-cost}

![Choosing an engine with ALGORITHM: the bars at the left show its cost](screen:cost-heavy)

Turn [[ALGORITHM]] and the engine's splash shows its cost at the top left, from one bar to five.

| Cost | Engines |
| --- | --- |
| 1 | SPEECH, SYN KICK |
| 2 | ANALOG, NOISE, VA VCF, CHIPTUNE, SNARE, HI-HAT, SYN SNARE |
| 3 | WAVESHAPE, GRAIN, WAVETABLE, CHORDS, SWARM, PHASE DIST, TERRAIN, STRING MCH, KICK, RING HAT |
| 4 | MODAL, ADDITIVE, STRING, 6-OP FM 1, 2, 3 |
| 5 | FM 2-OP, PARTICLE |

**Voices** multiply the cost. A pad of four notes costs four times one note. `UNISON` with four voices on a single note weighs as much as a chord of four.

The rest is cheaper than it looks:

- A filter takes a few percent, and nothing at all when wide open or off.
- `CHARACTER` and `SUB` add about 0.4 to 1.2 % to a voice.
- `HALL` and `ECHO` with both `AMOUNT`s at 0 cost nothing once the tail has died away.

The FM-1 itself shows what each track takes: turn [[SELECT]] while the music plays, and its card has a percentage at the right. From 25 % the figure is red. Start saving there.

## Making a pattern lighter {#cpu-lighter}

::: steps In this order, the smallest losses first
1. Walk through the tracks with [[SELECT]] and find the dearest one.
2. Give it fewer `VOICES` on the `GLO` page, or fewer in `UNISON`.
3. Shorten its `RELEASE`: a note you let go keeps its voice until it has faded.
4. Take a cheaper engine. A bass on FM 2-OP can often be done on ANALOG or PHASE DIST.
5. If you can hardly hear the effect, switch it off altogether.
:::

For a sense of scale: the factory demos take 58 to 76 % on average, and recording all ten USB channels adds about 4 %. Four PHASE DIST voices once took 63.5 % of one core; shared between two cores it came to 33 %.

## The DEBUG page {#cpu-debug}

![DEBUG: the cores, the average, the peak, the errors](screen:debug)

Four fields are useful for music. `AVG` is the average, `PEAK` the heaviest block, `SHED` how many voices were dropped, `XRUN` how many blocks were late. [[K2]] clears the counters: clear them, play the thickest passage, look.

[[K1]] switches the second core off for comparison. The sound stays the same as long as the first has time enough. After a restart there are two cores again.

{{params DEBUG}}

::: warning 396 MHz
[[K3]] raises the processor's clock from 360 to 396 MHz from the next start: [[SAVE]], switch off, switch on. It gives a tenth more time. The chip's maker does not promise that speed for mass-produced devices, and the project has only made short trials on one FM-1. Not for the stage. If the FM-1 fails to start that way, it goes back to 360 by itself the next time.
:::
