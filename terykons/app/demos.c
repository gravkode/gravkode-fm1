/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Five arrangements (0.75: ACID TECHNO the fifth). The pattern owns its sounds and sends. MASTER stays global. */
#define DEMOS 5u
_Static_assert(DEMOS <= 8u, "demo_want is a byte");
static const char *const DEMO_NAME[DEMOS] = {
    "CLUB", "AMBIENT", "ELECTRO", "HARD TECHNO", "ACID TECHNO"
};
static const char *const DEMO_SHOWS[DEMOS] = {
    "UPDRAFT", "FIRST LIGHT", "RELAY", "REDLINE", "BLACK GOLD"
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
    if (d == 0u) {   /* Updraft: F minor, a descending bass and an ascending answer */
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
    } else if (d == 1u) {   /* First Light: suspended fifths, glass and a slow choir */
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
    } else if (d == 2u) {   /* Relay: alternating robot phrases over a syncopated pulse */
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
    } else if (d == 3u) {   /* Redline: short kicks, offbeat acid, a one-beat hole and a pickup roll */
        demo_tempo(p, 152);
        p->swing = 50;
        demo_fx(p, 13, 26, 9, 27);
        demo_lane(p, TS1, GRAV_ENGINE_CHORDS, I_BANK, 77, 27, 56, 41, 112,
                  "...0..0....1..0." "...0..0..7...6.." "...0..0....1..0." "...0..0.........");
        demo_lane(p, TS2, GRAV_ENGINE_VA_VCF, I_BANK, 100, 0, 50, 29, 118,   /* (0.75: 93 before ACID) */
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
    } else if (d == 4u) {   /* (0.75) Black Gold: A Phrygian, dark and hypnotic. A 303-style line through ACID on one
                             * note, its flat second and tritone, an accent every third note against the four, its cutoff
                             * opening slowly over three bars and closing in the fourth; a drone under it, a bare fifth
                             * stabbing into the echo, noise rising into the turn */
        demo_tempo(p, 134);
        p->swing = 50;
        demo_fx(p, 22, 55, 20, 50);
        demo_lane(p, TS1, GRAV_ENGINE_VA_VCF, I_BANK, 100, 8, 50, 33, 110,
                  "00.0.10.0.0.3.0." "00.0.10.0.0.6.0." "00.0.10.0.0.3.0." "00.0.10.0.C.1.0.");
        demo_lane(p, TS2, GRAV_ENGINE_CHORDS, I_BANK, 84, 60, 60, 45, 110,
                  "................" "..........0....." "................" "......0...1.....");
        demo_lane(p, TS3, GRAV_ENGINE_SWARM, W_BANK, 52, 45, 50, 45, 96,
                  "0---------------" "----------------" "----------------" "----------------");
        demo_lane(p, TS4, GRAV_ENGINE_NOISE, I_BANK, 58, 45, 58, 64, 96,
                  "................" "................" "................" "0-0-0-0-0-0-0-0-");
        demo_lane(p, TD1, GRAV_ENGINE_BASS_DRUM, I_BANK, 88, 0, 50, 0, 0,
                  "X...X...X...X..." "X...X...X...X..." "X...X...X...X..." "X...X...X...X.o.");
        demo_lane(p, TD2, GRAV_ENGINE_SYN_SNARE, C_BANK, 80, 26, 52, 0, 0,
                  "....X.......X..." "....X.......X..." "....X.......X..." "....X.......X..o");
        demo_lane(p, TD3, GRAV_ENGINE_HI_HAT, W_BANK, 66, 6, 40, 0, 0,
                  "xoxoxoxoxoxoxoxo");
        demo_lane(p, TD4, GRAV_ENGINE_HI_HAT, W_BANK + 3, 56, 16, 62, 0, 0,
                  "..X...X...X...X.");
        demo_vel(p, TS1, "KDDKDDKDDKDDKDDKDDKDDKDDKDDKDDKDDKDD");
        demo_whole(p, TS1, SEQ_LK_RESONANCE, 72);
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 0, 26, 16, 56);
        demo_ramp(p, TS1, SEQ_LK_CUTOFF, 27, 99, 56, 22);
        demo_whole(p, TS2, SEQ_LK_OSC2, 13);                  /* (its chord: a bare fifth) */
        demo_whole(p, TS2, SEQ_LK_SUSTAIN, 10);
        demo_whole(p, TS2, SEQ_LK_DECAY, 50);
        demo_whole(p, TS3, SEQ_LK_CUTOFF, 34);
        demo_ramp(p, TS4, SEQ_LK_CUTOFF, 0, 7, 16, 62);
        demo_whole(p, TD3, SEQ_LK_OSC1, 14);                  /* (the hats short: DECAY) */
        demo_whole(p, TD4, SEQ_LK_OSC1, 42);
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
