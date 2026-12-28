# Licences and thanks {#licences}

Terykons was written by one author, GRAVCODE. It sounds and starts thanks to many people who opened their code. This chapter is about them, and about what you are allowed to do.

![The Terykons splash](screen:logo)

## What you may do {#lic-you}

The firmware is free. Play it, record it, perform with it, sell your music: the licence does not reach your recordings, they are yours.

You may also copy the firmware, change it and pass it on. There is one condition: pass on its source code too, under the same licence. The code is on GitHub, and the site's front page links to it.

There is no warranty. You install the firmware at your own risk.

## The licence {#lic-firmware}

The firmware as a whole is under the **GNU General Public License, version 3 (GPL-3.0-only)**. Its implementation of Ableton Link requires that. Terykons' own files are under MPL-2.0, as the first line of each one says.

| Part | Authors | Licence |
| --- | --- | --- |
| Terykons: tracks, sequencer, mixer, effects, screens, site | GRAVCODE | MPL-2.0 |
| fm1-base, the ground for FM-1 firmwares | Charles Vestal | MPL-2.0 |
| Felucca and felucca-bsp, the work with the FM-1's hardware | Leo Kuroshita, Hügelton Instruments | MPL-2.0 |
| The Plaits engines, Beads' reverb and tape, the stmlib library | Émilie Gillet, Mutable Instruments | MIT |
| Bluetooth and Wi-Fi | Henri David, from the Optimist project | MPL-2.0 |
| Ableton Link in C | Henri David, after Ableton's source | GPL-3.0-only |
| Ableton Link's protocol and rules | © 2016 Ableton AG | GPL-2.0-or-later |
| MIDI sync, the compressed start | keremimo (Kerem Kilic, Ellic Studio) | MPL-2.0 |
| UPKR, unpacking | Dennis Ranke | public domain |
| The SBC encoder of Bluetooth sound | the Android Open Source Project, Broadcom | Apache-2.0 |
| micro-ecc, Bluetooth keys | Kenneth MacKay | BSD-2-Clause |
| Parts of the AC79 SDK, radio data | Zhuhai Jieli Technology | Apache-2.0 |
| libc++ headers | the LLVM project | Apache-2.0 with the LLVM exception |
| newlib headers | newlib's authors | BSD-style |
| Finding the FM-1 in the installer | Chris Farrell, fm-static | MPL-2.0 |
| m-bootloader, optional | Julius Vitkauskas | MIT |
| The fonts Barlow, Fira Sans, Terminus | The Barlow Project Authors; The Mozilla Foundation and Telefonica S.A.; Dimitar Toshkov Zhekov | SIL OFL 1.1 |

The idea of running FM-1 firmware in a browser came from Groove OS by Peter Gombos.

## Mutable Instruments {#lic-mutable}

The voice of Terykons is Plaits, a Mutable Instruments module whose code is open to everyone. The space and the tape colours grew out of Beads, another of its modules. Émilie Gillet is the author of both. Terykons adds separate knobs, a filter, envelopes, a mixer and all that surrounds them; the mathematics of the timbres is Plaits'.

*Plaits: Copyright 2016–2021 Emilie Gillet. Beads: Copyright 2014–2021 Emilie Gillet. stmlib: Copyright 2012 Emilie Gillet. MIT License.*

Mutable Instruments takes no part in Terykons and does not answer for it.

## Trademarks {#lic-marks}

M-VAVE and FM-1 belong to their owners. Ableton, Live and Link belong to Ableton AG. Mutable Instruments, Plaits and Beads are named here to say where the code comes from. Terykons is not connected with any of these companies, and they have neither checked nor approved it.

## Where the full texts are {#lic-texts}

All the licences are in the repository with the code: `LICENSES`, `base/LICENSES`, `terykons/vendor`. The Mutable Instruments notices are on the site's front page as well. The platform's credits are in `base/CREDITS.md`.

{{qr https://github.com/gravkode/gravkode-fm1 The source code of Terykons}}
