# Memory and backups {#storage}

Two questions bother everyone: has it been saved, and what if the FM-1 gets lost. The [[SAVE]] button answers the first, a file on your computer the second. What a pattern, a song and a sound are is told in [How everything is kept](#data). This chapter is about the memory itself: how much there is, when it writes and how to take it all with you.

## What lives where {#storage-map}

![The FM-1's whole memory and who lives in it](diagram:35-storage)

A pattern is written with [[SAVE]], or when you go to another one. A sound of your own is written when you pick a place for it with [[SAVE]] held. The rest, meaning the song, the settings with their one `LIVE` set, Link and up to four Wi-Fi networks, is saved with [[SAVE]] or by itself while the FM-1 is stopped.

Undo ([[HOME+SEQ]]) lives in working memory and is gone when you switch off.

## Saving by itself: exactly when {#storage-auto}

The FM-1 saves its settings by itself when three things are true: the sequencer is stopped, you have touched nothing for 2 seconds, and the sound died away 3 seconds ago. While a `HALL` tail is still ringing, saving waits. It never starts while you play, because writing to flash memory stops reading from it.

A pattern does not save itself while it is on the screen. That is on purpose: you can experiment and go back to what was saved.

::: example Try it on your FM-1
1. Stop the sequencer. Turn a sound knob on [[S1]] and wait 7 seconds. Press nothing.
2. Put a step into the pattern. Wait again.
3. Switch off and on. The knob is where you left it. The step is gone.
4. Put the step in again, tap [[SAVE]], see `SAVED`. Now it survives switching off.
:::

[[SAVE]] is lit while something is unsaved. A tap writes everything at once, and the white keys light up one after another.

## Saving while you play {#storage-playing}

You can save a pattern without stopping. Each save goes to a fresh place out of 32; the old copy becomes useless, and it can only be cleared away in silence. With all 16 patterns in use there is room for about 15 saves in a row. After that the screen says `STOP TO SAVE`: stop for a moment and there is room again.

A sound of your own waits its turn while you play: `PRESET QUEUED`, and later, in silence, `PRESET SAVED`.

Power pulled in the middle of a save? The previous version of the pattern stays: a new one counts only when it has been written to the end.

## A copy of everything on the computer {#storage-backup}

The site's Companion page sees the FM-1 as 82 files: 16 patterns, 64 sounds, the song, the settings.

::: steps Making a backup
1. Stop the sequencer and tap [[SAVE]]: only what is saved goes into the backup.
2. Plug in the cable, open the page in Chrome or Edge, click Connect and allow MIDI.
3. Click Back up all. One archive lands on your disk: TERYKONS, the version, the date.
:::

{{qr companion/ Companion}}

Putting it back is as easy: Restore from a backup, and choose the archive. With Send only what changed ticked, only the files that differ are sent. A pattern that is empty in the backup becomes empty on the FM-1. The settings come last, the screen says `SETTINGS IN` `RESTARTING`, and the FM-1 restarts.

One file at a time works too. Download saves a single pattern or sound; Replace puts another file in its place, a friend's if you like. That is how pattern 3 moves to place 12, and how a bass travels between two FM-1s.

::: limits The small print
- While the sequencer plays, the FM-1 accepts no changes. The page tells you so.
- A sound's place can be given another sound, but not emptied.
- Unsaved edits of the pattern on the screen are lost if you write that pattern from the computer.
:::

## Updating and going back {#storage-versions}

A firmware update leaves patterns, sounds, the song and settings alone. Make a backup first all the same: it takes a minute.

Going back is harder, because old firmware does not know new things. After 1.7, version 1.6.1 will play your patterns but skip their own `MASTER`, `GLUE` and `EQ`, and if you save such a pattern there, that part is gone. From 1.1 or newer to 1.0, all the settings are lost. If you are going back for long, use a backup made by the old version.

The factory firmware from M-VAVE lays its memory out in its own way. Before installing it, a backup is a must.
