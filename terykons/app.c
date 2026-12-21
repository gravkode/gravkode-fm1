/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Terykons: eight tracks, four synths on Plaits' engines and four drums, played from the keys, MIDI and the
 * sequencer, each synth with its envelope, LFO and filter (synth/, dsp/), all through the effect (HALL, TAPE, ECHO:
 * dsp/grav_fx.cpp), on the FM-1's own panel and screen. Bluetooth MIDI since 0.63 (app/ble.c, off until GLO's BT);
 * no WiFi. Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope.
 * The app itself is in app/, its parts included below in order (ui/ and files.c among them): one unit, so a part
 * sees all that the parts before it declare, and the order is the code's (moved, a part changes the build). */
#include "fastmath.h"
#include "dsp/grav_engine.h"
#include "dsp/grav_plaits.h"
#include "synth/synth.h"
#include "synth/event_queue.h"
#include "seq/seq.h"
#include "seq/bank.h"
#include "presets/presets.h"
#include "presets/store.h"
#include "ble/rec.h"

/* the app's parts, in this order: one unit, each part seeing what the ones before it declare */
#include "app/state.c"
#include "app/voices.c"
static void track_unlock(uint32_t t);
#include "app/midi.c"
#include "app/performance.c"
#include "app/render.c"
#include "app/demos.c"
#include "app/settings.c"
#include "app/ui.c"
#include "app/sound.c"
#include "app/browser.c"
#include "ui/icons.c"
#include "app/track_icons.c"
#include "app/text.c"
#include "app/ble.c"                     /* (0.63) Bluetooth MIDI */
#include "app/glo.c"
#include "app/params.c"
#include "app/steps.c"
#include "app/patterns.c"
#include "app/random.c"                  /* (1.2) RANDOM: a track's steps varied by chance */
#include "app/record.c"
#include "app/cc.c"                      /* (0.76) MIDI in's control changes */
#include "app/mixer.c"
#include "app/live_controls.c"
#include "app/keys.c"
#include "app/buttons.c"
#include "app/knobs.c"
#include "app/dials.c"
#include "app/home.c"
#include "ui/scene.c"
#include "app/show.c"
#include "app/lake.c"
#include "app/grid.c"
#include "app/overlays.c"
#include "app/glo_pages.c"
#include "app/bands.c"
#include "app/draw.c"
#include "files.c"                       /* the patterns, sounds and settings as files for a computer */
#include "app/frame.c"
#include "app/host.c"
