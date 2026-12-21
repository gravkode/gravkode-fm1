# FM-1 RAM audit

Device linker reports for 1.0.0-UI (3221EBB1, commit 185164d) and 1.0.0-RAM
(EE1893BB). Both use 491,264 bytes of available SRAM and reserve 8,192 bytes.

| Bytes | UI | RAM |
|---|---:|---:|
| Code in RAM | 38,188 | 38,588 |
| Data and BSS | 139,940 | 135,828 |
| Pool | 304,920 | 282,904 |
| Free | 8,208 | 33,936 |
| Available beyond reserve | 16 | 25,744 |
| Flash image | 538,220 | 538,556 |

Net saving is 25,728 bytes after code and alignment. HALL keeps all ten
delay lengths and 16-bit storage. The ring uses 21,760 samples instead of
32,768, enough for 21,626 occupied positions and interpolation. Its size
is divisible by 32 for the LFO update. Wrapping now requires a conditional
subtract. Measure worst-case HALL timing on hardware before release.

Each drum needs at most two 12-sample float buffers, saving 1,664 bytes
over four voices. FM routing descriptors keep the function pointer and
use bytes for operator count and bus indices, saving 1,536 bytes. The
mono effects send uses 24 floats instead of 256, saving 928 bytes.
Effect jobs finish in order before the next one starts.

Keep the 96 KiB echo line, 67.5 KiB display canvas, four 16 KiB Plaits
scratch areas, USB rings, undo and queued pattern. Reducing them directly
could affect delay range, rendering speed, Particle, USB reliability or
pattern transitions.

After saving the baseline host and rebuilding, run
`python3 tests/ram_audio.py OLD_HOST build/host/terykons_host` from terykons.
All 14 ten-channel recordings matched byte for byte (five demos, three FM
banks, both hi-hats and four effect qualities). All 70 simulator scenarios
and 1,228 single/dual-core comparisons passed. These are host checks.
