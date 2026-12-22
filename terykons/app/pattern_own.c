/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* What the pattern playing has of its own (1.3; own.c), four parts, each a knob of HOME's PATTERN page
 * (pattern_page.c), and (1.7) MASTER, GLUE and EQ, EFFECT's knob turned further; and the names and pages of the sounds that came in with a pattern.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

static const char *const PART_NAME[PARTS + 1u] = {"SOUND", "MIXER", "EFFECT", "TEMPO", "MASTER"};
static struct {                              /* the part put back to the song's last, while nothing else changed: the knob
                                              * turned right again brings its own back as it was (a detent too far) */
    uint32_t edits;
    uint8_t part;                            /* + 1; 0: none */
} part_back;

static int part_own(uint32_t i)              /* 1: the pattern's own, 0: the song's */
{
    return i == PART_SOUND ? !!(pown.on & OWN_SOUND) : i == PART_MIXER ? !!(pown.on & OWN_MIX) : i == PART_MASTER ? !!(pown.on & OWN_MASTER) :
           (seq.pat.flags & (i == PART_EFFECT ? SEQ_PAT_FX : SEQ_PAT_TEMPO)) != 0;
}

static uint32_t parts_own(void)              /* the pattern playing's, a bit each */
{
    uint32_t m = 0;
    for (uint32_t i = 0; i <= PARTS; i++)
        m |= (uint32_t)part_own(i) << i;
    return m;
}

/* a bit for each pattern with something of its own (the one playing: as it is), for the patterns' list */
static uint32_t patterns_own(void)
{
    static uint32_t seen = 0xFFFFFFFFu, mask;
    if (seen != bank.seq) {                  /* (the flash's, again after each save) */
        seen = bank.seq;
        mask = 0;
        for (uint32_t n = 0; n < BANK_PATTERNS; n++) {
            const seq_pattern_t *p = bank_pattern(&bank, n);
            if (p && ((p->flags & (SEQ_PAT_FX | SEQ_PAT_TEMPO)) || pown_saved(n)))
                mask |= 1u << n;
        }
    }
    return (mask & ~(1u << seq.pattern)) | (parts_own() ? 1u << seq.pattern : 0u);
}

/* right: the pattern's own from now on, beginning as what is heard; left: the song's again. HOME + SEQ undoes either */
static void part_turn(uint32_t i, int32_t e)
{
    const int to = e > 0;
    if (i == PART_EFFECT && part_own(to ? PART_EFFECT : PART_MASTER))
        i = PART_MASTER;                     /* (1.7) EFFECT's knob further right: MASTER, GLUE, EQ too; and back the same way */
    if (part_own(i) != to) {
        uint32_t f = plat_lock();
        if (to && part_back.part == i + 1u && part_back.edits == seq.edits && undo_of == (int8_t)seq.pattern && !undo_sound &&
            !demo_writing) {
            undo_swap();
            undo_done = 0;
            part_back.part = 0;
        } else {
            undo_keep();
            if (i < PART_EFFECT || i == PART_MASTER) {
                pown_part(i == PART_SOUND ? OWN_SOUND : i == PART_MIXER ? OWN_MIX : OWN_MASTER, to);
            } else if (i == PART_EFFECT) {
                for (uint32_t k = 0; k <= FX_N && to; k++)
                    seq_pat_fx(&seq.pat, k) = (uint8_t)(k < FX_N ? fx_params[k] : fx_quality);
                seq.pat.flags = (uint8_t)(to ? seq.pat.flags | SEQ_PAT_FX : seq.pat.flags & ~SEQ_PAT_FX);
                pattern_fx_in();
            } else {
                if (to)
                    seq.pat.bpm = seq.bpm;
                seq.pat.flags = (uint8_t)(to ? seq.pat.flags | SEQ_PAT_TEMPO : seq.pat.flags & ~SEQ_PAT_TEMPO);
                seq_tempo(&seq);
            }
            seq.edits++;
            part_back.part = to ? 0u : (uint8_t)(i + 1u);
            part_back.edits = seq.edits;
        }
        plat_unlock(f);
        ui.redraw = 1;
    }
    app_say(PART_NAME[i], to ? "THIS PATTERN'S" : "THE SONG'S");
}

static void pown_now(void)                    /* the tracks a tail kept back: the pattern's own now */
{
    if (!pown.due)
        return;
    uint32_t f = plat_lock();
    pown_settle();
    plat_unlock(f);
    pown_names();
}

/* each frame: the tracks whose sound came in or went with a pattern: its preset's name (as at power-on, by what it is;
 * one changed since by the preset it came from, with its *), its page. What was kept to go back to on them, gone */
static void pown_names(void)
{
    static uint8_t shown;
    int8_t id[SYNTH_TRACKS];
    uint32_t f = plat_lock();
    const uint32_t m = pown.fresh, edited = pown.edited;
    memcpy(id, pown.id, sizeof id);
    pown.fresh = 0;
    plat_unlock(f);
    if (shown != pown.count) {
        shown = pown.count;
        ui.redraw = 1;
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        if (!(m >> t & 1u))
            continue;
        if (edited >> t & 1u) {
            preset_id[t] = preset_title(&user_presets, *track_engine(t), SYNTH_IS_DRUM(t), id[t]) ? id[t] : PRESET_CUSTOM;
        } else {
            preset_t p;
            preset_capture(t, &p);
            preset_id[t] = (int8_t)preset_match(&user_presets, &p);
        }
        ui.preset_edited = (uint8_t)((ui.preset_edited & ~(1u << t)) | (edited & 1u << t));
        memset(algo_kept[t], 0, sizeof algo_kept[t]);
        if (undo_sound && undo_snd.track == t)
            undo_sound = 0;
        if (pb.open && !pb.step && pb.track == t)
            pb_close();
        sound_page_fit(t);
    }
}
