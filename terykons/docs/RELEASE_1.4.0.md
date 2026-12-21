# Terykons 1.4.0 — the whole mix, finished on the FM-1

Two new pages at the end of FX work on everything at once: a compressor and an equaliser. Until you turn them, everything sounds exactly as before.

## GLUE

Press FX until GLUE. The compressor holds the loud moments down, so drums, bass and synths sit together.

| Knob | | |
| --- | --- | --- |
| K1 | GLUE | how hard it holds, OFF to 100; the loudness stays about the same |
| K2 | ATTACK | 0.1 to 30 ms |
| K3 | RELEASE | 0.1 to 1.2 s, or AUTO, which follows the music |
| K4 | MIX | the held sound against the untouched one |

A pressure gauge shows how many decibels it takes off. The lowest bass counts for less, so a kick does not pull the whole mix down with it.

## EQ

FX once more. LOW (120 Hz), MID and HIGH (7 kHz) each go from -12 to +12 dB, and K4 sets where MID is, from 200 Hz to 5 kHz. The screen shows the curve.

Both belong to the song, as MASTER does, and SAVE keeps them. They are heard on the FM-1 and on USB 1–2; the tracks on USB 3–10 stay dry.

## Changed

- FX has six pages: HALL, TAPE, ECHO, MASTER, GLUE, EQ. FX held with SELECT jumps between them.

## Compatibility

Patterns, presets and settings from every earlier version load as before. Going back is safe: 1.1.1, 1.2.0 and 1.3.0 open settings saved by 1.4 whole, without GLUE and EQ. Save the settings there, and GLUE and EQ are back at rest in 1.4.

GLUE and EQ have no parameter locks, no MIDI CC and no place among LIVE's targets.

## Verification

Stable build **4FDE8E0A** passed the stack checks with 22,736 bytes of free SRAM including the 8,192-byte reserve. The simulator passed 78 scripts, again under the address and undefined-behaviour sanitizers, 1,228 single/dual-core comparisons, and settings saved by eleven older versions. With GLUE and EQ at rest all five demos sound bit for bit as in 1.3.0. EQ stays within 0.004 dB of the curve it shows. Over the five demos GLUE at its default times keeps the loudness within 1 dB.

On an FM-1 nine patterns played with GLUE and EQ on, with no gap in the sound; the two together take about 5 % of the time there is.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [Guide](https://gravkode.github.io/gravkode-fm1/manual/#glue-eq-fx) · [Посібник](https://gravkode.github.io/gravkode-fm1/manual/uk/#glue-eq-fx)
