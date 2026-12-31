#pragma once
#include <stdint.h>
#include "../sound/controls.h"

#define PRESET_FACTORY 4u
#define PRESET_TITLE 17u                 /* (0.27) a factory sound's name: up to 16 (a user's record keeps its 10;
                                          * 0.48: or a place's, up to 16 too) */
enum { PRESET_CAT_BASS, PRESET_CAT_LEAD, PRESET_CAT_PAD, PRESET_CAT_PLUCK, PRESET_CAT_KEYS, PRESET_CAT_SYNTH,
       PRESET_CAT_FX, PRESET_CAT_USER, PRESET_CAT_DRUM, PRESET_CATEGORIES };   /* (1.14: in the browser's order, the
                                          * first eight a synth track's tabs) */
#define PRESET_USERS 64u
#define PRESET_CLUB 69
#define PRESET_OPEN 72
#define PRESET_END 75
#define PRESET_CUSTOM (-1)
#define PRESET_WORDS 68u                 /* (0.64) SPEECH's fifth factory sound, SHEVCHENKO: Terykons' own words (its
                                          * WORD BANK 6). Past the users' slots, so that no id moves; a step's sound
                                          * alone (a pattern of before 1.7 may hold one), not in the browser, nor a track's preset */

/* (0.71) a synth sound's CHARACTER and SUB pages (chr[]): DRIVE (0..100, 0: none), TYPE (PRESET_CHR_TYPES: WARM,
 * TUBE, TAPE, DIRTY), DRIFT (0..100); SUB's LEVEL (0..100, 0: none), WAVE (SINE, TRIANGLE, SQUARE), OCTAVE (0: one
 * down, 1: two). (0.72) UNISON's: UNISON (0 OFF, 1..3: 2..4 voices a note), DETUNE, SPREAD (0..100); its filter's
 * model (PRESET_FLT_MODELS: 0 the SVF, as before; LADDER, ACID, DIRTY: LP each, flt[]'s TYPE 0 with them, so that
 * the settings of a Terykons before read its filter as an LP). The rest reserved: 0 (each 0..100). All 0: the sound as it was,
 * sample for sample */
enum { PRESET_CHR_DRIVE, PRESET_CHR_TYPE, PRESET_CHR_DRIFT, PRESET_CHR_SUB, PRESET_CHR_WAVE, PRESET_CHR_OCT,
       PRESET_CHR_UNISON, PRESET_CHR_DETUNE, PRESET_CHR_SPREAD, PRESET_CHR_MODEL, PRESET_CHR_USED };
#define PRESET_CHR_N 15u
#define PRESET_CHR_TYPES 4u
#define PRESET_SUB_WAVES 3u
#define PRESET_SUB_OCTS 2u
#define PRESET_UNISONS 4u
#define UNISON_DETUNE 40u                /* (0.72) DETUNE as UNISON comes on with none: 8 cents at the ends */
#define PRESET_FLT_MODELS 4u

/* A sound, independent of track/voice allocation, FX and patterns; since 0.37 with its LFO and envelope (a synth
 * track's MOD and ENV pages: mod_set PRESET_MOD; a sound saved before has none, and leaves the track's as they are). Drum and synth versions of an
 * engine have different controls: keep their presets separate. Names are at most ten ASCII characters (0.48: a
 * user's also a place, by its number: place). */
typedef struct {
    uint8_t engine, osc[3], tune, shape[3];
    char name[11];
    uint8_t drum;
    grav_controls_t controls;
    uint8_t mod_set;                     /* (0.37) PRESET_MOD: lfo[] and env[] are its (a sound saved before: 0xFF) */
    uint8_t lfo[3];                      /* LFO RATE, LFO DEPTH, LFO DEST (0..100, as MOD's knobs) */
    uint8_t env[3];                      /* ATTACK, DECAY, RELEASE (0..100); (0.58) SUSTAIN, CURVE: env_sus, env_curve
                                          * (0.59: and RANGE) */
    uint8_t place;                       /* (0.48) a user's: its name a place's, places.h's 1.. (0: none, the
                                          * name its own; a sound saved before 0.37: 0xFF, none) */
    uint8_t flt_set;                     /* (0.52) PRESET_FLT: flt[] is its (a sound saved before, or a drum's: not;
                                          * its filter open, PRESET_FLT_DEFAULT, as it was made) */
    uint8_t flt[5];                      /* a synth sound's filter: CUTOFF, RESONANCE, TYPE (0 LP, 1 BP, 2 HP), ENV
                                          * AMT (50: none), KEY TRACK (0..100) */
    uint8_t env_sus;                     /* (0.58, reserved before: 0) its envelope's SUSTAIN + 1 (1..101); 0, a sound
                                          * saved before: 70, as it was */
    uint8_t env_curve;                   /* (0.58, reserved before: 0) its CURVE: 0 LIN, as before; 1 EXP. (0.59) Bit 1
                                          * its RANGE: 0 LONG, as before; 1 SHORT (0.58 refuses the sound). (0.62)
                                          * Bits 2..7 its filter's VEL / 2 (0..50: VEL 0..100, 0 as before; 0.61
                                          * refuses a sound with one) */
    uint8_t chr_set;                     /* (0.71) PRESET_CHR: chr[] is its (a sound saved before, or a drum's: not;
                                          * none, as it was made). A record saved before ends here: erased flash */
    uint8_t chr[PRESET_CHR_N];
} preset_t;
#define PRESET_MOD 0xA5u
#define PRESET_FLT 0x5Au
#define PRESET_SIZE_036 184u             /* a sound as 0.22..0.36 saved it: up to mod_set (no LFO, no envelope) */
#define PRESET_SIZE_051 192u             /* as 0.37..0.51 saved it: up to flt_set (no filter) */
#define PRESET_CHR 0xC4u
#define PRESET_SIZE_070 200u             /* as 0.52..0.70 saved it: up to chr_set (no CHARACTER, no SUB) */
#define PRESET_LFO_DEFAULT {50, 0, 0}
/* (0.58) a synth sound's envelope, whole: ATTACK, DECAY, RELEASE (env[]), SUSTAIN (0..100), CURVE (0 LIN, 1 EXP);
 * (0.59) RANGE: 0 LONG, the times as before (ATTACK, DECAY 20 ms a step, RELEASE 40), 1 SHORT (a tenth: 2, 4) */
