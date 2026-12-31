/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* SEQ's pages drawn: the grid, the piano roll, a drum's steps; the mixer's, PAN's and FILTER's strips; the
 * patterns' grid.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* (1.2) a step's RATCHET, its cell cut in that many (six at most), and its MICRO, a mark over it that much to a side */
static void draw_step_time(int32_t x, int32_t y, int32_t h, uint32_t t, uint32_t s)
{
    uint32_t n;
    const int32_t micro = seq_lock_time(&seq.pat, t, s, &n);
    if (n == SEQ_FLAM) {                     /* (1.11) a flam: a narrow slice before the rest */
        cv_rect(x + 2, y, 2, h, C_BLACK);
        n = 1;
    }
    for (uint32_t k = 1; k < n && k < 6u; k++)
        cv_rect(x + (int32_t)(k * 12u / (n < 6u ? n : 6u)), y, 1, h, C_BLACK);
    if (micro) {
        const int32_t mx = x + 5 + micro * 5 / SEQ_MICRO_MAX;
        cv_rect(mx, y, 2, 4, C_WHITE);
    }
}

/* SEQ (step mode): every track's steps of the page shown, a row each, in the track's colour (its terricon's, 0.28):
 * a step on brighter the harder; the selected track's row on a ground of its colour, its steps at their brightest */
static void draw_grid(int32_t dy, uint32_t now)
{
    const uint32_t page = ui.view_page;
    cv_rect(24, GRID_Y + dy + SEQ_S_TRACKS * GRID_DY + 1, 214, 1, C_DIM);   /* (1.14) the synths over it, the drums under */
    for (uint32_t t = 0; t < SEQ_TRACKS; t++) {
        const seq_track_t *tr = &seq.pat.track[t];
        const int32_t y = GRID_Y + dy + (int32_t)t * GRID_DY + (t >= SEQ_S_TRACKS ? GRID_DRUMS : 0), sel = t == track_sel;
        const int32_t at = seq.playing ? seq.step[t] : -1, hit = flash256(now - ui.hit_at[t], 200u);
        const uint16_t hue = TRACK_HUE[t], sel_lo = mix565(C_BLACK, hue, 90);
        if (sel)                             /* the selected track: its row on a ground of its colour */
            cv_rect(0, y - 1, 240, CELL_H + 2, mix565(C_BLACK, hue, 40));
        const int muted = seq.mute >> t & 1u;   /* silent (muted, or another soloed): its name red, steps dim */
        cv_text(3, y - 1, &FONT_XS, TRACK_NAME[t], muted ? C_RED : sel ? C_WHITE : hue);
        for (uint32_t i = 0; i < SEQ_PAGE; i++) {
            const uint32_t s = page * SEQ_PAGE + i;
            const int32_t x = step_x(i);
            if (s >= tr->length) {           /* past its length: a dot */
                cv_rect(x + 5, y + CELL_H / 2, 2, 1, C_LINE);
                continue;
            }
            const seq_step_t *st = &tr->step[s];
            uint16_t c = i % 4u ? RGB(20, 20, 25) : RGB(28, 28, 34);
            if (st->on)
                c = muted ? C_DIM : mix565(C_BLACK, hue, (sel ? 150 : 90) + (int32_t)st->vel * (sel ? 106 : 120) / 127);
            if (at == (int32_t)s)            /* its step playing: lit; a note, flashing as it begins */
                c = st->on ? mix565(c, C_WHITE, 64 + hit * 192 / 256) : RGB(70, 70, 82);
            if (t < SEQ_S_TRACKS || st->on)
                track_mark(t, x, y, 12, CELL_H, c);
            else                             /* (1.14) a drum's are pads, one off a dot, the beat's larger */
                cv_disc((float)x + 6.0f, (float)y + 6.5f, at == (int32_t)s ? 4.0f : i % 4u ? 2.2f : 3.0f,
                        at == (int32_t)s ? RGB(120, 120, 132) : i % 4u ? RGB(44, 44, 52) : RGB(64, 64, 74));
            if (st->on && st->n > 1u)        /* a chord: a notch */
                cv_rect(x + 9, y, 3, 3, sel ? sel_lo : RGB(20, 20, 25));
            if (st->on)                      /* (1.2) a ratchet: cut as often; MICRO: a mark to its left or right */
                draw_step_time(x, y, CELL_H, t, s);
            if (seq_lock_mask(&seq.pat, t, s, 0))   /* its locks: a mark at its foot */
                cv_rect(x + 1, y + CELL_H - 3, 4, 2, sel ? C_WHITE : C_GRAY);
            if (sel && (ui.step_held == (int8_t)s || (ui.lock_held >> i & 1u))) {   /* held: framed */
                cv_rect(x - 1, y - 1, 14, 1, C_WHITE);
                cv_rect(x - 1, y + CELL_H, 14, 1, C_WHITE);
                cv_rect(x - 1, y, 1, CELL_H, C_WHITE);
                cv_rect(x + 12, y, 1, CELL_H, C_WHITE);
            }
            if (sel && ui.rec && !seq.playing && ui.rec_pos == s)
                cv_rect(x, y + CELL_H - 2, 12, 2, C_RED);
        }
    }
    draw_pages(dy, page, seq.playing ? seq.step[track_sel] : -1, seq.playing ? step_frac(now) : 0);
}

