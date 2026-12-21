# Terykons 1.2.0 — steps that breathe

Four new things for the sequencer. Patterns you already have play exactly as before.

## MICRO and RATCHET

Hold a step, then hold EDIT: the four knobs are now the step's own.

| Knob | | |
| --- | --- | --- |
| K1 | MICRO | sooner or later, up to half a 16th either way |
| K2 | RATCHET | its notes 2, 3, 4, 6 or 8 times over their length |
| K3 | COND | the condition, as ALGO turns it |
| K4 | SLIDE | as before |

The step goes first: EDIT first and then a white key still clears that step's locks. Copying a step takes MICRO and RATCHET with it, and the grid shows both on the step.

## FILL

A step's condition can now also be FILL or NOT FILL. Hold SEL while the song plays: FILL steps play and NOT FILL steps rest, on every track, until you let go. A tap of SEL is still the mixer.

## RANDOM

ARP's third page varies the selected track by chance. NOTES swaps notes between the track's own steps, so the result stays in your harmony. VELOCITY and SOUND move each step's loudness and timbre. ROLL is another throw. On a drum track the first knob is HITS, which adds soft hits on empty steps. Turned back to 0, every step is as it was, and HOME + SEQ undoes the lot.

## Also

- An arpeggio started by a step could play on after STOP. It now stops with the song.
- The hint shown while EDIT is held in step mode names MICRO and RATCHET.

## Compatibility

Patterns, presets and settings from every earlier version load as before. Going back is safe too: 0.62 to 1.1.1 open a pattern made here with its notes and locks. They play a step with MICRO or RATCHET on its place and once, and a FILL or NOT FILL step every time. A pattern saved there still has them when it returns to 1.2.

## Verification

Stable build **8E2EB20F** passed the stack checks with 29,600 bytes of free SRAM including the 8,192-byte reserve. The simulator passed 74 scripts, also under the address and undefined-behaviour sanitizers, and 1,228 single/dual-core comparisons. The sequencer played 1,500 random patterns without the new functions event for event as 1.1.1. A pattern with MICRO, RATCHET and FILL was saved here, changed and saved in the 1.1.1 simulator, and read back here whole.

On an FM-1 the notes sent over MIDI came within 5 ms of their calculated times, moved or repeated. FILL and RANDOM worked there too, and RANDOM turned while a demo played caused no break in the sound.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Guide](https://gravkode.github.io/gravkode-fm1/manual/#parameter-locks) · [Посібник](https://gravkode.github.io/gravkode-fm1/manual/uk/#параметр-локи)
