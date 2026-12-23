# What can be stored where (Terykons 1.6.1)

Facts carry `file:line` at 1.6.1 (commit 21cec54). A path that does not start with base/ or docs/ is under terykons/; a bare
`name.c` is in terykons/app/ (bank.c and seq.c in terykons/seq/, store.c in terykons/presets/). "Simulator" marks what
was seen in the 1.6.1 host simulator; "estimate" marks a number that was not measured. Nothing here was tried on a real
FM-1. Sections 4, 5, 6, 7 and 9 end in proposals: none of them is approved, and none is implemented. How to write patterns
and songs from the computer is section 8.

## In short

| | |
|---|---|
| Patterns the player has | 16, and one copy; 32 physical places of 8 KiB |
| A saved pattern | 6,240 bytes; with its own sounds or mixer 7,885 (simulator) |
| Songs | one, 200 bytes: 64 rows, 1 to 32 repeats, eight mutes a row |
| LIVE | one set for the instrument, 164 bytes in the settings record |
| User presets | 64 slots of 216 bytes; a computer cannot empty one |
| Room left for the app's image | 31,580 bytes (566,368 of 597,948) |
| Flash nothing uses | 44 KiB, 0xF1000 to 0xFBFFF (since 1.8 the factory music takes 24 of them, up to 0xF7000; 20 KiB left) |
| SRAM left | 13,216 bytes, 6,144 of them the reserve |

What follows for 1.7:

1. **Songs and packs can go to 1.6.1 as it is**, as files over the site's companion page: patterns, then the song. One song
   exists, so a pack's song replaces the player's: ask, and keep the old one.
2. **A pack should bring its sounds inside its patterns** (their own SOUND part), not as user presets: a preset cannot be
   taken out again, and pattern locks name presets by slot number.
3. **LIVE sets**: from the page by changing 164 bytes of the settings record (works now, the FM-1 restarts); in 1.7 as a
   file of its own, without the restart.
4. **Demos**: a table of the five 1.6 CRC-32s (20 bytes) lets 1.7 offer to replace an untouched old demo. Today's
   `demo_sum` is not strict enough for that: it takes a demo whose tempo, sidechain, SPEED or own mixer was changed for
   an untouched one (simulator).

## 1. The flash

| From | To | Size | What | Where |
|---|---|---|---|---|
| 0x00000 | 0x04000 | 16 KiB | boot area | base/include/plat.h:656 |
| 0x04000 | 0x97000 | 588 KiB | the app; image at most 597,948 bytes, 566,368 used | terykons/fm1.toml:97, the build's sizes.json |
| 0x97000 | 0xD7000 | 256 KiB | pattern bank, 32 places of 8 KiB | terykons/seq/bank.h:15-20 |
| 0xD7000 | 0xD8000 | 4 KiB | Bluetooth record | terykons/ble/rec.h:14-17 |
| 0xD8000 | 0xE0000 | 32 KiB | store objects, a pair of 4 KiB sectors each: old drums (0xD8000), old pattern (0xDA000), panel (0xDC000), presets of 0.21 (0xDE000) | terykons/app.h:70-73 |
| 0xE0000 | 0xE5000 | 20 KiB | update staging; crash history (0xE2000) and debug statistics (0xE4000) in it | base/device/crashlog.c:7-24, dbgstats.c:8 |
| 0xE5000 | 0xED000 | 32 KiB | user presets, a log of 8 sectors, 15 records of 256 bytes each | terykons/presets/store.h:4-5, store.c:7-19 |
| 0xED000 | 0xEF000 | 8 KiB | the song, 2 sectors, 15 records each | terykons/app/state.c:262, song.c:425-433 |
| 0xEF000 | 0xF1000 | 8 KiB | LINK and Wi-Fi record, 2 sectors, 512-byte records | terykons/app/link.c:15-37 |
| **0xF1000** | **0xFC000** | **44 KiB** | **nothing: no code in the tree names or writes it** (since 1.8: the factory music to 0xF7000, terykons/app/demos.c `MUSIC_LO`) | base/include/plat.h:637-638 (its window) |
| 0xFC000 | 0xFE000 | 8 KiB | settings, a pair | terykons/app.h:73 |
| 0xFF000 | 0x100000 | 4 KiB | key_mac, never written | base/include/plat.h:621-626 |

