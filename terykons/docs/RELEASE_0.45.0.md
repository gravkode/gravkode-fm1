# Terykons 0.45.0 — the new base

Package: `terykons-0.45.0.fwsc`, identity `FM-1_73004500`. After 0.44.1 (`9f947de`: the newer FM-1s).

Terykons now stands on today's fm1-base, the platform under it, as an app with the platform in a submodule (`base/`),
the way the newer FM-1 firmwares are built. Until 0.44 it was a copy of the October fm1-base with felucca-bsp pasted
in and its own changes inside them, so nothing the platform gained since could come in. It gained a lot: 533 changes
by December, fixes among them for the FM-1s sold since autumn, for USB, the second core, the flash, TRS MIDI and the
battery reading. They are all in.

For the player:

- **USB audio is always the ten channels:** the mix on the computer's inputs 1-2 and each track on its own, S1 to S4
  on 3 to 6, D1 to D4 on 7 to 10, on the computer's clock, as 0.42.2's MULTI. GLO's USB page shows them and has no
  knob: 0.42 to 0.44's K1 AUDIO (STEREO or MULTI) is gone. A Mac sees one device, Terykons FM-1, 10 inputs and 2
  outputs; a recording app takes 1-2 for the mix as before.
- **Installed from the site:** <https://gravkode.github.io/gravkode-fm1/install/> (Chrome or Edge), with the manual
  and Terykons in the browser.
- Nothing else changes: the sound, the pages and the saved work (settings, patterns, presets) are as in 0.44.1, read
  as they were.

Inside: Terykons is an app in `terykons/`; fm1-base is `base/`, gravkode/fm1-base's `terykons` branch, with
felucca-bsp inside it as `base/bsp` (gravkode/felucca-bsp's `terykons` branch): upstream with a few changes on top,
each one that could go upstream:

- the build compiles C++ units (Plaits, Beads): `clang++`, a unit's directory for its quoted includes alone
  (`-iquote`: Plaits' `string.h` does not hide the C library's), `o2_device_include`, the host's C++ library;
- `plat_audio_debug` for the DEBUG page (the audio interrupt's last, peak and budget times, its overloads);
- `APP_PALETTES`: Terykons' five palettes after fm1-base's five, numbered as saved;
- `fm1_core.h` (the core's number alone, for stmlib's per-core state);
- USB audio with every channel the app's on the computer's clock (`usb_audio_channels = 10` with
  `usb_audio_in_host_clock`; felucca-bsp's `UA_MC_HC`, fm1-base's `PLAT_USB_CH_ALL`): the app writes the ten channels
  into the render's block, and after the render a job on the second core resamples it into the USB ring (0.42.2's
  8-tap fractional delay, steered by the ring's fill, in RAM and calling nothing in the flash); the next render waits
  for it; the packets carry the strict 44.1 pattern on a synchronous endpoint. Upstream had the ten channels on the
  FM-1's clock only (its own resampler, 16 taps on the first core, at 8 channels at most).

In the app: `cv_glow` moved into it (it was fm1-base's), `plat_core` in place of `plat_cpu_index`. The store's records
are as before byte for byte (the same header and CRC-32), so the saved work loads as it was.

Not on yet, to be measured on a heavy patch first: `audio_ahead` (a block rendered ahead: fewer dropouts, 5.8 ms more
latency), the CPU at 396 MHz (as a setting), backup over USB.

Validation on 17 December 2026: all 29 simulator scenarios (`usb.txt` for the ten channels always), the screenshot
script, the dual-core (1018 bit-exact comparisons), sequencer, pattern bank and preset tests; fm1-base's own tests,
with a new one, `tests/uac_mc_hc_test.c` (thirty model seconds at 0 and ±200 ppm, renders taking up to 95 % of their
time: the ring steady, 44,100 frames a second, sines clean 62 to 76 dB, a silent channel exact). On an FM-1 (the
first kind) with macOS: installed over 0.44.0, the saved settings, patterns and presets as they were; the load as
before (19 % idle, 25 % playing a voice, no block missed); the Mac sees Terykons FM-1 with 10 inputs and 2 outputs at
44.1 kHz, the input at 44,099.92 Hz by its clock with no gap; S1's note on inputs 1-2 and 3 alone, 4 to 10 exactly
silent; a bench build (`FM1B_UAC_SAW=1`) recorded 20 s, every frame of the eight sawtooth channels in order.

Device build/compiler checks pass: image **413120 B** (0.44.1: 409328), RAM code **4592 / 32768 B**, RAM
**92196 / 98304 B** (0.44.1: 94244), pool **332968 / 344064 B**; package **616895 B**. The browser emulator builds too
(517546 B of WebAssembly); the site: <https://gravkode.github.io/gravkode-fm1/>.

Package SHA-256: `3577f80b78caa3a3883433cc52db124d885f784cec7959cae3478f2247092010`.
