/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The demos (0.57): six patterns a new FM-1 starts with in 1..6, each another style and its own tempo (the song's as it
 * comes in, SEQ_PAT_TEMPO): DUB TECHNO a chord's stab and its echoes written into the steps, each quieter and darker,
 * dust, a sub, a pad the LFO moves (only the stab, the rim and the pad sent to the effect: ECHO turned up, they echo,
 * nothing else); HYPNOTIC TECHNO a kick swept down to its body, a rumble swelling after it, a vibraphone's motif in
 * threes through a band pass opening over the bars, a blip and its echoes, wood in sevens, the middle kept clear;
 * BREAKBEAT a break, a plucked DX bass over a held sub, a brassy lead its filter opening, a riser;
 * ELECTRO two robots' words changing with the rounds (their conditions; 0.64: Terykons' own among them, UKRAINE WIN,
 * GRAVCODE DEVELOPMENT), vowels stabbed, an FM bass, an 808-like kit;
 * HOUSE chords through a resonant filter sweeping over the bars, a phase distortion bass, a DX e-piano, a string
 * machine high passed, its filter gliding (SLIDE); AMBIENT long notes and slow envelopes. The first five take none of
 * the tracks' own sounds: they sound as made whatever those are. The first three give every note a sound of its own
 * (a step's, a factory preset's, its knobs locked over it); ELECTRO and HOUSE give a track a sound and its knobs for
 * the whole pattern, a lock each (SEQ_STEP_ALL). Their automation is a lock on each note, a line from one value to
 * another (demo_ramp). GLO's DEMOS puts those missing into the empty patterns (patterns.c). Each is built here into
 * a pattern from a few lines, a character a step. (A part of app.c, included there in its order: one unit with the
 * parts before it.) */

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
enum { COND_1_2 = SEQ_COND_RATIO, COND_2_2, COND_4_4 = SEQ_COND_RATIO + 8u };   /* a step's condition: the A-th
                                                                                      * of every B rounds */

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

/* the track's sound for the whole pattern, a factory one, and a knob's lock on every step of it (SEQ_STEP_ALL: one
 * lock each, a note's own over it) */
static void demo_track(seq_pattern_t *p, uint32_t t, uint32_t engine, int32_t id)
{
    (void)seq_lock_set_sound(p, t, SEQ_STEP_ALL, engine, id);
}
static void demo_whole(seq_pattern_t *p, uint32_t t, uint32_t param, int32_t value)
{
    (void)seq_lock_set(p, t, SEQ_STEP_ALL, param, value);
}

/* (0.64) a word of Terykons' own (SPEECH's SHEVCHENKO, its WORD BANK 6: UKRAINE, WIN, GRAVCODE, DEVELOPMENT) at a step
 * of its own, held len steps, note semitones above root; on the rounds its condition says, the line's notes not
 * playing then (a step whose condition fails plays nothing, the note before held its own length) */