A record put in 0xE5000 to 0xFBFFF must keep bytes 0xF00 to 0xF07 of every sector erased: the update's loader looks for its
own record there (plat.h:614-620).

**Places and saves.** 16 patterns and the copy (`BANK_CLIP`) share the 32 places. A save goes to the next free place in turn,
which spreads the wear, and its header is written last, so a cut save leaves the old copy (bank.c:145-172, 180-208). The
older copy becomes stale. Stale places are erased at power-on (settings.c:484-486), when room is needed and the sequencer is
stopped (patterns.c:725-737), or a sector at a time after 3 s of silence (patterns.c:811-815). With all 16 patterns and the
copy there, 15 saves fit while playing; then the screen says STOP TO SAVE (patterns.c:738-741).

**When a pattern is saved.** On SAVE, or when another pattern is waiting (patterns.c:731). A stopped FM-1 saves its settings
and song by itself, but never the pattern (buttons.c:262-300). So an edited pattern can be on the screen while its place in the
flash is still empty or old.

**Presets** are compacted when 15 free records or fewer remain (store.c:142-145). **The song** takes a page a save and erases
one sector in 15 saves, never the one with the newest record (song.c:463-483; terykons/tests/song_store.txt).

## 2. The bytes

All little endian. `docs/tools/patternfile.py` has all of this as code.

**Pattern**, 6,240 bytes (seq/seq.h:30-141):