/* SEQ again: the selected track alone. A synth track's notes as a piano roll: the page's 16 steps across (the
 * white keys), 20 semitones up (the notes' own, followed), a note as long as its length, brighter the harder, its
 * start lit; the keyboard at the left, each C named. A drum track's 64 steps, a page a row (the one on the white
 * keys on a ground of its colour), each step's velocity a bar */
#define ROLL_Y 43                            /* the roll's top row: 20 semitones, 6 rows each, to 163 */
#define ROLL_N 20
#define ROLL_DY 6
#define DRUM_Y 43                            /* the drum's four pages, 28 high, 31 apart: to 164 */
#define DRUM_H 28
#define DRUM_DY 31

static int black_note(int32_t n)
{
    const int32_t k = n % 12;
    return k == 1 || k == 3 || k == 6 || k == 8 || k == 10;
}

/* the roll's lowest note: kept while the track's notes fit in it; else they are centred (more than the roll holds:
 * the page's) */
static void roll_follow(void)
{
    int32_t lo = 127, hi = 0, plo = 127, phi = 0, b = ui.roll_lo == 0xFF ? -1 : ui.roll_lo;
    for (uint32_t s = 0; s < TRK.length; s++) {
        const seq_step_t *st = &TRK.step[s];
        for (uint32_t k = 0; st->on && k < st->n; k++) {
            const int32_t n = st->note[k];
            lo = n < lo ? n : lo;
            hi = n > hi ? n : hi;
            if (s / SEQ_PAGE == ui.view_page) {
                plo = n < plo ? n : plo;
                phi = n > phi ? n : phi;
            }
        }
    }
    if (lo > hi)                             /* none: around the next step's note */
        lo = hi = ui.last_chord[0];
    if (hi - lo >= ROLL_N && plo <= phi) {
        lo = plo;
        hi = phi;
    }
    if (b < 0 || lo < b || hi > b + ROLL_N - 1)
        b = lo - (ROLL_N - 1 - (hi - lo)) / 2;
    ui.roll_lo = (uint8_t)clamp(b, 0, 127 - (ROLL_N - 1));
}

static void step_frame(int32_t x, int32_t y, int32_t h)   /* the step held: framed in white */
{
    cv_rect(x - 1, y - 1, 14, 1, C_WHITE);
    cv_rect(x - 1, y + h, 14, 1, C_WHITE);
    cv_rect(x - 1, y, 1, h, C_WHITE);
    cv_rect(x + 12, y, 1, h, C_WHITE);
}

