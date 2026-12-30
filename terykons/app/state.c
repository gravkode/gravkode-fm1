/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The app's constants and state: the effect's knobs, the settings record (settings_t: its layout as each older
 * version saved it, checked), the defaults of the tracks' sounds, tap tempo's limits, the settings as set and as
 * stored, the patterns' copy, undo and chain, the pages and the buttons' names.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

#if PLAT_USB_CH_ALL                         /* (0.45: fm1-base's channels, every one the app's, on the computer's clock) */
_Static_assert(PLAT_USB_CH == GRAV_USB_CH && PLAT_USB_CH_STRIDE == GRAV_USB_CH,
               "USB audio: the mix and a channel for each track (fm1.toml usb_audio_channels = 10, usb_audio_in_host_clock)");
#endif

_Static_assert(APP_BLOCK <= 256u, "dual-core voice buffers fit APP_BLOCK");

void *(memmove)(void *d, const void *s, __SIZE_TYPE__ n);   /* dsp/grav_libc.c's on the FM-1, whose C library declares
                                                              * none (in brackets: not a host's macro) */

/* the effect's knobs, 0..100: HALL's AMOUNT, TIME, TONE; TAPE's DIFFUSE, MOD (its QUALITY apart); ECHO's
 * AMOUNT, TIME (a note value: 0..GRAV_ECHO_TIMES - 1, dsp/grav_fx.h), FEEDBACK. Until 0.31, Beads': DENSITY, TIME,
 * SIZE, SHAPE, PITCH, FEEDBACK, DRY/WET, REVERB (fx_layout 0) */
enum { FX_HALL, FX_HALL_TIME, FX_TONE, FX_DIFFUSE, FX_MOD, FX_ECHO, FX_ECHO_TIME, FX_FEEDBACK, FX_N };
static const uint8_t FX_DEFAULT[FX_N] = {0, 40, 55, 70, 60, 0, 7, 35};   /* (both AMOUNTs 0: off; ECHO at 1/8.) */
#define FX_LAYOUT 1u                         /* fx_layout: the knobs as 0.32 has them */
#define FX_OLD_REVERB 7u                     /* (Beads' REVERB, as saved before: HALL's AMOUNT now) */

/* The first 1600 bytes stay identical to the 1.0 settings layout. */
enum { PF_VOL, PF_SEND=8, PF_PAN=16, PF_TONE=24, PF_DECAY=32, PF_DRIVE=40,
       PF_CUT=48, PF_RES=52, PF_HALL=56, PF_TIME, PF_ECHO, PF_FB, PF_MASTER,
       PF_WARM, PF_BLEND, PF_DJ, PERF_N };
typedef struct { uint8_t dest; int8_t depth; } perf_route_t;
typedef struct {
    uint8_t scene[2][PF_DJ];
    uint8_t saved, groups, mute[4];
    perf_route_t route[4][4];
} perf_bank_t;

#define SET_MAGIC 0x47525639u
/* GLO's METRONOME: clicks while recording live; OFF; COUNT: and a bar's count-in when recording starts from a stop */
enum { METRO_REC, METRO_OFF, METRO_COUNT };
enum { MIDI_IN_SELECTED, MIDI_IN_CHANNELS };   /* GLO's MIDI, IN: any channel the track selected; or a track's
                                                * channel that track (the others the one selected) */
enum { CLOCK_OFF, CLOCK_IN, CLOCK_OUT, CLOCK_BOTH };   /* and CLOCK (with Start, Continue, Stop): in the knob's order */
/* GLO's SCREEN, K2 SKY: HOME's sky. DAY a blue one, its sun flaring at each kick, clouds drifting at the
 * tempo; NIGHT (as it comes) a moon, stars twinkling at each hi-hat. (0.46: OFF, black, gone; as saved, NIGHT) */
enum { SKY_NIGHT = 1, SKY_DAY = 3 };         /* (0.30.2: NIGHT as it comes; 0 and 2, as saved before, are NIGHT) */
static const char *const SKY_NAME[4] = {"NIGHT", "NIGHT", "NIGHT", "DAY"};
/* GLO's SCREEN, K3 SHOW: how long playing with nothing touched before the show (OFF: never) */
enum { SHOW_OFF, SHOW_10, SHOW_30, SHOW_60, SHOW_120, SHOW_N };
static const char *const SHOW_NAME[SHOW_N] = {"OFF", "10 S", "30 S", "1 MIN", "2 MIN"};
static const uint32_t SHOW_MS[SHOW_N] = {0u, 10000u, 30000u, 60000u, 120000u};
#define BLE_SET_ON 2u
/* (0.63) MIDI out: to the computer over USB and to the one connected over Bluetooth (a link no one listens on takes
 * nothing; a build without Bluetooth: USB alone) */
