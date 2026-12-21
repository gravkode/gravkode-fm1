# Terykons 1.0.0

The first full release. Dense patterns keep their voices, recording the tracks over USB no longer freezes, and the
tempo of a MIDI clock is right. Patterns, sounds and settings are saved as in 0.90.

## Playing and editing

- The mixer shows numerical levels and holds recent peaks on all eight tracks.
- ENV shows the envelope and FILTER previews the response and envelope sweep. Nonlinear models show an approximation.
- Hold EDIT and turn PRESET to jump between engines. OCT+ changes the scope and OCT- restores the original sound.
- Settings autosave waits until companion file transfers are quiet.

## Fixed

- **USB recording froze for a few milliseconds on dense patterns.** An hour of a nine-pattern chain recorded on 0.90
  had 52 such places, the longest 5.2 ms, and the FM-1 itself missed 23 blocks. Converting ten channels to the
  computer's clock took time that the busiest blocks did not have. The same hour on 1.0 had none, and no block missed.
- **Voices were taken when they need not be.** The protection cut a voice for every block over 90 % of its time: about 3
  a minute on that chain, about 30 while recording. A voice is now taken only when the FM-1 falls behind and does not
  catch up, or when the average load stays over 90 %. The same chain, recorded for an hour: 15 voices taken instead of
  about 1,800.
- **The tempo of a MIDI clock coming in is right.** It was cut down to a whole number and wandered by one: a DAW at 128
  BPM showed as 127, and ECHO timed its repeats by that, almost 1 % off the beat. It is now rounded and steady, from 60
  to 180 BPM.

## Changed

- **The sound is made one block ahead.** This is what both fixes rest on: a block that takes longer than its time still
  plays whole, and the lighter ones after it catch up. **It costs 5.8 ms:** from a key to its sound is now about 12 to
  17 ms, 6 to 12 before. The notes and the clock sent over MIDI leave that much earlier beside the FM-1's own sound; if
  another instrument sounds early, delay its track in the DAW.
- CPU in the footer may show PK (yellow) over 100 % on dense patterns. By itself it is not a fault: SH (a voice taken)
  and XR (a block missed) are.

## Checked

Earlier 1.0 development builds were tested on one FM-1 with a chain of nine dense patterns.

- **An hour of recording over USB,** ten channels, a test signal on the tracks checked frame by frame. No frame was
  repeated or wrong. Two gaps of about 0.04 seconds came when the Mac restarted its own audio.
- **An hour led by the Mac's MIDI clock,** recorded over USB at the same time: tempo changes, notes and chords,
  controllers, bend, pressure, pedal, Stop, Start and Continue. No note hung after any of the ten stops. The recording
  broke only as the settings saved themselves (Known, below).
- **24 minutes of the same over Bluetooth MIDI,** no voice taken. It ended when the Mac was closed and went to sleep:
  the FM-1 played on, and USB came back by itself when the Mac woke.
- **The patterns were the same afterwards,** byte for byte.

## Compatibility

- **Nothing changes in the files.** 0.90 reads everything 1.0 saves, and going back is safe.
- Back up patterns and settings before installing.

## Known

- **A pause of up to half a second a few seconds after stopping.** Since 0.77 changed settings save themselves once the
  FM-1 is stopped and quiet; writing them holds the whole FM-1 for 0.3 to 0.5 seconds. Nothing of its own sounds then,
  but a computer playing through the FM-1 breaks off for that long. This release still pauses during that write.
- **Newer FM-1s** (the M-VAVE logo under the screen) are supported in the code; 1.0 has been tried on a first FM-1
  only.

## Performance and memory

- Free SRAM is **33,936 bytes**, including the 8,192-byte reserve. The smaller HALL buffer keeps all ten delay lengths and 16-bit precision. Compact FM routing, drum scratch and mixer buffers contribute to the 25,728 bytes saved since the UI test build.
- All 14 ten-channel simulator recordings matched the UI build byte for byte across five demos, three FM banks, both hi-hats and four effects quality settings.
- Stable build **5DC83DE3** passed 70 simulator scripts, migration from ten older versions and 1,228 single/dual-core comparisons. The USB audio and overload tests passed with and without rendering ahead.
- On the development FM-1 with HALL amount and time at 100, the peak block took 4,290 of 5,804 µs. The 39-second ten-channel USB capture had no host gaps. No blocks were missed or voices shed. All nine patterns and settings matched the pre-install backup.

[Web installer](https://gravkode.github.io/gravkode-fm1/install/) · [Manual](https://gravkode.github.io/gravkode-fm1/manual/)
