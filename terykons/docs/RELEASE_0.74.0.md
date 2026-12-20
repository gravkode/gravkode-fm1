# Terykons 0.74.0

## Ready for firmware hubs

- **An identity of its own.** The package now answers with FM-1_879 and its version: 0.74.0 is FM-1_879007400. Until
  0.73 it answered with FM-1_73 and its version, a number other firmwares use too, so a hub could not tell which
  firmware ran on a connected FM-1. 879 spells TRY on a phone keypad, from TeRYkons.
- **The same FM-1 for the computer.** The USB serial number stays as it was. A Mac or a PC keeps the FM-1 as the same
  device, and DAWs keep its MIDI and audio settings.
- **The hubs' card.** The repository's root holds `fmhub.json`, the card The Firmware Hub reads, and an up-to-date
  `firmware.json` for RemoteFM1 and M-Flasher. Their picture is HOME at night (`terykons/docs/img/card.png`).
- **Other firmwares.** The README and the manual now say that Terykons does not read other firmwares' projects, sounds
  or samples, and that it can write over what they saved in the FM-1's flash. Before you install another firmware, the
  companion page keeps Terykons' patterns, sounds and settings as files.

## Under the hood

- **fm1-base brought up to date** with ten upstream changes. The audio codec now starts before the screen, which is
  upstream's fix for a pop at power-on.
- **Fresh screenshots.** The manual's and the README's pictures are retaken from this version. ARP, the step pages and
  TEMPO among them now show the four controls a page has had since 0.69, and DEBUG shows its newer counters.

## Tested on an FM-1

- 0.74.0 installed from M-VAVE's stock firmware (V16, M-VAVE's current download), from LOOM-8 0.41 and from
  Terykons 0.73.
- From 0.74.0, the stock firmware, LOOM-8 and Terykons 0.73 installed again.
- After the stock firmware or LOOM-8, Terykons started with its settings, but its patterns were gone. The companion
  page's files brought them back byte for byte.

## Compatibility

- The sound is unchanged: eight demo patterns render the same as in 0.73 on all ten USB channels, byte for byte.
- Patterns, sounds and settings are unchanged from 0.73, and 0.73 reads everything 0.74 saves.
- The installer and the hubs show the new identity once 0.74 is on the FM-1. An FM-1 that still runs 0.73 or older
  answers with FM-1_73.
- Back up patterns and settings before installing.

## Performance

- The same as 0.73: SRAM 8,432 bytes free, including the 8,192-byte reserve. The image grows by 336 bytes.

[Web installer](https://gravkode.github.io/gravkode-fm1/install/) · [Manual](https://gravkode.github.io/gravkode-fm1/manual/)

Stable build **1555BDC0** passed 65 simulator scripts and 1,228 dual-core comparisons.