| Offset | Bytes | What |
|---|---|---|
| 0 | 4 | "SEQ2" 0x53455132 |
| 4 | 2 | tempo 30..300 (its own with flag 1) |
| 6 | 1 | swing 50..75 |
| 7 | 1 | flags: 1 own tempo, 2 own effect; the other six free |
| 8 | 8 x 516 | tracks: length 1..64, swing (0 the pattern's), 2 effect bytes, 64 steps of 8 bytes (on, notes 1..4, four notes, velocity 1..127, length 1..64) |
| 4136 | 4 | "DRM1" 0x44524D31 |
| 4140 | 2 | locks used, at most 512 |
| 4142 | 2 | speed, two bits a track: a step is a 16th, 8th, quarter, half |
| 4144 | 512 x 4 | locks: key, value 0..100, second byte; keys strictly rising |
| 6192 | 8 x 6 | sidechain: source, depth, threshold, attack, release, ratio |

The two effect bytes of the eight tracks make 16 values; 9 are used: HALL, its TIME, TONE, DIFFUSE, MOD, ECHO, its TIME,
FEEDBACK, QUALITY (seq.h:113-117, state.c:21-22, patterns.c:60-87). Lock keys, and what the second byte holds for SOUND, COND
and SLIDE: seq.h:50-118. A lock may cover its whole track (`SEQ_STEP_ALL`): one lock instead of one a step. At most 16
different step sounds are heard in a pattern (voices.c:239).

**What a pattern owns.** Tempo and effect are in the pattern. SOUND and MIXER are `own_rec_t` after it, 1,645 bytes
(own.c:19-36; the simulator's file is 7,885): version, parts (1 SOUND, 2 MIXER), voices of the four synth tracks, volume,
send, pan, filter, resonance, width, eight sounds of 198 bytes, the presets their names came from. The place has 1,696 bytes
for it (bank.h, `BANK_OWN_MAX`): **51 left**. A record with a value out of range is ignored whole (own.c:306-345).

*1.7.0:* the record has 12 bytes more, MASTER's (GAIN the last), GLUE's and EQ's knobs, told of by bit 2 of its third byte (`more`): 1,657
bytes, **40 left**. 1.3 to 1.6.1 read such a pattern, play its other parts and leave these; saving it there drops them.

**Song**, 200 bytes (state.c:266-272): "SNG1", rows used, at end (0 LOOP, 1 STOP), two reserved bytes, 64 rows of pattern
0..15, repeats 1..32, mutes (a bit a track). In the flash after a CRC-32 and a counter, 208 bytes in a 256-byte page
(song.c:430-441).

**LIVE**, 164 bytes at offset 1600 of the settings (state.c:26-35): scenes A and B of 63 values each, saved (bits A, B), groups
in use, four mute groups, 4 macros x 4 routes (destination, depth -100..100).

**Settings**, 1,764 bytes (state.c:57-141, magic 0x47525639). The master chain is spread over old bytes: MASTER in
`fx_reserved` and `show_reserved[0]`, GLUE and EQ in `osc`, `mod`, `env` (settings.c:110-113, 155-169).

**Old data in 1.6.1, and new data in an older version**

| Data | How it is read |
|---|---|
| Pattern of 0.18 to 0.34 (4,140 bytes), of 0.35 to 0.67 (6,192) | as it is: no locks, or no sidechain (bank.c:34-38, seq.c:660-668) |
| Pattern of 0.15 to 0.17 | taken from the old store objects into pattern 1, only if the bank has none (settings.c:384-404) |
| Settings of any of 18 known sizes | brought up to date, what they lack at its default (settings.c:201-310) |
| Settings of an unknown size, as 1.1 and later look to 1.0 | not read: defaults. Going back from 1.1 or later to 1.0 loses the settings |
| Pattern with its own sounds, in 1.1.1 or 1.2 | the steps and locks play, with the song's sounds; lost if saved there; the longer backup file is refused (terykons/docs/RELEASE_1.3.0.md:29-31) |
| Pattern with a lock knob the version does not know | none of its locks and no SPEED (seq.c:69-92, 664-668); as a file from a computer it is refused |
| Song, in 1.4 or older | not known, left in the flash (terykons/docs/RELEASE_1.5.0.md:35) |

The 22 patterns that eleven versions from 0.45 to 1.3 saved (terykons/tests/migrate) come back from `patternfile.py` byte for byte.

What 1.6.1 does with bytes a later version might add (simulator; it decides sections 5 and 9): the seven free effect bytes
and a new flag stay when 1.6.1 edits and saves the pattern; bytes past the own record's end are dropped by such a save, and a
record with an unknown part alone is ignored; the song's two reserved bytes stay; bytes after the song's record in its page do
not disturb reading it, and are not copied to the next save.

## 3. Song Mode exactly

- One song, 0 to 64 rows; a row is a pattern, 1 to 32 repeats, mutes (state.c:263-272).
- A row has no tempo, effect or sound of its own. It gets them from its pattern: with its own tempo or effect they change on
  the row's first step, and the song's come back with the first pattern without (seq.c `seq_tempo`, patterns.c:57-87;
  simulator: 126 then 150 BPM).
- A pattern lasts as long as its longest track with a step on, muted or not, SPEED counted; an empty one 16 steps
  (seq.c:624-631; simulator). A row's change comes exactly there; there are no fades. A track still ringing keeps its sound
  until it is quiet (own.c:12-13).
- Two rows after each other with the same pattern do not load it again (song.c:40): its rounds go on. So 1ST plays once in a
  song of one pattern, and again after another pattern was between (simulator).
- AT END: LOOP starts from row 1, STOP stops exactly at the end (song.c:102, seq.c:878; simulator).
- Mutes: the row's; the mixer's mutes and solos are put by at the start and come back at the end (song.c:53-90). LIVE mute groups
  add to the row's while it plays (mixer.c:9-20).
- LIVE scenes and macros are the instrument's: they stay on through every change of pattern, and a scene holds its values over
  a pattern's own effect (performance.c:94-101; terykons/tests/live_scene.txt).
- Starts only with PLAY on the SONG page (song.c:234-241). A pattern picked by hand or by MIDI program change ends it
  (patterns.c:21-33). While it leads, the chain rests (patterns.c:674-679).
- FILL is live only: a row has no place for it (state.c:267); notes can be recorded into the patterns while it plays; REC on the SONG page records rows.
- **LINK**: a pattern with its own tempo sets the session's tempo. With LINK on, a song of 126 and 150 BPM turned the session
  to 150 and back (simulator). A song to be played with Live should keep one tempo.
- Length: up to 2,048 plays of a pattern; a pattern is 4 bars at 64 steps of a 16th, up to 32 bars at SPEED 1/2.

For factory songs of 2 to 4 minutes at 126 BPM: 63 to 126 bars, 16 to 32 plays of a 4-bar pattern. Six to eight patterns with
mutes and repeats need 12 to 25 rows. Give every pattern of a song the same own tempo: the song's own tempo is a global setting
that no song file carries.

## 4. The demos

Five: CLUB, AMBIENT, ELECTRO, HARD TECHNO, ACID TECHNO (app/demos.c), built by code into RAM. Each has its own tempo and effect
and takes its sounds from the factory banks by one SOUND lock a track; none has an own sound record. The master chain is not
theirs (demos.c:3).

**Loading** (GLO, DEMOS, K1; patterns.c:468-614). Demos not found go into empty patterns, in order. Empty means: no step on,
never saved, not queued, and if on the screen, not edited (`demo_room`, patterns.c:479-483). Nothing is asked and nothing is
overwritten. It says DEMOS IN 1 2 3 4 5, NO EMPTY PATTERN, NO ROOM FOR ALL, or STOP TO LOAD. UNDO is lost: its room is used.

**A new FM-1** (no pattern and no settings saved) gets the five in patterns 1 to 5 at its first start (settings.c:405-415).

**Recognition.** `demo_sum_of` (demos.c:301-313) is an FNV-1a sum of swing, tracks and locks, compared with the sums of this
version's demos, made at every power-on (demos.c:315-321). It exists so that no demo is loaded twice. It leaves out the
tempo, flags, SPEED, sidechain and own record. Simulator: CLUB with another tempo, a sidechain, another SPEED and an own mixer
still counts as CLUB; with one velocity or the effect changed it does not.

A demo of an older version is recognised only if it is the same today. The demos were last changed in 0.75, so those of 0.75
to 1.6.1 are (by the source; not run against a 0.75 build); HARD TECHNO of 0.66 to 0.74 is not (one level changed) and counts
as the player's. If 1.7 replaces the five without more, a player's five old demos stay as patterns and five new ones go into
the next empty places.

**Proposal for 1.7.** Keep a constant table of the old demos' CRC-32s over the whole 6,240 bytes, and call a pattern an untouched
old demo only if its size is 6,240, it has no own record and its CRC is in the table. The bank's header already holds that CRC
(bank.h:33-40), so nothing is computed. The 1.6.1 values (simulator):

| Demo | CRC-32 | demo_sum |
|---|---|---|
| CLUB, UPDRAFT | 1BCE5C06 | 9B9261BA |
| AMBIENT, FIRST LIGHT | 03B9F3A6 | 751F39DF |
| ELECTRO, RELAY | 1652BF7A | 4E8DCED1 |
| HARD TECHNO, REDLINE | 63FC92F4 | 111F9083 |
| ACID TECHNO, BLACK GOLD | BA764B9F | EA3E36A3 |

- The DEMOS page offers it as a knob of its own (K2 UPDATE), never by itself at power-on. K1 stays as it is.
- An old demo that a song row or the chain uses is left alone, or asked about: the player built on it.
- Anything else, an edited demo included, is never touched. A changed tempo makes it the player's, also when LINK
  changed it (steps.c:627-629): the safe side.
- Cost: 20 bytes of table and about 300 bytes of code (estimate).

## 5. LIVE sets

There is **one set for the whole instrument**, in the settings (section 2); LIVE starts switched off. A scene holds absolute values
of 63 controls, and only controls that differ between A and B move, once both are saved (performance.c:65-69). So a set whose
A and B differ only in the effect, MASTER and the cutoffs works over any pattern; one that moves volumes or timbres fits only the
pattern it was made for. The DJ filter is in no scene: a macro turns it.

| | How | Firmware | RAM | Older versions | Risk |
|---|---|---|---|---|---|
| A | The page reads the settings, changes bytes 1600 to 1763, writes them back | none; 1.6.1 as it is (simulator: both scenes there after the restart) | none | 1.1 and later | the FM-1 restarts after 3 s; settings changed since their last save are lost |
| B | A companion file "live" of 164 bytes | about 300 bytes (estimate) | none: the files' buffer | the page skips a file the FM-1 does not have | low; the player's set is still replaced: ask |
| C | Factory sets in the image, chosen on the LIVE page | 164 bytes a set, less as differences from the defaults, and about 500 of code (estimate) | 164 for undo | no format change | the page's knobs are taken: where to put it needs a design |
| D | A set a pattern, in the free 44 KiB | 600 to 900 bytes (estimate) | about 330 (this one's and the next's) | ignored; left behind if a pattern is moved there | high: what LIVE does when the pattern changes under a morph; copy, clear, undo, backup |
| E | In the own record | - | - | - | does not fit: 164 bytes, 51 free. Macros, groups and mutes alone (37) would |

**Recommendation.** A for the packs now, with the old set kept in the pack's undo. B in 1.7, and the page uses it when the
FM-1 has it. C for one or two sets that work over any pattern, if 1.7 should show LIVE without a computer. Not D in 1.7.

## 6. Factory Packs

**What the companion can write today** (terykons/files.c:5-31; protocol base/docs/COMPANION.md): 82 files.

| File | Bytes | Checked by the FM-1 | Delete |
|---|---|---|---|
| pattern01 to pattern16 | 4,140, 6,192, 6,240 to 7,936 | size, CRC-32, steps, locks (bank.c:242-297) | yes |
| preset01 to preset64 | 216 (184, 192, 200) | the sound's ranges | **no** |
| song | 200 | rows, ranges (song.c:435-441) | yes |
| settings | 1,764 or an older size | as at power-on; then a restart | no |

Scenes have no file of their own. Writes and deletes are refused while the FM-1 plays (files.c `app_file_busy`). A write is
kept only when all of it is there and its CRC is right; a cut one leaves the old file.

**Cost over USB** (simulator, counted):

| | Round trips | Bytes to the FM-1 |
|---|---|---|
| list of the 82 files | 82 | 1,148 |
| a pattern of 6,240 | 15 | 7,413 |
| a pattern of 7,885 | 18 | 9,350 |
| the song, or a preset | 3 | about 300 |
| settings read and written | 14 | 2,289 |

Eight patterns with their own sounds and a song: 147 round trips, 75 KB. The time on a real FM-1 was not measured; at
one USB-MIDI packet of 48 bytes a millisecond the bytes alone take 1.6 s, so a few seconds with the erases (estimate).

**The page already restores any zip with files/NAME** (base/web/companion/index.html:266-299) and leaves files not in the zip
alone. So a zip with files/pattern06 and files/song would work today, but it overwrites its fixed places without a question for
each. That is a backup, not a pack.

**Two traps** (simulator):
- The list shows what is saved. A pattern on the screen, edited and not saved, has size 0; writing there removes the
  player's steps, and UNDO with them (files.c `files_pattern_changed`). Only the pattern on the screen can be like that.
- A preset written into an empty slot cannot be taken out again (files.c:10-12).

**Proposed pack file**: a zip, `NAME.terykons-pack.zip`, read by the page's own zip.js (stored or deflated; it checks each CRC):

    pack.json
      { "format": "terykons-pack", "version": 1, "id": "black-gold-live", "title": "...", "author": "GRAVCODE",
        "licence": "...", "needs": "1.3.0", "made": "2026-12-22",
        "patterns": [ { "id": "intro", "name": "Intro", "file": "patterns/intro", "size": 7885, "crc32": "..." } ],
        "song": { "at_end": "STOP", "rows": [ ["intro", 4, ["D1", "D2"]], ["drop", 8, []] ] },
        "live": { "file": "live", "crc32": "..." },
        "presets": [ { "id": "gold", "file": "presets/gold", "crc32": "..." } ] }
    patterns/intro, patterns/drop, live, presets/gold

- The song names patterns by id; the page writes the 200 bytes once the places are known.
- Sounds come inside the patterns (SOUND part) or from the factory banks. Presets are a separate, optional choice. If a
  pattern's locks do use them, they are numbered 4, 5, .. in the pack and the page changes the lock values and the own record's
  preset numbers to the slots chosen (4 + slot - 1).
- A pattern packs well: 6,240 bytes deflate to about 330 to 540 (measured on the demos), an own record to about 100.

**Installing**
1. Read the list. Ask the player to stop and to press SAVE, because of the first trap. Leave out the pattern the settings say
   is on the screen (byte 74) unless it is saved.
2. Free places are those of size 0. Show the plan: "Intro goes to P6 ..", "your song of 12 rows will be replaced".
3. Too few places: install nothing by default. Offer untouched 1.6 demos (the CRCs of section 4) and patterns the player
   ticks one by one.
4. Before writing, save an undo file: every file about to be replaced, and the list of what was installed with its CRCs; in the
   browser and as a download in the page's backup format.
5. Write the patterns, then the song, then LIVE last (it restarts the FM-1). Read each CRC back. If one fails, delete the patterns
   written so far, so no song points at nothing.

**Undoing**: delete a pattern only if its CRC is still the pack's; one the player has edited since stays. Put the song and the
LIVE set back only if they are still the pack's; otherwise ask.

**Limits**: one song at a time; 16 patterns (a new FM-1 with its demos has 11 free: one song of eight, not two); a browser with
Web MIDI and SysEx; the FM-1 stopped. **Needed**: page work only. No firmware change for patterns, song and presets on 1.5 and
later (a pack without a song: 1.3).

## 7. The image's budget

31,580 bytes are free. Measured in the 1.6.1 build (symbol sizes) and from the source:

| | Bytes |
|---|---|
| `demo_build`, the five demos' code | 1,780 |
| their note and velocity strings | 1,973 |
| the helpers (`demo_lane`, `demo_ramp`, ..) | 762 |
| finding, planning, saying where (`demo_sum_of`, `demos_find`, `demos_plan`, `demos_said_where`) | 548 |
| **all** | **about 5,060** |

| A pattern as | Bytes | Notes |
|---|---|---|
| builder code | about 750 a demo of 84 notes and 57 locks | a level or a ramp is one call of 15 to 20 bytes (estimate), whatever its number of locks |
| compact table | 181 to 406, 333 on average | the same five demos in the encoding below; and a reader of about 400 bytes once (estimate) |
| deflated | 331 to 541 | needs an inflater in the firmware |
| raw | 6,240 | |

The table's sizes were counted for an encoding, not made by one: no encoder or reader is written yet. It has a header of 7
bytes (16 with an effect); for each track its length, swing, a bit a step, a byte a note unless all are the same, 8 bytes of
velocities and half a byte a note to choose one, a byte a length if any is not 1; 2 bytes a step lock (COND, SLIDE and SOUND
3) and 2 more for each knob a track locks; 2 bytes a pattern-wide lock (SOUND 3). So **N step locks cost 2 N bytes** and 2 a
knob. In code, single locks cost about 15 each (estimate).

| In the image | Bytes (estimate from the averages) |
|---|---|
| five new demos, twice as dense as today's, as tables | about 3,700 with the reader, instead of 4,515 today |
| a full song of eight such patterns | about 5,500 and 60 to 90 for its rows |
| three songs | about 17,000: fits, and leaves little for the rest of 1.7 |

**Recommendation.** Tables for the demos, made from `patternfile.py`'s patterns by a script as presets/three_packed.h is: what is
composed is what is built, with no second hand-written version. At most one song in the image, offered on the DEMOS page,
only if the player has no song and enough places are empty. All other songs as packs: no image bytes, and they can be corrected
without a release.

## 8. Writing patterns and songs from the computer: docs/tools/patternfile.py

Python 3.9 or later, nothing to install. It never talks to an FM-1: files, and the host simulator as a program.

    export TERYKONS_HOST=/path/to/terykons_host      # else terykons/build/host/terykons_host of this tree
    cd docs/tools && python3 test_patternfile.py     # 14 tests, about 2 s

    from patternfile import Pattern, Song, Row, Fx, Own, Mix, Sound, factory, play

    p = Pattern(bpm=126, swing=54)                   # its own tempo; Pattern() goes at the song's
    p.fx = Fx(hall=21, hall_time=42, echo=17, echo_time="1/8.", feedback=32)      # its own effect
    p["S2"].sound("VA VCF", "CLUB").line("0..0..C--.03..7.", root="C1", vel=118)  # S1..S4, D1..D4
    p["S2"].ramp("cutoff", 20, 80).lock_all(vol=90, send=5)
    p["S1"].play(0, "C3 Eb3 G3", vel=110, len=6, cutoff=40, flt_type="ACID")      # a chord with its locks
    p["D1"].sound("KICK", "CLUB").hits("X...X...X...X..o")
    p["D1"].step[12].ratchet = 3;  p["D1"].step[15].cond = "FILL";  p["S1"].step[0].micro = -8
    p["S1"].sidechain = {"source": "D1", "depth": 60}
    p["S4"].speed = "1/4";  p["S4"].length = 64      # 64 quarter notes: 16 bars
    p.save("pattern01")
    q = p.copy();  q["D2"].sound("SNARE", "CLUB").hits("....X.......X...")    # a second pattern from the first

    s = Song([Row(1, 4, mute="D1 D2"), Row(1, 4), Row(2, 8)], at_end="STOP")
    s.save("song");  print(s.bars({1: p, 2: q}), s.seconds({1: p, 2: q}))
    play({1: p, 2: q}, song=s, seconds=60, wav="x.wav")      # a recording; raises if the firmware refused it

From the shell: `patternfile.py show|check FILE`, `play OUT.wav SECONDS 1=pattern01 song=song`,
`image OUT.bin 1=pattern01 song=song` (then `FM1B_FLASH=OUT.bin terykons_host SCRIPT OUTDIR`),
`extract IMAGE.bin DIR`.

- Steps count from 0 in the module, patterns and preset slots from 1 (as on the screen and in the file names).
- `cond` takes "5%".."95%", "1:2".."8:8", "1ST", "NOT 1ST", "FILL", "NOT FILL". `lock(step, name=None)` takes one away.
- Names of the knobs: `patternfile.PARAMS`; on a drum also tone, decay, body, clean, punch, snappy, noise, sweep, drive.
  What timbre, morph and harmonics do on each engine: `patternfile.ENGINES`.
- `factory("VA VCF", "INDUSTRIAL")` is a bank's sound as a `Sound`, to change any value the firmware keeps (envelope,
  filter, character, unison, arp, the engine's extra pages) and put into `Own(sounds=[8 of them], voices=[..], mixer=[..])`.
- `to_bytes()` refuses what the firmware would refuse, more than 512 locks, more than 16 different step sounds.
- `Pattern.user_presets()` lists the user's slots a pattern depends on: for factory content it must be empty.

Checked in the simulator: the five 1.6 demos, a pattern with all four parts of its own and a song, each saved by the
firmware, come back byte for byte; a composed pattern has the expected locks, tempo, effect and is heard; a song of two
tempos changes rows, mutes and stops when `Song.seconds` says; all 96 sounds of the three banks from `factory()` equal
the firmware's own bytes. Not checked: anything on a real FM-1.

Limits that shape the music: the four synth tracks share four voices, one each unless the pattern has its own sounds
(`Own.voices`), so a chord on a one-voice track holds one note (simulator: four notes on S1, one voice; with `voices=[4, 0, 0, 0]`
four, and the other tracks silent). The CHORDS engine makes its chord from one note.

## 9. A master chain of the pattern's own (proposal)

Today MASTER (DRIVE, WARMTH, MIX), GLUE (GLUE, ATTACK, RELEASE, MIX) and EQ (LOW, MID, HIGH, MID FREQ) are global: 11 values in the
settings (settings.c:110-113, 155-169). All demos play through whatever the player has set there.

| | 1. The free effect bytes | 2. The own record's end | 3. The song |
|---|---|---|---|
| Room | 7 bytes (16 less 9 used) and a free flag bit | 51 bytes | 2 reserved bytes; 48 after the record in its page |
| Holds | 7 of the 11: DRIVE, WARMTH, MIX, GLUE, LOW, MID, HIGH | all 11 | a number of a factory setting in a reserved byte; or all 11 in a second record after the first, with a CRC |
| File | 6,240 as now | 7,896 even for a pattern with nothing else of its own | 200 as now; the 11 values need a longer file, which 1.6.1 refuses |
| RAM | about 8 (the song's own put by) | about 24 (the record is kept twice more; the shared buffer is the settings' size already) | about 12 |
| Code (estimate) | 200 to 300 bytes | 400 to 600 | 200 to 400 |
| 1.6.1 reads it | whole, plays with the global master; **keeps the bytes when it edits and saves** (simulator) | plays with the global master; a record with the master alone is ignored; **dropped by its next save** (simulator) | reads the song; keeps the reserved bytes, drops what follows the record (simulator) |
| 1.3 to 1.6 | by the source the same: neither flag nor bytes are checked (seq.c:55-64, patterns.c:71-75) | refused by 1.2 and older as any longer file | 1.5 and later |
| demo_sum | covers the effect bytes: a demo's master is part of what "untouched" means; the 1.6 demos' sums do not change (the bytes are 0) | not covered | not touched |
| UNDO, copy, paste, clear, backup | free: part of the pattern | mostly free: they carry the record | the song's own |
| Changes | on the pattern's first step, with its effect | on the first step, track by track as a sound does: needs its own moment | once a song; patterns outside a song do not have it |

A fourth way needs no change: compose for the master at rest, and get the weight from each sound's DRIVE, the mixer, the
sidechain and the effect. It is what the 1.6 demos do.

**Recommendation: way 1**, a flag (4) `SEQ_PAT_MASTER` and the seven values in effect values 9 to 15. GLUE's ATTACK, RELEASE and
MIX and EQ's MID FREQ stay the instrument's: they are the settings of the tool, the seven are the sound. If all 11 must be the
pattern's, only way 2 holds them, at the price of losing them in an older version and of 1,657 more bytes a file.

**On the screen.** HOME's PATTERN page has four knobs, all taken: SOUND, MIXER, EFFECT, TEMPO (pattern_own.c:7). Do not add a page
for one switch. Let K3 EFFECT have a third place: SONG, OWN, and one further right OWN + MASTER; said "EFFECT AND MASTER THIS
PATTERN'S". While it is on, turning a knob on MASTER, GLUE or EQ turns the pattern's, as the effect's pages do now, and those pages
should show it. An older pattern with its own effect stays at OWN: nothing it plays changes.

**A change on a first step.** By the source nothing jumps: DRIVE, WARMTH and MIX glide with a time constant of 7.6 ms
(dsp/grav_engine.c:996-1000), GLUE and its MIX of 11 ms (dsp/bus.inc:53-54), an EQ band moves at most 0.06 dB a chunk, 12 dB in
0.12 s (dsp/bus.inc:203-216). So a strong EQ of the pattern's own arrives a 16th late. Not listened to.

**To settle before building it**: a LIVE scene that holds MASTER or WARMTH stays over the pattern's, as it does over the effect, and
LIVE's macro 4 adds to it; how a loud own master is kept from surprising a player whose other patterns have none.