#define MIDI_OUT (TO_USB | TO_BLE)
#define PREV_SET_MAGIC 0x54504C32u
#define OLD_SET_MAGIC 0x54504C31u            /* "TPL1": the settings record; another magic loads defaults */
typedef struct {
    uint32_t magic;
    int8_t octave;                       /* -2 .. +2 */
    uint8_t engine_id;                   /* GRAV_ENGINE_* (dsp/grav_plaits.h): one of Plaits' 24 */
    uint8_t ble;                         /* (0.63) GLO's BT: BLE_SET_ON, Bluetooth MIDI on; anything else off (0, as
                                          * saved by 0.10..0.62, which kept the byte unread; 1 was 0.8's "switched
                                          * off") */
    uint8_t theme;                       /* GLO's SCREEN: the palette + 1 (device/gfx.c PALETTES); 0 (as saved
                                          * before): the app's, APP_PALETTE */
    uint8_t osc[3];                      /* (1.4) the master bus (BUS_KNOBS), chain_reserved[0] BUS_SAVED. Until 1.3 */
    uint8_t mod[3];                      /* S1's sound, for what read a record before 0.37: none of those takes one of */
    uint8_t env[3];                      /* this size, and 1.1..1.3 read past these: they load the rest as it is */
    uint8_t voices;                      /* 1 MONO, 2..4 POLY (GLO); 0, in a record saved before 0.12: the default */
    uint8_t velocity_off;                /* the FM-1's keys play at a fixed velocity (GLO); MIDI in keeps its own */
    uint8_t sky;                         /* GLO's SCREEN, K2: HOME's sky, SKY_*: NIGHT (1; 0 as saved before),
                                          * OFF (2), DAY (3) */
    uint8_t fx[FX_N];                    /* 0.13: the effect's knobs; in a record saved before (20 bytes): defaults */
    uint8_t fx_quality;                  /* GRAV_FX_* (dsp/grav_fx.h) */
    uint8_t fx_layout;                   /* FX_LAYOUT; 0 (as saved before): Beads' knobs */
    uint8_t fx_reserved[2];
    /* 0.16: the synth tracks' sounds (S1..S4): engine, OSC's three knobs, voices (0..4, together 4 at most). engine_id
     * keeps S1's; osc[] did until 1.3 */
    uint8_t trk_engine[SYNTH_S_TRACKS];
    uint8_t trk_osc[SYNTH_S_TRACKS][3];
    uint8_t trk_voices[SYNTH_S_TRACKS];
    uint8_t trk_sus[SYNTH_S_TRACKS];     /* (0.58, reserved before: 0) each synth track's SUSTAIN + 1 (1..101); 0, as
                                          * saved before: 70 */
    /* 0.17: the drum tracks' sounds (D1..D4): a drum engine (KICK, SNARE, HI-HAT), OSC's three knobs */
    uint8_t drum_engine[SYNTH_D_TRACKS];
    uint8_t drum_osc[SYNTH_D_TRACKS][3];
    /* 0.18: the song's tempo (every pattern's), and the pattern it was on */
    uint16_t bpm;                        /* SEQ_BPM_MIN..SEQ_BPM_MAX */
    uint8_t pattern;                     /* 0..BANK_PATTERNS - 1 */
    uint8_t metro;                       /* 0.24: GLO's METRONOME, METRO_*: REC (0, as saved before), OFF, COUNT */
    /* 0.19: the drums' knobs beyond TONE and DECAY (drum_osc's TIMBRE and MORPH): TUNE (50: as the note), and SHAPE's
     * three (dsp/grav_drums.h); drum_osc's HARMONICS unread since (0.61: a snare's BODY there, HI HAT's CLEAN: drum_body) */
    uint8_t drum_tune[SYNTH_D_TRACKS];
    uint8_t drum_shape[SYNTH_D_TRACKS][3];
    grav_controls_t controls[SYNTH_TRACKS];
    /* 0.26: the mixer (SEL): each track's share through the effect (SEND, 0..100), the tracks muted (a bit each) */
    uint8_t send[SYNTH_TRACKS];
    uint8_t mute;
    uint8_t trk_curve[SYNTH_S_TRACKS];   /* (0.58, reserved before: 0) each synth track's envelope's CURVE: 0 LIN, 1 EXP */
    uint8_t trk_range;                   /* (0.59, reserved before: 0) the synth tracks' envelopes' RANGE, a bit each:
                                          * 0 LONG, as before; 1 SHORT */
    uint8_t drum_body;                   /* (0.61, reserved before: 0) 1: drum_osc's third byte each drum's BODY or
                                          * CLEAN (0 none); 0, saved before: Plaits' HARMONICS there, unread since
                                          * 0.19, cleared as it loads */
    uint8_t scale;                       /* (1.12, reserved before: 0) the keys' SCALE * 12 + ROOT (scale.c); 0 OFF, C */
    /* 0.27: the mixer's fader on each track (VOL, 0..100; its sound's own LEVEL, OUTPUT's, goes with its preset) */
    uint8_t vol[SYNTH_TRACKS];
    /* 0.37: each synth track's LFO and envelope (mod[] and env[] above were S1's, until 1.3) */
    uint8_t trk_mod[SYNTH_S_TRACKS][3];
    uint8_t trk_env[SYNTH_S_TRACKS][3];
    /* 0.39: MIDI (GLO's MIDI page): each track's channel (1..16; 0 OFF: no MIDI out, none in by channel), IN
     * (MIDI_IN_*), CLOCK (CLOCK_*) */
    uint8_t midi_ch[SYNTH_TRACKS];
    uint8_t midi_in;
    uint8_t midi_clock;
    uint8_t usb_audio;                   /* (0.42, a byte reserved in 0.39..0.41: 0) GLO's USB: AUDIO, 0 STEREO, 1 MULTI */
    uint8_t chord_12;                    /* (1.12, reserved before: 0) S1's and S2's CHORD, CH_*, 4 bits each */
    uint8_t pan[SYNTH_TRACKS];           /* the mixer's PAN (SEL again): 0 left .. 50 centre .. 100 right */
    uint8_t show;                        /* GLO's SCREEN, K3 SHOW (SHOW_*): playing and nothing touched so long,
                                          * the screen a show of the music; older settings: 30 S */
    uint8_t cpu;                         /* (0.46, reserved before: 0) DEBUG's K3: the CPU's clock from the next start,
                                          * 0 360 MHz (the stock one), 1 396 (app_cpu_396) */
    uint8_t show_reserved[2];
    uint8_t trk_flt[SYNTH_S_TRACKS][PRESET_FLT_N];   /* each synth track's filter: CUTOFF, RESONANCE, TYPE, ENV
                                                     * AMT, KEY TRACK (presets.h's order) */
    uint8_t mix_flt[SYNTH_TRACKS];       /* the mixer's FILTER on each track: 50 off, below LP, above HP */
    uint8_t mix_res[SYNTH_TRACKS];       /* and its RESONANCE */
    /* 0.62 (a record past what a Terykons before reads: it loads the rest as it was): each synth track's filter VEL
     * (FLT MOD's K3: velocity on its cutoff, 0 none) and its WIDTH (the mixer's PAN page, K2: 0 none) */
    uint8_t trk_vel[SYNTH_S_TRACKS];
    uint8_t width[SYNTH_S_TRACKS];
    /* 0.71 (past what a Terykons before reads): each synth track's CHARACTER and SUB (presets.h PRESET_CHR_*; all 0:
     * none, as before) */
    uint8_t trk_chr[SYNTH_S_TRACKS][PRESET_CHR_N];
    /* 0.77 (past what a Terykons before reads: it loads the rest as it was): the chain of patterns, chain_n of them in
     * chain_at, in order (under two: none) */
    uint8_t chain_n;
    uint8_t chain_at[16];
    uint8_t chain_reserved[2];           /* (1.4) [0]: BUS_SAVED, osc[], mod[], env[] above the master bus's;
                                          * (1.7) [1]: BUS_GAIN_SAVED, env[2] its GAIN (until 1.6 whatever was there) */
    uint8_t chord_34;                    /* (1.12, reserved before: 0) S3's and S4's CHORD */
    perf_bank_t performance;
} settings_t;
#define SCALES 11u                       /* the keys' scales, OFF among them (scale.c) */
enum { CH_OFF, CH_TRIAD, CH_7TH, CH_9TH, CH_6TH, CH_SUS4, CH_POWER, CH_MINOR, CH_MINOR7, CH_MINOR9, CH_N };   /* CHORD */
#define BUS_SAVED 0x14u
#define BUS_GAIN_SAVED 0x17u
#define SET_SIZE_012 20                  /* the record as 0.12 saved it: up to sky (a byte reserved then) */
#define SET_SIZE_013 32                  /* as 0.13..0.15 saved it: up to fx_reserved[] (one sound) */
#define SET_SIZE_016 56                  /* as 0.16 saved it: up to trk_reserved[] (no drums) */
#define SET_SIZE_017 72                  /* as 0.17 saved it: up to drum_osc[] (the tempo the pattern's) */
#define SET_SIZE_018 76                  /* as 0.18 saved it: up to metro, then reserved (the drums on Plaits'
                                          * three knobs) */
