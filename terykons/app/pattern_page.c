/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* HOME's PATTERN page drawn (1.3): what the pattern playing has of its own (pattern_own.c).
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
