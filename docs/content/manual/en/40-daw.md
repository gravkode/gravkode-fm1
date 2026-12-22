# Recording into a DAW {#daw}

The aim is simple: press record and end up with ten channels, named and in time. Setting up takes a few minutes, and then you can keep the project as a template. First what is common to all, then five programs one by one.

![One cable: sound, notes and tempo between the FM-1 and a DAW](diagram:43-daw)

## The same for everyone {#daw-common}

::: steps Before the first recording
1. Plug the FM-1 in with a data cable. If you will use Link, switch it on now: USB restarts for a second.
2. Start the DAW and choose Terykons FM-1 as the input device.
3. Set the project's sample rate to 44100.
4. Enable the inputs: 1–2 as a stereo pair, 3–10 as mono.
5. Make nine audio tracks and give them inputs from the table.
6. Turn monitoring off. You hear the FM-1 directly, without the DAW's delay.
:::

| Track in the DAW | Input | Track in the DAW | Input |
| --- | --- | --- | --- |
| MIX | 1–2 | D1 kick | 7 |
| S1 | 3 | D2 snare | 8 |
| S2 | 4 | D3 hi-hat | 9 |
| S3 | 5 | D4 hi-hat | 10 |
| S4 | 6 | | |

The drums are named after the engines of a new FM-1. If you have something else on [[D4]], call it that.

::: tip A ten-second check
Arm every track, start a pattern and mute the FM-1's tracks one after another ([[SEL]], white keys 1–8). In the DAW the meters should drop in the same order.
:::

## Ableton Live {#daw-live}

1. Open Settings (the Live menu on a Mac, Options on Windows), the Audio tab.
2. Input Device: Terykons FM-1. Output Device: the FM-1 or your speakers. Sample Rate: 44100.
3. Click Input Config. Enable the stereo pair 1/2 and the mono inputs 3–10.
4. Turn on View, Mixer Controls, In/Out. On each audio track set Audio From to Ext. In and pick its input below.
5. Set Monitor to Off. Click the Arm buttons with Cmd held (Ctrl on Windows) to arm several tracks.
6. Press Arrangement Record and start the FM-1.

Want it the other way round, with Live playing the FM-1? Add an External Instrument device: it sends MIDI to the Terykons FM-1 port and takes the sound back from the input you choose. On the FM-1 set `IN` to `CHANNELS`; then channel 3 and input 5 are [[S3]].

## Logic Pro {#daw-logic}

1. Logic Pro, Settings, Audio, Devices. Input Device: Terykons FM-1.
2. File, Project Settings, Audio: Sample Rate 44.1 kHz.
3. Make the tracks: in the New Tracks window choose Audio, 8 tracks, Audio Input 3, and tick Ascending. Logic hands out inputs 3 to 10 by itself.
4. Tick Record Enable there too and click Create.
5. Make the ninth track separately: stereo, input 1–2.
6. Press Record in the control bar.

## Bitwig Studio {#daw-bitwig}

1. Click the Bitwig logo at the top: the Dashboard. Settings, Audio.
2. Choose a Driver model, and Terykons FM-1 under Selected Device(s). Sample rate: 44100.
3. The device's inputs are shown as mono paths or stereo pairs. Make one pair of 1–2 and eight mono.
4. On each audio track pick its input from the input chooser: hardware inputs are at the top.
5. Monitoring off, record arm on for all nine, then Global Record and the transport.

## FL Studio {#daw-fl}

Audio recording comes with the Producer Edition and up.

1. Options, Audio settings (F10). On a Mac choose Terykons FM-1 as the input. Windows needs an ASIO driver; for devices without their own, the maker offers FL Studio ASIO.
2. Sample rate: 44100.
3. In the mixer pick a track and set its input menu to the FM-1's channel. For channels 3–10 use the lower list, Mono, or the sound will sit on one side.
4. Repeat for the others: one mixer track, one input. The input menu also has Auto-map, which hands out inputs in a row.
5. Right-click Record and check that Audio is ticked.
6. Switch on the disk recording icon on each track, press Record, then Play.

## REAPER {#daw-reaper}

1. Preferences, Audio, Device. Choose Terykons FM-1, tick Enable inputs, input range 1 to 10.
2. Request sample rate: 44100.
3. Make nine tracks. Press Record Arm on each.
4. Click the input field: Input: Stereo with 1/2 for the mix, Input: Mono with 3 to 10 for the rest.
5. Turn Record Monitoring off so that you do not hear the FM-1 twice.
6. Press Record on the transport bar.

## Keeping the FM-1 and the DAW together {#daw-sync}

A recorded pattern is easy to cut when it sits on the grid. Choose one way.

| Program | Link | MIDI clock to the FM-1 |
| --- | --- | --- |
| Ableton Live | yes: Settings, Link | Settings, MIDI: Sync for the Terykons FM-1 port |
| Logic Pro | yes: Control-click the Sync button, Ableton Link | Project Settings, Synchronization, MIDI: the port and its Clock tick |
| Bitwig Studio | yes: Settings, Synchronization | The same page, MIDI Sync: clock and Start/Stop for the port |
| FL Studio | not found in its manual | MIDI settings: Send master sync, and Enable MIDI master sync in the Options menu |
| REAPER | not found in its manual | Preferences, MIDI Devices, the output: Send clock to this device |

Link is easier to live with: nobody leads, and the tempo can be turned at either end. It has [the next part](#link) to itself. For MIDI clock the FM-1's `CLOCK` must be at `IN` or `IN+OUT`: press Play in the DAW and the FM-1 starts with it.

The recording lands a little behind the grid: about 10 ms on the way plus the program's buffer. Shift all nine tracks by the same amount and they stay in time with each other.

## Arranging from the DAW {#daw-arrange}

A DAW can do more than record: it can lead, starting the FM-1 and changing its patterns. The song is then built on the DAW's timeline and played by the FM-1.

::: example Four bars of verse, four of chorus
1. FM-1: the verse in pattern 1, the chorus in pattern 2, `CLOCK` at `IN+OUT`.
2. DAW: send clock to the FM-1 and make a MIDI track with Terykons FM-1 as its output.
3. In the verse's last bar, on beat four, put a program change with the number of pattern 2.
4. Press Play in the DAW. The FM-1 starts by itself, says `NEXT PATTERN 2` on beat four and plays the chorus from beat one.
5. Bring pattern 1 back the same way. When it all fits, record the ten channels.
:::

Put the program change a little before the place you want, because the FM-1 changes patterns when the current one has finished. Right on beat one, it comes in a whole round later.

::: note What has really been tried
Recording ten channels has been tested with Ableton Live 11 on a Mac. The steps for the other programs follow their makers' manuals; the project has not tried those programs with an FM-1.
:::
