/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Eight arrangements. The pattern owns its sounds and sends. MASTER stays global. */
#define DEMOS 8u
_Static_assert(DEMOS <= 8u, "demo_want is a byte");
static const char *const DEMO_NAME[DEMOS] = {
    "DUB TECHNO", "HYPNOTIC TECHNO", "BREAKBEAT", "ELECTRO", "CLUB", "AMBIENT", "INDUSTRIAL", "HARD TECHNO"
};
static const char *const DEMO_SHOWS[DEMOS] = {
    "AFTERGLOW", "ORBIT", "SPLICE", "RELAY", "UPDRAFT", "FIRST LIGHT", "FOUNDRY", "REDLINE"
};

#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static uint8_t demos_new = 0;            /* the simulator: a new FM-1 without them (its tests start empty);
                                          * "demos_new 1", then "power": as the FM-1 comes */
#else
#define demos_new 1
#endif

enum { TS1, TS2, TS3, TS4, TD1, TD2, TD3, TD4 };   /* the tracks */
enum { COND_2_2 = SEQ_COND_RATIO + 1u };   /* second of two passes */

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

/* C, W and I are the Three banks. The second hat of each pair is open.
 * Lines shorter than four bars loop independently. */
enum { C_BANK = PRESET_CLUB, W_BANK, I_BANK };
static void demo_lane(seq_pattern_t *p, uint32_t track, uint32_t engine, int bank,
                      int level, int send, int pan, uint32_t root, uint32_t velocity, const char *line)
{
    uint32_t length = 0;
    while (length < SEQ_STEPS && line[length]) length++;
    if (track >= TD1)
        demo_hits(p, track, length, line);
    else
        demo_notes(p, track, length, root, velocity, line);
    demo_track(p, track, engine, bank);
    demo_whole(p, track, SEQ_LK_VOL, level);
    demo_whole(p, track, SEQ_LK_SEND, send);
    demo_whole(p, track, SEQ_LK_PAN, pan);
}