#define SET_SIZE_021 92
#define SET_SIZE_025 1404                /* as 0.21..0.25 saved it: up to the mixer (every track sent whole, none muted) */
#define SET_SIZE_026 1420                /* as 0.26 saved it: up to the faders (each at 100) */
#define SET_SIZE_036 1428                /* as 0.27..0.36 saved it: up to the tracks' LFOs and envelopes (one for all) */
#define SET_SIZE_037 1452                /* as 0.37..0.38 saved it: up to MIDI's (channels 1..8, any in, clock both) */
#define SET_SIZE_042 1464                /* as 0.39..0.42 saved it: up to the pans (each in the centre) */
#define SET_SIZE_043 1472                /* as 0.43 saved it: up to SHOW (30 S) */
#define SET_SIZE_051 1476                /* as 0.44..0.51 saved it: up to the filters (each open, the mixer's off) */
#define SET_SIZE_061 1512                /* as 0.52..0.61 saved it: up to VEL and WIDTH (none) */
#define SET_SIZE_070 1520                /* as 0.62..0.70 saved it: up to CHARACTER and SUB (none) */
#define SET_SIZE_076 1580                /* as 0.71..0.76 saved it: up to the chain (none) */
#define MIX_FLT_OFF 50u                  /* the mixer's FILTER at its centre: off */
#define MIX_RES_DEFAULT 30u
#define MIX_FLT_REST 300u                /* ms: FILTER turned on to OFF rests there while turned on (a centre detent) */
_Static_assert(__builtin_offsetof(settings_t, performance) == 1600 && SET_SIZE_076 == __builtin_offsetof(settings_t, chain_n) &&
               SET_SIZE_070 == __builtin_offsetof(settings_t, trk_chr) &&
               SET_SIZE_061 == __builtin_offsetof(settings_t, trk_vel) &&
               SET_SIZE_043 == __builtin_offsetof(settings_t, show) &&
               SET_SIZE_051 == __builtin_offsetof(settings_t, trk_flt) &&
               SET_SIZE_042 == __builtin_offsetof(settings_t, pan) &&
               SET_SIZE_037 == __builtin_offsetof(settings_t, midi_ch) &&
               SET_SIZE_036 == __builtin_offsetof(settings_t, trk_mod) &&
               SET_SIZE_026 == __builtin_offsetof(settings_t, vol) &&
               SET_SIZE_025 == __builtin_offsetof(settings_t, send) &&
               SET_SIZE_021 == __builtin_offsetof(settings_t, controls) && SET_SIZE_018 == __builtin_offsetof(settings_t, drum_tune) && SET_SIZE_012 == __builtin_offsetof(settings_t, fx) &&
               SET_SIZE_013 == __builtin_offsetof(settings_t, trk_engine) &&
               SET_SIZE_016 == __builtin_offsetof(settings_t, drum_engine) &&
               SET_SIZE_017 == __builtin_offsetof(settings_t, bpm), "the settings record's layout");
