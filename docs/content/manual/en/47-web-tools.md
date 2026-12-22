# The site: tools in your browser {#web-tools}

The FM-1 has a site beside it. Five things there do what cannot be done on the box itself: they install the firmware, keep backups, hand over a network, stand in for the FM-1 when it is not with you, and answer questions.

| Page | What for | Needs an FM-1 |
| --- | --- | --- |
| [Installer](#install) | Install or update the firmware, bring the factory one back | yes, by cable |
| [Emulator](#web-emu) | The same firmware in a browser window | no |
| [Companion](#storage-backup) | Backups; patterns and sounds as files | yes, or the emulator |
| [Wi-Fi](#link-router) | Give the FM-1 a network for Link | yes, by cable |
| Manual | What you are reading | no |

## What the computer needs {#web-needs}

The pages that talk to the FM-1 do it through Web MIDI. Chrome and Edge on a computer have it. Safari has not, nor have the browsers on an iPhone. There is nothing to install; the browser asks once whether the page may use MIDI.

The FM-1 has one port. If a DAW or another tab holds it, the page will not find the box. Close what you do not need and click again.

Files, patterns and the Wi-Fi password travel by cable between the browser and the FM-1. They reach no server.

## The installer {#web-install}

It puts the latest version on with one button, no modes and no paper clips. It is described step by step [at the start of the book](#install). Two of its skills get forgotten:

- **Bringing the factory firmware back.** At the bottom of the page is a section for M-VAVE's file, FM-1.fwsc. [Make a backup](#storage-backup) first.
- **Reading a crash report.** If the FM-1 froze or restarted by itself, do not switch it off: connect it and click the button that reads the report. It shows where the firmware tripped, and that helps to fix it.

The FM-1 will not start at all? Then the installer cannot see it and you need the other road, described in the same chapter, [if something goes wrong](#install-trouble).

## The emulator {#web-emu}

The browser window runs the same firmware as the box: the same engines, pages, locks and songs. You can try almost everything in this book there while your FM-1 is in the post.

::: steps First sounds
1. Open the page and click Switch on. Without that the browser gives no sound.
2. Turn the knobs with the mouse or its wheel, press the buttons.
3. Click the panel so that the computer's keyboard works.
:::

{{qr emu/ The emulator}}

| Computer key | On the FM-1 |
| --- | --- |
| Q W E R T Y U I | the first eight white keys |
| A S D F G H J K | the second eight white keys |
| 1–0 and minus | the eleven black keys |
| P, O | [[PLAY]], [[REC]] |
| Esc | [[HOME]] |
| Z, X | [[OCT-]], [[OCT+]] |
| Up and down arrows | [[SELECT]] |

Shift makes combinations easy: Shift-click [[HOME]] and it stays held until you click it again. The white keys then pick patterns, as on the real one.

Patterns, sounds and the song survive a reload of the page. They are kept in this browser on this computer. Factory reset wipes it all and starts with a clean FM-1.

The emulator takes a MIDI keyboard too: click MIDI ports in the bar under the instrument and choose the input. On a phone, turn the screen sideways.

::: limits What the emulator does not have
USB audio, Bluetooth, Wi-Fi and Link. The processor's load always reads 0 %, so [try heavy patterns on the hardware](#cpu-marks). The latency depends on the computer.
:::

## From the browser to the FM-1 {#web-move}

Companion sees the emulator as one more FM-1. So an idea from the train can be on the real box the same evening.

::: steps Moving a pattern
1. In the emulator: [[HOME]] to `PATTERN`, [[K1]] `SOUND` and [[K2]] `MIXER` to `OWN`. Now the pattern carries its sounds with it. [[SAVE]].
2. Leave the emulator open, open Companion in the next tab and click Connect.
3. In the Files list click Download beside your pattern.
4. At home connect the FM-1, stop it, open Companion and click Connect again. If the page asks which FM-1, pick the real one.
5. Beside an empty pattern click Replace and choose the file. The FM-1 says, for instance, `USB PATTERN 05`.
:::

Without `OWN` on those two knobs the steps and locks arrive, and the sounds now on the FM-1 play them. Sometimes that turns out better than the original.

## Screen reader {#web-reader}

The FM-1 can tell what is on its screen: the page's name, a knob's value, the state of a step. The emulator passes those words to the system's screen reader, so you can play without seeing the picture. The emulator's panel works entirely from the keyboard: Tab moves between knobs and buttons, the arrows turn, the space bar presses.
