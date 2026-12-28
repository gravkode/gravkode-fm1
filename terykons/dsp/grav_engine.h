#pragma once
#include <stdint.h>
#include "../synth/synth.h"
#include "sidechain.h"
extern volatile uint8_t grav_reduction[SYNTH_TRACKS];   /* gain reduction, dB */
#include "grav_fx.h"
#include "../sound/controls.h"

typedef struct {
    uint32_t voice_us[2], fx_us, wait_us, jobs;
    uint32_t masks[2], active, steals, shed;
    uint32_t fx_core;                    /* the core the effect ran on (1: CPU1, a chunk behind the voices) */
} grav_debug_t;
extern grav_debug_t grav_debug;         /* audio-owned; UI copies with plat_lock */
extern volatile uint32_t grav_dual_core; /* UI request, sampled once at a block boundary */
extern volatile uint32_t grav_debug_reset;
extern volatile float grav_track_load[SYNTH_TRACKS];   /* (0.62) each track's voices' render time, smoothed, in % of
                                                        * a block's time (one core's): TRACKS' CPU column */
extern volatile float grav_track_peak[SYNTH_TRACKS];   /* (0.26) each track's loudest sample in the last block
                                                        * (its voices', before the effect and MASTER): the meters */
#define GRAV_USB_CH (2u + SYNTH_TRACKS)  /* (0.42) USB audio MULTI's channels: the mix, then each track */
#define GRAV_USB_GAIN 0.5f               /* their level: half a full MASTER's (6 dB of headroom: a hot drum stays clean) */
extern int16_t *grav_usb_out;            /* set: the next render's frames there too, GRAV_USB_CH 16-bit samples each: the
                                          * mix as heard (the effect in, MASTER aside), then each track's voices alone
                                          * (after its fader, the whole of them, none of the effect), at GRAV_USB_GAIN,
                                          * the master's limiter on each */

typedef struct {
    float gain;                          /* MASTER, glided */
    uint32_t strikes_seen[SYNTH_VOICES_MAX];   /* each voice's strikes count at the last render */
    uint8_t asleep[SYNTH_VOICES_MAX];    /* quiet and let go: not rendered until its next note (the CPU, the battery) */
    uint32_t fade_left[SYNTH_VOICES_MAX];   /* taken by the overload protection: samples of its fade-out left */
    uint32_t cost[SYNTH_VOICES_MAX], fx_cost;  /* measured ticks per 256 frames */
    uint32_t enc_cost;                   /* (1.10) and per SBC frame, Bluetooth audio's */
    uint8_t engine[SYNTH_VOICES_MAX];
    float fader[SYNTH_VOICES_MAX];
    uint8_t ramp[SYNTH_VOICES_MAX];
} grav_engine_t;