/* a fresh FM-1's tracks: a lead, a bass, chords, a pluck; each one voice (MONO), so each plays at once */
static const uint8_t TRACK_ENGINE[SYNTH_S_TRACKS] = {GRAV_ENGINE_WAVESHAPING, GRAV_ENGINE_VA_VCF, GRAV_ENGINE_CHORDS,
                                                     GRAV_ENGINE_STRING};
/* and its kit: a kick, a snare, a closed and an open hi-hat (TIMBRE, MORPH: the decay, HARMONICS), each drum's note
 * (the one a new step plays) */
static const uint8_t DRUM_ENGINE[SYNTH_D_TRACKS] = {GRAV_ENGINE_BASS_DRUM, GRAV_ENGINE_SNARE_DRUM, GRAV_ENGINE_HI_HAT,
                                                    GRAV_ENGINE_HI_HAT};
/* the kit: TONE, DECAY, and Plaits' HARMONICS its SHAPE comes from (settings.c drum_knobs_from); 0.61 its hats
 * brighter (TONE 85, 70 before: a clang at 2.7 kHz) and CLEAN (DRUM_K3: the drums' third OSC byte, BODY or CLEAN) */
static const uint8_t DRUM_OSC[SYNTH_D_TRACKS][3] = {{40, 55, 40}, {50, 50, 50}, {85, 25, 50}, {85, 70, 50}};
static const uint8_t DRUM_K3[SYNTH_D_TRACKS] = {0, 0, 100, 100};
static const uint8_t DRUM_NOTE[SYNTH_D_TRACKS] = {36, 55, 60, 60};
#define VOICES_DEFAULT SYNTH_POLY_VOICES
#define FIXED_VELOCITY 100u              /* the keys' velocity with VELOCITY off */
#define TAP_TAPS 5u                       /* tap tempo: the last five taps, four beats, averaged */
#define TAP_GAP_MS 2500u                 /* a pause longer: a new count (30 BPM is 2000 ms a beat) */
#define TAP_MIN_MS (60000u / SEQ_BPM_MAX) /* closer: the same tap (a chord, a bounce; until 0.54 each counted, a chord
                                           * set 300 BPM) */