enum { PRESET_ENV_ATTACK, PRESET_ENV_DECAY, PRESET_ENV_RELEASE, PRESET_ENV_SUSTAIN, PRESET_ENV_CURVE, PRESET_ENV_RANGE,
       PRESET_ENV_N };
#define PRESET_ENV_DEFAULT {10, 50, 30, 70, 0, 0}
#define PRESET_SUSTAIN_DEFAULT 70u       /* (as it was, fixed, before 0.58) */
#define PRESET_CURVES 2u
#define PRESET_RANGES 2u
#define PRESET_FLT_DEFAULT {100, 0, 0, 50, 0}
enum { PRESET_FLT_CUTOFF, PRESET_FLT_RES, PRESET_FLT_TYPE, PRESET_FLT_ENV, PRESET_FLT_KEY, PRESET_FLT_N };
#define PRESET_FLT_TYPES 3u
/* (0.72) FILTER's TYPE knob: LP, BP, HP (the SVF's), then the models' (LADDER, ACID, DIRTY: LP each); kept as the TYPE
 * (flt[]) and the model (chr[]) apart, a step's lock as the knob's */
#define FLT_KNOB_TYPES (PRESET_FLT_TYPES + PRESET_FLT_MODELS - 1u)

#define PRESET_LOG_RECORDS 120u
#define PRESET_PENDING 8u
typedef struct {
    int16_t live[PRESET_USERS];
    uint8_t state[PRESET_LOG_RECORDS];
    uint32_t seq, next;
    uint8_t n_pending, pending_slot[PRESET_PENDING], ok;
    preset_t pending[PRESET_PENDING];
} preset_bank_t;

#ifdef __cplusplus
extern "C" {
#endif
void presets_init(preset_bank_t *b);
int presets_valid(const preset_bank_t *b);
int preset_valid(const preset_t *p);
const preset_t *preset_user(const preset_bank_t *b, uint32_t slot);
int preset_used(const preset_bank_t *b, uint32_t slot);
int preset_put(preset_bank_t *b, uint32_t slot, const preset_t *p);
/* IDs: 0..3 factory, 4..67 user slots, -1 custom; (0.64) 68, SPEECH's words. 69..71 Three, 72..74 open hats. Only matching engine AND
 * track kind are browsed. */
void presets_at(const uint8_t *three);   /* (1.10) where the factory banks lie, packed (three_packed.h THREE_BLOB); 0: none */
int preset_get(const preset_bank_t *b, uint32_t engine, int drum, int id, preset_t *p);
/* (0.27) a sound's whole name (a factory one's up to 16), 0 if there is none; its kind, for the browser (a user's:
 * MINE), and the kinds' names */
const char *preset_title(const preset_bank_t *b, uint32_t engine, int drum, int id);
uint32_t preset_category(uint32_t engine, int id);
uint32_t preset_places(void);              /* (0.48) the places a sound can be named after (places.h), A to Z */
const char *preset_place(uint32_t i);
extern const char *const PRESET_CATEGORY[PRESET_CATEGORIES];
int preset_match(const preset_bank_t *b, const preset_t *p);
const uint8_t *preset_filter(const preset_t *p);   /* (0.52) its filter: its own, or open (one saved before) */
const uint8_t *preset_chr(const preset_t *p);      /* (0.71) its CHARACTER and SUB: its own, or none (all 0) */
void preset_env(const preset_t *p, uint8_t *env);  /* (0.58) its envelope's PRESET_ENV_N (one saved before: SUSTAIN
                                                    * 70, LIN) */
void preset_env_put(preset_t *p, const uint8_t *env);
#define PRESET_VEL_MAX 100u
uint32_t preset_vel(const preset_t *p);    /* (0.62) a synth sound's filter VEL, 0..100 (even): velocity on its cutoff */
void preset_vel_put(preset_t *p, uint32_t vel);
#ifdef __cplusplus
}
#endif
