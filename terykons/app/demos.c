/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The demos (0.57): six patterns a new FM-1 starts with in 1..6, each another style and its own tempo (the song's as it
 * comes in, SEQ_PAT_TEMPO): DUB TECHNO a chord's stab and its echoes written into the steps, each quieter and darker,
 * dust, a sub, a pad the LFO moves (only the stab, the rim and the pad sent to the effect: ECHO turned up, they echo,
 * nothing else); HYPNOTIC TECHNO a kick swept down to its body, a rumble swelling after it, a vibraphone's motif in
 * threes through a band pass opening over the bars, a blip and its echoes, wood in sevens, the middle kept clear;
 * BREAKBEAT a break, a plucked DX bass over a held sub, a brassy lead its filter opening, a riser;
 * ELECTRO a robot's words answering a melody sung on vowels, an acid bass, an 808-like kit; HOUSE chords through a
 * resonant filter sweeping over the bars, a DX e-piano, bass and pad, the kick filtered away in the last bar;
 * AMBIENT long notes and slow envelopes. The first five give every note a sound of its own (a step's, a factory
 * preset's, its knobs locked over it): they sound as made whatever the tracks' own sounds are; their automation is
 * a lock on each note, a line from one value to another (demo_ramp). GLO's DEMOS puts those missing into the empty
 * patterns (patterns.c). Each is built here into a pattern from a few lines, a character a step. (A part of app.c,
 * included there in its order: one unit with the parts before it.) */

#define DEMOS 6u
static const char *const DEMO_NAME[DEMOS] = {"DUB TECHNO", "HYPNOTIC TECHNO", "BREAKBEAT", "ELECTRO", "HOUSE",
                                             "AMBIENT"};
static const char *const DEMO_SHOWS[DEMOS] = {"STEP ECHOES", "A RUMBLE", "A DX BASS", "ROBOT TALK",
                                              "SWEEPS", "LONG NOTES"};

#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static uint8_t demos_new = 0;            /* the simulator: a new FM-1 without them (its tests start empty);
                                          * "demos_new 1", then "power": as the FM-1 comes */
#else
#define demos_new 1
#endif

enum { TS1, TS2, TS3, TS4, TD1, TD2, TD3, TD4 };   /* the tracks */

/* a line of notes: '.' none, '-' the note before held a step longer, else a note, '0'..'9' then 'A'..'Z' that many
 * semitones above root */
static void demo_notes(seq_pattern_t *p, uint32_t t, uint32_t length, uint32_t root, uint32_t vel, const char *s)
{
    seq_track_t *k = &p->track[t];
    int32_t last = -1;
    k->length = (uint8_t)length;
    for (uint32_t i = 0; s[i] && i < SEQ_STEPS; i++) {
        const char c = s[i];
        if (c == '-' && last >= 0)
            k->step[last].len++;
        else if (c != '.' && c != '-') {
            seq_step_t *st = &k->step[i];
            st->on = 1;
            st->n = 1;
            st->note[0] = (uint8_t)(root + (uint32_t)(c <= '9' ? c - '0' : c - 'A' + 10));
            st->vel = (uint8_t)vel;
            st->len = 1;
            last = (int32_t)i;
        }
    }
}

/* a drum's line: 'X' a hit, 'x' a softer one, 'o' a ghost, '.' none */
static void demo_hits(seq_pattern_t *p, uint32_t t, uint32_t length, const char *s)
{
    seq_track_t *k = &p->track[t];
    k->length = (uint8_t)length;
    for (uint32_t i = 0; s[i] && i < SEQ_STEPS; i++)
        if (s[i] != '.') {
            k->step[i].on = 1;
            k->step[i].note[0] = DRUM_NOTE[t - TD1];
            k->step[i].vel = s[i] == 'X' ? 120u : s[i] == 'x' ? 85u : 50u;
        }
}

static uint32_t demo_value(char c) { return (uint32_t)(c <= '9' ? c - '0' : c - 'A' + 10) * 5u; }   /* '0' 0, 'K' 100 */

/* a knob's locks on the track's notes one after another, a character each ('0'..'9', 'A'..'K': 0, 5 .. 100; '.' none);
 * the last one on for the rest of them */
static void demo_locks(seq_pattern_t *p, uint32_t t, uint32_t param, const char *s)
{
    uint32_t j = 0;
    for (uint32_t i = 0; i < SEQ_STEPS; i++) {
        if (!p->track[t].step[i].on)
            continue;
        if (s[j] != '.')
            (void)seq_lock_set(p, t, i, param, (int32_t)demo_value(s[j]));
        if (s[j + 1u])
            j++;
    }
}

static void demo_envelope(seq_pattern_t *p, uint32_t t, const char *adr)   /* ATTACK, DECAY, RELEASE on every note */
{
    for (uint32_t i = 0; i < 3u; i++) {
        const char v[2] = {adr[i], 0};
        demo_locks(p, t, SEQ_LK_ATTACK + i, v);
    }
}

/* the track's note-th note (from 0) its own sound, a factory one (engine's id 0..3) */
static void demo_sound(seq_pattern_t *p, uint32_t t, uint32_t note, uint32_t engine, int32_t id)
{
    for (uint32_t i = 0; i < SEQ_STEPS; i++)
        if (p->track[t].step[i].on && !note--) {
            (void)seq_lock_set_sound(p, t, i, engine, id);
            return;
        }
}

/* every note of the track a sound of its own, a factory one; and a knob's lock, the same, on every note */
static void demo_voice(seq_pattern_t *p, uint32_t t, uint32_t engine, int32_t id)
{
    for (uint32_t i = 0; i < SEQ_STEPS; i++)
        if (p->track[t].step[i].on)
            (void)seq_lock_set_sound(p, t, i, engine, id);
}
static void demo_all(seq_pattern_t *p, uint32_t t, uint32_t param, int32_t value)
{
    for (uint32_t i = 0; i < SEQ_STEPS; i++)
        if (p->track[t].step[i].on)
            (void)seq_lock_set(p, t, i, param, value);
}
static void demo_one(seq_pattern_t *p, uint32_t t, uint32_t note, uint32_t param, int32_t value)   /* one note's */
{
    for (uint32_t i = 0; i < SEQ_STEPS; i++)
        if (p->track[t].step[i].on && !note--) {
            (void)seq_lock_set(p, t, i, param, value);
            return;
        }
}

/* the track's notes' velocities one after another, a character each ('0'..'K': 0 .. 100 % of 127); the last one on
 * for the rest of them */
static void demo_vel(seq_pattern_t *p, uint32_t t, const char *s)
{
    uint32_t j = 0;
    for (uint32_t i = 0; i < SEQ_STEPS; i++) {
        if (!p->track[t].step[i].on)
            continue;
        const uint32_t v = demo_value(s[j]) * 127u / 100u;
        p->track[t].step[i].vel = (uint8_t)(v ? v : 1u);
        if (s[j + 1u])
            j++;
    }
}

static uint32_t demo_count(const seq_pattern_t *p, uint32_t t)   /* the track's notes */
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < SEQ_STEPS; i++)
        n += p->track[t].step[i].on;
    return n;
}