static void draw_roll(int32_t dy, uint32_t now)
{
    const seq_track_t *tr = &TRK;
    const uint32_t p0 = ui.view_page * SEQ_PAGE, len = tr->length;
    const int32_t at = seq.playing ? seq.step[track_sel] : -1, hit = flash256(now - ui.hit_at[track_sel], 200u);
    const int32_t y0 = ROLL_Y + dy, y1 = y0 + ROLL_N * ROLL_DY;
    const uint16_t hue = TRACK_HUE[track_sel];
    const int muted = seq.mute >> track_sel & 1u;
    roll_follow();
    const int32_t lo = ui.roll_lo;
    for (int32_t r = 0; r < ROLL_N; r++) {   /* the keyboard, the rows (a black key's darker), each C's line */
        const int32_t n = lo + ROLL_N - 1 - r, y = y0 + r * ROLL_DY, blk = black_note(n);
        cv_rect(0, y, 7, ROLL_DY - 1, blk ? RGB(34, 34, 40) : RGB(118, 118, 128));
        for (uint32_t i = 0; i < SEQ_PAGE; i++) {
            const uint32_t s = p0 + i;
            uint16_t c = s >= len ? RGB(9, 9, 11) : blk ? RGB(15, 15, 19) : RGB(24, 24, 30);
            if (at == (int32_t)s)            /* the step playing: its column lighter */
                c = mix565(c, RGB(96, 96, 112), 70);
            cv_rect(step_x(i), y, 12, ROLL_DY - 1, c);
        }
        if (n % 12 == 0) {                   /* a C: named, and a line under it */
            char t[6];
            note_name(n, t);
            cv_rect(step_x(0), y + ROLL_DY - 1, step_x(15) + 12 - step_x(0), 1, RGB(44, 44, 54));
            cv_text(8, y - 4, &FONT_T, t, C_GRAY);
        }
    }
    for (uint32_t s = 0; s < p0 + SEQ_PAGE && s < len; s++) {   /* the notes: the page's, and those held into it */
        const seq_step_t *st = &tr->step[s];
        if (!st->on || s + st->len <= p0)
            continue;
        uint32_t end = s + st->len;          /* (the step after its last, within the page and the length) */
        end = end < p0 + SEQ_PAGE ? end : p0 + SEQ_PAGE;
        end = end < len ? end : len;
        if (end <= p0)
            continue;
        const int32_t x0 = step_x(s < p0 ? 0u : s - p0), x1 = step_x(end - 1u - p0) + 12;
        uint16_t c = muted ? C_DIM : mix565(C_BLACK, hue, 150 + (int32_t)st->vel * 106 / 127);
        if (at == (int32_t)s)                /* its step playing: flashing as it begins */
            c = mix565(c, C_WHITE, 64 + hit * 192 / 256);
        else if (at > (int32_t)s && at < (int32_t)end)   /* held on: a little lighter */
            c = mix565(c, C_WHITE, 40);
        for (uint32_t k = 0; k < st->n; k++) {
            const int32_t r = lo + ROLL_N - 1 - (int32_t)st->note[k];
            if (r < 0)                       /* above the roll, or below: a mark at its edge */
                cv_rect(x0 + 3, y0 - 3, 6, 2, c);
            else if (r >= ROLL_N)
                cv_rect(x0 + 3, y1, 6, 2, c);
            else {
                const int32_t y = y0 + r * ROLL_DY;
                cv_rect(x0, y, x1 - x0, ROLL_DY - 1, c);
                if (s >= p0) {               /* its start; (1.2) its RATCHET's repeats, over its length */
                    uint32_t n;
                    seq_lock_time(&seq.pat, track_sel, s, &n);
                    cv_rect(x0, y, 2, ROLL_DY - 1, mix565(c, C_WHITE, 140));
                    if (n == SEQ_FLAM) {
                        cv_rect(x0 + 3, y, 1, ROLL_DY - 1, C_BLACK);
                        n = 1;
                    }
                    for (uint32_t q = 1; q < n; q++)
                        cv_rect(x0 + (int32_t)q * (x1 - x0) / (int32_t)n, y, 1, ROLL_DY - 1, C_BLACK);
                }
            }
        }
    }
    if (ui.step_held >= (int32_t)p0 && ui.step_held < (int32_t)(p0 + SEQ_PAGE))
        step_frame(step_x((uint32_t)ui.step_held - p0), y0, y1 - y0 - 1);
    if (ui.rec && !seq.playing && ui.rec_pos >= p0 && ui.rec_pos < p0 + SEQ_PAGE)
        cv_rect(step_x(ui.rec_pos - p0), y1, 12, 2, C_RED);
    draw_pages(dy, ui.view_page, at, seq.playing ? step_frac(now) : 0);
}

