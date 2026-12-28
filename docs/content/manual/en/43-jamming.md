# Playing together {#jamming}

Link gives you a shared clock. The music is up to the people, and a few agreements help. Here are four setups, the easiest first, and one rule that saves them all.

![The FM-1 in the middle: a keyboard, a phone, a second FM-1, a computer recording](diagram:44-live-performer)

## Before the first note {#jam-before}

Agree on three things. It takes a minute:

- **Who holds the low end.** One kick and one bass for everybody. Two kicks in one room argue even when they are perfectly in time.
- **The key.** Name a note and a scale, A minor for instance. The FM-1 will not tell anyone for you. Set it as `ROOT` and `SCALE` on [the `KEYS` page](#arp-keys), and your white keys will not leave it.
- **The tempo.** Whoever began brought it. After that anyone can turn it, so let one person do it.

## The rule: leave with a mute {#jam-mute}

![The drums are out, the bar goes on](screen:jam-mutes)

In a Link session [[PLAY]] stops everyone. If you want to be silent for eight bars, leave [[PLAY]] alone. Open the mixer with [[SEL]] and mute your tracks with white keys 1–8. The pattern runs on in silence, and when you lift the mute you are exactly in the bar.

If your neighbour's program does not share start and stop, their stop will not touch you. Find that out before the set, not during it.

## With Live, one cable {#jam-live}

The FM-1 plays rhythm and bass; Live holds the pads, the voice and the samples, and records everything at the same time.

::: steps Putting it together
1. FM-1 on the cable, [[GLO]], `LINK`: `ON`, `USB CABLE`. In Live click Link and switch Start Stop Sync on.
2. In Live make the tracks for the FM-1 as in the [recording chapter](#daw). Monitoring off.
3. Choose Terykons FM-1 as Live's output, so that both sound in the same headphones. Take Live's output down by 3–6 dB.
4. Arm the tracks and press record. The FM-1 comes in with it on the bar.
:::

After the session Live has the mix, eight dry tracks and your pads. A failed bar of kick can be replaced and nothing else suffers.

## Two FM-1s, no computer {#jam-two}

![The rhythm for instrument A: kick, snare, hi-hat between the beats](screen:jam-steps)

Call them A and B. A makes the network, B joins it. Give A's network to B once through the [Wi-Fi page](#link-router); after that they find each other.

::: example House for two, 124 BPM
1. A: `LINK` `ON`, `OWN WI-FI`. `TEMPO` 124. B: `LINK` `ON`, `WI-FI`. Both say `1 PEER`.
2. A takes the rhythm and the bass. B takes chords and a lead and leaves its own [[D1]]–[[D4]] empty.
3. Either of you presses [[PLAY]]. Both say `PLAY AT THE BAR` and come in together.
4. After 16 bars A mutes the kick and the bass. B is left with the chords and brings `HALL` up.
5. After 8 bars A lifts the mutes on beat one.
:::

```grid
D1 X...X...X...X...
D2 ....X.......X...
D3 ..x...x...x...x.
# Instrument A. The kick on every quarter, the snare on two and four, the hi-hat in between
```

Each takes the sound from their own output, because Link does not carry it. Bring the two headphone outputs together on a small mixer.

## The FM-1 and a phone {#jam-phone}

There is no router in the park, hence `OWN WI-FI`. The phone joins the FM-1's network, an app with Link plays its loops, the FM-1 plays its own. Put the phone close by: the signal is stronger and you can both see the screen.

There is a second way, for when you want notes: [Bluetooth MIDI](#bluetooth) turns the phone into a keyboard for the selected track. The tempo can go that way too, but over Link it is steadier.

## The FM-1 in the middle of a set {#jam-center}

| What is connected | Where | What for |
| --- | --- | --- |
| A keyboard | the MIDI IN socket | Playing the selected track on full-size keys |
| A phone or a second FM-1 | `OWN WI-FI` | The shared tempo |
| A computer | USB | Recording ten channels |
| The venue's mixer | the headphone output | What the audience hears |

The computer only records here. If it hangs, the room will not notice: the FM-1 plays by itself. And if it does not, you have the whole set split into tracks.

Set `IN` to `SELECTED`: the keyboard follows [[SELECT]], and one instrument under your hands turns into eight.

## A bridge for an old drum machine {#jam-bridge}

You have a box that understands only MIDI clock, and the session lives in Link. The FM-1 can translate: while Link leads, it sends clock in the session's time. Set `CLOCK` to `OUT` and route the Terykons FM-1 port to your box in the computer. Start and stop travel along with the tempo.

## What can go wrong {#jam-trouble}

- **The other one is audibly late.** Link lines up the bar; it knows nothing of somebody's speakers and buffers. In Live, make up for the delay in its settings; the FM-1 already allows for its own.
- **The tempo jumped by itself.** Somebody has a pattern with its own `TEMPO`. On the `PATTERN` page turn [[K4]] back to `SONG`.
- **Someone dropped off the network.** Let them play on: they still have the same tempo. When the network returns, they land on the grid without your help.