/* a knob's locks on the track's notes from..to (from 0; past its last: to its last), a to b in a line: automation */
static void demo_ramp(seq_pattern_t *p, uint32_t t, uint32_t param, uint32_t from, uint32_t to, int32_t a, int32_t b)
{
    const uint32_t n = demo_count(p, t);
    if (to >= n)
        to = n - 1u;
    for (uint32_t k = from; k <= to && n; k++)
        demo_one(p, t, k, param, to > from ? a + (b - a) * (int32_t)(k - from) / (int32_t)(to - from) : a);
}

static void demo_tempo(seq_pattern_t *p, uint32_t bpm)   /* its own tempo, the song's when it comes in */
{
    p->flags |= SEQ_PAT_TEMPO;
    p->bpm = (uint16_t)bpm;
}

/* its own effect, the song's when it comes in (patterns.c): HALL's AMOUNT and TIME, ECHO's AMOUNT (at 1/8.) and
 * FEEDBACK; the rest as they come, DIGITAL */
static void demo_fx(seq_pattern_t *p, uint32_t hall, uint32_t time, uint32_t echo, uint32_t feedback)
{
    p->flags |= SEQ_PAT_FX;
    for (uint32_t i = 0; i < FX_N; i++)
        seq_pat_fx(p, i) = FX_DEFAULT[i];
    seq_pat_fx(p, FX_HALL) = (uint8_t)hall;
    seq_pat_fx(p, FX_HALL_TIME) = (uint8_t)time;
    seq_pat_fx(p, FX_ECHO) = (uint8_t)echo;
    seq_pat_fx(p, FX_FEEDBACK) = (uint8_t)feedback;
    seq_pat_fx(p, FX_N) = GRAV_FX_DIGITAL;
}