static void draw_drum_steps(int32_t dy, uint32_t now)
{
    const seq_track_t *tr = &TRK;
    const int32_t at = seq.playing ? seq.step[track_sel] : -1, hit = flash256(now - ui.hit_at[track_sel], 200u);
    const uint16_t hue = TRACK_HUE[track_sel];
    const int muted = seq.mute >> track_sel & 1u;
    for (uint32_t p = 0; p < SEQ_PAGES; p++) {
        const int32_t y = DRUM_Y + dy + (int32_t)(p * DRUM_DY), shown = p == ui.view_page;
        char t[4];
        if (shown)                           /* the page on the white keys: on a ground of its colour */
            cv_rect(0, y - 1, 240, DRUM_H + 2, mix565(C_BLACK, hue, 40));
        int_text((int32_t)p + 1, t);
        cv_text(7, y + DRUM_H / 2 - 8, &FONT_XS, t, shown ? C_WHITE : C_GRAY);
        for (uint32_t i = 0; i < SEQ_PAGE; i++) {
            const uint32_t s = p * SEQ_PAGE + i;
            const int32_t x = step_x(i);
            if (s >= tr->length) {           /* past its length: a dot */
                cv_rect(x + 5, y + DRUM_H / 2, 2, 1, C_LINE);
                continue;
            }
            const seq_step_t *st = &tr->step[s];
            uint16_t c = i % 4u ? RGB(20, 20, 25) : RGB(28, 28, 34);
            if (st->on)
                c = muted ? RGB(30, 30, 34) : mix565(C_BLACK, hue, shown ? 70 : 50);
            if (at == (int32_t)s && !st->on)
                c = RGB(70, 70, 82);
            cv_rect(x, y, 12, DRUM_H, c);
            if (st->on) {                    /* its velocity: a bar up from the foot, the harder the higher */
                const int32_t h = 6 + (DRUM_H - 6) * (int32_t)st->vel / 127;
                uint16_t b = muted ? C_DIM : mix565(C_BLACK, hue, (shown ? 170 : 130) + (int32_t)st->vel * 86 / 127);
                if (at == (int32_t)s)
                    b = mix565(b, C_WHITE, 64 + hit * 192 / 256);
                cv_rect(x, y + DRUM_H - h, 12, h, b);
                draw_step_time(x, y, DRUM_H, track_sel, s);
            }
            if (ui.step_held == (int8_t)s)
                step_frame(x, y, DRUM_H);
            if (ui.rec && !seq.playing && ui.rec_pos == s)
                cv_rect(x, y + DRUM_H - 2, 12, 2, C_RED);
        }
    }
    if (at >= 0) {                           /* where it plays: a mark under its step */
        const int32_t y = DRUM_Y + dy + (at / (int32_t)SEQ_PAGE) * (int32_t)DRUM_DY + DRUM_H + 1;
        cv_rect(step_x((uint32_t)at % SEQ_PAGE) + 3, y, 6, 1, C_WHITE);
    }
}

static void draw_seq_body(int32_t dy)        /* the strip (rows STRIP_Y on), drawn dy rows up or down */
{
    if (ui.step_mode == 2 && SYNTH_IS_DRUM(track_sel))
        draw_drum_steps(dy, plat_ms());
    else if (ui.step_mode == 2)
        draw_roll(dy, plat_ms());
    else if (ui.step_mode)
        draw_grid(dy, plat_ms());
    else
        draw_terricons(dy, plat_ms());
}

static void draw_seq(void)
{
    if (ui.step_mode)                        /* step mode: its knobs at the page's top */
        draw_chips(0, 15u, 0);
    draw_seq_body(0);
}

/* a mixer strip's top (the mixer's, PAN's, FILTER's): the track's name, on the theme's colour when it is the one
 * selected, dim while the track is silent */
static void strip_name(int32_t x, int32_t dy, uint32_t t, int32_t sel, int muted)
{
    cv_rect(x, 22 + dy, 26, 114, sel ? mix565(C_BLACK, C_HI, 30) : RGB(12, 12, 17));
    if (sel) cv_rect(x, 22 + dy, 26, 15, C_HI);
    cv_text(x + 13 - text_w(&FONT_XS, TRACK_NAME[t]) / 2, 22 + dy, &FONT_XS, TRACK_NAME[t],
            sel ? C_BLACK : muted ? C_DIM : C_WHITE);
}

/* PAN's and FILTER's dial at cx, cy: its ring, the centre marked over it, the pointer (two pixels wide) at v, 0..100 */
static void strip_dial(int32_t cx, int32_t cy, int32_t v, int32_t sel, uint16_t c)
{
    const int8_t *d = DIAL_POINT[v * 48 / 100];
    dial_ring(cx, cy, 10, sel ? C_GRAY : C_DIM);
    cv_rect(cx, cy - 13, 1, 2, C_GRAY);
    cv_line(cx, cy, cx + d[0] * 9 / 127, cy + d[1] * 9 / 127, c);
    cv_line(cx + 1, cy, cx + 1 + d[0] * 9 / 127, cy + d[1] * 9 / 127, c);
}

