# Ableton Link: one tempo {#link}

Think of two drummers who can hear each other. Nobody conducts, yet they play together. Ableton Link does this for machines: the FM-1, Ableton Live, apps on a phone, a second FM-1. Everyone on the same network with Link switched on has the same tempo, the same beat one and, if they want it, the same start and stop.

![Link's two controls: GLO opens the page, K1 switches it on](panel:link)

## Quick start with a computer {#link-quick}

::: steps Five steps over the cable
1. Connect the FM-1 to the computer with a data cable.
2. Tap [[GLO]] until `LINK` is lit.
3. [[K1]] right: `LINK ON`. Leave [[K2]] at `USB CABLE`.
4. Wait 10–20 seconds. `CONNECTING` turns into `ALONE`: the connection is there, but nobody else is yet.
5. Switch Link on in your program. The FM-1 says `LINK 1 PEER`.
:::

Now turn `TEMPO` on the FM-1 and watch it move in the program. The other ways to connect, without a computer or with a phone, are in [the next chapter](#link-connections).

## How Link differs from MIDI clock {#link-clock}

| | MIDI clock | Link |
| --- | --- | --- |
| Who leads | one leader, the rest listen | nobody, all are equal |
| Who changes the tempo | the leader only | anyone |
| What it knows | ticks, 24 a quarter note | the tempo, the beat and where the bar begins |
| Joining in the middle | wait for a Start | any time, straight onto the grid |
| How it travels | a MIDI cable, USB, Bluetooth | a network: the USB cable or Wi-Fi |

Link carries time and nothing else. No sound goes over it, no notes, no pattern numbers: each plays their own part through their own speakers. To record the FM-1 there is [USB audio](#usb-audio); to play it with notes there is [MIDI](#midi).

## The LINK page {#link-page}

![One neighbour, playing together](screen:link-playing)

[[K2]] picks the road. Your choice takes effect half a second after the knob stops, so you can turn past the ones you do not want.

A new FM-1 has Link off. After that it remembers your choice: it saves by itself when the sequencer has been still for a while, or at once with [[SAVE]].

{{params LINK}}

To the right of `ON` is the state:

| Words | Meaning |
| --- | --- |
| `CONNECTING` | No network yet |
| `ALONE` | The network is there, no neighbours |
| `1 PEER`, `2 PEERS` | How many others are in the session; it counts up to eight |
| `AT THE BAR` | [[PLAY]] is pressed, waiting for the bar to begin |
| `PLAYING` | Playing |

## Start and stop {#link-start}

![PLAY is pressed: the FM-1 waits for the bar](screen:link-armed)

Alone in the session, the FM-1 starts the moment you press [[PLAY]]. With neighbours it waits for the next bar so that everyone comes in together. The screen says `PLAY AT THE BAR`. Changed your mind? Press [[PLAY]] again: `PLAY CANCELLED`.

- **Somebody else presses start**: the FM-1 comes in on the same bar and says `PLAY LINK`.
- **You press stop**: everyone stops. Their stop stops the FM-1 too: `STOP LINK`.
- **You join while others play**: the FM-1 does not start by itself. Press [[PLAY]] and it comes in on beat one.
- **The FM-1 was playing when you switched Link on**: it plays on, eases onto the shared bar and starts nobody.

For a shared start the other program needs its own setting switched on. In Live it is called Start Stop Sync. Without it a program shares only the tempo and the beat, and everyone has their own buttons.

::: tip Counting in
With neighbours you need no metronome count: waiting for the bar does that job. Switch [[REC]] on, press [[PLAY]], and you have a second or two to get your hands in place.
:::

## The shared tempo {#link-tempo}

There is one tempo and anyone can turn it. Turn `TEMPO` on the FM-1 and everyone moves. Change it in Live and the FM-1 moves. Whoever arrives later takes the tempo of those already there.

The FM-1 shows and sets whole BPM, from 30 to 300. If the session is at 125.5, it plays at exactly 125.5 and the screen reads 126.

::: warning A pattern with its own tempo
A pattern can have a `TEMPO` of its own (the `PATTERN` page). Under Link it pulls the whole session along. Tried: a neighbour at 126, the FM-1 brought in a pattern at 140, and the neighbour went to 140 too. As an effect it is wonderful; in somebody else's set, warn them.
:::

The network disappears in mid-song? The FM-1 plays on at the same tempo and joins again when the network is back.

## Link and everything else {#link-with}

**USB audio.** The cable carries Link, ten channels of sound and MIDI at the same time. Switching Link on restarts USB for a second, so do it before you record.

**MIDI clock.** While Link leads, the FM-1 does not listen to a clock coming in. It goes on sending its own, in the session's time. That makes the FM-1 a bridge: a program or device that knows only MIDI clock follows Link through it. Set `CLOCK` to `OUT`.

**Swing, `SPEED` and pattern lengths** stay yours. Link keeps a bar of four quarter notes. A track of 12 steps will wander against the rest just as it did before.

**Effects.** `ECHO` counts its time from the shared tempo, so the repeats land on the beat even when somebody else is turning it.

## Questions people ask {#link-faq}

**Can I hear the FM-1 in Live over Link?** No. Link is time without sound. Live has a newer feature called Link Audio; the FM-1 takes no part in it.

**Do I need the Internet?** No. You need a shared network, and the FM-1 can [make one itself](#link-own).

**Cable and Wi-Fi at once?** Link takes one road, the one chosen with [[K2]]. Sound and MIDI over the cable work whichever you choose.

**How many people fit?** The FM-1 counts up to eight neighbours. Its own network has room for four devices.

::: note What has been tried
An FM-1 with a Mac over the cable: Ableton Live 11 and a test program that speaks Link. Tempo, start and stop went both ways, and through a minute of the busiest demo the clocks of Live and the FM-1 stayed within a fifth of a millisecond. Wi-Fi through a router, a phone on the FM-1's own network, Windows and Linux have not been tried by the project on real gear yet. In the simulator the router and the FM-1's own network work: tempo, start, stop, coming back after a break.
:::
