# Terykons 0.64.0 — its own name, its own words

Package: `terykons-0.64.0.fwsc`, identity `FM-1_73006400`. After 0.63.0 (`cd123f3`: Bluetooth MIDI).

A small release: the FM-1 comes to a computer by its own name, and SPEECH has words of Terykons' own, which ELECTRO
says.

For the player:

- **A Mac shows the FM-1 as Terykons FM-1.** Its USB MIDI port showed in every app as Felucca, or as whatever had run
  on the FM-1 the first time the Mac saw it. The FM-1 gave no serial number, so macOS knew it by its USB port alone and
  kept the name it first saw there. It gives one now, from its chip, and a computer takes it for a device of its own:
  Terykons FM-1, the MIDI port and the sound alike.
  - Once after the update: in Ableton (or any app) tick the new Terykons FM-1 port's Track, Sync or Remote as the old
    one had them, and pick Terykons FM-1 again as the audio device if the app asks. The old name stays in the Mac's
    MIDI setup, grey, until it is deleted there (Audio MIDI Setup, Window, Show MIDI Studio).
  - Windows sees a new device too, and sets it up by itself.
  - Two FM-1s on one computer are told apart whichever port each is in.
- **SPEECH has a sixth word bank, TERYKONS:** UKRAINE, WIN, GRAVCODE and DEVELOPMENT, each spliced from the sounds of
  Plaits' own words. WORD BANK 6 (SOUND's second page, K1) reaches it; MORPH shows the word. HARMONICS picks among the
  five banks as before, so every sound saved before sounds as it did.
- **ELECTRO says them:** its large robot says UKRAINE ... WIN in the first bar of one pass and GRAVCODE DEVELOPMENT in
  that of the next, where that bar was silent. The words are a step's sound of their own, SHEVCHENKO (not in the
  presets' browser). The rest of ELECTRO is as it was.
- **The manual:** the Bluetooth name is Terykons and four digits (Terykons 1899, say), as it goes over the air, not
  TERYKONS; the USB device's name; what to do on a Mac that still shows an old name.

Compatibility:

- Settings, patterns and sounds: the same formats, untouched.
- A pattern that already holds ELECTRO keeps it as it was written; GLO's DEMOS writes the new one into an empty
  pattern.
- The other five demos are sample for sample as on 0.63.0.
- The serial number makes the FM-1 a new device to every computer it has met (above).

Inside:

- `fm1.toml`: `usb_serial = true`, fm1-base's serial from the chip's ID with a digest of the USB audio configuration
  mixed in (`FM1B_USB_SERIAL_MIX`). The build's note that the USB audio options were on without it is gone. 192 B of
  the image, 32 B of RAM.
- `vendor/plaits/dsp/speech/lpc_speech_synth_words.*`: `bank_5`, 601 bytes; `LPC_SPEECH_SYNTH_NUM_ALL_BANKS` is 6,
  and `dsp/engine/speech_engine.cc` gives the word bank all six; `LPC_SPEECH_SYNTH_NUM_WORD_BANKS` (HARMONICS' quantizer)
  stays 5. `app/params.c`: WORD BANK to 6, the bank's and the words' names; `sound/controls.c`: WORD BANK's range.
- `presets/presets.c`: `PRESET_WORDS`, id 68, SPEECH's fifth factory sound, past the users' slots so that no id moves;
  `app/demos.c` `demo_word`, the two words on ELECTRO's first bar (conditions 1:2 and 2:2).
- `app/host.c`, the simulator alone: `app_host_reboot` clears `files_restart`. After settings came from the companion,
  the simulator restarted again at every stop, and a PLAY held through it came back as a new press. The FM-1 was not
  affected: its restart clears the RAM.
- fm1-base is unchanged (`1f8868a`).

Validation on 20 December 2026:

- All 45 simulator scripts pass. `tests/vel.txt` checks the sixth bank and its four words by name;
  `tests/presets_test.c` the factory sound.
- The sequencer, presets, dual-core and Bluetooth record tests and `tests/companion_test.py` pass.
- DUB TECHNO, HYPNOTIC TECHNO, BREAKBEAT, HOUSE and AMBIENT are sample for sample as on 0.63.0.
- AddressSanitizer and UndefinedBehaviorSanitizer: the 45 scripts and the screenshots' script. No report.
- On an FM-1 with a player's patterns, sounds and settings (0.63.0 first, then this code as a development build):
  - 0.63.0 started with them as they were: load 20 to 26 % playing, no buffer lost, no crash.
  - Bluetooth MIDI with a Mac both ways: a note in played a voice; the keys' notes, the clock, Start and Stop came
    out. The FM-1 showed as Terykons 1899.
  - With the serial number the Mac made a new device, Terykons FM-1, MIDI and audio (10 inputs, 2 outputs); the
    sequencer's notes and clock came out on it.
- Not tested on Windows.

Seen once and not found: on 0.63.0, after an hour of Bluetooth tests with a Mac, the sequencer ran with no notes and
a key gave no voice until the FM-1 restarted. Neither the FM-1 nor the simulator has shown it again.

Device build/compiler checks pass:

| Measure | 0.64.0 | 0.63.0 |
| --- | --- | --- |
| Image | **488112 B** | 487008 B |
| SRAM, as one budget | **445616 / 491264 B** | 445584 / 491264 B |
| `.data`+`.bss` | **123464 B** | 123432 B |
| Free (8192 kept spare) | **45648 B** | 45680 B |
| Package | **616895 B** | 616895 B |

The image's 1,104 B more: the words and the demo's steps 912 B, the serial number 192 B.

The browser emulator builds too (629611 B of WebAssembly).

Package SHA-256: `4fafadfe7c07b5357de86b8d2bd1a298e26ad523df972eaeebf04d5dc62cb180`.