/* a mixer strip's foot: M, lit red while the track is muted; S, lit in the theme's colour while it is soloed */
static void strip_mute_solo(int32_t x, int32_t dy, uint32_t t)
{
    for (uint32_t b = 0; b < 2u; b++) {
        const int on = b ? (int)(ui.solo >> t & 1u) : (int)(set.mute >> t & 1u);
        const int32_t bx = x + 1 + (int32_t)b * 12;
        const char *l = b ? "S" : "M";
        if (on)
            cv_rect(bx, 120 + dy, 11, 14, b ? C_HI : C_RED);
        else {
            cv_rect(bx, 120 + dy, 11, 14, C_LINE);
            cv_rect(bx + 1, 121 + dy, 9, 12, C_BLACK);
        }
        cv_text(bx + 6 - text_w(&FONT_T, l) / 2, 121 + dy, &FONT_T, l, on ? C_BLACK : C_DIM);
    }
}

/* the mixer (SEL), under the track's line: the eight tracks a strip each, S1..S4 then D1..D4: its name (the
 * selected one's in the theme's colour), its VOL as a fader (0.27; before, its sound's LEVEL), a meter of its sound beside it (falling back over
 * 0.6 s), its SEND as a bar (its share through the effect), M lit red when it is muted, S lit when it is soloed (a
 * silent track's strip dim). While it sounds, the strip under the track's line redraws alone, as SEQ's does */
static void draw_mixer_body(int32_t dy)
{
    const int32_t H = 52;
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        const int32_t x = 8 + (int32_t)t * 28, top = 40 + dy, sel = t == track_sel;
        const int muted = seq.mute >> t & 1u;   /* (silent: muted, or another soloed) */
        strip_name(x, dy, t, sel, muted);
        const int32_t vol = mix_shown(t, SEQ_LK_VOL, set.vol[t], x + 1, 99 + dy);
        const int32_t lv = vol * H / 100, m = (int32_t)ui.meter[t] * H / 256;
        const int32_t peak = (int32_t)ui.peak_hold[t] * H / 256;
        char number[8];
        int_text(vol, number);
        cv_text(x + 13 - text_w(&FONT_XS, number) / 2, 94 + dy, &FONT_XS, number,
                muted ? C_DIM : sel ? C_HI : C_WHITE);
        for (int i = 1; i < 4; ++i) cv_rect(x + 10, top + i * 13, 3, 1, C_DIM);
        cv_rect(x + 5, top, 4, H, RGB(24, 24, 30));   /* the fader: its slot, filled to the level, its cap */
        cv_rect(x + 5, top + H - lv, 4, lv, muted ? C_DIM : sel ? C_HI : C_GRAY);
        cv_rect(x + 1, top + H - lv - 1, 12, 3, muted ? C_DIM : C_WHITE);
        cv_rect(x + 16, top, 6, H, RGB(18, 18, 23));   /* the meter, a segment every other row */
        for (int32_t r = 0; r < m; r += 2)
            cv_rect(x + 16, top + H - 1 - r, 6, 1, muted ? C_DIM : r >= H * 7 / 8 ? C_WHITE : r >= H / 2 ? C_HI : C_AMB);
        if (!muted && peak) cv_rect(x + 15, top + H - peak, 8, 1, C_WHITE);
        cv_rect(x + 1, 110 + dy, 22, 4, RGB(24, 24, 30));   /* the send */
        cv_rect(x + 1, 110 + dy, mix_shown(t, SEQ_LK_SEND, set.send[t], x + 1, 115 + dy) * 22 / 100, 4,
                muted ? C_DIM : sel ? C_HI : C_GRAY);
        strip_mute_solo(x, dy, t);
    }
}

/* SEL again, PAN: the eight tracks a strip each, as on the mixer: its name, a pan pot (a ring, its top
 * marked, the pointer where the track sits: full left, the top, full right), its PAN in words (L50 .. C .. R50),
 * its sound as two meters, left and right (each full while the track is in the middle; the far side empty at a
 * side), M and S as on the mixer. The keys mute and solo here too */
