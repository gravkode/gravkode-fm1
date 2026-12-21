# Terykons 1.5.0 — songs

HOME a fourth time opens **SONG**: the patterns in the order you want them, each as many times as you want, with the tracks muted that you want.

![SONG: four rows, the first playing its first of two times, the second with the drums muted, END LOOP](img/screen-song.png)

## SONG

A song is up to 64 rows. A row is a pattern, how many times it plays (1 to 32) and the tracks muted while it plays.

- **Make it:** with the cursor on END, each white key adds a row with that pattern. SELECT moves the cursor; on a row a white key changes its pattern and the black keys 1–8 mute its tracks.

| Knob | | |
| --- | --- | --- |
| K1 | PATTERN | the row's pattern |
| K2 | REPEAT | X1 to X32 |
| K3 | AT END | LOOP (the first row again) or STOP |
| K4 | MOVE | the row up or down |

OCT+ copies the row, OCT- deletes it (held for a second: every row), HOME + SEQ undoes.

- **Play it:** PLAY on SONG plays from the row the cursor is on. Each row's pattern and mutes come in on its first step; the row playing counts its times on the screen, and the song keeps playing on every other page. PLAY on any other page plays the pattern or the chain as before. A MIDI Start while SONG is open starts the song too.
- **Record it live:** REC on SONG, then PLAY. Pick patterns with the white keys and mute tracks with the black ones as you play: each pattern played becomes a row, the same one again a repeat.

The song is kept on the FM-1 by itself and by SAVE, and the site's backup page saves it as `song`.

## Changed

- HOME has four pages: HOME, TEMPO, PATTERN, SONG.
- While a song plays, each row says which tracks are muted. The mixer's mutes work on top of them and come back as they were when it stops.
- A chain picked up after something else played starts from its first pattern.

## Compatibility

Patterns, presets and settings from every earlier version load as before. Going back is safe: older versions don't know the song and leave it where it is, and back on 1.5 it is there. A backup with a song put back on an FM-1 with 1.4 or older skips the song.

## Verification

Stable build **423656FD** passed the stack checks with 22,288 bytes of free SRAM including the 8,192-byte reserve; the image is 580,096 bytes of the 581,564 the app has. The simulator passed 80 scripts, again under the address and undefined-behaviour sanitizers, the companion's file test with the song, and 1,228 single/dual-core comparisons. A model of the song checked 30 random runs of edits made while it plays (rows added, moved, deleted, undone, mutes and repeats changed) against the simulator. All five demos sound bit for bit as in 1.4.0. A song saved 32 times goes through both of its flash sectors; a damaged record gives the one before it. 1.4.0 runs on a flash with a song in it, and 1.5 finds the song again.

On an FM-1 a song of two rows played its rows in turn, stopped at its end and started again, and saved itself while stopped.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Guide](https://gravkode.github.io/gravkode-fm1/manual/#song-home-a-fourth-time) · [Посібник](https://gravkode.github.io/gravkode-fm1/manual/uk/#song-home-учетверте)
