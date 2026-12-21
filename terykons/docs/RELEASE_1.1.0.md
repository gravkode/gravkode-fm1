# Terykons 1.1.0 — LIVE

Press **HOME + SEL** to open LIVE. Capture two mixes and turn K1 to move between them. A mine cart follows the transition across the screen.

## Try it

1. Hold **EDIT** and press white key **1** to capture scene A.
2. Lower a track in the mixer and turn up HALL. Return to LIVE and use **EDIT + 2** to capture B.
3. Press **1** for A, start playback and turn **K1** towards B. Only the parameters that differ move. Step locks continue to play.
4. Sweep **K2** left for low-pass or right for high-pass. Centre is dry. **K3** adds reverb and echo. **K4** adds drive and warmth at the current master blend.

White key **4** opens MAP. Each knob can control up to four targets with independent positive or negative depths. Use **9–16** to mute tracks and **EDIT + 5–8** to save four mute groups. Recall them with **5–8**.

## Saving and compatibility

Scenes, assignments and mute groups are shared across patterns. Stop and press SAVE to keep them. LIVE starts bypassed after a restart. **3** toggles bypass and **EDIT + 3** resets the knobs. Neither command undoes a mute group.

Back up settings before upgrading. Version 1.1 reads 1.0 settings and adds 164 bytes when saving. Keep your original settings backup for a downgrade. Pattern and preset formats are unchanged.

## Verification

Stable build **4A247103** passed the stack checks with 32,736 bytes of free SRAM including the 8,192-byte reserve. The simulator passed 71 scripts and 1,228 single/dual-core comparisons. With LIVE bypassed, all 14 ten-channel recordings matched 1.0.0 byte for byte. The DJ filter changed the stereo mix while leaving all eight USB stems intact.

On a development FM-1 running the 1.1 test build, the scene and macro test recorded no missed blocks or dropped voices. All nine stored patterns and the original settings matched the backup.

[Install](https://gravkode.github.io/gravkode-fm1/install/) · [LIVE guide](https://gravkode.github.io/gravkode-fm1/manual/#live) · [Посібник](https://gravkode.github.io/gravkode-fm1/manual/uk/#live)