static void draw_pan_body(int32_t dy)
{
    char t[8];
    const int32_t H = 26;
    for (uint32_t tr = 0; tr < SYNTH_TRACKS; tr++) {
        const int32_t x = 8 + (int32_t)tr * 28, cx = x + 12, cy = 55 + dy, sel = tr == track_sel;
        const int muted = seq.mute >> tr & 1u;
        strip_name(x, dy, tr, sel, muted);
        const int32_t pan = mix_shown(tr, SEQ_LK_PAN, set.pan[tr], x + 1, 42 + dy);
        const int32_t m = (int32_t)ui.meter[tr] * H / 256;
        const int32_t ml = m * (pan > 50 ? 100 - pan : 50) / 50, mr = m * (pan < 50 ? pan : 50) / 50;
        const uint16_t c = muted ? C_DIM : sel ? C_HI : C_WHITE;
        strip_dial(cx, cy, pan, sel, c);
        pan_text((uint32_t)pan, t);
        cv_text(x + 13 - text_w(&FONT_XS, t) / 2, 70 + dy, &FONT_XS, t, muted ? C_DIM : pan == 50 ? C_GRAY : c);
        for (uint32_t s = 0; s < 2u; s++) {  /* its meters, L and R, a segment every other row */
            const int32_t mx = x + 6 + (int32_t)s * 8, h = s ? mr : ml, top = 88 + dy;
            cv_rect(mx, top, 6, H, RGB(18, 18, 23));
            for (int32_t r = 0; r < h; r += 2)
                cv_rect(mx, top + H - 1 - r, 6, 1, muted ? C_DIM : r >= H * 7 / 8 ? C_WHITE : r >= H / 2 ? C_HI : C_AMB);
        }
        strip_mute_solo(x, dy, tr);
    }
}

/* SEL a third time, FILTER: each track's dial (the centre off; left LP, right HP), its cutoff, and its curve
 * (20 Hz .. 20 kHz across, +12 .. -24 dB down; lit as the track sounds); M and S as on the mixer */
static void draw_mix_flt_body(int32_t dy)
{
    char t[12];
    const int32_t H = 26, W = 24;
    for (uint32_t tr = 0; tr < SYNTH_TRACKS; tr++) {
        const int32_t x = 8 + (int32_t)tr * 28, cx = x + 12, cy = 55 + dy, sel = tr == track_sel;
        const int muted = seq.mute >> tr & 1u;
        strip_name(x, dy, tr, sel, muted);
        const uint32_t f = (uint32_t)mix_shown(tr, SEQ_LK_MIX_FLT, set.mix_flt[tr], x + 1, 42 + dy);
        const uint16_t c = muted ? C_DIM : sel ? C_HI : C_WHITE;
        strip_dial(cx, cy, (int32_t)f, sel, c);   /* (the centre: off) */
        mix_flt_text(f, t, 0);
        cv_text(x + 13 - text_w(&FONT_XS, t) / 2, 70 + dy, &FONT_XS, t, muted ? C_DIM : f == MIX_FLT_OFF ? C_GRAY : c);
        {                                    /* its curve: |H| of the filter (r: f / cutoff, dd: the damping) */
            const int32_t top = 88 + dy, bx = x + 1;
            const int32_t res = mix_shown(tr, SEQ_LK_MIX_RES, set.mix_res[tr], x + 1, 115 + dy);
            const float fc = mix_cutoff(f), dd = 2.0f * fm_exp2f(-(float)res * 0.04f);
            const uint16_t bg = RGB(18, 18, 23);
            const uint16_t fill = muted ? RGB(40, 40, 48) : mix565(bg, C_AMB, 80 + (int32_t)ui.meter[tr] * 160 / 256);
            cv_rect(bx, top, W, H, bg);
            if (f == MIX_FLT_OFF)            /* (off: the sound as it is, a flat line) */
                cv_rect(bx, top + H / 3, W, 1, C_DIM);
            else
                for (int32_t i = 0; i < W; i++) {
                    const float r = fm_exp2f((15.0f + (float)i * (120.0f / (float)(W - 1)) - fc) * (1.0f / 12.0f));
                    const float r2 = r * r, den = (1.0f - r2) * (1.0f - r2) + dd * dd * r2;
                    const float db = 3.0103f * fm_log2f((f < MIX_FLT_OFF ? 1.0f : r2 * r2) / fm_maxf(den, 1e-12f));
                    const int32_t y = clamp((int32_t)((12.0f - db) * (float)H / 36.0f), 0, H);   /* (+12 .. -24 dB) */
                    if (y < H) {
                        cv_rect(bx + i, top + y, 1, H - y, fill);
                        cv_rect(bx + i, top + y, 1, 1, c);
                    }
                }
        }
        strip_mute_solo(x, dy, tr);
    }
}

