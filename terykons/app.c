/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Terykons: eight tracks, four synths on Plaits' engines and four drums, played from the keys, MIDI and the
 * sequencer, each synth with its envelope, LFO and filter (synth/, dsp/), all through the effect (HALL, TAPE, ECHO:
 * dsp/grav_fx.cpp), on the FM-1's own panel and screen. Bluetooth MIDI since 0.63 (app/ble.c, off until GLO's BT),
 * Ableton Link over Wi-Fi or USB since 1.6 (app/link.c), sound to Bluetooth headphones since 1.10 (app/bt_audio.c).
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope.
 * The app itself is in app/, its parts included below in order (ui/ and files.c among them): one unit, so a part
 * sees all that the parts before it declare, and the order is the code's (moved, a part changes the build). */
#include <stddef.h>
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
#include "app/scale.c"                   /* (1.12) the keys' scale and chords */
static void track_unlock(uint32_t t);
static int track_ringing(uint32_t t);
static void pown_due(uint32_t t);         /* (own.c, 1.3) a pattern's own sounds and mixer, as the audio interrupt takes */
static void pown_change(void);            /* them in: a track's still to come, the pattern queued come in, the tracks */
static uint32_t pown_waiting(void);       /* still waiting (a bit each) */
static void pown_now(void);               /* (pattern_own.c) */
static void unison_sync(uint32_t t);      /* (render.c: midi.c before it, 1.7) */
static void pown_names(void);
enum { PART_SOUND, PART_MIXER, PART_EFFECT, PART_TEMPO, PARTS, PART_MASTER = PARTS };   /* what a pattern can have of its own, PATTERN's K1..K4 */
#include "app/midi.c"
#include "app/performance.c"
#include "app/render.c"
#include "app/demos.c"
#include "app/beside.c"                  /* (1.10) banks and pictures in the flash beside the image */
#include "app/ui.c"
#include "app/own.c"                     /* (1.3) a pattern's own sounds and mixer */
#include "app/settings.c"
#include "app/sound.c"
#include "app/browser.c"
#include "ui/icons.c"
#include "app/track_icons.c"
#include "app/text.c"
#include "app/ble.c"                     /* (0.63) Bluetooth MIDI */
#include "app/glo.c"
#include "app/params.c"
#include "app/keys_page.c"               /* (1.12) ARP's KEYS: their knobs, the notes a key plays */
#include "app/steps.c"
#include "app/patterns.c"
#include "app/pattern_own.c"             /* (1.3) which parts are the pattern's own, and turned so */
#include "app/random.c"                  /* (1.2) RANDOM: a track's steps varied by chance */
#include "app/record.c"
#include "app/cc.c"                      /* (0.76) MIDI in's control changes */
#include "app/mixer.c"
#include "app/song.c"                    /* (1.5) the song: rows of patterns */
#include "app/link.c"                    /* (1.6) Wi-Fi and Ableton Link */
#include "app/bt_audio.c"                /* (1.10) the sound to Bluetooth headphones */
#include "app/bus.c"                     /* (1.4) FX's GLUE and EQ */
#include "app/live_controls.c"
#include "app/clear.c"                   /* (1.13) SEQ or HOME held and REC: a track or the pattern cleared, its sound too */
#include "app/keys.c"
#include "app/buttons.c"
#include "app/knobs.c"
#include "app/dials.c"
#include "app/home.c"
#include "ui/scene.c"
#include "app/splash.c"
#include "app/lake.c"
#include "app/grid.c"
#include "app/overlays.c"
#include "app/glo_pages.c"
#include "app/pattern_page.c"            /* (1.3) HOME's PATTERN */
#include "app/bands.c"
#include "app/draw.c"
#include "files.c"                       /* the patterns, sounds and settings as files for a computer */
#include "app/frame.c"
#include "app/host.c"