static settings_t set;
/* What the flash has of them, as a sum (FNV-1a; 0.63: a whole copy until then, 1.5 KB of RAM): SAVE writes the
 * settings only when theirs differs. set_stored_any 0: none of this version's there, SAVE writes */
static uint32_t set_stored_sum;
static uint8_t set_stored_any;
static uint32_t set_sum_of(const settings_t *s)
{
    uint32_t h = 2166136261u;
    const uint8_t *b = (const uint8_t *)s;
    for (uint32_t i = 0; i < sizeof *s; i++)
        h = (h ^ b[i]) * 16777619u;
    return h;
}
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit (or the pattern unsaved) */
static uint8_t files_restart;            /* (0.46, files.c) settings from a computer: the restart soon, no SAVE before */
#define FILES_QUIET_MS 3000u
static uint32_t files_at;                /* (files.c) the computer's last request about the files */
static bank_t bank;                      /* the patterns in the flash (seq/bank.h) */
static uint32_t copy_gen;                /* (0.63) the pattern's edits as its copy began, */
static uint8_t copy_tries;               /* and the copies made again for a change under them */
static int8_t copy_from = -1, clip_from = -1;   /* the pattern copied (being, and done); -1: none, or not
                                                * known (since a restart, the copy kept but not its number) */
static int8_t copy_track = -1, clip_track = -1;   /* (0.77) and the track copied with it (SEQ + OCT-); -1: the
                                                * whole pattern (HOME + OCT-), or not known: SEQ + OCT+ pastes the
                                                * copy's track of the selected one's name */
#define CONFIRM_TRACK 0x80u                  /* (0.77) ui.confirm: SEQ held, OCT+ pressed once (a track's PASTE) */
/* (0.77) a step copied (a step held, OCT-): its notes, its locks (COND, SLIDE, MICRO among them), its sound's engine;
 * pasted on the steps held (OCT+) */
static struct {
    uint8_t have, drum, engine;
    int8_t micro;                            /* (1.2) */
    uint8_t ratchet;
    seq_step_t step;
    uint32_t mask;
    uint8_t val[SEQ_LK_PARAMS];
} step_clip;
/* UNDO (HOME + SEQ): the pattern as it was before its last CLEAR, PASTE or a track's clear (SEQ + REC), while
 * that pattern plays; UNDO swaps it with the pattern, so again is REDO. (1.8) In the cache RAM (fm1.toml
 * cache_ram_ways): 7.9 KB of the SRAM back. The main loop's alone, as that memory is; no undo, RANDOM or DEMOS on an
 * FM-1 whose cache would not be RAM (undo_room 0: never seen) */
