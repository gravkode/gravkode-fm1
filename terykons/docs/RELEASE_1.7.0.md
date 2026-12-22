# Terykons 1.7.0 — six styles, whole songs, a real manual

## New

**Factory music.** All of it is new. Six styles: TECHNO, AMBIENT, ELECTRO, HARD TECHNO, ACID TECHNO and DUB TECHNO. Each has a demo and a whole song of three to four minutes, played by the FM-1's own engines.

- `GLO` > `DEMOS`: K2 picks all the demos or one style's song, K1 loads it, K3 puts the new demos in the place of the old ones.
- Loading fills empty patterns only, and a song's rows go onto an empty SONG page only. UPDATE changes an old demo only if nobody has touched it.
- Every style has a ready LIVE set: two scenes, macros and mute groups. On the LIVE page hold `EDIT` and press white 9 to 14; `EDIT` + white 16 brings your own scenes back until the power goes off.

**Four packs of music on the site.** UPDRAFT, FIRST LIGHT, IN E and REDLINE, SECOND MIX are whole songs of eight patterns; GROOVES is nine patterns, take any of them. The packs page puts them into empty patterns from the browser, never over yours, and takes them out again. They need 1.7.0.

**GAIN on the MASTER page.** K4, from 0 to +12 dB: clean loudness at the end of the mix, after GLUE and EQ, before the limiter. HALL's amount, which K4 mirrored there, stays on the HALL page.

**A pattern's own master.** On the PATTERN page turn EFFECT once more, to `+MASTER`: the pattern keeps its own MASTER, GLUE and EQ besides its effect.

**The manual.** A book of 54 chapters, a Quick Start and a cheat sheet on one sheet, as PDF in Ukrainian, English and Russian.

**The Academy.** Sixty lessons on the site, from the first beat to a whole song and a live set, in Ukrainian, English, Russian and Spanish. An emulator beside the text shows which control to touch and waits until the FM-1 has really done it.

## Faster

- The new music asks for more than any before it, so the sound engine was made to do the same work in less time. All six demos play with every voice, recorded over ten USB channels or not. The loads are in `docs/PERFORMANCE_1.7.0.md`.
- HOME is drawn about twice as fast at rest and two to three times as fast under a heavy pattern.
- `PLAY` and the keys no longer wait for the screen: under the heaviest demo a press was heard after 165 ms on average, now after 13.
- When there is still no time left, the quietest released voice goes first, not the oldest.

## Fixed

- A button or key pressed and let go while the screen was being drawn could be missed.
- Ableton Live could not join the FM-1's Link session over the USB cable. The two heard each other, but Live, like any program built with Link's library of October 2023 to March 2026, takes messages only from addresses that share its own first three numbers. The FM-1 now takes an address next to the computer's.
- Over the cable, Link's clocks were compared with an error of up to 16 ms while a busy pattern played, and jumped when they were compared again. Now they stay within 0.2 ms.
- Over Bluetooth, MIDI clock and notes waited for the whole screen to be drawn when LINK was off. In a busy pattern the clock came up to 193 ms late; now 82 ms at most.
- The mix together with loud sound from the computer could wrap round into a loud crackle.
- CHIPTUNE with CLOCK ON, and SPEECH with REPLAY ON, could hold a note for ever.
- The mixer's FILTER page said OFF while a lock on every step (`SEQ` + knob) was filtering the track; VOL, SEND and PAN hid such a lock too. While the pattern plays the strips now show what sounds, the lock marked with a small square, and the knob below keeps the track's own value in grey.
- On the mixer's PAN and FILTER pages K4, the track's VOL, had no caption until it was turned.
- HOME, SEQ or EDIT held for another button no longer count as a tap when let go.
- A MIDI note after a step's own sound took that sound's UNISON.
- A knob already at AUTO jumped to 49 when turned left.
- The second LEVEL on the SHAPE page of SNARE and HI-HAT is now called DRIVE OUT, which is what it does.
- PASTE names both patterns. ARP on a drum track opens RANDOM, the one page that works there.
- The emulator in the browser keeps its patterns after a reload.
- The last line of a GLO page no longer shows half through the list of tracks.

## Compatibility

Patterns, songs, sounds, LIVE and settings load as before, and an update changes none of your patterns. Going back to 1.6.1: it plays your patterns without their own MASTER, GLUE and EQ, and saving such a pattern there drops that part.

## Verification

Build **A5FE8335**. The image is 587,704 bytes of the 597,948 the app has; 4,496 bytes of SRAM are free including the 4,096-byte reserve. The simulator passed 119 scripts, and 381 checks of the control map.

On an FM-1: all six demos alone and with ten USB channels recorded; the songs of HARD TECHNO and AMBIENT from start to end while recorded, the other four row by row; LIVE sets, macros and mutes; patterns changed and written while playing, with sound going both ways over USB. No audio was lost and the recordings have no gaps. The one place where voices were dropped: LIVE on HARD TECHNO and ELECTRO with every macro turned all the way while recording (11 and 1 quiet tails in 40 seconds).

Ableton Link over the USB cable with Ableton Live 11 on a Mac: tempo, start and stop both ways, and a minute of HARD TECHNO with the clocks within 0.2 ms and no voice dropped. With a test program: the same, up to five peers, and the heaviest demos recorded on ten channels with sound from the Mac going in meanwhile. In that last case HARD TECHNO and ELECTRO dropped one voice each in 7 seconds. Bluetooth MIDI with a Mac: notes, clock, start and stop both ways, and a held note let go when the connection drops. No audio was lost.

The packs page was tested against the simulator, faults and a pulled cable included, and the packs' heaviest patterns on an FM-1: no voice dropped.

Nobody has judged the Academy's sixty lessons by ear yet: their steps were run in the simulator and their recordings measured.

Still not tested: pressing `SAVE` while the FM-1 plays (patterns that save themselves while it plays were), putting a pack from the page into a real FM-1 (song files written over USB by a program, the same way, were), joining a router's Wi-Fi, a phone on the FM-1's own network, and the cable on Windows and Linux.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Academy](https://gravkode.github.io/gravkode-fm1/en/academy/) · [Packs](https://gravkode.github.io/gravkode-fm1/en/packs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.6.1](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.6.1)
