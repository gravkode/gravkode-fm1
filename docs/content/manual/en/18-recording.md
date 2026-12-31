# Recording live {#recording}

Steps are handy when you know what you want. When the tune sits in your fingers, playing it is faster. Terykons records in two ways: at leisure, step by step while everything stands still, and in time, while the pattern plays.

## Step by step {#recording-step}

![REC while stopped: waiting for the next step](screen:seq-rec-step)

This way asks for no sense of rhythm, only for the right notes in the right order.

::: steps A bass entered by ear
1. Stop the sequencer, pick [[S2]] and an octave.
2. [[REC]]. The screen goes to `HOME` and says `REC STEP 1`.
3. Play a note. It lands in the first step, and the screen waits for the second.
4. A rest? Turn [[SELECT]] right: one click skips one step.
5. Take a chord with all fingers together. It fills one step, if the track has the voices for it.
6. [[REC]] ends the recording: `REC OFF`.
:::

[[SELECT]] to the left goes back a step: play it again and the new note replaces the old. Recording starts from the page of steps you looked at last, so you can add a second bar without walking through the first.

Every note comes out one step long. Make the long ones later on the grid, with `DURATION`.

## In time {#recording-live}

![The count-in: a red IN 3 on HOME](screen:seq-rec-count)

[[PLAY]], then [[REC]]: the screen says `REC LIVE`, and whatever you play on the picked track turns into steps. It works from silence too: [[REC]], then [[PLAY]].

A note lands on **the nearest step** and lasts as long as you held the key. Hurried or lazy fingers are not kept; it all comes out straight. If you mean to keep them, [turn the grid off](#recording-quantize).

On a drum track pitch makes no difference: any key is a hit. Tap with two fingers and it comes out livelier than with one.

### On the grid or as played {#recording-quantize}

[[GLO]], [[K4]]: `QUANTIZE`.

- `ON`: a note stands exactly on its step. This is how the FM-1 comes.
- `OFF`: a note keeps the place where you played it. It is still written on the nearest step, and the distance becomes that step's [`MICRO`](#timing-micro), up to half a 1/16 early or late.

A chord takes the timing of its first note. On a track with `SPEED` 1/8 or slower the steps are longer than `MICRO` can reach, so a note from the middle between two steps is pulled closer to one of them.

Changed your mind about one step? Hold it, hold [[EDIT]] and turn [[K1]] to 0. Or set `QUANTIZE` back to `ON` and play that step again.

### Metronome and count-in {#recording-count}

The metronome lives in [[GLO]], on [[K3]]:

- `REC`: clicks only while recording. This is how the FM-1 comes.
- `COUNT`: clicks while recording and counts one bar before it. [[REC]], [[PLAY]], a red `IN 4`, `IN 3`, `IN 2`, `IN 1`, and then the first step.
- `OFF`: silent.

You want the count when you start on the first beat: without it the first note is nearly always late. The click is heard in the headphones and the speaker, and stays out of the USB recording.

::: example A two-bar tune
[[S4]], `LENGTH` 32, metronome on `COUNT`. [[REC]], [[PLAY]], four clicks, play. When the two bars are up, recording goes on: the track has started its loop again, and you can add what you missed. Press [[REC]] once more to listen without the risk of touching something.
:::

![What was played: two As and one note above](screen:seq-rec-notes)

## A second layer and an eraser {#recording-overdub}

Recording goes on top of what is there. A note on an empty step is added; on a busy one the first new note replaces the old. Notes taken almost together, within 60 ms, count as one chord.

![SEQ held while recording: the eraser on D3](screen:seq-erase)

To erase, hold [[SEQ]] while recording. For as long as you hold it the screen says `ERASE D3`, and the steps of the picked track vanish one by one as playback passes them. A short press does no harm and only reminds you: `HOLD SEQ TO ERASE`.

All of it wrong? [[HOME+SEQ]] undoes **the whole take**, from the first note to the last, in one go. So record boldly, ten tries in a row if you like.

## Knobs are recorded too {#recording-knobs}

![The cutoff lands as a lock on the step that is playing](screen:seq-rec-lock)

Start playback, then open a page whose knobs can be locked, `FILTER` for example. Press [[REC]]: this time the page stays where it is. Now hold [[REC]] and turn. Each move becomes a [lock](#locks) on the step that is playing, and the screen shows it: `LOCK CUTOFF 290`.

It helps to know how this is counted. On a step without a lock the knob starts from the track's own value, and the step before has no say. That makes a recorded move good for accents: a jerk on one step, let go, and that step alone flares up. A long even rise will not come out this way. For that, set two locks and join them with a [slide](#locks-slide).

## Where else notes come from {#recording-midi}

Notes from an outside keyboard are recorded just like those played on the FM-1. Which channel goes to which track is told in the chapter on [MIDI](#midi).

::: limits What recording does not do
- It does not keep your distance from the grid while `QUANTIZE` is `ON`. For that, [turn it `OFF`](#recording-quantize).
- It does not record the arpeggiator's notes, only the keys you held.
- It does not record changes of pattern. [Recording a song](#song-recording) does that.
:::

{{shortcuts recording}}