/* a track's sound: its engine and Plaits' three knobs (the LFO's share in) */
typedef struct {
    uint32_t engine;                     /* GRAV_ENGINE_* */
    float timbre, morph, harmonics;      /* 0..1 */
    float pitch;                         /* semitones on its notes (the LFO's; a drum's TUNE), beside the render's
                                          * pitch_offset */
    float shape[3];                      /* a drum's SHAPE knobs, 0..1 (dsp/grav_drums.h) */
    float click[2];                      /* (0.60) a drum's CLICK page: CLICK, COLOR, 0..1 (CLICK 0: none) */
    const grav_controls_t *controls;
    float send;                          /* (0.26) its share through the effect, 0..1; the rest goes past it, dry. 1
                                          * (every track): the whole mix through it, as before */
    float gain;                          /* (0.27) the mixer's fader on it, 0..1 (1: as before, sample for sample) */
    uint8_t sound_revision;              /* manual sound replacement, independent of step locks */
    uint8_t manual_gain;                 /* glide manual edits only, never sequencer locks */
    float pan;                           /* (0.43) its place in the stereo, -1 left .. 0 centre .. 1 right: its dry
                                          * sound's (the effect's send stays mono). Every track at 0: as before,
                                          * sample for sample */
    /* (0.52) a synth track's filter: after its engine, before its envelope, each voice its own (a state-variable
     * filter, 12 dB an octave; 0.72 or one of its models, GRAV_FLT_LADDER ..). flt GRAV_FLT_OFF: not run (as before,
     * sample for sample); cutoff in semitones on the MIDI notes' scale (69: 440 Hz), flt_env the envelope's share at
     * its top (semitones, either way), flt_key the note's (0..1, from C4), damp its damping (2: none .. small:
     * ringing; a model's resonance from it) */
    uint8_t flt;
    float cutoff, flt_env, flt_key, damp;
    float flt_vel;                       /* (0.62) the note's velocity's share (semitones at velocity 127: up) */
    float width;                         /* (0.62) a synth track's WIDTH, 0..1: its sound, a moment later and moving,
                                          * added to one side and taken from the other (0: as before, sample for
                                          * sample; the sum of the two sides as before) */
    /* (0.52) the mixer's filter on the track, any track: after its envelope and its fader, as on the track's own bus
     * (each voice its own: the same, the filter linear). mix_flt GRAV_FLT_LP or _HP, OFF: not run; mix_cut its cutoff
     * (semitones, as cutoff), mix_damp its damping (as damp) */
    uint8_t mix_flt;
    float mix_cut, mix_damp;
    sidechain_t sc;
    /* (0.71) a synth track's CHARACTER and SUB: after its engine, before its filter, each voice its own (all 0, and
     * a drum track's: none, the sound as before, sample for sample) */
    float drive;                         /* CHARACTER's DRIVE, 0..1 */
    uint8_t drive_type;                  /* and its TYPE, GRAV_DRIVE_* */
    uint8_t sub_wave, sub_oct;           /* SUB's WAVE (GRAV_SUB_*), OCTAVE (0: one down, 1: two) */
    float sub;                           /* SUB's LEVEL, 0..1 */
    float drift;                         /* CHARACTER's DRIFT, 0..1: each voice's pitch, timbre and cutoff wandering */
    /* (0.72) UNISON: a note's stack of voices (synth.h: the voices' places in it, synth_voice_t uni, uni_n), each
     * apart by up to detune semitones (the stack's ends: -detune, +detune, the rest evenly between) and spread about
     * the track's PAN (the ends at -spread, +spread, 0..1), each at 1 / sqrt(the stack's voices) */
    float detune, spread;
} grav_sound_t;
enum { GRAV_FLT_OFF, GRAV_FLT_LP, GRAV_FLT_BP, GRAV_FLT_HP,
       GRAV_FLT_LADDER, GRAV_FLT_ACID, GRAV_FLT_DIRTY };   /* (0.72) a synth track's filter's models, each an LP */
enum { GRAV_DRIVE_WARM, GRAV_DRIVE_TUBE, GRAV_DRIVE_TAPE, GRAV_DRIVE_DIRTY };
enum { GRAV_SUB_SINE, GRAV_SUB_TRIANGLE, GRAV_SUB_SQUARE };

void grav_engine_init(grav_engine_t *e);
/* n stereo frames, 24-bit: the synth's voices (their notes, velocities, strikes and envelopes), each on its track's
 * sound, mixed, through the effect (fx: grav_fx.h), then MASTER and the limiter */
void grav_engine_render_tracks(grav_engine_t *e, int32_t *lr, uint32_t n, synth_t *synth, uint32_t master_q12,
                               const grav_sound_t sound[SYNTH_TRACKS], float pitch_offset,
                               const grav_fx_params_t *fx);
/* the same with one sound for every voice */
void grav_engine_render(
    grav_engine_t *e,
    int32_t *lr,
    uint32_t n,
    synth_t *synth,
    uint32_t engine,
    uint32_t master_q12,
    float timbre,
    float morph,
    float harmonics,
    float pitch_offset,
    const grav_fx_params_t *fx
);