#ifdef PLAT_HOST
#define CACHE_RAM
#else
#define CACHE_RAM __attribute__((section(".cache_ram")))
#endif
static seq_pattern_t undo_pat CACHE_RAM;
static int undo_room(void) { return plat_cache_ram()->status == PLAT_CR_OK; }
static int8_t undo_of = -1;                     /* its pattern; -1: none (another pattern since, or none yet) */
static uint8_t undo_done;                       /* 1: undone (HOME + SEQ again: REDO) */
static uint8_t undo_count;                      /* (1.13) the patterns kept since power-on (clear.c: whose the last is) */
/* (1.13) CLEAR's sound, with the pattern kept: the parts of undo_own (OWN_SOUND, OWN_MIX) that were the song's, of these tracks
 * (a bit each), their chords, the mutes and solos. These come back after another pattern came in too: they are not that pattern's */
static struct { uint8_t on, parts, tracks, chord[2], mute, solo; } undo_song;
static uint8_t undo_sound;                      /* 1: HOME + SEQ swaps a track's sound back (undo_snd: a preset chosen
                                                 * since the pattern was last kept); 0: the pattern */
/* ALGO: the extra controls of the engines a track left (algo_keep), two a track, the latest first. In RAM:
 * power-off forgets them */
#define ALGO_KEPT 2u
typedef struct {
    uint8_t used, engine, flags;             /* flags: GRAV_CUSTOM_FM's bit */
    int8_t preset;
    uint8_t edited;
    uint8_t value[GRAV_CONTROL_BYTES];
} algo_kept_t;
static uint8_t drum_memory[SYNTH_D_TRACKS][6][4];  /* SHAPE and a valid bit per model */
static algo_kept_t algo_kept[SYNTH_TRACKS][ALGO_KEPT] PLAT_POOL;   /* (1.10: in the pool, as own.c's pown) */
/* a chain: HOME held, white keys one after another: the patterns in that order, round (0.41.1: each once, a
 * key again not added; stopping ends it). pos: the one playing (-1: the first, still queued); turns: the sequencer's
 * pattern ends seen; build: the keys while HOME is held (two or more make the chain when it is let go) */
#define CHAIN_MAX 16u
static struct {
    uint8_t n, at[CHAIN_MAX];
    int8_t pos;
    uint8_t playing;
    uint32_t turns;
    uint8_t bn, build[CHAIN_MAX];
} chain;
/* (1.5) the song (song.c): its rows, each a pattern, how many times it plays, the tracks muted in it; after the last
 * from the first again, or stopped */
#define SONG_LO 0xED000u                 /* its two sectors, past the presets' log */
#define SONG_ROWS 64u
#define SONG_REPS 32u
#define SONG_SHOWN 7u                    /* rows on its page */
#define SONG_MAGIC 0x31474E53u           /* "SNG1" */
typedef struct { uint8_t pattern, reps, mute; } song_row_t;
typedef struct {
    uint32_t magic;
    uint8_t n, stop, reserved[2];
    song_row_t row[SONG_ROWS];
} song_t;
static struct {
    song_t s, undo;                      /* undo: before a row deleted, the song cleared or recorded over */
    uint32_t edits, saved, turns, touched, del_at, seq;
    uint8_t undo_ok;                     /* 1 an undo, 2 a redo */
    uint8_t at, top;                     /* the cursor, a row or END (s.n); the first row shown */
    uint8_t playing, on;                 /* the sequencer plays (as seen last); the song does */
    int8_t row;                          /* the row playing; gone: no longer in the song, or still to come after it */
    uint8_t gone, rep, now, lifted;      /* its times played, its mutes; the mixer's mutes and solos (mute, solo) put by */
    uint8_t mute, solo;
    uint8_t armed, cued, go;             /* the row to come + 1, its pattern + 1; PLAY pressed */
    uint8_t rec, rec_from, rec_n, rec_pat, rec_mute, rec_half;   /* recording: 1 armed, 2 on; from row, rows so far */
    uint8_t last;                        /* its newest record's page + 1 */
} song;
static void song_init(void);
static void link_init(void);             /* (link.c, 1.6) Ableton Link: its record in at power-on, and kept */
static void link_keep(int asked);
static void link_block(uint32_t n);      /* the steps put on the session's beat (the audio interrupt) */
#ifdef PLAT_HOST
static void link_bar_check(uint32_t count0, int32_t due0);
#endif
static int link_play_press(void);        /* PLAY, a start waiting for the bar: cancelled */
static void seq_play(void);              /* the sequencer started: at once, or at the session's bar */
static int seq_starting(void);           /* it is about to */
static uint32_t used_mask, used_seq;     /* the bank's patterns with a step on, as of its save used_seq (patterns_used) */

