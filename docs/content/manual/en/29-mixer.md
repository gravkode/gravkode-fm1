# The mixer {#mixer}

The mixer is eight strips, one for each track, and one effect they all share. Here you decide what is louder, what sits to the left, what stands further back and what keeps quiet. The sound of each track arrives already made.

![The mixer while it plays: a live level beside each fader](screen:mix-balance)

Press [[SEL]] and `MIXER` opens. Press again for `PAN`, then `FILTER`, `SIDECHAIN` and `SC TIME`. The sixth press takes you back to the page you came from. [[SELECT]] picks the track, and the knobs always turn the picked one.

![The way through the mixer](diagram:11-mixer)

The order inside a strip is `VOL`, the mixer's filter, the sidechain, and only then the pan and the send to the effect. Three things follow, and they are worth remembering:

- `VOL` also changes what goes to the effect. Turn a track down and its echo goes down with it.
- The sidechain hears its source after the source's `VOL` and filter. Set the kick's `VOL` to 0 and it stops pumping the bass.
- The send goes to the effect in mono, before the pan. A track can sit on the left while its tail spreads to both sides.

One mixer usually serves every pattern. Set [[K2]] to `OWN` on the `PATTERN` page and this pattern gets its own `VOL`, `PAN`, `WIDTH`, `SEND` and filter ([how](#own-sounds)). Sidechain settings always belong to the pattern, and mutes are shared by all of them.

## The training loop {#training-loop}

To make the numbers in these chapters mean something, everything is shown on one loop. It takes five minutes to build. It lives in pattern 8 with its own sounds, mixer, effect and master, so the rest of your music stays as it was.

::: steps A loop on five tracks
1. Hold [[HOME]] and press white key 8. The screen says `PATTERN 8`.
2. Press [[HOME]] twice: the `PATTERN` page. Turn [[K1]], [[K2]] and [[K4]] one click right (`OWN`), [[K3]] two clicks (`+MASTER`). Press [[HOME]] twice more.
3. [[GLO]], [[K2]] one click left: `VELOCITY OFF`, every step equally strong. [[HOME]], and [[K1]] up to a tempo of 124.
4. Pick tracks with [[SELECT]] and sounds with [[PRESET]]: S2 `C MAIORSK`, S3 `MARINKA`, D1 `C HIRNYK`, D2 `C YALTA`, D3 `C SPIRNE`.
5. Go to S2. Press [[OCT-]] twice, play white key 5 (that is C2), switch on [[SEQ]] and press all sixteen white keys.
6. Black key 3 picks S3. Press white 1, then hold it and turn [[K1]] to `NOTE C3` and [[K3]] to `DURATION 16`.
7. Black key 5 (D1): steps 1, 5, 9, 13. Black key 6 (D2): 5 and 13. Black key 7 (D3): 3, 7, 11, 15. Then [[HOME]], and [[OCT+]] twice.
:::

![The finished loop](screen:mix-grid "row")
![Pattern 8 keeps everything its own](screen:mix-own "row")

```grid
D1 X...X...X...X...
D2 ....X.......X...
D3 ..X...X...X...X.
S2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2
S3 C3 - - - - - - - - - - - - - - -
# The training loop: 124 BPM, one bar
```

The levels in the text were measured on a recording from USB 1–2, which the volume knob does not touch. Loudness is given in LUFS, a measure close to how loud a thing seems to the ear: the nearer to zero, the louder. Beside it stand the peak and the crest factor, which is how many decibels the peaks rise over the average. With every `VOL` at 100 the loop gives −23.2 LUFS, a peak of −8.1 dB and a crest factor of 15.8 dB.

## Levels on the screen {#meters}

The column beside a fader shows the track's peak after `VOL` and the filter. It jumps up at once and slides down over a little more than half a second, and the thin line on top remembers the highest point for a moment. The sidechain and the pan come later, so the column does not show them.

| Height of the column | The track's peak | What it means |
| --- | --- | --- |
| A quarter | −26 dB | A quiet layer, a tail, a background |
| Half, the colour changes | −16.5 dB | An ordinary working track |
| Three quarters | −7 dB | Very loud: a kick with plenty of `DRIVE` |
| The top eighth, white | about 0 dB | The track is up against the limit |

The scale is squeezed at the top, so "a little more" in the upper half is already many decibels. A rule of thumb: synths live below the middle, the kick reaches the middle or slightly over it. If everything stands at three quarters, turn it all down.

## VOL {#vol}

{{params MIXER}}

The fader follows a square: 50 is a quarter of the level, not a half. That makes it comfortable at the bottom of its travel, but the first clicks down are hard to hear.

| `VOL` | 100 | 90 | 80 | 70 | 60 | 50 | 40 | 30 | 20 | 10 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| dB | 0 | −1.8 | −3.9 | −6.2 | −8.9 | −12 | −15.9 | −20.9 | −28 | −40 |

There is nothing above 100. So a balance is made from the top down: turn down what is loud, leave what is quiet. A preset never touches `VOL`, so you can change sounds without losing the balance. `VOL` can be locked on a step, and so can `SEND`, `PAN` and both knobs of the mixer's filter ([locks](#locks)).

## PAN and WIDTH {#pan}

{{params PAN}}

![The hi-hat at L15, the pad spread by 60 %](screen:mix-pan)

`PAN` moves a track between the sides and keeps its overall loudness steady. At R25 the left channel is already 5.3 dB under the centre and the right one 2.3 dB over it. At R50 the left is silent. For hi-hats and percussion 10 to 20 is enough: the ear notices the place, and nothing is lost in mono.

`WIDTH` is there on S1–S4 only. It adds a copy of the sound, 4.5 to 9.5 ms late, with a plus on one side and a minus on the other. The sound spreads out, and in mono the copies cancel and leave what was there before. We checked it: the mono sum at `WIDTH` 100 matches the original to the last bit.

| `WIDTH` | 20 % | 40 % | 60 % | 80 % | 100 % |
| --- | --- | --- | --- | --- | --- |
| Sides against the middle | −17 dB | −11 dB | −7.6 dB | −5.1 dB | −3.1 dB |
| Correlation of the sides | 0.96 | 0.86 | 0.70 | 0.53 | 0.35 |

::: tip What goes where
Kick, bass and snare stay in the centre with `WIDTH OFF`. Give a pad 40–70 %, a lead 20–40 %. Place the hi-hat with the pan: drums have no `WIDTH`.
:::

## SEND and RETURN {#send}

![Send and return: the dry sound stays whole](diagram:12-send-return)

`SEND` says how much of the track goes to the effect. The dry sound loses nothing by it: this is adding, and never a fade from dry to wet. `SEND` 0 gives the track with no effect at all, and 50 against 100 makes its echo half the level (−6 dB).

`RETURN` on [[K3]] is the same knob as `AMOUNT` on the `HALL` page: how much reverb comes back into the mix, for all the tracks at once. The echo has its own amount on the `ECHO` page, so `RETURN` 0 takes the hall away and leaves the echo.

A new FM-1 has `SEND` at 100 on every track and the effects off. Before you open the hall, do one thing first: set the `SEND` of the kick and the bass to 0.

## MUTE and SOLO {#mute-solo}

![S3 and D3 are off: a red letter M](screen:mix-mute)

On any page of the mixer white keys 1–8 switch tracks S1–D4 off and on again. Black keys 1–8 solo them, several at once if you like. Mutes are saved, solos are not.

A mute stops the notes of the sequencer and the arpeggiator. A note that is already sounding dies away with its envelope, with no cut. The keys and MIDI still play a muted track, so you can solo on it by hand over the loop.

::: warning A muted kick does not pump
A muted track gives the sidechain nothing: the bass comes up to its full level. If you want the movement without the kick, build a [ghost trigger](#ghost).
:::

## The mixer's filter {#mixer-filter}

{{params MIXER FILTER}}

![The hi-hat through a high-pass at 120 Hz](screen:mix-filter)

The third page is a filter on one knob, as on a DJ's mixer. Left of the centre it cuts the top, right of it the bottom, 12 dB an octave. The middle is `OFF`, and the knob rests there for a moment so that you do not run past it. It has nothing to do with the sound's own filter and comes after it.

| Clicks from the centre | 5 | 10 | 15 | 20 | 25 | 30 | 35 | 40 | 50 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Left, `LP` |  | 5.9K |  | 1.8K | 960 | 591 |  |  | 46 |
| Right, `HP` | 36 | 65 | 120 | 220 | 403 | 740 | 1.4K | 2.5K | 8.4K |

- **Room for the bass.** Give pads and leads `HP` 120–220: there is nothing useful in them below that.
- **Depth.** A hi-hat with `LP` 9.6K steps back without getting quieter.
- **Movement.** `FILTER` can be locked. Sixteen locks on sixteen steps make a sweep the sound itself does not have.
- **A transition.** Close the filter on the synths only and leave the kick: see [performing](#performing).