static void demo_word(seq_pattern_t *p, uint32_t t, uint32_t step, uint32_t len, uint32_t note, uint32_t word,
                      uint32_t cond)
{
    seq_step_t *st = &p->track[t].step[step];
    st->on = 1;
    st->n = 1;
    st->note[0] = (uint8_t)note;
    st->vel = 110;
    st->len = (uint8_t)len;
    (void)seq_lock_set_sound(p, t, step, GRAV_ENGINE_SPEECH, PRESET_WORDS);
    (void)seq_lock_set(p, t, step, SEQ_LK_OSC1, (int32_t)(word * 25u + 10u));   /* (MORPH: the word, a quarter each) */
    (void)seq_lock_set(p, t, step, SEQ_LK_COND, (int32_t)cond);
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
    } else if (d == 3u) {                    /* ELECTRO, 124, F sharp minor, straight: an 808's kick off the beat, the
                                              * bar's first a boom, a snare on two and four, clean hats, a rim; an FM
                                              * bass in octaves, dry; two robots' words (SPEECH): a low one's
                                              * UKRAINE ... WIN in the first bar of a round, GRAVCODE DEVELOPMENT in
                                              * the next's (0.64: Terykons' own), its ELECTRONIC every round, its
                                              * MACHINE one round and a high one's SYNTHESIZER the other (their
                                              * conditions), DIGITAL after them; vowels
                                              * stabbed through a band pass, a bell's bleeps and their echo. A track's
                                              * sound and its knobs: a lock each for the whole pattern (demo_track,
                                              * demo_whole) */
        demo_tempo(p, 124);
        demo_fx(p, 22, 35, 32, 40);
        p->swing = 50;
        demo_hits(p, TD1, 32, "X.....X...X.....X.....X..X...x..");
        demo_track(p, TD1, GRAV_ENGINE_BASS_DRUM, 2);          /* (VUHLEHIRSK: deep, an 808's) */
        demo_whole(p, TD1, SEQ_LK_TUNE, 38);                   /* (F sharp, 46 Hz) */
        demo_locks(p, TD1, SEQ_LK_OSC1, "FBBFBBB");            /* (DECAY: a boom on the bar's first, the rest short) */
        demo_whole(p, TD1, SEQ_LK_SHAPE2, 20);                 /* (DRIVE) */
        demo_whole(p, TD1, SEQ_LK_CLICK, 40);
        demo_whole(p, TD1, SEQ_LK_COLOR, 50);
        demo_whole(p, TD1, SEQ_LK_SEND, 0);
        demo_hits(p, TD2, 32, "....X.......X.......X.......X..o");
        demo_track(p, TD2, GRAV_ENGINE_SNARE_DRUM, 1);         /* (TORETSK: tight) */
        demo_whole(p, TD2, SEQ_LK_OSC2, 50);                   /* (BODY) */
        demo_whole(p, TD2, SEQ_LK_SEND, 35);
        demo_hits(p, TD3, 16, "xoxoxoxoxoxoxoxo");
        demo_track(p, TD3, GRAV_ENGINE_HI_HAT, 1);             /* (ZARICHNE: closed) */
        demo_whole(p, TD3, SEQ_LK_OSC0, 85);                   /* (TONE) */
        demo_whole(p, TD3, SEQ_LK_OSC1, 22);                   /* (DECAY: a tick) */
        demo_whole(p, TD3, SEQ_LK_OSC2, 100);                  /* (CLEAN) */
        demo_whole(p, TD3, SEQ_LK_PAN, 70);
        demo_whole(p, TD3, SEQ_LK_SEND, 0);
        demo_hits(p, TD4, 32, "...x...x......x....x.......x..x.");
        demo_track(p, TD4, GRAV_ENGINE_SYN_SNARE, 1);          /* (YAMPIL, tuned up: a rim) */
        demo_whole(p, TD4, SEQ_LK_TUNE, 66);
        demo_whole(p, TD4, SEQ_LK_MIX_FLT, 44);                /* (its top off) */
        demo_whole(p, TD4, SEQ_LK_VOL, 80);
        demo_whole(p, TD4, SEQ_LK_PAN, 25);
        demo_whole(p, TD4, SEQ_LK_SEND, 60);
        demo_notes(p, TS2, 64, 30, 127, "..00.C.00..C.0AC..00.C.0..0C..A7..00.C.00..C.0AC..00.C.0..0C.357");
        demo_track(p, TS2, GRAV_ENGINE_FM, 2);                 /* (SHAKHTARSK: an FM bass, round) */
        demo_whole(p, TS2, SEQ_LK_ATTACK, 0);
        demo_whole(p, TS2, SEQ_LK_RELEASE, 1);
        demo_whole(p, TS2, SEQ_LK_SEND, 0);
        demo_notes(p, TS1, 64, 42, 110, "................0---------..........7-----------0-------5-------");
        demo_track(p, TS1, GRAV_ENGINE_SPEECH, 3);             /* (SLOVIANSK: words) */
        demo_whole(p, TS1, SEQ_LK_OSC2, 100);                  /* (the bank: the synthesizer's words) */
        demo_locks(p, TS1, SEQ_LK_OSC1, "5HA4");               /* (ELECTRONIC, SYNTHESIZER, MACHINE, DIGITAL) */
        demo_whole(p, TS1, SEQ_LK_OSC0, 40);                   /* (SPECIES: a large robot) */
        demo_one(p, TS1, 1, SEQ_LK_OSC0, 70);                  /* (and a small one, every other round) */
        demo_one(p, TS1, 1, SEQ_LK_COND, COND_2_2);
        demo_one(p, TS1, 2, SEQ_LK_COND, COND_1_2);
        demo_whole(p, TS1, SEQ_LK_ATTACK, 0);
        demo_whole(p, TS1, SEQ_LK_RELEASE, 5);
        demo_whole(p, TS1, SEQ_LK_CUTOFF, 78);
        demo_whole(p, TS1, SEQ_LK_VOL, 75);
        demo_whole(p, TS1, SEQ_LK_SEND, 45);
        demo_word(p, TS1, 0, 8, 42, 0, COND_1_2);              /* (0.64) the first bar's, UKRAINE ... WIN on a */
        demo_word(p, TS1, 12, 4, 49, 1, COND_1_2);             /* round, GRAVCODE DEVELOPMENT on the next */
        demo_word(p, TS1, 2, 6, 47, 2, COND_2_2);
        demo_word(p, TS1, 8, 8, 42, 3, COND_2_2);
        demo_notes(p, TS4, 32, 54, 100, ".......7-.....5-.......A-..7-...");
        demo_track(p, TS4, GRAV_ENGINE_SPEECH, 2);             /* (HORLIVKA: formants) */
        demo_locks(p, TS4, SEQ_LK_OSC1, "28FC");               /* (a vowel a note) */
        demo_whole(p, TS4, SEQ_LK_ATTACK, 0);
        demo_whole(p, TS4, SEQ_LK_RELEASE, 2);
        demo_whole(p, TS4, SEQ_LK_FLT_TYPE, 1);                /* (band pass) */
        demo_whole(p, TS4, SEQ_LK_CUTOFF, 60);
        demo_whole(p, TS4, SEQ_LK_RESONANCE, 15);
        demo_whole(p, TS4, SEQ_LK_PAN, 28);
        demo_whole(p, TS4, SEQ_LK_SEND, 50);
        demo_notes(p, TS3, 64, 78, 127, "..........................0..7............................7..0..");
        demo_track(p, TS3, GRAV_ENGINE_FM, 1);                 /* (SVIATOHIRSK: a sine bell) */
        demo_whole(p, TS3, SEQ_LK_ATTACK, 0);
        demo_whole(p, TS3, SEQ_LK_RANGE, 1);                   /* (SHORT) */
        demo_whole(p, TS3, SEQ_LK_DECAY, 70);
        demo_whole(p, TS3, SEQ_LK_SUSTAIN, 0);
        demo_whole(p, TS3, SEQ_LK_CURVE, 1);
        demo_whole(p, TS3, SEQ_LK_PAN, 74);
        demo_whole(p, TS3, SEQ_LK_SEND, 70);
    } else if (d == 4u) {                    /* HOUSE, 126, C minor, swung: Cm9 Abmaj9 Fm11 Gm7 stabbed (CHORDS) left
                                              * and right through a resonant filter opening over three bars, closing
                                              * in the fourth, a hard stab brighter (VEL); a phase distortion bass, its
                                              * AMOUNT up in the last bar; a DX e-piano's phrase, its answer every
                                              * other round; a string machine's fifths high passed, the filter gliding
                                              * (SLIDE) up over three bars and down in the fourth; a kick on every
                                              * beat, a clap and its fill every fourth bar, a closed hat, an open one
                                              * off the beat brightening. The four synth tracks: four engines, none
                                              * alike */
        demo_tempo(p, 126);
        demo_fx(p, 28, 45, 18, 35);
        p->swing = 56;
        demo_hits(p, TD1, 64, "X...X...X...X...X...X...X...X...X...X...X...X...X...X...X...X..x");
        demo_track(p, TD1, GRAV_ENGINE_BASS_DRUM, 2);          /* (VUHLEHIRSK: deep) */
        demo_whole(p, TD1, SEQ_LK_TUNE, 40);                   /* (G, 49 Hz) */
        demo_whole(p, TD1, SEQ_LK_OSC1, 48);                   /* (DECAY) */
        demo_whole(p, TD1, SEQ_LK_SHAPE0, 60);                 /* (PUNCH) */
        demo_whole(p, TD1, SEQ_LK_SHAPE2, 25);                 /* (DRIVE) */
        demo_whole(p, TD1, SEQ_LK_CLICK, 35);
        demo_whole(p, TD1, SEQ_LK_COLOR, 45);
        demo_whole(p, TD1, SEQ_LK_SEND, 0);
        demo_hits(p, TD2, 16, "....X.......Xo.o");
        demo_track(p, TD2, GRAV_ENGINE_SYN_SNARE, 2);          /* (KHRESTIVKA: a clap, darker) */
        demo_whole(p, TD2, SEQ_LK_OSC0, 50);
        demo_one(p, TD2, 2, SEQ_LK_COND, COND_4_4);            /* (its fill: every fourth bar) */
        demo_one(p, TD2, 3, SEQ_LK_COND, COND_4_4);
        demo_whole(p, TD2, SEQ_LK_VOL, 55);
        demo_whole(p, TD2, SEQ_LK_SEND, 45);
        demo_hits(p, TD3, 16, "xo.xxo.xxo.xxo.x");
        demo_track(p, TD3, GRAV_ENGINE_HI_HAT, 1);             /* (ZARICHNE: closed) */
        demo_whole(p, TD3, SEQ_LK_OSC0, 80);                   /* (TONE) */
        demo_whole(p, TD3, SEQ_LK_OSC1, 15);                   /* (DECAY) */
        demo_whole(p, TD3, SEQ_LK_OSC2, 100);                  /* (CLEAN) */
        demo_whole(p, TD3, SEQ_LK_VOL, 70);
        demo_whole(p, TD3, SEQ_LK_PAN, 32);
        demo_whole(p, TD3, SEQ_LK_SEND, 0);
        demo_hits(p, TD4, 64, "..x...x...x...x...x...x...x...x...x...x...x...x...x...x...x...x.");
        demo_track(p, TD4, GRAV_ENGINE_HI_HAT, 2);             /* (PAVLOPIL: open) */
        demo_whole(p, TD4, SEQ_LK_OSC1, 40);
        demo_whole(p, TD4, SEQ_LK_OSC2, 100);                  /* (CLEAN) */
        demo_ramp(p, TD4, SEQ_LK_MIX_FLT, 0, 15, 34, 50);      /* (dark to open) */
        demo_whole(p, TD4, SEQ_LK_VOL, 60);
        demo_whole(p, TD4, SEQ_LK_PAN, 68);
        demo_whole(p, TD4, SEQ_LK_SEND, 20);
        demo_notes(p, TS1, 64, 53, 115, "..7-.7-...7-.7-...3-.3-...3-.3-...0-.0-...0-.0-...2-.2-...2-.2-2");
        demo_track(p, TS1, GRAV_ENGINE_CHORDS, 2);             /* (MARINKA) */
        demo_whole(p, TS1, SEQ_LK_OSC1, 45);                   /* (WAVE) */
        demo_locks(p, TS1, SEQ_LK_OSC2, "AAAAGGGGCCCC88888");  /* (m9, M9, m11, m7) */
        demo_vel(p, TS1, "KFKFKFKFKFKFKFKFK");                 /* (hard, soft) */
        demo_whole(p, TS1, SEQ_LK_VEL, 35);                    /* (the hard ones brighter) */
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 0, 11, 46, 84);       /* (the sweep) */
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 12, 16, 84, 52);
        demo_whole(p, TS1, SEQ_LK_RESONANCE, 40);
        demo_whole(p, TS1, SEQ_LK_ENV_AMT, 62);
        demo_whole(p, TS1, SEQ_LK_ATTACK, 0);
        demo_whole(p, TS1, SEQ_LK_DECAY, 12);
        demo_whole(p, TS1, SEQ_LK_SUSTAIN, 0);
        demo_whole(p, TS1, SEQ_LK_RELEASE, 3);
        demo_locks(p, TS1, SEQ_LK_PAN, "7D7D7D7D7D7D7D7D7");   /* (left, right) */
        demo_whole(p, TS1, SEQ_LK_VOL, 90);
        demo_whole(p, TS1, SEQ_LK_SEND, 70);
        demo_notes(p, TS2, 64, 24, 120, "..C...C-..C..O.C..8...8-..8..K.8..5...5-..5..H.5..7...7-..7..J.A");
        demo_track(p, TS2, GRAV_ENGINE_PHASE_DISTORTION, 1);   /* (NOVOHRODIVKA: round) */
        demo_whole(p, TS2, SEQ_LK_OSC0, 27);                   /* (AMOUNT) */
        demo_ramp(p, TS2, SEQ_LK_OSC0, 15, 19, 27, 50);        /* (the last bar: growling up) */
        demo_whole(p, TS2, SEQ_LK_ATTACK, 0);
        demo_whole(p, TS2, SEQ_LK_RELEASE, 2);
        demo_whole(p, TS2, SEQ_LK_VOL, 86);
        demo_whole(p, TS2, SEQ_LK_SEND, 0);
        demo_notes(p, TS3, 64, 72, 80, "......7..A..C---......A..7..3---......8..7..5---......7..A..2---");
        demo_track(p, TS3, GRAV_ENGINE_SIX_OP_2, 1);           /* (YASYNUVATA: E.PIANO 1) */
        for (uint32_t i = 6; i < 12u; i++)                     /* (its answer: every other round) */
            demo_one(p, TS3, i, SEQ_LK_COND, COND_2_2);
        demo_whole(p, TS3, SEQ_LK_ATTACK, 0);
        demo_whole(p, TS3, SEQ_LK_RELEASE, 8);
        demo_locks(p, TS3, SEQ_LK_PAN, "4G4G4G4G4G4G");        /* (left, right) */
        demo_whole(p, TS3, SEQ_LK_VOL, 75);
        demo_whole(p, TS3, SEQ_LK_SEND, 55);
        demo_notes(p, TS4, 64, 53, 60, "7---------------3---------------0---------------2---------------");
        demo_track(p, TS4, GRAV_ENGINE_STRING_MACHINE, 2);     /* (NIU-YORK: an ensemble) */
        demo_whole(p, TS4, SEQ_LK_OSC2, 10);                   /* (CHORD: fifths, whatever the bar's chord) */
        demo_whole(p, TS4, SEQ_LK_FLT_TYPE, 2);                /* (high pass) */
        demo_whole(p, TS4, SEQ_LK_RESONANCE, 25);
        demo_locks(p, TS4, SEQ_LK_CUTOFF, "ACG9");             /* (where each bar's glide arrives) */
        demo_all(p, TS4, SEQ_LK_SLIDE, 16);                    /* (a bar long) */
        demo_whole(p, TS4, SEQ_LK_ATTACK, 12);
        demo_whole(p, TS4, SEQ_LK_RELEASE, 20);
        demo_whole(p, TS4, SEQ_LK_VOL, 66);
        demo_whole(p, TS4, SEQ_LK_SEND, 80);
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
