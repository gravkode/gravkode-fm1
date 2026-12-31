# Presets {#presets}

The FM-1 comes with 195 sounds built in: 147 for synth tracks and 48 for drum tracks. They are named after towns and villages of the Donetsk region. `MAKIIVKA` is a lead, `TORETSK` sounds nothing like `AVDIIVKA`, and in a week you will know them like streets.

## Finding a sound {#presets-browse}

![S2 plays a bass: the list opens among the basses](screen:browser-engine "row")
![A drum track has kinds of its own](screen:browser-drum "row")

Turn [[PRESET]]. The list opens on the kind of the sound you have, and the sound changes at once: play it from the keys, or listen to it in the pattern that is running. [[PRESET]] goes round inside the kind, past its last sound to the first.

The words at the top are the kinds. Synth tracks have `BASS`, `LEAD`, `PAD`, `PLUCK`, `KEYS`, `SYNTH` and `FX`, drum tracks `KICK`, `SNARE`, `HAT` and `OPEN HAT`. The last one, `MINE`, holds the sounds you saved. [[OCT-]] and [[OCT+]] go from one kind to another.

To the right of the name are the engine and the bank: `CLUB`, `WARM` or `INDUSTRIAL`. When the list has closed, one letter is left of the bank: `MAIORSK` of `CLUB` is called `C MAIORSK`.

{{shortcuts presets}}

::: tip Listen in the mix
Start a pattern and go through a track's sounds with it running. A bass that impresses on its own often gets lost next to the kick, and a modest one falls into place. If you liked the first one better, [[HOME+SEQ]] brings back the sound you started from.
:::

Every engine has an `INIT`: a clean start, the engine without decoration. An asterisk by the name means you have changed something. When a sound has moved far from its preset it is called `CUSTOM`.

## Four banks {#presets-banks}

| Bank | How many | By ear |
| --- | --- | --- |
| Factory | 108 | The engines as they are: main knobs only, the other pages clean. Good to learn from |
| `Club`, names with `C` | 29 | `TUBE`, `LADDER`, short envelopes. Straight into the mix |
| `Warm`, names with `W` | 29 | `TAPE`, `DRIFT`, a soft top |
| `Industrial`, names with `I` | 29 | `DIRTY` in both the drive and the filter; `ACID` on `VA VCF` |

Many leads and synths of the last three banks have a `SUB` an octave down and `UNISON` 2. Give the track two voices on [[GLO]], and they will square their shoulders.

## All the sounds by category {#presets-library}

The colour is the bank, the small print the engine. To reach one: open the list with [[PRESET]], find the kind with [[OCT-]] or [[OCT+]], then turn [[PRESET]] to the name.

### BASS

{{presets BASS}}

### LEAD

{{presets LEAD}}

### SYNTH

{{presets SYNTH}}

### PLUCK

{{presets PLUCK}}

### KEYS

{{presets KEYS}}

### PAD

{{presets PAD}}

### FX

{{presets FX}}

### DRUM

For D1–D4. Kicks are under `KICK`, snares under `SNARE`, hats under `HAT` and, with a long tail, under `OPEN HAT`.

{{presets DRUM}}

## Saving your own {#presets-save}

![SAVE held: 16 slots a page, four pages](screen:save-slots)

There are 64 slots for your own sounds. Their names come off the map too: you choose one of 145, with no letters to type.

::: steps A sound into your own slot
1. Pick the track with the sound.
2. Hold [[SAVE]]. Don't let go: the grid of slots opens.
3. [[SELECT]] chooses the name. [[OCT-]] and [[OCT+]] turn the pages.
4. Press the white key of the slot you want. The screen says `PRESET SAVED`.
:::

![While the music plays, the sound waits its turn](screen:save-queued)

While something is playing, writing waits for silence: `PRESET QUEUED` means the sound is in the queue, and `PRESET SAVED` appears when you stop. The queue holds eight sounds. If you let go of [[SAVE]] with a name chosen but no slot, you will see `PRESET NOT SAVED`.

Saving into a used slot replaces it without asking. Your own sounds are in the list under `MINE`.

| A preset holds | A preset doesn't hold |
| --- | --- |
| The engine, all its knobs, the FM patch | `VOICES` |
| `OUTPUT`, the envelope, the LFO | The mixer, `PAN`, `WIDTH`, `SEND` |
| The filter, `CHARACTER`, `SUB`, `UNISON` | The effect and the master |
| The arpeggio | Notes, steps, tempo |

Synth-track sounds and drum-track sounds are two separate lists. A kick saved on D1 won't be found on S1.

## Taking them to a computer {#presets-export}

The site has a companion page. In Chrome or Edge it sees the FM-1 over USB, with no programs or drivers. With it you can:

- back up everything in one archive: 16 patterns, your 64 sounds, the song, the settings;
- download or replace a single sound, even one from somebody else's FM-1;
- put it all back.

It writes only while the music is stopped. The factory sounds can't be taken out: they are part of the firmware and the same for everyone. Sounds of other synthesizers, DX7 files among them, can't be loaded. How to make a copy and bring it back is in [chapter 46](#storage-backup).

{{qr companion/ The companion in a browser}}