/* Parameter pages: UI state only, independent of DSP. */
enum {
    PAGE_OSC = 0,
    PAGE_MOD,
    PAGE_ENV,
    PAGE_GLO,                            /* the firmware and its global settings: VOICES, VELOCITY */
    PAGE_FX_HALL,                        /* the effect (FX, again TAPE, again ECHO): the reverb's AMOUNT, TIME,
                                          * TONE */
    PAGE_FX_TAPE,                        /* QUALITY, DIFFUSE, MOD */
    PAGE_FX_ECHO,                        /* the delay's AMOUNT, TIME, FEEDBACK */
    PAGE_DEBUG,                          /* GLO again: dual-core diagnostics */
    PAGE_HOME,                           /* HOME: the terricons (HOME again: TEMPO); SEQ: step mode on it (0.48: SEQ
                                          * until then) */
    PAGE_SHAPE,                          /* a drum track's: EDIT after its DRUM page (OSC's): SHAPE's knobs */
    PAGE_SOUND,
    PAGE_OUTPUT,
    PAGE_SCREEN,                         /* GLO again: THEME, SKY, SHOW (GLO again: DEMOS) */
    PAGE_MIXER,                          /* SEL: the eight tracks' LEVEL, SEND, mutes; the effect's RETURN */
    PAGE_ARP,                            /* ARP: the selected track's arpeggiator: MODE, RATE, OCTAVES */
    PAGE_ARP_2,                          /* ARP again: GATE, HOLD */
    PAGE_TEMPO,                          /* HOME again (from HOME's terricons): TEMPO, SWING, LENGTH; again
                                          * the sound's pages */
    PAGE_MIDI,                           /* GLO again: the selected track's CHANNEL, IN, CLOCK; again USB */
    PAGE_USB,                            /* GLO again: USB's ten channels, shown; again SCREEN */
    PAGE_PAN,                            /* SEL again: each track's PAN; again back */
    PAGE_FILTER,                         /* a synth track's sound: its filter's CUTOFF, RESONANCE, TYPE */
    PAGE_FLT_MOD,                        /* and its ENV AMT, KEY TRACK (before OUTPUT) */
    PAGE_MIX_FLT,                        /* SEL a third time: each track's FILTER (LP, HP), RESONANCE */
    PAGE_DEMOS,                          /* (0.57) GLO again, after SCREEN: the demos into the empty patterns; again
                                          * DEBUG */
    PAGE_ENV_2,                          /* (0.58) ENV again: the selected synth track's SUSTAIN, CURVE */
    PAGE_CLICK,                          /* (0.60) a drum track's: EDIT after SHAPE: CLICK, COLOR; 0.61 BODY, CLEAN */
    PAGE_BLE,                            /* (0.63) GLO again, after USB: Bluetooth MIDI on or off, its link */
    PAGE_MASTER,                         /* master saturation after HALL and ECHO */
    PAGE_SC, PAGE_SC_TIME,              /* SEL 4 and 5: routing, then dynamics */
    PAGE_CHARACTER,                      /* (0.71) a synth track's sound after FLT MOD: DRIVE, TYPE, DRIFT */
    PAGE_SUB,                            /* (0.71) and its sub-oscillator's LEVEL, WAVE, OCTAVE */
    PAGE_UNISON,                         /* (0.72) and its UNISON, DETUNE, SPREAD (before OUTPUT) */
    PAGE_LIVE, PAGE_MAP,
    PAGE_RANDOM,                         /* (1.2) ARP a third time: the track's steps varied by chance (random.c) */
    PAGE_PATTERN,                        /* (1.3) HOME a third time: what of its sound is the pattern's own */
    PAGE_GLUE, PAGE_EQ,                  /* (1.4) FX 5 and 6: the master bus, a compressor and three bands */
    PAGE_SONG,                           /* (1.5) HOME a fourth time: the song's rows (song.c) */
    PAGE_LINK,                           /* (1.6) GLO again, after BT AUDIO: Ableton Link (link.c) */
    PAGE_BT_AUDIO,                       /* (1.10) GLO again, after BT: the sound to headphones (bt_audio.c) */
    PAGE_EUCLID,                         /* (1.11) ARP a fourth time: hits spread evenly over the track (random.c) */
    PAGE_KEYS,                           /* (1.12) ARP a fifth time: the keys' scale and chords (scale.c, keys_page.c) */
    PAGE_N
};
#define IS_PERF(p) ((p) == PAGE_LIVE || (p) == PAGE_MAP)
#define IS_BUS_PAGE(p) ((p) == PAGE_GLUE || (p) == PAGE_EQ)
#define IS_BUS_KNOB(p, i) (IS_BUS_PAGE(p) || ((p) == PAGE_MASTER && (i) == 3u))   /* (1.7) MASTER's K4, GAIN */
#define IS_FX_PAGE(p) (((p) >= PAGE_FX_HALL && (p) <= PAGE_FX_ECHO) || (p) == PAGE_MASTER || IS_BUS_PAGE(p))
#define IS_HOME_PAGE(p) ((p) == PAGE_HOME || (p) == PAGE_TEMPO || (p) == PAGE_PATTERN || \
                         (p) == PAGE_SONG)   /* HOME's button's */
