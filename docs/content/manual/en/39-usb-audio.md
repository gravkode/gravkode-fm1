# Sound over USB {#usb-audio}

The FM-1 is a sound card as well. Plug in the cable and the computer finds a device called Terykons FM-1: ten channels to record, two to play back. There is no driver to install. You play once, and the DAW holds the finished mix and every track by itself, so the snare can be fixed tomorrow.

![Ten channels to the computer, two back](diagram:19-usb-audio)

## Which channel is what {#usb-channels}

| Channel | What is in it | In the DAW |
| --- | --- | --- |
| 1–2 | The finished mix: with the effect, `MASTER`, `GLUE`, `EQ` and the effects and the filter of `LIVE` | stereo |
| 3, 4, 5, 6 | [[S1]], [[S2]], [[S3]], [[S4]] | mono |
| 7, 8, 9, 10 | [[D1]], [[D2]], [[D3]], [[D4]] | mono |

![A reminder within reach: GLO, the USB page](screen:usb)

The `USB` page in [[GLO]] shows the same list. It has no knobs: there are always ten channels and nothing to switch. Older texts mention STEREO and MULTI modes; this firmware no longer has them.

## A track by itself: what is in it and what is not {#usb-dry}

Channels 3–10 take the track after its voices, `VOL`, the mixer's filter and `SIDECHAIN`. So the level, a filter closed in the mixer and the breathing from the kick are all recorded.

Pan, width, `HALL`, `ECHO` and the whole master are not. A track arrives dry, mono, in the middle. Give it space and a place in the DAW; for the FM-1's own effect, take the mix on 1–2.

::: tip Two safety nets in one take
Record all ten channels at once. The mix on 1–2 is a finished result with the right mood. The tracks beside it save you when the bass turns out too loud.
:::

## Levels {#usb-levels}

The [[MASTER]] knob does not touch the recording. Listen quietly at night, turn it all the way down, and the DAW gets the same thing. Tried: [[S1]] with a kick peaked at −15.3 dB on channels 1–2 with the knob in the middle and with the knob at zero.

Everything comes 6 dB lower than the output at full [[MASTER]]. That is headroom, room for a loud hit before it meets the ceiling. Each channel also has a soft limiter of its own for when the headroom runs out. Too quiet in the DAW? Turn it up there.

## The computer's sound through the FM-1 {#usb-playback}

Choose Terykons FM-1 as the sound output and the computer plays through the FM-1's speaker and headphones. [[MASTER]] sets the volume. That sound does not go back into the recording, and neither does the FM-1's metronome, so there is no loop.

::: warning Two loud sources
The computer's sound is added after the FM-1's limiter. If both are at the limit, the output overloads. Take the DAW's output down by 3–6 dB and it stays clean.
:::

## Format, clocks, latency {#usb-format}

- **44.1 kHz, 16-bit.** The FM-1 has no other rate. Set the project to 44100, or the DAW will refuse or start converting.
- **Two devices at once.** You can record from the FM-1 and listen through the laptop's speakers. The FM-1 follows the computer's clock, so recordings do not drift or click.
- **Latency.** Sound takes about 10 ms to reach the computer, plus the DAW's buffer. Back from the computer to the FM-1, about 23 ms.

## Mac: permission and Mic Mode {#usb-mac}

To macOS every input is a microphone. The first start asks for permission. If you missed it, switch it on in System Settings, Privacy & Security, Microphone.

The second trap is sneakier. macOS has microphone modes (Mic Modes), and `Voice Isolation` cleans a voice of noise, which to it is what a synth is. Channels 1–2 go almost silent or crackle, while 3–10 are fine. While the DAW is recording, open the microphone menu at the top of the screen and choose Standard.

Checked on a Mac: all ten channels, Ableton Live 11, iZotope RX. The project has not tested Windows or Linux yet.

## When something is off {#usb-trouble}

| What you hear | Why | What to do |
| --- | --- | --- |
| Everything doubled, hollow | You hear the FM-1 and the DAW's monitoring of it | Turn the track's monitoring off, or [[MASTER]] down |
| 1–2 silent, 3–10 record | Voice Isolation | Mic Mode: Standard |
| Every channel empty | No microphone permission | Privacy & Security, Microphone |
| The DAW will not start its audio | Devices at different rates | 44100 everywhere; on a Mac, look in Audio MIDI Setup |
| A second missing in the recording | [[GLO]], `LINK` was switched on over the cable and USB restarted | Switch Link on before you record |
| The port has an old name | macOS remembers the firmware before | Unplug, delete the grey device in Audio MIDI Setup, plug in again |
