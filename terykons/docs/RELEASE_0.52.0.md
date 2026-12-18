# Terykons 0.52.0 — filters

Package: `terykons-0.52.0.fwsc`, identity `FM-1_73005200`. After 0.51.0 (`4ae70fb`: a step's own sound).

![CHORDS' FILTER page: CUTOFF 880 Hz, RESONANCE 60, TYPE LP; its tabs MIX, FILTER, FLT MOD, OUTPUT in a window, 5/7](img/screen-filter.png)

For the player:

- **A filter on each synth track.** S1 to S4 each have a filter of their own, after the engine and before the
  envelope, each voice through it: a state-variable filter, 12 dB an octave, as in Mutable Instruments' modules. EDIT
  reaches its two pages after the engine's own and before OUTPUT:
  - **FILTER:** CUTOFF (20 Hz to 19.9 kHz, shown in Hz), RESONANCE (0 to a near ring), TYPE (LP, BP, HP);
  - **FLT MOD:** ENV AMT (-50 to +50: the track's envelope opens the filter as a note begins, or closes it, up to
    eight octaves) and KEY TRACK (0 to 100 %: the cutoff following the note).
- **The LFO on the filter:** MOD's LFO DEST has a fourth destination, CUTOFF (four octaves either way at full depth).
- **CUTOFF locked on a step** (LOCK mode, the FILTER page): LOCK CUTOFF 1.2K, each step its own cutoff.
- **Part of the sound:** a user preset keeps the filter, a factory preset brings it open, and a step's own sound (0.51)
  plays with its own.
- **Open, it is not there:** as it comes (LP, CUTOFF at the top, nothing moving it) the filter is not run, and the
  sound is as in 0.51, sample for sample.

![The mixer's FILTER playing: S1 at LP 667 Hz with RESONANCE 70, D1 HP 280, D3 LP 3.6K, D4 LP 9.6K, the others OFF; each strip its dial, its cutoff, its curve lit as it sounds](img/screen-mix-filter.png)

- **A filter on every track of the mixer.** SEL a third time (MIXER, PAN, FILTER, back) opens FILTER: one knob a
  track, as on a DJ mixer: up in the centre OFF, turned left a low-pass whose cutoff goes down (17.6 kHz to 46 Hz),
  right a high-pass going up (22 Hz to 8.4 kHz); K2 its RESONANCE (30 as it comes). Each strip shows its dial, its
  cutoff and its curve (lit as the track sounds), and M and S: the keys mute and solo as on the mixer. It is the
  drums' filter, and the synths' second.
- It sits as on a channel of a mixing desk: after the track's envelope and fader, before its PAN and its send to the
  effect. Turned from LP to HP or back, it rests at OFF for a moment. OFF, it is not run. Saved with the settings; not
  locked on a step. USB audio's track inputs have it.
- SEL now takes one press more to leave the mixer (MIXER, PAN, FILTER, back).
- **Older and newer:** sounds and settings saved before 0.52 load with every filter open and off. **A Terykons
  before 0.52** does not read a sound saved by 0.52 (its slot looks empty), nor settings with LFO DEST at CUTOFF (it
  starts as it comes), and a pattern with a CUTOFF lock loads without any of its locks.

![FLT MOD: ENV AMT +30, KEY TRACK 50](img/screen-flt-mod.png)

Inside:

- `dsp/grav_engine.c`, `dsp/grav_engine.h`: `svf_run`, a TPT (zero-delay) state-variable filter, its coefficient
  stepping from block to block in steps of 8 samples, each step's exact (stable however fast the cutoff moves),
  denormals flushed. `grav_sound_t` has `flt`, `cutoff`, `flt_env`, `flt_key`, `damp` (a synth track's: run in
  `render_chunk` after the engine, the cutoff from the envelope's level and the note each chunk) and `mix_flt`,
  `mix_cut`, `mix_damp` (any track's, run on the voice's row after its envelope and fader: the filter linear, the
  same as on the track's bus); each voice its own state (`flt_state`, `mix_state`), touched only by the core that
  renders it; both reset when off or when a sleeping voice wakes. Off, neither runs.
- `presets/`: a sound is 200 bytes (`flt_set`, `flt[5]`: CUTOFF, RESONANCE, TYPE, ENV AMT, KEY TRACK;
  `PRESET_SIZE_051` the 192-byte one, read as before with the filter open: `preset_filter`); `preset_valid`,
  `preset_match` with it; LFO DEST 101 (CUTOFF) valid. `store.c` and `files.c` take the three sizes.
- `seq/seq.h`: `SEQ_LK_CUTOFF`, the sixteenth lock, the last a lock's 4-bit parameter has room for.
- `app.c`: `trk_flt` (each synth track's), `PAGE_FILTER` and `PAGE_FLT_MOD` among the sound pages (`sound_page_kind`,
  `sound_page_fit`: the same kind of page again after ALGO), `render_span` the cutoff from the knob, its lock and the
  LFO; `LFO_DEST_CUTOFF` stored as 101; `hz_text`. The mixer's: `set.mix_flt`, `set.mix_res`, `PAGE_MIX_FLT`,
  `mix_flt_turn` (its rest at OFF, `MIX_FLT_REST`), `draw_mix_flt_body` (each track's curve). The settings record
  1512 bytes (`SET_SIZE_051` the 1476-byte one); `settings_valid` takes LFO DEST 101. The simulator's `expect flt.N`,
  `flt_running`, `peak`, `mix_flt`, `mix_res` and `save051`.
- `tests/filter.txt` (new): the pages, LP's darkening, RESONANCE's peak, TYPE, ENV AMT, KEY TRACK, the LFO on CUTOFF
  (saved over a restart), a CUTOFF lock, a sound saved and loaded with its filter, the settings, 0.51's settings open,
  a drum without. `tests/mix_filter.txt` (new): the page, OFF, LP, the rest at OFF, HP, RESONANCE, a drum's, mute and
  solo, saved, 0.51's settings off. `dual_core_test.cpp`: both filters bit-exact on one core and two (64 and 48 new
  comparisons) and heard. `nav.txt`, `sound_pages.txt`, `soundlock.txt`, `six_op_controls.txt` and the SEL tests for
  the new pages; `screens.txt`: `screen-filter.png`, `screen-flt-mod.png`, `screen-mix-filter.png`.

Validation on 18 December 2026: all 34 simulator scenarios (`filter.txt` and `mix_filter.txt` new), the screenshot
script, `tests/companion_test.py`, the dual-core (1130 bit-exact comparisons), sequencer, pattern bank and preset
tests. Not yet run on an FM-1: the filters' CPU is estimated, not measured (a few multiplications a sample a voice,
a few percent of a core with every filter on); worth listening for RESONANCE at 100 on a loud track.

Device build/compiler checks pass: image **449548 B** (0.51.0: 443788), SRAM **443632 / 475136 B** as one budget: RAM
code **4592 B**, `.data`+`.bss` **105476 B** (0.51.0: 104660), pool **333560 B**, **31504 B** free (8192 kept
spare); package **616895 B**. The browser emulator builds too (583276 B of WebAssembly).

Package SHA-256: `1f29568b63c52c068bb78e7d006b52fbb8f5ef307c1eb6535278c0200cf8f6c7`.
