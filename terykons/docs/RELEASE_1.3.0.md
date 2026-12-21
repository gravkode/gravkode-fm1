# Terykons 1.3.0 — patterns with sounds of their own

Until now every pattern shared one set of sounds. Now a pattern can have its own: a verse and a chorus, or two different songs, on one FM-1. Patterns you already have play exactly as before.

## PATTERN

Press HOME until PATTERN, the third page. Each knob gives the pattern playing one part of its own.

| Knob | | |
| --- | --- | --- |
| K1 | SOUND | all eight tracks' sounds, and VOICES |
| K2 | MIXER | VOL, SEND, PAN, WIDTH, FILTER and RESONANCE of every track |
| K3 | EFFECT | HALL, TAPE and ECHO |
| K4 | TEMPO | the BPM |

Right is OWN, left is SONG. OWN begins as what you hear, and from then on your knobs, presets and MIDI controllers change that part in this pattern only. The other patterns stay as they were.

The pattern's own comes in on its first step. The song's sounds return with the next pattern that has none of its own. A note still ringing at the change keeps its sound until it ends or its track plays again.

A small square marks such a pattern in the header and in the list while HOME is held. Copy, paste, reload, undo and the computer's backup take its own parts along with the steps.

## Changed

- A demo's tempo and effect are now its own. Leave the demo and the song's tempo and effect are back; until 1.2 the demo's stayed.
- HOME has three pages: the terricons, TEMPO, PATTERN. HOME from TEMPO used to go straight back to the terricons.

## Compatibility

Patterns, presets and settings from every earlier version load as before. Going back is safe for the steps: 1.1.1 and 1.2.0 open a pattern with its own sounds whole, with every step and lock, and play it with the song's sounds and mixer. Its own sounds are still there back in 1.3, unless you saved that pattern again in the older version.

A backup file of such a pattern is longer, and an FM-1 with 1.2 or older refuses it.

## Verification

Stable build **258E3F90** passed the stack checks with 24,480 bytes of free SRAM including the 8,192-byte reserve. The simulator passed 77 scripts, 1,228 single/dual-core comparisons, and settings saved by ten older versions. All five demos sound bit for bit as in 1.2.0. Hundreds of runs of random playing were compared with a model of what each pattern and the song should hold, with no difference; some of them ran under the address and undefined-behaviour sanitizers, which found nothing.

On an FM-1 two patterns with different sounds and mixers played in a chain at about 78 % load, with no gap in the sound, also while one was being saved.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Guide](https://gravkode.github.io/gravkode-fm1/manual/#pattern-home-a-third-time) · [Посібник](https://gravkode.github.io/gravkode-fm1/manual/uk/#pattern-home-утретє)