static uint32_t meter_of(float peak)         /* a track's loudest sample (0..~1) as a meter's height, 0..256 */
{
    return peak > 0.0f ? (uint32_t)(peak / (peak + 0.15f) * 256.0f) : 0u;
}

/* HOME held, K4 turned: the 16 patterns for a moment, over the page: the one playing lit, the next one framed
 * (blinking), one with steps white, an empty one dim; (1.3) one with something of its own (PATTERN) marked */
static void draw_patterns(void)
{
    const uint32_t used = patterns_used(), its = patterns_own(), blink = (plat_ms() / 250u) & 1u;
    char t[8];
    cv_rect(4, 20, 232, 123, C_LINE);
    cv_rect(5, 21, 230, 121, C_BLACK);
    cv_text(12, 24, &FONT_XS, "PATTERN", C_GRAY);
    if (clip_from >= 0 || ui.copy_req || ui.bank_copy) {   /* the copy, and the buttons for it (0.77: a track's,
                                                             * its name after the number) */
        const int busy = ui.copy_req || ui.bank_copy, tr = busy ? copy_track : clip_track;
        cv_text(80, 24, &FONT_XS, "COPY", C_GRAY);
        int_text((busy ? copy_from : clip_from) + 1, t);
        cv_text(110, 24, &FONT_XS, t, C_WHITE);
        if (tr >= 0)
            cv_text(110 + text_w(&FONT_XS, t) + 6, 24, &FONT_XS, TRACK_NAME[tr], C_WHITE);
    }
    if (song.on && !chain.bn) {              /* (1.5) the song: the row playing of how many */
        cv_text(12, 129, &FONT_XS, "SONG", C_GRAY);
        t[0] = 0;
        text_num(t, "", clamp(song.row + 1, 1, SONG_ROWS));
        text_num(t, "/", song.s.n);
        cv_text(46, 129, &FONT_XS, t, C_HI);
    } else if (chain.bn || chain.n) {        /* the chain (being made: the keys so far), the one playing lit */
        const uint32_t n = chain.bn ? chain.bn : chain.n;
        const uint8_t *at = chain.bn ? chain.build : chain.at;
        int32_t w = 0, x = 46;
        cv_text(12, 129, &FONT_XS, "CHAIN", C_GRAY);
        for (uint32_t i = 0; i < n; i++) {
            int_text(at[i] + 1, t);
            w += text_w(&FONT_XS, t);
        }
        /* (0.63) each number its own width and a gap, 6 px or as little as 3 so that sixteen fit: 12 px each
         * before, a two-digit one's whole width: 10 11 12 read 101112 */
        const int32_t gap = n > 1u ? clamp((186 - w) / (int32_t)(n - 1u), 3, 6) : 0;
        for (uint32_t i = 0; i < n; i++) {
            int_text(at[i] + 1, t);
            cv_text(x, 129, &FONT_XS, t, !chain.bn && (int32_t)i == chain.pos ? C_HI : C_WHITE);
            x += text_w(&FONT_XS, t) + gap;
        }
    } else {
        /* and SEQ UNDO (REDO once undone), lit while there is one; PASTE or RELOAD lit while it asks. (0.77)
         * two rows, RELOAD's room */
        const char *const what[6] = {"OCT- COPY", "OCT+ PASTE", "REC CLEAR", "EDIT RELOAD", "",
                                     undo_done ? "SEQ REDO" : "SEQ UNDO"};
        const uint16_t hue[6] = {C_DIM, ui.confirm == B_OCTUP ? C_HI : C_DIM, C_DIM,
                                 ui.confirm == B_EDIT ? C_HI : C_DIM, C_DIM, undo_of >= 0 || undo_sound || undo_song.parts ? C_GRAY : C_DIM};
        for (uint32_t i = 0; i < 6; i++) {   /* (left, centre, right of each row) */
            const int32_t w = text_w(&FONT_T, what[i]), x = i % 3u == 0u ? 12 : i % 3u == 1u ? 120 - w / 2 : 228 - w;
            cv_text(x, i < 3u ? 121 : 132, &FONT_T, what[i], hue[i]);
        }
    }
    if (seq.next != SEQ_NO_PATTERN) {
        cv_text(150, 24, &FONT_XS, "NEXT", C_GRAY);
        int_text(seq.next + 1, t);
        cv_text(184, 24, &FONT_XS, t, C_HI);
    }
    for (uint32_t n = 0; n < BANK_PATTERNS; n++) {
        const int32_t x = 9 + (int32_t)(n % 4u) * 57, y = 37 + (int32_t)(n / 4u) * 20;   /* (0.40: room for the copy's
                                                                                    * buttons under them; 0.77 two
                                                                                    * rows of them) */
        const int cur = n == seq.pattern, nxt = n == seq.next;
        if (cur)
            cv_rect(x, y, 53, 18, C_HI);
        else if (nxt && blink)
            cv_rect(x, y, 53, 18, C_WHITE);
        else if (nxt) {
            cv_rect(x, y, 53, 18, C_WHITE);
            cv_rect(x + 1, y + 1, 51, 16, C_BLACK);
        } else
            cv_rect(x, y + 16, 53, 2, used & 1u << n ? C_LINE : C_BLACK);
        int_text((int32_t)n + 1, t);
        cv_text(x + 26 - text_w(&FONT_S, t) / 2, y + 1, &FONT_S, t,
                cur || (nxt && blink) ? C_BLACK : used & 1u << n || nxt ? C_WHITE : C_DIM);
        if (its >> n & 1u)                   /* (1.3) a sound, mixer, effect or tempo of its own: a mark */
            cv_rect(x + 45, y + 4, 4, 4, cur || (nxt && blink) ? C_BLACK : C_HI);
    }
}

