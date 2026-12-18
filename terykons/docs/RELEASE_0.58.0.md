# Terykons 0.58.0 — the envelope whole

Package: `terykons-0.58.0.fwsc`, identity `FM-1_73005800`. After 0.57.0 (`c45a3e0`: demos).

For the player:

- **ENV again opens ENV 2**, as ARP opens ARP 2. ENV opens the one shown last. It holds the selected synth track's:

  | Knob | Parameter | Range |
  | --- | --- | --- |
  | K1 | SUSTAIN | 0 to 100 %: the level a held note stays at after DECAY. 70, as it was fixed before |
  | K2 | CURVE | LIN: DECAY and RELEASE fall in a straight line, as before. EXP: they fall by a factor, as a plucked string does, to -60 dB in their time |

- **A pluck:** ATTACK 0, a short DECAY, SUSTAIN 0, CURVE EXP. The note falls away while the key is still held. With
  FLT MOD's ENV AMT up, the filter closes with it: an acid line.
- **An organ:** SUSTAIN 100. A held note stays at its full level.
- **SUSTAIN turned while a note holds** moves its level there in about 10 ms, without a click.
- **Both are part of the track's sound.** They are kept in a user preset and in the settings. A factory preset brings
  70 and LIN. Both lock on a step in step mode, on ENV 2.
- **A drum track's LFO and ENV pages** now keep their line (THE LFO IS S1-S4'S, A DRUM ENVELOPES ITSELF) whole.
  Before, it was wiped as the knobs went over to a drum track. The first letter of THE LFO was also lost.

Compatibility:

- Sounds, settings and patterns saved before load with SUSTAIN 70 and LIN, and sound as they did. All six demos
  recorded sample for sample the same as on 0.57.0.
- SUSTAIN and CURVE are kept in bytes that were reserved and always 0:
  - in a sound, the two after its filter (`env_sus`: SUSTAIN + 1, and `env_curve`);
  - in the settings, `trk_sus` (was `trk_reserved`) and `trk_curve` (four of `mix_reserved`'s seven).

  A 0 there reads as before. The records keep their sizes.
- An older Terykons plays a sound or settings saved by 0.58 at SUSTAIN 70 and LIN.
- A pattern with a SUSTAIN or CURVE lock loses all its locks on an older Terykons, as a pattern with 0.53's locks did
  before 0.53. Patterns without them load as before.

Inside:

- `synth/envelope.c`: the sustain level comes from the knob. CURVE EXP's decay goes towards SUSTAIN, and its release
  towards 0, by a factor a sample (`envelope_curve`). The factors are worked out again only as the times change
  (`fm_expf`: the device has no libm).
  - SUSTAIN's level glides to a new value.
  - A level below a raised SUSTAIN glides up to it instead of jumping.
  - LIN at SUSTAIN 70 is the same arithmetic as before.
- `presets`: `PRESET_ENV_*` (`PRESET_ENV_N` five), `preset_env` and `preset_env_put`. `preset_match` compares SUSTAIN
  and CURVE too. `preset_valid` refuses SUSTAIN past 100 and CURVE past EXP.
- `seq`: `SEQ_LK_SUSTAIN` and `SEQ_LK_CURVE`, in the second bank after 0.53's.
- `app`: `PAGE_ENV_2` and `env_page`. A track's envelope is five values (`trk_env`, a step's sound, a kept sound). The
  simulator's `env3` and `env4` read SUSTAIN and CURVE.

Validation on 18 December 2026:

- All 38 simulator scenarios. The new one is `tests/env.txt`:
  - ENV 2 as a tab;
  - SUSTAIN 70 and LIN as they come;
  - heard through the track's peak: a held note at 70 %; SUSTAIN 0 LIN half down at half DECAY; EXP -30 dB there;
    SUSTAIN 40 held; the EXP release;
  - CURVE's ends, K3 none, ENV opening the page shown last;
  - each track its own, a drum track none;
  - a user preset bringing both back, a factory one 70 and LIN;
  - both locked on a step;
  - kept in the settings over a restart.
- The six demos recorded before and after: identical, sample for sample.
- The screenshot script: ENV with its two tabs, and ENV 2, new.
- The presets test:
  - a factory sound at 70 and LIN;
  - one saved before at 70 and LIN;
  - SUSTAIN 0 and EXP saved and read back;
  - a sound the same but for them another;
  - out of range refused.
- The dual-core test (1130 bit-exact comparisons), the sequencer and bank tests, `tests/companion_test.py`.

Not yet run on an FM-1.

Device build/compiler checks pass:

| Measure | 0.58.0 | 0.57.0 |
| --- | --- | --- |
| Image | **429724 B** | 427580 B |
| SRAM, as one budget | **445968 / 475136 B** | 445648 / 475136 B |
| RAM code | **4592 B** | 4592 B |
| `.data`+`.bss` | **107816 B** | 107496 B |
| Pool | **333560 B** | 333560 B |
| Free (8192 kept spare) | **29168 B** | 29488 B |
| Package | **616895 B** | 616895 B |

The browser emulator builds too (603143 B of WebAssembly, 0.57.0: 601209).

Package SHA-256: `e055c4b92eb4e307ea40c9e8c49ec8a75876abf2909a7855354825a55f668b33`.