static void demo_build(uint32_t d, seq_pattern_t *p)
{
    seq_defaults(p);
    if (d == 0u) {   /* Afterglow: D minor, answered by a distant electric piano */
        demo_tempo(p, 120);
        p->swing = 55;
        demo_fx(p, 25, 50, 25, 45);
        demo_lane(p, TS1, GRAV_ENGINE_CHORDS, W_BANK, 91, 86, 40, 50, 112,
                  "...0-.....0....." "......0--......." "...5-.....5....." "..3-.....0-.....");
        demo_lane(p, TS2, GRAV_ENGINE_VA_VCF, W_BANK, 96, 0, 50, 26, 116,
                  "..0--.0....C..0-" "..0--.0..3...7.." "..5--.5....C..5-" "..3-..3...7..C..");
        demo_lane(p, TS3, GRAV_ENGINE_SIX_OP_2, W_BANK, 78, 72, 65, 62, 96,
                  ".........7..A---" ".............3.." ".......C--..A..." "....7--......0--");
        demo_lane(p, TS4, GRAV_ENGINE_SWARM, W_BANK, 58, 53, 48, 50, 86,
                  "0---------------" "----------------" "5---------------" "3---------------");
        demo_lane(p, TD1, GRAV_ENGINE_BASS_DRUM, W_BANK, 98, 0, 50, 0, 0,
                  "X...X...X...X..." "X...X...X...X..o");
        demo_lane(p, TD2, GRAV_ENGINE_SYN_SNARE, W_BANK, 68, 67, 62, 0, 0,
                  "....x.......x..." "....x....o..x...");
        demo_lane(p, TD3, GRAV_ENGINE_HI_HAT, W_BANK, 79, 18, 35, 0, 0,
                  "..x...x...x..o.x" "..x..ox...x...x.");
        demo_lane(p, TD4, GRAV_ENGINE_HI_HAT, W_BANK + 3, 70, 45, 70, 0, 0,
                  "..............x." "......x.........");
        demo_vel(p, TS1, "K9HI9IK");
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 0, 4, 49, 86);
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 5, 6, 71, 46);
        demo_one(p, TS3, 4, SEQ_LK_COND, COND_2_2);
    } else if (d == 1u) {   /* Orbit: 15 against 16, a second pulse in sevens */
        demo_tempo(p, 132);
        p->swing = 52;
        demo_fx(p, 30, 40, 28, 43);
        demo_lane(p, TS1, GRAV_ENGINE_SIX_OP_2, C_BANK, 80, 54, 57, 60, 101,
                  "0..7..3..A..7..");
        demo_lane(p, TS2, GRAV_ENGINE_PHASE_DISTORTION, C_BANK, 96, 0, 50, 24, 117,
                  ".0-..00..0-..07." ".0-..03..0-..0A." ".0-..00..0-..07." ".0-..0A..07..03.");
        demo_lane(p, TS3, GRAV_ENGINE_STRING, W_BANK, 70, 61, 25, 60, 97,
                  "..C..7.");
        demo_lane(p, TS4, GRAV_ENGINE_SWARM, C_BANK, 64, 57, 66, 48, 94,
                  "......0---......" "..........3---.." "......7---......" "..A---....7---..");
        demo_lane(p, TD1, GRAV_ENGINE_SYN_KICK, C_BANK, 99, 0, 50, 0, 0,
                  "X...X...X...X...");
        demo_lane(p, TD2, GRAV_ENGINE_SYN_SNARE, W_BANK, 66, 32, 55, 0, 0,
                  "....x.......x..o");
        demo_lane(p, TD3, GRAV_ENGINE_RING_HAT, C_BANK, 73, 15, 30, 0, 0,
                  "x.ox..x.x.ox..x.");
        demo_lane(p, TD4, GRAV_ENGINE_RING_HAT, W_BANK + 3, 72, 20, 72, 0, 0,
                  "..x...x...x...x.");
        demo_ramp(p, TS2, SEQ_LK_CUTOFF, 0, 16, 44, 83);
        demo_ramp(p, TS2, SEQ_LK_CUTOFF, 17, 99, 83, 47);
        demo_locks(p, TS1, SEQ_LK_PAN, "5F6E8");
    } else if (d == 2u) {   /* Splice: broken kick and ghost snares, a bass pickup into bar four */
        demo_tempo(p, 120);
        p->swing = 57;
        demo_fx(p, 30, 40, 28, 43);
        demo_lane(p, TS1, GRAV_ENGINE_WAVESHAPING, C_BANK, 79, 31, 41, 53, 103,
                  ".........3.5-7.." "..C---....7.5..." ".........3.5-A.." "..C--..F..CA75..");
        demo_lane(p, TS2, GRAV_ENGINE_SIX_OP_1, C_BANK, 98, 0, 50, 29, 119,
                  "0--...0.C..0..3." "..0.0--...7..A7." "0--...0.C..0...3" "..5..5..7.A..C..");
        demo_lane(p, TS3, GRAV_ENGINE_CHORDS, C_BANK, 76, 57, 62, 53, 102,
                  "..0-.........0.." ".......0........" "..0-.........3.." ".....5....7-....");
        demo_lane(p, TS4, GRAV_ENGINE_PARTICLE, I_BANK, 54, 50, 28, 69, 87,
                  "..............0." "...7.......0...." "..............0." "......7..7.0.0.C");
        demo_lane(p, TD1, GRAV_ENGINE_BASS_DRUM, C_BANK, 99, 0, 50, 0, 0,
                  "X.....X.X..x...." "..X..x....X..X.." "X.....X.X..x...x" "..X.....X.X..xx.");
        demo_lane(p, TD2, GRAV_ENGINE_SNARE_DRUM, I_BANK, 89, 28, 50, 0, 0,
                  "....X..o....X.o." ".o..X....o..X..o" "....X..o....X..." "....X..o...oX.xx");
        demo_lane(p, TD3, GRAV_ENGINE_HI_HAT, C_BANK, 79, 12, 35, 0, 0,
                  "x.oxx.oxx.oxx.xo" "xo.xx.oxxo.xx.oo");
        demo_lane(p, TD4, GRAV_ENGINE_RING_HAT, C_BANK + 3, 64, 42, 69, 0, 0,
                  "..x.......x....." "......x.......x.");
        demo_locks(p, TD2, SEQ_LK_OSC1, "E6G5");
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 6, 99, 45, 89);
        demo_one(p, TS4, 0, SEQ_LK_COND, COND_2_2);
    } else if (d == 3u) {   /* Relay: alternating robot phrases over a syncopated pulse */
        demo_tempo(p, 126);
        p->swing = 51;
        demo_fx(p, 18, 34, 29, 38);
        demo_lane(p, TS1, GRAV_ENGINE_SPEECH, C_BANK, 84, 44, 50, 42, 110,
                  "0-----..7----..." "................" "0-----..5----..." "................");
        demo_lane(p, TS2, GRAV_ENGINE_FM, C_BANK, 99, 0, 50, 30, 118,
                  "0..0..C..03..7.." "..0C..0.7..A..3." "0..0..C..03..7.." "..0C..0.A.7.3.1.");
        demo_lane(p, TS3, GRAV_ENGINE_CHIPTUNE, C_BANK, 72, 46, 69, 66, 96,
                  "................" "..0.7.A.C...A7.." "................" "..3.7.A.F..CA7..");
        demo_lane(p, TS4, GRAV_ENGINE_SIX_OP_3, C_BANK, 76, 38, 33, 54, 105,
                  "......0......3.." ".....7....3....." "......0......7.." ".....A....7.....");
        demo_lane(p, TD1, GRAV_ENGINE_SYN_KICK, W_BANK, 100, 0, 50, 0, 0,
                  "X..x..X...X....." "X.....X..x...X..");
        demo_lane(p, TD2, GRAV_ENGINE_SYN_SNARE, C_BANK, 96, 33, 52, 0, 0,
                  "....X.......X..." "....X.......X..o");
        demo_lane(p, TD3, GRAV_ENGINE_HI_HAT, C_BANK, 78, 11, 33, 0, 0,
                  "xox.xx.oxox.xx.o");
        demo_lane(p, TD4, GRAV_ENGINE_RING_HAT, I_BANK, 62, 55, 68, 0, 0,
                  "...x...o..x...o." "...x......x..x..");
        demo_whole(p, TS1, SEQ_LK_OSC2, 100);
        demo_locks(p, TS1, SEQ_LK_OSC1, "27CH");
        demo_whole(p, TS1, SEQ_LK_ATTACK, 0);
        demo_whole(p, TS1, SEQ_LK_RELEASE, 4);
        demo_locks(p, TS3, SEQ_LK_PAN, "5F5F5F5F");
    } else if (d == 4u) {   /* Updraft: F minor, a descending bass and an ascending answer */
        demo_tempo(p, 120);
        p->swing = 54;
        demo_fx(p, 21, 42, 17, 32);
        demo_lane(p, TS1, GRAV_ENGINE_CHORDS, C_BANK, 94, 47, 43, 48, 116,
                  "..5..5-....5..5." "..1..1-....1...." "..8..8-....8..8." "..3..3-...0..3..");
        demo_lane(p, TS2, GRAV_ENGINE_VA_VCF, C_BANK, 99, 0, 50, 24, 119,
                  ".5-.5..H.5-.5..8" ".1-.1..D.1-.1..3" ".8-.8..K.8-.8..A" ".3-.3..F.3..0.3.");
        demo_lane(p, TS3, GRAV_ENGINE_SIX_OP_2, C_BANK, 82, 50, 63, 65, 101,
                  ".......0..3..7.." ".......8..7..3.." ".......A..C..F.." "....C--.A.7..3..");
        demo_lane(p, TS4, GRAV_ENGINE_STRING_MACHINE, W_BANK, 65, 42, 47, 48, 89,
                  "5---------------" "1---------------" "8---------------" "3-------0-------");
        demo_lane(p, TD1, GRAV_ENGINE_BASS_DRUM, C_BANK, 99, 0, 50, 0, 0,
                  "X...X...X...X..." "X...X...X...X..o");
        demo_lane(p, TD2, GRAV_ENGINE_SYN_SNARE, C_BANK, 92, 34, 50, 0, 0,
                  "....X.......X..." "....X.......X.o.");
        demo_lane(p, TD3, GRAV_ENGINE_HI_HAT, C_BANK, 85, 12, 32, 0, 0,
                  ".o.x.o.x.o.xx..x" ".o.x.o.x.o.x.oox");
        demo_lane(p, TD4, GRAV_ENGINE_HI_HAT, C_BANK + 3, 79, 24, 68, 0, 0,
                  "..x...x...x...x.");
        demo_vel(p, TS1, "KDGKJDFKDGKJDHJ");
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 0, 9, 59, 88);
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 10, 99, 85, 54);
        demo_one(p, TD2, 4, SEQ_LK_COND, COND_2_2);
    } else if (d == 5u) {   /* First Light: suspended fifths, glass and a slow choir */
        demo_tempo(p, 82);
        p->swing = 50;
        demo_fx(p, 48, 78, 23, 48);
        demo_lane(p, TS1, GRAV_ENGINE_SIX_OP_3, W_BANK, 91, 65, 44, 50, 99,
                  "0---------------" "----------------" "5---------------" "3---------------");
        demo_lane(p, TS2, GRAV_ENGINE_FM, W_BANK, 81, 14, 50, 26, 89,
                  "0---------------" "7---------------" "5---------------" "3-------A-------");
        demo_lane(p, TS3, GRAV_ENGINE_GRAIN, W_BANK, 77, 65, 64, 57, 94,
                  "....0-----------" "--------3-------" "----5-----------" "--------0-------");
        demo_lane(p, TS4, GRAV_ENGINE_MODAL, W_BANK, 87, 78, 32, 62, 89,
                  "0---......7--..." "...C---.......A." "....F--..C--...." "..7---.....3--..");
        demo_whole(p, TS2, SEQ_LK_SUSTAIN, 79);
        demo_whole(p, TS2, SEQ_LK_ATTACK, 14);
        demo_whole(p, TS2, SEQ_LK_RANGE, 0);
        demo_whole(p, TS2, SEQ_LK_RELEASE, 18);
        demo_locks(p, TS3, SEQ_LK_OSC0, "6D8B");
        demo_locks(p, TS4, SEQ_LK_PAN, "5FG57G5C");
        demo_one(p, TS4, 4, SEQ_LK_COND, COND_2_2);
    } else if (d == 6u) {   /* Foundry: machine strikes in twelve over a half-time backbeat */
        demo_tempo(p, 138);
        p->swing = 53;
        demo_fx(p, 23, 37, 20, 34);
        demo_lane(p, TS1, GRAV_ENGINE_MODAL, I_BANK, 81, 55, 61, 51, 114,
                  "0..0...1..7.");
        demo_lane(p, TS2, GRAV_ENGINE_SIX_OP_1, I_BANK, 93, 0, 50, 27, 115,
                  "0-..0..C..1..0-." "0..0..C..0..7.1." "0-..0..C..1..0-." "0..0..C..7..6.1.");
        demo_lane(p, TS3, GRAV_ENGINE_GRAIN, I_BANK, 62, 46, 33, 51, 96,
                  "............0---" "--------........" "............1---" "----7---........");
        demo_lane(p, TS4, GRAV_ENGINE_PARTICLE, I_BANK, 68, 28, 70, 63, 103,
                  "..0..7...1...C.." "..0..7...1..C.7.");
        demo_lane(p, TD1, GRAV_ENGINE_SYN_KICK, I_BANK, 96, 0, 50, 0, 0,
                  "X..x..X...X..X.." "X...X..x..X.X..x");
        demo_lane(p, TD2, GRAV_ENGINE_SYN_SNARE, I_BANK, 94, 23, 50, 0, 0,
                  "........X.....o." "....o...X....x..");
        demo_lane(p, TD3, GRAV_ENGINE_RING_HAT, I_BANK, 72, 12, 34, 0, 0,
                  "x.ox..xox.ox..xo");
        demo_lane(p, TD4, GRAV_ENGINE_RING_HAT, I_BANK + 3, 60, 52, 71, 0, 0,
                  "......x........x" "..........x.....");
        demo_locks(p, TS1, SEQ_LK_PAN, "4F9C");
        demo_vel(p, TS1, "KFHI");
        demo_ramp(p, TS2, SEQ_LK_CUTOFF, 0, 99, 46, 89);
        demo_locks(p, TD2, SEQ_LK_TUNE, "HE8FD");
    } else if (d == 7u) {   /* Redline: short kicks, offbeat acid, a one-beat hole and a pickup roll */
        demo_tempo(p, 152);
        p->swing = 50;
        demo_fx(p, 13, 26, 9, 27);
        demo_lane(p, TS1, GRAV_ENGINE_CHORDS, I_BANK, 77, 27, 56, 41, 112,
                  "...0..0....1..0." "...0..0..7...6.." "...0..0....1..0." "...0..0.........");
        demo_lane(p, TS2, GRAV_ENGINE_VA_VCF, I_BANK, 93, 0, 50, 29, 118,
                  ".00..0C..00..01." ".00..0C..00..76." ".00..0C..00..01." ".00..0C..76..1..");
        demo_lane(p, TS3, GRAV_ENGINE_WAVESHAPING, I_BANK, 68, 30, 33, 53, 104,
                  "................" "..C..C..D..C..76" "................" "..C..D..I..J....");
        demo_lane(p, TS4, GRAV_ENGINE_NOISE, I_BANK, 53, 41, 63, 64, 100,
                  "...............0" "................" "...............0" "........0-0-0---");
        demo_lane(p, TD1, GRAV_ENGINE_BASS_DRUM, I_BANK, 100, 0, 50, 0, 0,
                  "X...X...X...X..." "X...X...X...X..x" "X...X...X...X..." "X...X...X.....xx");
        demo_lane(p, TD2, GRAV_ENGINE_SNARE_DRUM, I_BANK, 90, 21, 51, 0, 0,
                  "....X.......X..." "....X.......X..o" "....X.......X..." "....X...o.x.xXXX");
        demo_lane(p, TD3, GRAV_ENGINE_HI_HAT, I_BANK, 79, 7, 32, 0, 0,
                  "xoxoxoxoxoxoxoxo" "xoxoxoxoxoxoxoxx");
        demo_lane(p, TD4, GRAV_ENGINE_HI_HAT, I_BANK + 3, 69, 17, 68, 0, 0,
                  "..x...x...x...x." "..x...x...x..x..");
        demo_whole(p, TD1, SEQ_LK_OSC1, 36);
        demo_ramp(p, TS2, SEQ_LK_CUTOFF, 0, 21, 40, 87);
        demo_ramp(p, TS2, SEQ_LK_CUTOFF, 22, 99, 87, 47);
        demo_whole(p, TS2, SEQ_LK_RESONANCE, 55);
        demo_ramp(p, TD2, SEQ_LK_TUNE, 9, 99, 46, 62);
        demo_one(p, TS3, 0, SEQ_LK_COND, COND_2_2);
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