/* Eight hydraulic presses. The head travels 2 px per dB to 20 dB.
 * Read the audio envelope directly, including the release after a hit. */
static void draw_pistons(int32_t dy)
{
    for (unsigned t = 0; t < SYNTH_TRACKS; ++t) {
        const int x = 8 + 28 * (int)t, y = 40 + dy;
        const int muted = (seq.mute >> t) & 1u, sel = track_sel == t;
        const uint8_t *k = seq.pat.sc[t].knob;
        const unsigned src = k[SC_SOURCE], db = grav_reduction[t];
        const int on = src && k[SC_DEPTH] && k[SC_RATIO] > 1;
        const uint16_t ink = !on || muted ? C_DIM : sel ? C_HI : C_WHITE;
        const int head = y + 11 + 2 * (int)(db > 20 ? 20 : db);
        strip_name(x, dy, t, sel, muted);
        cv_rect(x + 1, y, 24, 60, RGB(19, 22, 25));
        for (int j = 0; j < 2; ++j) {
            const int rail = x + 2 + 20 * j;
            cv_rect(rail, y + 4, 2, 54, C_LINE);
            for (int i = 0; i <= 4; ++i)
                cv_rect(rail, y + 14 + i * 10, 2, 1, C_GRAY);
        }
        cv_rect(x + 9, y + 4, 8, head - y, C_DIM);
        cv_rect(x + 10, y + 4, 2, head - y, ink);
        cv_rect(x + 4, y, 18, 7, C_LINE);
        cv_rect(x + 5, y + 1, 16, 1, ink);
        cv_rect(x + 7, y + 3, 2, 2, C_GRAY);
        cv_rect(x + 17, y + 3, 2, 2, C_GRAY);
        for (int i = y + 57; i > head + 6; i -= 3)
            cv_rect(x + 6, i, 14, 2, on ? mix565(C_LINE, C_AMB, 48 + (int)(db > 12 ? 12 : db) * 16) : C_LINE);
        cv_rect(x + 4, head, 18, 6, ink);
        cv_rect(x + 4, head + 4, 18, 2, db ? C_AMB : C_DIM);
        cv_rect(x + 1, y + 59, 24, 2, C_GRAY);
        char label[12];
        if (active_page == PAGE_SC) sc_text(SC_SOURCE, src, label);
        else int_text(-(int32_t)db, label);
        cv_text(x + 13 - text_w(&FONT_XS, label) / 2, y + 62, &FONT_XS, label, ink);
        strip_mute_solo(x, dy, t);
    }
}
