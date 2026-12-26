# Terykons 1.9.1: installs over Skiff and FMini-1

Terykons 1.6 to 1.9 could not be installed over Skiff or FMini-1. The installer stopped at once: `the device stopped after 2 requests: nothing was written`. 1.9.1 has the size those firmwares expect.

## What was wrong

The firmware running on the FM-1 looks at a new one before it lets it in. Skiff and FMini-1 take only a firmware whose place in the memory ends at `0x93000`, the ordinary size. For Ableton Link, Terykons 1.6 made its place 16 KB longer. Since 1.8 it no longer needs that room, so the ordinary size is back.

## What else is new

When the firmware on the FM-1 refuses a file, the install page now says so and tells what to do. Before, it only asked to replug the cable.

## What stays as it was

Everything you play: sounds, pages, buttons, music, Link, Bluetooth and USB are those of 1.9.0.

## Compatibility

- From 1.9.0 or older: patterns, songs, sounds, LIVE and settings stay. The update erases only the 16 KB at the end of the old firmware's own place; the patterns start right after it.
- Back to 1.9.0: nothing is lost.
- From Skiff, FMini-1 or another firmware: save your work with that firmware's own tools first. Terykons can write over it.

## Verification

Build **09FB26A2**. The image is 564,464 bytes of the 581,564 there is room for now; the free SRAM is 13,760 bytes including the 4,096-byte reserve.

- The tests that need no FM-1 all pass, 124 of 124. One is new and holds the size of the package.
- The update loader, run on a computer with the two packages: from 1.9.0 to 1.9.1 the bytes of the patterns, sounds, songs and settings stay the same; back to 1.9.0 the update completes.
- The install page, with a stand-in for an FM-1 that stops after 2 requests: the new message shows.
- The package has the size and the parts that the sources of Skiff 2.8 and FMini-1 2.6.0 ask for. This was read in their code.

Not tried yet: this version on an FM-1, and an install over Skiff or FMini-1 on a real one.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Manual, Quick Start and cheat sheet](https://gravkode.github.io/gravkode-fm1/en/docs/) · [Посібник українською](https://gravkode.github.io/gravkode-fm1/docs/) · [1.9.0](https://github.com/gravkode/gravkode-fm1/releases/tag/v1.9.0)