static void demo_build(uint32_t d, seq_pattern_t *p)
{
    seq_defaults(p);
    if (d == 0u) {                           /* DUB TECHNO, 120, D minor, a little swung: Dm9 stabbed off the beat, its
                                              * echoes written into the steps (a dotted eighth apart, each quieter,
                                              * the filter closing), a sub, dust, a grainy pad the LFO moves; the
                                              * stab, the rim and the pad sent to the effect, nothing else */
        demo_tempo(p, 120);
        demo_fx(p, 25, 50, 25, 45);
        p->swing = 55;
        demo_hits(p, TD1, 16, "x...x...x...x...");
        demo_voice(p, TD1, GRAV_ENGINE_BASS_DRUM, 2);          /* (VUHLEHIRSK: deep; rounder, shorter) */
        demo_all(p, TD1, SEQ_LK_OSC0, 35);
        demo_all(p, TD1, SEQ_LK_OSC1, 50);
        demo_all(p, TD1, SEQ_LK_SEND, 0);
        demo_hits(p, TD2, 16, "....x.......x...");
        demo_voice(p, TD2, GRAV_ENGINE_SYN_SNARE, 1);          /* (YAMPIL: tight, tuned up, a rim) */
        demo_all(p, TD2, SEQ_LK_TUNE, 64);
        demo_hits(p, TD3, 16, "oo.ooo.ooo.ooo.o");
        demo_voice(p, TD3, GRAV_ENGINE_HI_HAT, 1);             /* (ZARICHNE: closed) */
        demo_all(p, TD3, SEQ_LK_SEND, 0);
        demo_hits(p, TD4, 16, "..x...x...x...x.");
        demo_voice(p, TD4, GRAV_ENGINE_HI_HAT, 1);             /* (the same, opened) */
        demo_all(p, TD4, SEQ_LK_OSC1, 55);
        demo_all(p, TD4, SEQ_LK_SEND, 0);
        demo_notes(p, TS1, 32, 50, 127, "..0..0..0..0..0.......0..0..0..0");
        demo_vel(p, TS1, "KFB85KFB8");                         /* (the stab, then its echoes) */
        demo_voice(p, TS1, GRAV_ENGINE_CHORDS, 2);             /* (MARINKA: minor) */
        demo_all(p, TS1, SEQ_LK_OSC2, 50);                     /* (CHORD: m9) */
        demo_locks(p, TS1, SEQ_LK_CUTOFF, "CBA98CBA9");
        demo_all(p, TS1, SEQ_LK_RESONANCE, 45);
        demo_all(p, TS1, SEQ_LK_ENV_AMT, 65);
        demo_envelope(p, TS1, "033");
        demo_notes(p, TS2, 32, 38, 100, "0-----....0--...0-----....5--.3.");
        demo_voice(p, TS2, GRAV_ENGINE_VA_VCF, 1);             /* (SHAKHOVE: sub) */
        demo_envelope(p, TS2, "1K2");
        demo_all(p, TS2, SEQ_LK_SEND, 0);
        demo_notes(p, TS3, 64, 84, 60, "0---------------------------------------------------------------");
        demo_voice(p, TS3, GRAV_ENGINE_PARTICLE, 1);           /* (SOLEDAR: dust) */
        demo_envelope(p, TS3, "4K4");
        demo_all(p, TS3, SEQ_LK_SEND, 0);
        demo_all(p, TS3, SEQ_LK_VOL, 40);                      /* (its clicks far back) */
        demo_notes(p, TS4, 64, 50, 50, "0-------------------------------7-------------------------------");
        demo_voice(p, TS4, GRAV_ENGINE_GRAIN, 1);              /* (HRANITNE: low grain) */
        demo_envelope(p, TS4, "CKC");
        demo_all(p, TS4, SEQ_LK_LFO_RATE, 2);                  /* (its TIMBRE swaying, slowly) */
        demo_all(p, TS4, SEQ_LK_LFO_DEPTH, 25);
    } else if (d == 1u) {                    /* HYPNOTIC TECHNO, 132, A minor, few sounds, the middle kept clear: a deep
                                              * kick (its pitch swept from ~125 Hz down to ~50 Hz, its body held) and a
                                              * rumble swelling after it (dark noise); a vibraphone's motif of four
                                              * notes every three steps through a band pass sweeping up over the bars
                                              * (a DX patch); a blip a bar and its echoes written into the steps, each
                                              * quieter and darker, left and right; wood in sevens, a rim, clean hats
                                              * on the off beats, an open one once a bar; the kick and the rumble dry */
        demo_tempo(p, 132);
        demo_fx(p, 30, 40, 28, 43);
        p->swing = 52;
        demo_hits(p, TD1, 16, "X...X...X...X...");
        demo_voice(p, TD1, GRAV_ENGINE_SYN_KICK, 2);           /* (UKRAINSK: the digital kick, deep) */
        demo_all(p, TD1, SEQ_LK_OSC0, 50);                     /* (TONE) */
        demo_all(p, TD1, SEQ_LK_OSC1, 68);                     /* (DECAY: its body held ~100 ms) */
        demo_all(p, TD1, SEQ_LK_SHAPE0, 80);                   /* (PUNCH: its pitch from ~125 Hz) */
        demo_all(p, TD1, SEQ_LK_SHAPE1, 70);                   /* (SWEEP: down to its body in ~80 ms) */
        demo_all(p, TD1, SEQ_LK_SHAPE2, 30);                   /* (DRIVE) */
        demo_all(p, TD1, SEQ_LK_TUNE, 40);                     /* (G1, ~50 Hz) */
        demo_all(p, TD1, SEQ_LK_SEND, 0);
        demo_notes(p, TS2, 64, 33, 80, ".0--.0--.0--.0--.0--.0--.0--.0--.0--.0--.0--.0--.0--.0--.0--.0--");
        demo_voice(p, TS2, GRAV_ENGINE_NOISE, 1);              /* (VUHLEDAR: dark) */
        demo_envelope(p, TS2, "1.1");                          /* (swelling after the kick) */
        demo_ramp(p, TS2, SEQ_LK_CUTOFF, 0, 11, 26, 44);
        demo_ramp(p, TS2, SEQ_LK_CUTOFF, 12, 15, 44, 30);
        demo_all(p, TS2, SEQ_LK_VOL, 90);
        demo_all(p, TS2, SEQ_LK_SEND, 0);
        demo_notes(p, TS1, 64, 57, 115, "0..7..3..C..0..7..3..C..0..7..3..C..0..7..3..C..0..7..3..C..0..7");
        demo_vel(p, TS1, "KDGD");
        demo_voice(p, TS1, GRAV_ENGINE_SIX_OP_2, 1);           /* (a DX vibraphone: VIBE 1) */
        demo_all(p, TS1, SEQ_LK_OSC2, 57);
        demo_envelope(p, TS1, "0.2");
        demo_all(p, TS1, SEQ_LK_FLT_TYPE, 1);                  /* (band pass: thin, the middle clear) */
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 0, 15, 40, 70);
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 16, 21, 70, 45);
        demo_all(p, TS1, SEQ_LK_RESONANCE, 50);
        demo_all(p, TS1, SEQ_LK_PAN, 40);
        demo_notes(p, TS3, 64, 81, 110, "...7..7..7..7......3..3..3..3......7..7..7..7......A..A..A..A...");
        demo_vel(p, TS3, "KD94KD94KD94KD94");                  /* (the blip, then its echoes a dotted eighth apart) */
        demo_voice(p, TS3, GRAV_ENGINE_WAVESHAPING, 1);        /* (OLHYNKA: soft) */
        demo_locks(p, TS3, SEQ_LK_CUTOFF, "C964C964C964C964");
        demo_locks(p, TS3, SEQ_LK_PAN, "3G3G3G3G3G3G3G3G");    /* (left, right) */
        demo_envelope(p, TS3, "0.1");
        demo_notes(p, TS4, 7, 76, 80, "0..5..7");
        demo_voice(p, TS4, GRAV_ENGINE_MODAL, 1);              /* (LYMAN: wood) */
        demo_all(p, TS4, SEQ_LK_OSC0, 45);
        demo_envelope(p, TS4, "0.2");
        demo_all(p, TS4, SEQ_LK_PAN, 20);
        demo_hits(p, TD2, 16, "......x..x......");
        demo_voice(p, TD2, GRAV_ENGINE_SYN_SNARE, 1);          /* (YAMPIL: tight, a rim) */
        demo_all(p, TD2, SEQ_LK_TUNE, 78);
        demo_all(p, TD2, SEQ_LK_PAN, 76);
        demo_hits(p, TD3, 16, "o.X.o.X.o.X.o.X.");
        demo_voice(p, TD3, GRAV_ENGINE_RING_HAT, 1);           /* (ZHELANNE: closed, clean) */
        demo_all(p, TD3, SEQ_LK_SHAPE0, 20);                   /* (NOISE: metal more than noise) */
        demo_all(p, TD3, SEQ_LK_OSC0, 55);                     /* (TONE) */
        demo_all(p, TD3, SEQ_LK_OSC1, 28);
        demo_all(p, TD3, SEQ_LK_PAN, 66);
        demo_hits(p, TD4, 32, "..............x...............x.");
        demo_voice(p, TD4, GRAV_ENGINE_RING_HAT, 2);           /* (MANHUSH: open, once a bar) */
        demo_all(p, TD4, SEQ_LK_SHAPE0, 25);
        demo_all(p, TD4, SEQ_LK_OSC1, 40);
        demo_all(p, TD4, SEQ_LK_MIX_FLT, 40);
    } else if (d == 2u) {                    /* BREAKBEAT, 120, G minor, electro breaks: a break (a deep kick off the
                                              * grid, a snare and its ghosts, hats on the off sixteenths, an open one
                                              * every two bars); a plucked bass (a DX patch: MORHOL TB1) its riff
                                              * answered in the second and fourth bars, a sub held under it; a brassy
                                              * lead its filter opening over the four bars; a noise riser into the loop.
                                              * The kick, the bass and the sub dry */
        demo_tempo(p, 120);
        demo_fx(p, 30, 40, 28, 43);
        p->swing = 54;
        demo_hits(p, TD1, 32, "X.........X.X.....X.......X..x..");
        demo_voice(p, TD1, GRAV_ENGINE_BASS_DRUM, 2);          /* (VUHLEHIRSK: deep) */
        demo_all(p, TD1, SEQ_LK_OSC0, 60);                     /* (TONE) */
        demo_all(p, TD1, SEQ_LK_OSC1, 42);                     /* (DECAY: short, the bass after it) */
        demo_all(p, TD1, SEQ_LK_SHAPE0, 85);                   /* (PUNCH) */
        demo_all(p, TD1, SEQ_LK_SHAPE1, 75);                   /* (SWEEP) */
        demo_all(p, TD1, SEQ_LK_SHAPE2, 50);                   /* (DRIVE) */
        demo_all(p, TD1, SEQ_LK_SEND, 0);
        demo_hits(p, TD2, 32, "....X..o.o..X..o....X..o....X.o.");
        demo_voice(p, TD2, GRAV_ENGINE_SNARE_DRUM, 1);         /* (TORETSK: tight) */
        demo_all(p, TD2, SEQ_LK_OSC0, 30);                     /* (TONE: its body) */
        demo_all(p, TD2, SEQ_LK_OSC1, 45);                     /* (DECAY) */
        demo_all(p, TD2, SEQ_LK_SHAPE0, 45);                   /* (SNAPPY: less wire) */
        demo_all(p, TD2, SEQ_LK_SHAPE1, 40);                   /* (DRIVE) */
        demo_all(p, TD2, SEQ_LK_TUNE, 44);
        demo_all(p, TD2, SEQ_LK_MIX_FLT, 43);
        demo_all(p, TD2, SEQ_LK_SEND, 45);
        demo_hits(p, TD3, 16, ".o.x.o.x.o.x.o.X");
        demo_voice(p, TD3, GRAV_ENGINE_HI_HAT, 1);             /* (ZARICHNE: closed) */
        demo_all(p, TD3, SEQ_LK_OSC1, 25);                     /* (DECAY: short) */
        demo_all(p, TD3, SEQ_LK_MIX_FLT, 38);                  /* (dark) */
        demo_all(p, TD3, SEQ_LK_VOL, 65);
        demo_all(p, TD3, SEQ_LK_PAN, 76);
        demo_hits(p, TD4, 32, "..............................x.");
        demo_voice(p, TD4, GRAV_ENGINE_RING_HAT, 2);           /* (MANHUSH: open) */
        demo_all(p, TD4, SEQ_LK_MIX_FLT, 42);
        demo_all(p, TD4, SEQ_LK_PAN, 24);
        demo_notes(p, TS2, 64, 31, 100, "0..0.C..0..3.5..0..0.C..0..A.7.50..0.C..0..3.5..0..0.C..3..5.7.A");
        demo_voice(p, TS2, GRAV_ENGINE_SIX_OP_1, 1);           /* (a DX bass: MORHOL TB1) */
        demo_all(p, TS2, SEQ_LK_OSC2, 11);
        demo_envelope(p, TS2, "0.1");
        demo_all(p, TS2, SEQ_LK_SEND, 0);
        demo_notes(p, TS4, 64, 31, 127, "0---------------0---------------0---------------0---------------");
        demo_voice(p, TS4, GRAV_ENGINE_VA_VCF, 1);             /* (SHAKHOVE: sub) */
        demo_envelope(p, TS4, "1.1");
        demo_all(p, TS4, SEQ_LK_SEND, 0);
        demo_notes(p, TS1, 64, 55, 100, "..................7..7..A.7.5.3...................7..7..A.7.C-A-");
        demo_voice(p, TS1, GRAV_ENGINE_WAVESHAPING, 2);        /* (KRAMATORSK: brass) */
        demo_envelope(p, TS1, "0.1");
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 0, 99, 25, 65);       /* (the filter opening over the bars) */
        demo_all(p, TS1, SEQ_LK_RESONANCE, 45);
        demo_all(p, TS1, SEQ_LK_PAN, 70);
        demo_all(p, TS1, SEQ_LK_VOL, 85);
        demo_notes(p, TS3, 64, 48, 100, "................................................0123456789ABCDEF");
        demo_voice(p, TS3, GRAV_ENGINE_NOISE, 3);              /* (SNIZHNE: air) */
        demo_envelope(p, TS3, "0.1");
        demo_ramp(p, TS3, SEQ_LK_CUTOFF, 0, 15, 15, 60);
        demo_ramp(p, TS3, SEQ_LK_VOL, 0, 15, 25, 65);
        demo_all(p, TS3, SEQ_LK_PAN, 30);
    } else if (d == 3u) {                    /* ELECTRO, 126, E minor: an 808-like kick, a clap, hats, a cowbell; an
                                              * acid bass in octaves its filter (the engine's) moving; a robot's words
                                              * (SPEECH: ELECTRONIC, MACHINE, SYNTHESIZER, VOLTAGE) answering a melody
                                              * sung on vowels (SPEECH's formants, a vowel a note), bleeps and their
                                              * echo */
        demo_tempo(p, 126);
        demo_fx(p, 20, 35, 25, 35);
        p->swing = 54;
        demo_hits(p, TD1, 32, "X.....X...X.....X.....X..X..X...");
        demo_voice(p, TD1, GRAV_ENGINE_BASS_DRUM, 2);
        demo_all(p, TD1, SEQ_LK_OSC1, 80);                     /* (DECAY: a boom) */
        demo_all(p, TD1, SEQ_LK_TUNE, 42);
        demo_all(p, TD1, SEQ_LK_SEND, 0);
        demo_hits(p, TD2, 16, "....X.......X...");
        demo_voice(p, TD2, GRAV_ENGINE_SYN_SNARE, 2);          /* (KHRESTIVKA: a clap) */
        demo_all(p, TD2, SEQ_LK_VOL, 75);
        demo_hits(p, TD3, 16, "xoxoxoxoxoxoxoxo");
        demo_voice(p, TD3, GRAV_ENGINE_HI_HAT, 1);
        demo_all(p, TD3, SEQ_LK_MIX_FLT, 45);
        demo_hits(p, TD4, 16, "..X.......X..X..");
        demo_voice(p, TD4, GRAV_ENGINE_RING_HAT, 2);           /* (MANHUSH, tuned: a cowbell) */
        demo_all(p, TD4, SEQ_LK_TUNE, 70);
        demo_all(p, TD4, SEQ_LK_OSC1, 30);
        demo_all(p, TD4, SEQ_LK_PAN, 70);
        demo_notes(p, TS2, 32, 28, 110, "0..0..C.0..0.3.50..0..C.0..A.7.C");
        demo_voice(p, TS2, GRAV_ENGINE_VA_VCF, 2);             /* (AVDIIVKA: acid) */
        demo_locks(p, TS2, SEQ_LK_OSC0, "6789A98789AB9876");   /* (its filter: the engine's) */
        demo_envelope(p, TS2, "0.1");
        demo_all(p, TS2, SEQ_LK_SEND, 0);
        demo_notes(p, TS1, 64, 40, 110, "........0-------........0-------........0-------........0-------");
        demo_voice(p, TS1, GRAV_ENGINE_SPEECH, 3);             /* (SLOVIANSK: words) */
        demo_all(p, TS1, SEQ_LK_OSC2, 100);                    /* (the bank: the synthesizer's words) */
        demo_locks(p, TS1, SEQ_LK_OSC1, "5AHJ");               /* (ELECTRONIC, MACHINE, SYNTHESIZER, VOLTAGE) */
        demo_locks(p, TS1, SEQ_LK_OSC0, "6C");                 /* (the formants: a voice low, then high) */
        demo_envelope(p, TS1, "0.3");
        demo_notes(p, TS4, 64, 52, 100, "0-3-5-7-........A-7-5-3-........0-3-5-7-........C-A-7-5-........");
        demo_voice(p, TS4, GRAV_ENGINE_SPEECH, 2);             /* (HORLIVKA: formants) */
        demo_locks(p, TS4, SEQ_LK_OSC1, "28FC5AH3");           /* (a vowel a note) */
        demo_envelope(p, TS4, "0.2");
        demo_all(p, TS4, SEQ_LK_PAN, 40);
        demo_notes(p, TS3, 32, 64, 127, "......C..C............F..F..F...");
        demo_vel(p, TS3, "KC");                                /* (each answered by its echo) */
        demo_voice(p, TS3, GRAV_ENGINE_WAVETABLE, 3);          /* (CHASIV YAR) */
        demo_locks(p, TS3, SEQ_LK_CUTOFF, "FC");
        demo_all(p, TS3, SEQ_LK_RESONANCE, 35);
        demo_envelope(p, TS3, "0.1");
        demo_all(p, TS3, SEQ_LK_PAN, 65);
    } else if (d == 4u) {                    /* HOUSE, 122, F minor, swung: Fm9 Dbmaj9 Bbm11 Eb6/9 stabbed (CHORDS)
                                              * through a resonant filter opening over three bars, closing in the
                                              * fourth; a DX e-piano's melody, a DX bass, an M1 pad under them; the
                                              * kick filtered away in the last bar, the open hat brightening */
        demo_tempo(p, 122);
        demo_fx(p, 25, 45, 15, 35);
        p->swing = 56;
        demo_notes(p, TS1, 64, 46, 120, "..7..7....7..7....3..3....3..3....0..0....0..0....5..5....5..5.5");
        demo_voice(p, TS1, GRAV_ENGINE_CHORDS, 1);             /* (OLEKSANDRIVKA: open) */
        demo_locks(p, TS1, SEQ_LK_OSC2, "AAAAFFFFCCCCEEEEE");  /* (m9, M9, m11, 6/9) */
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 0, 12, 22, 74);       /* (the sweep) */
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 12, 16, 74, 36);
        demo_all(p, TS1, SEQ_LK_RESONANCE, 55);
        demo_all(p, TS1, SEQ_LK_ENV_AMT, 60);
        demo_envelope(p, TS1, "0.3");
        demo_notes(p, TS3, 64, 65, 72, "....0-..3-..5---....7-..5-..3-0-....0-..3-..5---....A-..8-..7---");
        demo_voice(p, TS3, GRAV_ENGINE_SIX_OP_2, 1);           /* (E.PIANO 1) */
        demo_envelope(p, TS3, "0.3");
        demo_all(p, TS3, SEQ_LK_PAN, 60);
        demo_notes(p, TS2, 64, 34, 120, "..7...7-..7..J....3...3-..3..7....0...0-..0..5....5...5-..5..A.7");
        demo_voice(p, TS2, GRAV_ENGINE_SIX_OP_1, 1);           /* (a DX bass: BASS 1) */
        demo_all(p, TS2, SEQ_LK_OSC2, 20);
        demo_envelope(p, TS2, "0.1");
        demo_all(p, TS2, SEQ_LK_SEND, 0);
        demo_notes(p, TS4, 64, 46, 55, "7---------------3---------------0---------------5---------------");
        demo_voice(p, TS4, GRAV_ENGINE_SIX_OP_3, 1);           /* (M1 PADS) */
        demo_all(p, TS4, SEQ_LK_OSC2, 35);
        demo_envelope(p, TS4, "6.8");
        demo_all(p, TS4, SEQ_LK_CUTOFF, 50);
        demo_hits(p, TD1, 64, "X...X...X...X...X...X...X...X...X...X...X...X...X...X...X...X...");
        demo_voice(p, TD1, GRAV_ENGINE_BASS_DRUM, 2);          /* (VUHLEHIRSK: deep) */
        demo_all(p, TD1, SEQ_LK_OSC1, 45);
        demo_locks(p, TD1, SEQ_LK_MIX_FLT, "AAAAAAAAAAAACDEF");   /* (the last bar: high passed away) */
        demo_all(p, TD1, SEQ_LK_SEND, 0);
        demo_hits(p, TD2, 16, "....x.......x...");
        demo_voice(p, TD2, GRAV_ENGINE_SYN_SNARE, 2);          /* (KHRESTIVKA: a clap) */
        demo_hits(p, TD3, 16, "oxooox.oox.ooxoo");
        demo_voice(p, TD3, GRAV_ENGINE_HI_HAT, 1);             /* (a shaker) */
        demo_all(p, TD3, SEQ_LK_OSC0, 35);
        demo_all(p, TD3, SEQ_LK_MIX_FLT, 42);
        demo_hits(p, TD4, 64, "..o...o...o...o...o...o...o...o...o...o...o...o...o...o...o...o.");
        demo_voice(p, TD4, GRAV_ENGINE_HI_HAT, 2);             /* (PAVLOPIL: open) */
        demo_ramp(p, TD4, SEQ_LK_MIX_FLT, 0, 15, 28, 50);      /* (dark to open) */
        demo_all(p, TD4, SEQ_LK_SEND, 0);
    } else {                                 /* AMBIENT, 120, D major, no drums: long notes, slow envelopes; the
                                              * melody's
                                              * notes on STRING, three of them a sound of their own (glass, a bell),
                                              * S1 a STRING MACHINE's */
        demo_tempo(p, 120);
        demo_fx(p, 45, 70, 25, 50);
        demo_notes(p, TS3, 64, 47, 110, "3-------------------------------0-------------------------------");
        demo_locks(p, TS3, SEQ_LK_OSC2, "FA");                /* (M9, m9) */
        demo_locks(p, TS3, SEQ_LK_OSC0, "8");
        demo_locks(p, TS3, SEQ_LK_OSC1, "6");
        demo_envelope(p, TS3, "CKA");
        demo_notes(p, TS2, 64, 35, 80, "3-------------------------------0-------------------------------");
        demo_locks(p, TS2, SEQ_LK_OSC0, "4");
        demo_envelope(p, TS2, "8KA");
        demo_notes(p, TS1, 64, 57, 110, "0---------------------------------------------------------------");
        demo_sound(p, TS1, 0, GRAV_ENGINE_STRING_MACHINE, 1);  /* (SEREBRIANKA: soft) */
        demo_envelope(p, TS1, "KKK");
        demo_notes(p, TS4, 64, 62, 60, "4-....7-..2-....0---......9-..7.C-....9-..7-....4---....2-....0.");
        demo_sound(p, TS4, 4, GRAV_ENGINE_MODAL, 3);           /* (KOSTIANTYNIVKA: glass) */
        demo_sound(p, TS4, 6, GRAV_ENGINE_FM, 1);              /* (SVIATOHIRSK: a bell) */
        demo_sound(p, TS4, 9, GRAV_ENGINE_MODAL, 3);
        demo_envelope(p, TS4, "0AC");
    }
}

/* a pattern's sum (FNV-1a) of what a demo sets: its swing, steps and locks (not the tempo it was saved with); a pattern
 * with a demo's sum is that demo, untouched */
static uint32_t demo_sum_of(const seq_pattern_t *p)
{
    uint32_t h = 2166136261u ^ p->swing;
    const uint8_t *b = (const uint8_t *)p->track;
    for (uint32_t i = 0; i < sizeof p->track; i++)
        h = (h ^ b[i]) * 16777619u;
    b = (const uint8_t *)p->lock;
    for (uint32_t i = 0; i < (uint32_t)(p->nlocks < SEQ_LOCKS ? p->nlocks : SEQ_LOCKS) * sizeof p->lock[0]; i++)
        h = (h ^ b[i]) * 16777619u;
    return h ^ p->nlocks;
}

static uint32_t demo_sum[DEMOS];         /* each demo's, at power-on (app_init: undo_pat its room, no undo yet) */
static void demos_init(void)
{
    for (uint32_t d = 0; d < DEMOS; d++) {
        demo_build(d, &undo_pat);
        demo_sum[d] = demo_sum_of(&undo_pat);
    }
}
