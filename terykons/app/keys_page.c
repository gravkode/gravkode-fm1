/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* (1.12) ARP's KEYS page: K1 ROOT and K2 SCALE, the song's, K3 the selected track's CHORD (K4 its VOICES, GLO's); the
 * notes a key pressed plays, and a new step's chord on one voice (scale.c).
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

static const char *const SCALE_NAME[SCALES] = {"OFF", "MAJOR", "MINOR", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYD", "HARM MIN",
                                               "MAJ PENTA", "MIN PENTA", "BLUES"};
static const char *const CHORD_NAME[CH_N] = {"OFF", "TRIAD", "7TH", "9TH", "6TH", "SUS4", "POWER", "MINOR", "MINOR 7", "MINOR 9"};

static int scale_keys(void) { return scale_type() && !SYNTH_IS_DRUM(track_sel); }   /* the white keys are a scale's */

static int32_t key_note(uint32_t w)          /* the white key w's note then: its ROOT from C3 to B3 */
{
    return 48 + (int32_t)scale_root() + 12 * set.octave + degree_at(SCALE_MASK[scale_type()], w);
}

static uint32_t chord_places(uint32_t t)     /* how many notes a track sounds at once */
{
    const uint32_t v = set.trk_voices[t], n = GRAV_ENGINE_BIG(*track_engine(t)) && v > GRAV_BIG_PLACES ? GRAV_BIG_PLACES : v,
                   u = 1u + (uint32_t)trk_chr[t][PRESET_CHR_UNISON] % PRESET_UNISONS;
    return u < n ? n / u : 1u;
}

/* the notes of the chord a note plays on a track, note first (SEQ_NOTES of them, 0 past the last): how many. *h: on one
 * voice, its HARMONICS + 1 (else 0). An arp has them all, however many VOICES */
static uint32_t chord_notes(uint32_t t, int32_t note, uint8_t *n, uint32_t *h)
{
    const uint32_t type = chord_type(t);
    uint32_t c = 1, in;
    *h = 0;
    if (type && !seq_arp_on(&seq, t) && chord_engine(*track_engine(t)))
        *h = chord_harmonics(type, note);
    else if (type) {
        c = chord_shape(type, note, n, &in);
        if (!seq_arp_on(&seq, t) && c > chord_places(t))
            c = chord_places(t);
    }
    n[0] = (uint8_t)note;
    for (uint32_t k = c; k < SEQ_NOTES; k++)
        n[k] = 0;
    return c;
}

static int chord_short(uint32_t t)           /* its CHORD with more notes than it has VOICES for */
{
    uint8_t n[SEQ_NOTES];
    uint32_t h, in;
    return chord_type(t) && chord_notes(t, 60, n, &h) < chord_shape(chord_type(t), 60, n, &in) && !h;
}

/* the last chord's HARMONICS + 1, if the selected track plays its chords on one voice; 0: a new step has no lock of it */
static uint32_t chord_last(void)
{
    return chord_type(track_sel) && chord_engine(*track_engine(track_sel)) ? ui.last_h : 0u;
}

static void chord_lock(uint32_t s, int32_t v)   /* the step's lock on HARMONICS (-1: none) */
{
    uint32_t f = plat_lock();
    const int full = seq_lock_set(&seq.pat, track_sel, s, SEQ_LK_OSC2, v) < 0;
    seq.edits++;
    plat_unlock(f);
    if (full)
        app_say("LOCKS", "FULL");
}

/* a step's NOTE turned with SCALE on: along the scale; the chord K3 makes on its first note stays that chord, built on
 * the new one. *h: its chord on one voice (HARMONICS + 1), 0: none */
static void chord_move(seq_step_t *st, uint32_t s, int32_t e, uint32_t *h)
{
    const uint32_t type = chord_type(track_sel);
    uint8_t n[SEQ_NOTES];
    uint32_t in;
    const int whole = type && st->n > 1u && chord_shape(type, st->note[0], n, &in) >= st->n && !memcmp(n, st->note, st->n);
    *h = type && chord_engine(*track_engine(track_sel)) &&
         seq_lock_get(&seq.pat, track_sel, s, SEQ_LK_OSC2) == (int)chord_harmonics(type, st->note[0]) - 1;
    for (uint32_t k = 0; k < st->n; k++)
        st->note[k] = (uint8_t)scale_step(st->note[k], e);
    if (whole) {
        chord_shape(type, st->note[0], n, &in);
        memcpy(st->note, n, st->n);
    }
    if (*h)
        *h = chord_harmonics(type, st->note[0]);
}

static void keys_turn(uint32_t i, int32_t e)
{
    const uint32_t t = track_sel;
    char v[24];
    if (SYNTH_IS_DRUM(t)) {
        app_say("KEYS", "S1-S4 ONLY");
        return;
    }
    const uint32_t root = scale_root(), type = scale_type(), chord = chord_type(t);
    v[0] = 0;
    if (i == 2u) {
        const uint32_t to = (uint32_t)clamp((int32_t)chord + e, 0, CH_N - 1), at = 4u * (t & 1u);
        uint8_t *const b = chord_byte(&set, t);
        *b = (uint8_t)((*b & ~(15u << at)) | to << at);
        set_dirty |= to != chord;
        text_cat(v, CHORD_NAME[to]);
        if (chord_short(t)) {
            text_cat(v, ", VOICES ");
            text_cat(v, voices_text(set.trk_voices[t]));
        }
    } else {
        set.scale = (uint8_t)(12u * (uint32_t)clamp((int32_t)type + (i ? e : 0), 0, SCALES - 1) +
                              (uint32_t)clamp((int32_t)root + (i ? 0 : e), 0, 11));
        set_dirty |= set.scale != 12u * type + root;
        if (i)
            text_cat(v, SCALE_NAME[scale_type()]);
        else
            text_cat(v, pitch_name((int32_t)scale_root()));
    }
    app_say(PARAM_NAME[PAGE_KEYS][i], v);
}
