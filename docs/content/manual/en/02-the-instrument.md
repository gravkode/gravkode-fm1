# Meet the M-VAVE FM-1 {#instrument}

The FM-1 is a small box that already has everything music needs: keys, a screen, knobs, a speaker, a battery. Terykons replaces its program and leaves the hardware as it is. This chapter says what that hardware is, and which versions of it you can count on.

![What is what on the panel](panel:parts)

## What your hands find {#instrument-panel}

- **27 keys**, from F3 to G5 in the middle octave. They sense how hard you strike. Once a key is down, they sense how hard you lean on it.
- **Four page knobs**, [[K1]]–[[K4]]. The screen names them. They turn without end and do not press.
- **[[SELECT]], [[PRESET]], [[ALGORITHM]]**: track, sound, engine. Endless too.
- **[[MASTER]]**: the volume of the speaker and the headphones. The only knob with a stop at each end.
- **Twelve buttons** to the right of the screen, and two more, [[OCT-]] and [[OCT+]], above the keys.
- **A screen** of 240 by 240 dots.

The panel itself prints `KNOB1`–`KNOB4` and `PRESETS`. The screen and this book use shorter names: [[K1]]–[[K4]] and [[PRESET]]. The word `ALGO` on the screen means the [[ALGORITHM]] knob.

## What you can connect {#instrument-ports}

| Socket or radio | What for |
| --- | --- |
| USB | Power, MIDI both ways, 10 channels of audio to the computer and 2 back, Ableton Link by cable, installing, backups. Terykons takes no USB keyboards: the FM-1 is itself a device for a computer |
| MIDI IN | A TRS jack. Notes, controllers, clock, start and stop from another instrument. It is an input only: notes leave over USB and Bluetooth |
| Headphones | The same sound as the speaker, at the level of [[MASTER]]. A plug in the jack mutes the speaker |
| Bluetooth | MIDI with a computer, phone or tablet, and sound to headphones or a speaker |
| Wi-Fi | For Ableton Link only, on 2.4 GHz networks. It carries no audio |

The FM-1 has no card slot and no microphone.

::: note About the sockets
This book does not say on which side of the case each socket is, nor which kind of TRS adapter MIDI IN wants. The project has not measured it, and a guess here does harm. Go by the marks on your FM-1 and M-VAVE's own paper manual.
:::

## Power {#instrument-power}

The icon at the top right shows the battery in three levels: green, yellow, red. With the FM-1 connected to a computer a lightning bolt stands there instead. Keep the FM-1 on its cable while you install firmware; it needs the cable for that anyway.

## Which FM-1s it fits {#instrument-revisions}

Terykons is made for the **M-VAVE FM-1**. It is not for M-VAVE's other instruments such as the SMK-37: the installer checks that it is talking to an FM-1 and writes nothing to anything else.

There are two batches of the FM-1. The print under the screen tells them apart.

| | The first FM-1s | Newer, since autumn 2026 |
| --- | --- | --- |
| Under the screen | nothing printed | the FM-1 / M-VAVE logo |
| Memory chip | Puya P25Q80 | UC25HQ80 |
| Version needed | any | 0.44.1 or later |
| Where Terykons was tried | on a real instrument | supported in the code, not tried on a real one |

Both chips hold 1 MB but call themselves by different names, and the newer FM-1's screen wants another setup. An old version of Terykons knows neither. On a newer FM-1 it behaves oddly: [[SAVE]] leaves nothing after switch-off, the screen is pale and without red, updates do not start.

::: warning If yours is a newer FM-1
Install the current version only. Make a backup on the Companion page before updating. If something is wrong, write to the address at the foot of the site: such reports are the most useful ones right now.
:::

## Two cores and one megabyte {#instrument-inside}

Inside is a processor with two cores, which share the voices and the effect between them. There is little memory for audio, so Terykons does not play samples: every sound is computed as you hear it. In return a pattern takes about six kilobytes, and the whole instrument with its song fits in one small archive.

Chapter 45 explains what this means for your music and where the limits are. The exact figures are in the [specifications](#specifications).