#define IS_VARY_PAGE(p) ((p) == PAGE_RANDOM || (p) == PAGE_EUCLID)   /* (1.11) a drum track has these alone */
#define IS_ARP_PAGE(p) ((p) == PAGE_ARP || (p) == PAGE_ARP_2 || (p) == PAGE_KEYS || IS_VARY_PAGE(p))   /* ARP's button's */
#define IS_ENV_PAGE(p) ((p) == PAGE_ENV || (p) == PAGE_ENV_2)
#define IS_SC_PAGE(p) ((p) == PAGE_SC || (p) == PAGE_SC_TIME)
#define IS_MIXER_PAGE(p) ((p) == PAGE_MIXER || (p) == PAGE_PAN || (p) == PAGE_MIX_FLT || IS_SC_PAGE(p))   /* SEL's: the keys mute
                                                                                     * and solo on each */
#define IS_SOUND_PAGE(p) ((p) == PAGE_OSC || (p) == PAGE_SHAPE || (p) == PAGE_SOUND || (p) == PAGE_OUTPUT || \
                          (p) == PAGE_FILTER || (p) == PAGE_FLT_MOD || (p) == PAGE_CLICK || \
                          (p) == PAGE_CHARACTER || (p) == PAGE_SUB || (p) == PAGE_UNISON)

static uint8_t active_page = PAGE_HOME;
static uint8_t fx_page = PAGE_FX_HALL;   /* the FX page shown last: FX goes back to it (0.32: HALL first) */
static uint8_t home_page = PAGE_HOME;    /* HOME's (the terricons or TEMPO) shown last */
static uint8_t glo_page = PAGE_GLO;
static uint8_t arp_page = PAGE_ARP;      /* the ARP page shown last */
static uint8_t env_page = PAGE_ENV;      /* (0.58) the ENV page shown last */
static const char *const PAGE_NAME[PAGE_N] = {"OSC", "MOD", "ENV", "GLO", "HALL", "TAPE", "ECHO", "DEBUG",
                                              "HOME", "SHAPE", "DETAIL", "OUTPUT", "SCREEN", "MIXER", "ARP",
                                              "ARP 2", "TEMPO", "MIDI", "USB", "PAN", "FILTER",
                                              "FLT MOD", "FILTER", "DEMOS", "ENV 2", "CLICK", "BT", "MASTER",
                                              "SIDECHAIN", "SC TIME", "CHARACTER", "SUB", "UNISON", "LIVE", "MAP", "RANDOM", "PATTERN",
                                              "GLUE", "EQ", "SONG", "LINK", "BT AUDIO", "EUCLID", "KEYS"};
static const char *page_name(uint32_t page);
static uint32_t engine_shown(void);          /* (sound.c) */
static const char *drum_k3(uint32_t engine)   /* (0.61) a drum's CLICK page's K3, its third OSC byte: a snare's BODY,
                                               * HI HAT's CLEAN; 0, none (a kick's, RING HAT's) */
{
    return grav_drum_kind(engine) == 1 ? "BODY" : engine == GRAV_ENGINE_HI_HAT ? "CLEAN" : 0;
}

/* the controls by their names in plat.h, in its order */
static const char *const BTN_NAME[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                         "PLAY", "REC", "OCT-", "OCT+"};
