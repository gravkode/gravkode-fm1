/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* HOME's PATTERN page drawn (1.3): what the pattern playing has of its own (pattern_own.c); and SONG's (1.5, song.c).
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* PATTERN: which pattern; its four knobs; what SONG and OWN mean */
static void draw_pattern_page(void)
{
    int32_t h, r;
    char t[16];
    pattern_text(seq.pattern, t);
    cv_text(8, 24, &FONT_XS, t, C_HI);
    draw_dials(knob_row(&h, &r), 15u, 0);
    cv_text(8, 130, &FONT_T, "SONG  EVERY PATTERN'S", C_GRAY);
    const char *const own_text = "OWN  THIS PATTERN'S ALONE";
    cv_text(232 - text_w(&FONT_T, own_text), 130, &FONT_T, own_text, C_GRAY);
}

/* SONG: seven of its rows and END after the last: the number, the pattern, its repeats, the eight tracks (one muted
 * hollow); the cursor's row framed; the one playing marked, its time so far of how many (2/4) */
static void draw_song_page(void)
{
    char t[8];
    const uint32_t top = song_top();
    song.top = (uint8_t)top;
    for (uint32_t i = 0; i < SONG_SHOWN && top + i <= song.s.n; i++) {
        const uint32_t at = top + i;
        const int32_t y = 22 + (int32_t)i * 17;
        const int plays = song.on && !song.gone && song.row == (int)at, cur = at == song.at && song.rec != 2u;
        if (cur) {
            cv_rect(4, y, 232, 16, C_HI);
            cv_rect(5, y + 1, 230, 14, C_BLACK);
        }
        if (at == song.s.n) {
            const char *const m = song.rec ? (song.rec == 2u ? "RECORDING" : "PLAY STARTS THE TAKE") :
                                  song.s.n ? "WHITE KEYS ADD A ROW" : "WHITE KEYS ADD PATTERNS";
            cv_text(8, y + 1, &FONT_XS, song.rec == 2u ? "REC" : "END", song.rec ? C_RED : C_GRAY);
            cv_text(37, y + 1, &FONT_XS, song.rec == 2u ? "" : song.s.stop ? "STOP" : "LOOP", C_WHITE);
            cv_text(232 - text_w(&FONT_T, m), y + 3, &FONT_T, m, C_GRAY);
            break;
        }
        const song_row_t *const r = &song.s.row[at];
        int_text(at + 1u, t);
        cv_text(8, y + 3, &FONT_T, t, plays ? C_HI : C_GRAY);
        for (int32_t k = 0; plays && k < 5; k++)
            cv_rect(25 + k, y + 4 + k, 1, 9 - 2 * k, C_HI);
        t[0] = 0;
        text_num(t, "P", r->pattern + 1);
        cv_text(37, y + 1, &FONT_XS, t, C_WHITE);
        t[0] = 0;
        text_num(t, plays ? "" : "X", plays ? song.rep + 1 : r->reps);
        if (plays)
            text_num(t, "/", r->reps);
        cv_text(66, y + 1, &FONT_XS, t, plays ? C_HI : C_GRAY);
        for (uint32_t k = 0; k < SYNTH_TRACKS; k++) {
            const int32_t x = 108 + (int32_t)k * 15 + (k >= SYNTH_S_TRACKS ? 4 : 0);
            const int off = r->mute >> k & 1u;
            cv_rect(x, y + 4, 12, 8, off ? C_DIM : TRACK_HUE[k]);
            if (off)
                cv_rect(x + 1, y + 5, 10, 6, C_BLACK);
        }
    }
}
