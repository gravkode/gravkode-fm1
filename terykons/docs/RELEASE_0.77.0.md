# Terykons 0.77.0

![HOME held: the patterns, and under them OCT- COPY, OCT+ PASTE, REC CLEAR, EDIT RELOAD, SEQ UNDO](img/screen-patterns.png)

## The sequencer at hand

- **Copy a step.** In step mode or on the grid, hold a step and press OCT- (COPY STEP 3). The copy includes its
  notes, locks, condition, SLIDE and sound. Then hold one step or several and press OCT+: each becomes the copy
  (PASTE STEP 5, PASTE 3 STEPS). OCT- and OCT+ with no step held still change the page.
- **Copy a track.** Hold SEQ and press OCT- (COPY S1). Select another track, hold SEQ and press OCT+ twice
  (PASTE S1 INTO S2? OCT+ AGAIN). It takes the track's steps, LENGTH, SWING, SPEED and locks, its ALL locks included.
  It works from another pattern too: copy, pick the pattern, paste. A synth track goes to a synth track and a drum
  track to a drum track.
- **Double a track.** Hold SEQ and turn K3 on HOME, TEMPO or the grid. To the right, LENGTH 16 becomes 32, and steps
  1 to 16 come again as 17 to 32 with their notes, locks, conditions and sounds (DOUBLE 32), up to 64 steps. To the
  left it halves (HALF 8). **SPEED is now on K4 alone**; until 0.76, SEQ and K3 set it too.
- **Reload a pattern.** Hold HOME and press EDIT twice (RELOAD PATTERN 1? EDIT AGAIN). The pattern comes back as it
  was last saved: when you came to it, or at the last SAVE. Play it to pieces, then reload.
- **Everything is undone** by HOME + SEQ: a step or a track pasted, a track doubled or halved, a reload.
- **The hints show it.** SEQ held shows OCT-/+ COPY, PASTE TRACK and K3 LENGTH X2, /2. HOME held shows EDIT RELOAD
  under the patterns, in a second row.

## Kept for you

- **The settings save themselves.** With the sequencer stopped, nothing touched for 2 seconds and nothing heard for 3,
  the settings are saved if they changed: every track's sound, the mixer, the effect, GLO, the tempo, the pattern you
  are on and the chain. Nothing is shown, and SAVE goes out if nothing else is waiting. The save waits for silence
  because writing the flash stops the sound for a moment, as SAVE's does. A pattern you changed is still saved only
  when you leave it or on SAVE, so RELOAD can bring it back.
- **A chain survives stopping.** Stopping keeps the chain on the pattern it reached, and PLAY goes on from there.
  The chain is saved with the settings and comes back after a restart. One pattern picked by hand still ends it.
- **REC stays where you are.** Starting live recording on a page whose knobs lock (EDIT, LFO, ENV, SEL) no longer
  jumps to HOME, so you can record the knob right away. From other pages REC still shows HOME.

## Compatibility

- **Patterns and sounds are unchanged.** 0.76 reads every pattern and sound 0.77 saves.
- **The settings grow by 20 bytes, for the chain** (1,600 bytes, from 1,580). 0.76 reads them without the chain, so
  going back is safe. Settings saved by 0.76 or before load as they are, with no chain.
- **SEQ + K3** doubles or halves the track instead of setting SPEED. Use K4 for SPEED.
- Back up patterns and settings before installing.

## Performance and memory

- **Nothing new runs while playing.** The sound engines and the effect are as in 0.76.0. The settings check runs
  only when stopped, every half second.
- **SRAM free: 12,240 bytes**, against 12,304 in 0.76: 64 bytes for the step's copy and the chain kept.
- **Measured on an FM-1** (360 MHz, both cores) playing a user's pattern for 12 s: the longest audio block took
  3,731 µs of 5,804 µs, with no overloads.
- **Checked on the FM-1:** the new SEQ hint, and a chain of patterns 5 and 6 saved by itself with the settings once
  stopped and quiet. Every pattern stayed byte for byte as before the install, and the settings saved by 0.76 loaded
  unchanged.

[Web installer](https://gravkode.github.io/gravkode-fm1/install/) · [Manual](https://gravkode.github.io/gravkode-fm1/manual/)

Stable build **563D02CA** passed 67 simulator scripts and 1,228 dual-core comparisons. The FM-1 checks used a test
build of the same code (0.77.0-test). Both use the same device identity.
