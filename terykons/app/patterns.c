/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The patterns: the next one queued and picked, copied, pasted, cleared and undone, the chain, the bank's
 * patterns in use, and patterns(): the next one in at the pattern's end.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

static void song_update(void);               /* (1.5: song.c) */
static void song_off(void);
static int song_cued(void);

/* HOME held and a white key, K4, MIDI program change: the pattern to play next (stopped: at once, patterns()); the
 * one playing again: the queue undone */
static void pattern_queue(uint32_t n)        /* the next one (the one playing: none) */
{
    uint32_t f = plat_lock();
    seq.next = n == seq.pattern ? SEQ_NO_PATTERN : (uint8_t)n;
    seq.next_ready = 0;
    plat_unlock(f);
}

static void pattern_pick(int32_t n)
{
    char t[8];
    n = clamp(n, 0, (int32_t)BANK_PATTERNS - 1);
    chain.n = 0;                             /* (0.41: one pattern picked by hand, the chain gone) */
    song_off();                              /* (1.5: the song too) */
    pattern_queue((uint32_t)n);
    ui.patterns_until = plat_ms() + 1500u;
    ui.redraw = 1;
    int_text(n + 1, t);
    if (seq.playing)
        app_say(seq.next != SEQ_NO_PATTERN ? "NEXT PATTERN" : "PATTERN", t);
}

/* HOME held: OCT- copies the pattern playing (into the bank's copy slot, BANK_CLIP: kept across a restart),
 * OCT+ pastes the copy into it, REC clears it. A paste or a clear is heard at once, and saved as any edit */
static void pattern_text(int32_t n, char *t)    /* "PATTERN 3" (n < 0: "PATTERN") */
{
    t[0] = 0;
    text_cat(t, "PATTERN");
    if (n >= 0) {
        text_num(t, " ", n + 1);
    }
}

static void pattern_copy(void)
{
    char t[16];
    ui.copy_req = 1;
    copy_from = (int8_t)seq.pattern;
    copy_track = -1;
    pattern_text(seq.pattern, t);
    app_say("COPY", t);
    ui.redraw = 1;
}

/* (0.57) a pattern with an effect of its own (the demos, SEQ_PAT_FX; 1.3 PATTERN's EFFECT): it plays as it comes in
 * (loaded, queued, pasted, undone): its knobs (FX_N) and TAPE's QUALITY after them; values out of range leave the
 * song's. (1.3) The song's kept (pown.fx), and back with the first pattern without (until 1.2 the effect stayed) */
_Static_assert(FX_N + 1u <= SEQ_PAT_FX_MAX, "the effect's values in a pattern's tracks");
static void fx_put(const uint8_t *v)         /* the effect's knobs, QUALITY after them */
{
    for (uint32_t i = 0; i < FX_N; i++)
        fx_params[i] = v[i];
    fx_quality = v[FX_N];
}

static void pattern_fx_in(void)
{
    uint8_t v[FX_N + 1u];
    int its = (seq.pat.flags & SEQ_PAT_FX) != 0;
    for (uint32_t i = 0; i <= FX_N; i++) {
        v[i] = seq_pat_fx(&seq.pat, i);
        its &= v[i] < (i == FX_ECHO_TIME ? GRAV_ECHO_TIMES : i == FX_N ? (uint32_t)GRAV_FX_QUALITIES : 101u);
    }
    if (its && !pown.fx_on) {
        for (uint32_t i = 0; i <= FX_N; i++)
            pown.fx[i] = (uint8_t)(i < FX_N ? fx_params[i] : fx_quality);
        pown.fx_on = 1;
    }
    if (its) {
        fx_put(v);
    } else if (pown.fx_on) {
        pown.fx_on = 0;
        fx_put(pown.fx);
    }
}

static void pattern_fx_keep(void)            /* each frame: the effect turned while such a pattern plays, its own too */
{
    if (!(seq.pat.flags & SEQ_PAT_FX))
        return;
    uint32_t f = plat_lock();
    if (seq.pattern + 1u == ui.shown_pattern && (seq.pat.flags & SEQ_PAT_FX)) {   /* (not one just come in, its
                                                       * effect not yet the song's) */
        int changed = 0;
        if (!pown.fx_on)                      /* (1.3: one whose values were out of range: its own from here) */
            for (uint32_t i = 0; i <= FX_N; i++)
                pown.fx[i] = (uint8_t)(i < FX_N ? fx_params[i] : fx_quality);
        pown.fx_on = 1;
        for (uint32_t i = 0; i <= FX_N; i++) {
            const uint8_t v = (uint8_t)(i < FX_N ? fx_params[i] : fx_quality);
            if (seq_pat_fx(&seq.pat, i) != v) {
                seq_pat_fx(&seq.pat, i) = v;
                changed = 1;
            }
        }
        if (changed)
            seq.edits++;
    }
    plat_unlock(f);
}

/* seq.pat another's now (under the lock): its effect; (1.3) its own sounds and mixer, already in (pown_in, pown_swap); the
 * tracks' locks heard so far none, the new steps bring theirs */
static void pattern_replaced(void)
{
    pattern_fx_in();
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        track_unlock(t);                     /* (0.63: the pattern's own on every step, and the slides, with them: a track
                                              * with no step in the new one kept them) */
    seq.edits++;
    ui.step_held = -1;
    ui.redraw = 1;
}

static uint8_t demo_writing;                 /* GLO's DEMOS: the bank writing one (into demo_to), from undo_pat */
static void undo_keep(void)                  /* under the lock: the pattern as it is, for UNDO; (1.3) its own sounds and
                                              * mixer with it (0.58.1..1.2: the song's tempo and effect: own.c keeps
                                              * them now) */
{
    if (demo_writing)                        /* (0.63: a demo on its way into the flash is in undo_pat, page by page
                                              * over a few frames: a step, lock or take changed meanwhile wrote the
                                              * player's pattern over it, and the two went into the demo's slot
                                              * mixed. Nothing kept for that change: no UNDO of it) */
        return;
    undo_count++;
    undo_song.on = undo_song.parts = 0;
    if (!undo_room()) {
        undo_of = -1;
        return;
    }
    memcpy(&undo_pat, &seq.pat, sizeof undo_pat);
    undo_of = (int8_t)seq.pattern;
    undo_done = 0;
    undo_sound = 0;
    pown_settle();
    undo_own.parts = pown.on;
    undo_own.more = 0;
    pown_take(&undo_own, pown.on);
}

static void undo_swap(void)                  /* under the lock: the pattern and the one kept, each with its own */
{
    uint32_t *a = (uint32_t *)(void *)&seq.pat, *b = (uint32_t *)(void *)&undo_pat;
    const uint32_t speed = seq.pat.speed;
    for (uint32_t i = 0; i < sizeof undo_pat / 4u; i++) {
        const uint32_t x = a[i];
        a[i] = b[i];
        b[i] = x;
    }
    seq_tempo(&seq);
    seq_speeds(&seq, speed);
    pown_swap(&undo_own);
    pattern_replaced();
}

static void rec_keep(void)                   /* under the lock: a take's first change, the pattern kept before it */
{
    if (!ui.rec_kept || undo_of != (int8_t)seq.pattern)   /* (0.63: another pattern since: that one, at its first change) */
        undo_keep();
    ui.rec_kept = 1;
}

/* HOME + SEQ: the pattern and the one kept swapped (UNDO, again REDO), while the pattern kept plays */
static void pattern_undo(void)
{
    char t[16];
    if (undo_sound) {                        /* (a preset chosen last: the sound it replaced, swapped) */
        track_sound_t now;
        sound_keep(undo_snd.track, &now);
        sound_put(&undo_snd);
        undo_snd = now;
        pb.kept = 0;                         /* (the browser open: its next sound replaces this one) */
        set_dirty = 1;
        undo_done ^= 1u;
        t[0] = 0;
        text_cat(t, TRACK_NAME[now.track]);
        text_cat(t, " SOUND");
        app_say(undo_done ? "UNDO" : "REDO", t);
        ui.redraw = 1;
        return;
    }
    uint32_t f = plat_lock();                /* (1.16: before the look at the pattern: the sequencer changes it) */
    if (undo_of != (int8_t)seq.pattern)
        undo_of = -1;
    if (undo_of < 0 && !undo_song.parts) {
        plat_unlock(f);
        app_say("UNDO", "NOTHING");
        return;
    }
    if (undo_of >= 0)
        undo_swap();
    if (undo_song.on)                        /* (1.13: a clear with the sound; another pattern since: the sound alone) */
        pown_swap_song(&undo_own);
    plat_unlock(f);
    if (undo_song.on) {
        mutes_apply();
        set_dirty = 1;
        ui.redraw = 1;
    }
    undo_done ^= 1u;
    if (undo_of >= 0)
        pattern_text(seq.pattern, t);
    else {
        t[0] = 0;
        if (undo_song.tracks != 0xFFu)
            text_cat(t, TRACK_NAME[__builtin_ctz(undo_song.tracks)]);
        text_cat(t, undo_song.tracks != 0xFFu ? " SOUND" : "SOUNDS");
    }
    app_say(undo_done ? "UNDO" : "REDO", t);
}

/* the pattern playing replaced (a paste, a clear: src 0, a reload), kept for UNDO; (1.3) r: what the new one has of its
 * own (0: none) */
static void pattern_put(const seq_pattern_t *src, const own_rec_t *r)
{
    const uint32_t sum = r ? pown_sum(r, own_parts(r)) : 0u;
    uint32_t f = plat_lock();
    undo_keep();
    seq_replace(&seq, src);
    pown_in(r, 0);
    pown.sum = sum;
    pattern_replaced();
    plat_unlock(f);
}

/* HOME + OCT+: the copy into the pattern playing (0.49: asked first, ask; HOME + SEQ undoes it) */
static void pattern_paste(int ask)
{
    char t[24];
    if (ui.copy_req || ui.bank_copy) {       /* (the copy still on its way into the flash: a moment) */
        app_say("PASTE", "WAIT");
        return;
    }
    const seq_pattern_t *src = bank_pattern(&bank, BANK_CLIP);
    if (!src) {
        app_say("PASTE", "NOTHING COPIED");
        return;
    }
    if (ask) {
        t[0] = 0;
        text_num(t, "PASTE INTO ", seq.pattern + 1);
        text_cat(t, "?");
        ui.confirm = B_OCTUP;
        ui.redraw = 1;
        app_say(t, "OCT+ AGAIN");
        return;
    }
    pattern_put(src, pown_saved(BANK_CLIP));
    t[0] = 0;                                /* (1.7: both, as a track's) */
    text_num(t, "P", clip_from + 1);
    text_num(t, " INTO P", seq.pattern + 1);
    app_say("PASTE", t);
}

/* (0.77) SEQ + OCT-: the selected track copied. The copy is the pattern's, into the same slot as HOME + OCT-'s (kept
 * across a restart), and the track it is from */
static void track_copy(void)
{
    ui.copy_req = 1;
    copy_from = (int8_t)seq.pattern;
    copy_track = (int8_t)track_sel;
    app_say("COPY", TRACK_NAME[track_sel]);
    ui.redraw = 1;
}

/* (0.77) the sounds the locks of p name, each once, added to seen (from n, STEP_SOUNDS + 1 at most): track's alone
 * (only), or every track's but track's */
static uint32_t sounds_add(uint16_t *seen, uint32_t n, const seq_pattern_t *p, uint32_t track, int only)
{
    for (uint32_t i = 0; i < p->nlocks && n <= STEP_SOUNDS; i++) {
        const seq_lock_t *l = &p->lock[i];
        if ((SEQ_LOCK_PARAM(l->key) & ~SEQ_LK_ALL) != SEQ_LK_SOUND || (SEQ_LOCK_TRACK(l->key) == track) != only)
            continue;
        const uint16_t k = (uint16_t)((uint32_t)SYNTH_IS_DRUM(SEQ_LOCK_TRACK(l->key)) << 15 | (uint32_t)l->rsv << 7 |
                                      l->value);
        uint32_t j = 0;
        while (j < n && seen[j] != k)
            j++;
        if (j == n)
            seen[n++] = k;
    }
    return n;
}

/* (0.77) SEQ + OCT+: the copy's track into the selected one, asked first (ask); the same kind only (a synth track's
 * notes and knobs are not a drum's). The track copied (SEQ + OCT-), or after HOME + OCT- (or a restart) the copy's
 * track of the selected one's name. A drum's steps take the drum's own note. HOME + SEQ undoes it */
static void track_paste(int ask)
{
    char t[24];
    const uint32_t dt = track_sel;
    if (ui.copy_req || ui.bank_copy) {
        app_say("PASTE", "WAIT");
        return;
    }
    const seq_pattern_t *src = bank_pattern(&bank, BANK_CLIP);
    if (!src) {
        app_say("PASTE", "NOTHING COPIED");
        return;
    }
    const uint32_t st = clip_track >= 0 ? (uint32_t)clip_track : dt;
    t[0] = 0;
    text_cat(t, "PASTE ");
    text_cat(t, TRACK_NAME[st]);
    if (SYNTH_IS_DRUM(st) != SYNTH_IS_DRUM(dt)) {
        app_say(t, SYNTH_IS_DRUM(st) ? "DRUM TRACKS ONLY" : "SYNTH TRACKS ONLY");
        return;
    }
    if (ask) {
        text_cat(t, " INTO ");
        text_cat(t, TRACK_NAME[dt]);
        text_cat(t, "?");
        ui.confirm = CONFIRM_TRACK;
        app_say(t, "OCT+ AGAIN");
        return;
    }
    {
        uint16_t seen[STEP_SOUNDS + 1u];
        if (sounds_add(seen, sounds_add(seen, 0, &seq.pat, dt, 0), src, st, 1) > STEP_SOUNDS) {
            app_say("16 SOUNDS A PATTERN", "NO MORE");
            return;
        }
    }
    uint32_t f = plat_lock();
    undo_keep();
    const uint32_t speed = seq.pat.speed;
    const int r = seq_track_put(&seq.pat, dt, src, st);
    if (!r) {
        seq_speeds(&seq, speed);
        if (SYNTH_IS_DRUM(dt))
            for (uint32_t s = 0; s < SEQ_STEPS; s++)
                for (uint32_t k = 0; k < SEQ_NOTES; k++)
                    seq.pat.track[dt].step[s].note[k] = DRUM_NOTE[dt - SYNTH_S_TRACKS];
        track_unlock(dt);
        seq.edits++;
    }
    plat_unlock(f);
    if (r) {
        app_say("LOCKS FULL", "");
        return;
    }
    ui.step_held = -1;
    lock_hear();
    ui.redraw = 1;
    text_cat(t, " INTO ");
    text_cat(t, TRACK_NAME[dt]);
    app_say(t, "");
}

/* (0.77) HOME + EDIT: the pattern playing as it was last saved (when it was left, or on SAVE), asked first (ask);
 * nothing saved, an empty one. HOME + SEQ undoes it */
static void pattern_reload(int ask)
{
    char t[24], p[16];
    pattern_text(seq.pattern, p);
    if (seq.edits == seq.saved) {
        app_say("RELOAD", "NOTHING CHANGED");
        return;
    }
    if (bank_busy(&bank) || ui.copy_req) {   /* (a save or a copy on its way into the flash: a moment) */
        app_say("RELOAD", "WAIT");
        return;
    }
    if (ask) {
        t[0] = 0;
        text_cat(t, "RELOAD ");
        text_cat(t, p);
        text_cat(t, "?");
        ui.confirm = B_EDIT;
        ui.redraw = 1;
        app_say(t, "EDIT AGAIN");
        return;
    }
    pattern_put(bank_pattern(&bank, seq.pattern), pown_saved(seq.pattern));
    seq.saved = seq.edits;                   /* (as saved: SAVE no longer lit for it) */
    app_say("RELOAD", p);
}

/* HOME let go after two or more white keys: the chain, from the first (picked as the keys went: stopped, in
 * at once; playing, queued) */
static void chain_start(void)
{
    char t[3 * CHAIN_MAX + 1], k[4];
    memcpy(chain.at, chain.build, chain.bn);
    chain.n = chain.bn;
    chain.playing = seq.playing;
    uint32_t f = plat_lock();
    chain.turns = seq.turns;
    chain.pos = !seq.playing || (seq.pattern == chain.at[0] && seq.next == SEQ_NO_PATTERN) ? 0 : -1;
    plat_unlock(f);
    t[0] = 0;
    for (uint32_t i = 0; i < chain.n; i++) {
        int_text(chain.at[i] + 1, k);
        if (i)
            text_cat(t, " ");
        text_cat(t, k);
    }
    app_say("CHAIN", t);
    ui.redraw = 1;
}

/* each frame: at each pattern's end the chain's next one has come in; the one after it queued while playing;
 * stopped, the chain stays on the pattern it was on, nothing queued, and goes on from it at PLAY (0.77; 0.41.1..0.76
 * the chain was over; before, back to its first) */
static void chain_update(void)
{
    uint32_t f = plat_lock();
    const uint32_t turns = seq.turns, next = seq.next, playing = seq.playing;
    plat_unlock(f);
    if (!chain.n) {
        chain.turns = turns;
        chain.playing = (uint8_t)playing;
        return;
    }
    if (chain.playing && !playing) {         /* stopped: the chain kept */
        chain.playing = 0;
        pattern_queue(seq.pattern);          /* (its next one no longer queued) */
        ui.redraw = 1;
        return;
    }
    chain.playing = (uint8_t)playing;
    if (turns != chain.turns) {              /* an end: the next one in (unless it could not come in yet) */
        if (next == SEQ_NO_PATTERN)
            chain.pos = (int8_t)((chain.pos + (int32_t)(turns - chain.turns)) % (int32_t)chain.n);
        chain.turns = turns;
        ui.redraw = 1;
    }
    if (playing) {                           /* (1.5: pos -1 too, its first: until 1.4 the first time round without it) */
        const uint32_t want = chain.at[((uint32_t)chain.pos + 1u) % chain.n];
        if (want != next && !(want == seq.pattern && next == SEQ_NO_PATTERN))
            pattern_queue(want);
    }
}

static void chain_find(void)                 /* (1.5) the song over: the chain from the pattern it left */
{
    chain.pos = -1;
    for (uint32_t i = 0; i < chain.n; i++)
        if (chain.at[i] == seq.pattern)
            chain.pos = (int8_t)i;
}

static uint32_t patterns_used(void)          /* a bit for each pattern with a step on (the one playing: as it is) */
{
    if (used_seq != bank.seq) {              /* (the flash's, again after each save) */
        used_seq = bank.seq;
        used_mask = 0;
        for (uint32_t n = 0; n < BANK_PATTERNS; n++) {
            const seq_pattern_t *p = bank_pattern(&bank, n);
            if (p && seq_has_steps(p))
                used_mask |= 1u << n;
        }
    }
    return (used_mask & ~(1u << seq.pattern)) | (seq_has_steps(&seq.pat) ? 1u << seq.pattern : 0u);
}

/* GLO's DEMOS (0.57). K1 puts the demos missing into the empty patterns, one after another as a save goes (the sound
 * on), each unpacked into undo_pat and undo_own (the undo kept lost: its room); none overwritten, none twice. (1.7) K2 picks
 * a style's song instead: its patterns likewise (the demo is one of them), then its rows, into an empty song only. K3 puts a
 * new demo in the place of the old one (0.75 .. 1.6) still as it came, that no song's row and no chain plays */
static uint8_t demo_load = DEMOS;            /* what is loaded: a style's song, or DEMOS the demos */
static uint16_t demo_want;                   /* of it those still to put, a bit each (load_piece) */
static uint8_t demo_over;                    /* of the demos, those going into the old one's place */
static uint8_t demo_pick = DEMOS;            /* K2: what K1 loads, as demo_load */
static uint8_t demo_said;                    /* "STOP TO LOAD" said (demo_writing: above, with undo_keep) */
static uint8_t demo_to;
static int8_t demo_at[FACTORY_N];            /* where each is (its sum's pattern), -1 none: demos_find's */
static int8_t demo_old[DEMOS];               /* and the old ones untouched */

static uint32_t load_n(uint32_t load)        /* how many patterns it has */
{
    return load == DEMOS ? DEMOS : 1u + FACTORY_SONG[load].n;
}

static uint32_t load_piece(uint32_t load, uint32_t j)   /* its j-th: a song's demo first (the others go after it) */
{
    return load == DEMOS ? j : j ? FACTORY_SONG[load].first + j - 1u : load;
}

/* Reserve every saved slot, including automation-only patterns, short loops with
 * hidden steps and settings-only edits. A never-written slot has no bank record. */
static int demo_room(uint32_t n, uint32_t used)
{
    return !(used >> n & 1u) && !bank_pattern(&bank, n) && n != seq.next &&
           (n != seq.pattern || seq.edits == seq.saved);
}

static void demos_find(void)                 /* demo_at, demo_old, afresh once the patterns have changed */
{
    static uint32_t seen = 0xFFFFFFFFu, edits, pattern;
    if (seen == bank.seq && edits == seq.edits && pattern == seq.pattern)
        return;
    seen = bank.seq;
    edits = seq.edits;
    pattern = seq.pattern;
    memset(demo_at, -1, sizeof demo_at);
    memset(demo_old, -1, sizeof demo_old);
    for (uint32_t n = 0; n < BANK_PATTERNS; n++) {
        const seq_pattern_t *p = n == seq.pattern ? &seq.pat : bank_pattern(&bank, n);
        if (!p || !seq_has_steps(p))
            continue;
        const uint32_t h = demo_sum_of(p);
        for (uint32_t d = 0; d < FACTORY_N; d++)
            if (demo_at[d] < 0 && h == FACTORY[d].sum) {
                demo_at[d] = (int8_t)n;
                break;
            }
        for (uint32_t d = 0; d < DEMOS_OLD && (n != seq.pattern || seq.edits == seq.saved); d++)
            if (demo_old[d] < 0 && bank_is(&bank, n, DEMO_OLD[d]))
                demo_old[d] = (int8_t)n;
    }
}

/* where those of load that are missing would go: each its pattern, -1 there already or no room left */
static void demos_plan(int8_t *to, uint32_t load)
{
    const uint32_t used = patterns_used();
    uint32_t n = 0;
    demos_find();
    for (uint32_t j = 0; j < load_n(load); j++) {
        to[j] = -1;
        if (demo_at[load_piece(load, j)] >= 0)
            continue;
        if (load == DEMOS && demo_over >> j & 1u) {
            to[j] = demo_old[j];
            continue;
        }
        while (n < BANK_PATTERNS && !demo_room(n, used))
            n++;
        if (n < BANK_PATTERNS)
            to[j] = (int8_t)n++;
    }
}

static void demos_said_where(void)           /* all in: where; else, no room for the rest */
{
    char t[32];
    demos_find();
    t[0] = 0;
    text_cat(t, "IN");
    for (uint32_t d = 0; d < DEMOS; d++) {
        if (demo_at[d] < 0) {
            app_say("DEMOS", "NO ROOM FOR ALL");
            return;
        }
        text_num(t, " ", demo_at[d] + 1);
    }
    uint32_t len = 0;
    while (t[len]) len++;
    app_say("DEMOS", len > 23u ? "ALL LOADED" : t);
}

static void demos_song_in(void)              /* its patterns are in: its rows, over none (HOME + SEQ on SONG undoes it) */
{
    const factory_song_t *const its = &FACTORY_SONG[demo_load];
    demos_find();
    for (uint32_t j = 0; j < load_n(demo_load); j++)
        if (demo_at[load_piece(demo_load, j)] < 0) {
            app_say("SONG", "NOT ALL ROOM");
            return;
        }
    song.undo = song.s;
    song.undo_ok = 1;
    song.s.n = its->rows;
    song.s.stop = its->stop;
    for (uint32_t i = 0; i < its->rows; i++) {
        song.s.row[i] = FACTORY_ROWS[its->row + i];
        song.s.row[i].pattern = (uint8_t)demo_at[song.s.row[i].pattern];
    }
    song.at = 0;
    song.edits++;
    app_say("SONG", "IN: SEE HOME, SONG");
}

static uint32_t demo_song_room(uint32_t load, uint32_t *missing)   /* the empty patterns a song still needs; those it has
                                                                    * to load */
{
    int8_t to[LOAD_MAX];
    uint32_t need = 0, more = 0;
    demos_plan(to, load);
    for (uint32_t j = 0; j < load_n(load); j++)
        if (demo_at[load_piece(load, j)] < 0) {
            more++;
            need += to[j] < 0;
        }
    if (missing)
        *missing = more;
    return need;
}

static int demo_old_free(uint32_t d)         /* the old demo d, untouched, played by no row and no chain: K3's */
{
    if (demo_old[d] < 0 || demo_at[d] >= 0)
        return 0;
    for (uint32_t i = 0; i < song.s.n; i++)
        if (song.s.row[i].pattern == (uint8_t)demo_old[d])
            return 0;
    for (uint32_t i = 0; i < chain.n; i++)
        if (chain.at[i] == (uint8_t)demo_old[d])
            return 0;
    return 1;
}

static void demos_turn(uint32_t knob, int32_t e)   /* (K4: GLO's tabs) */
{
    int8_t to[LOAD_MAX];
    uint32_t want = 0;
    if (demo_want || demo_writing) {
        app_say("DEMOS", "LOADING");
        return;
    }
    if (knob == 1u) {                        /* K2: the demos, then each style's song */
        const int32_t d = (demo_pick == DEMOS ? 0 : (int32_t)demo_pick + 1) + e, n = d < 0 ? 0 : d > (int32_t)DEMOS ? (int32_t)DEMOS : d;
        demo_pick = (uint8_t)(n ? n - 1 : (int32_t)DEMOS);
        char t[24];
        t[0] = 0;
        text_cat(t, n ? DEMO_NAME[n - 1] : "ALL DEMOS");
        text_cat(t, n ? " SONG" : "");
        app_say("PICK", t);
        return;
    }
    demo_over = 0;
    demo_load = DEMOS;
    if (knob == 0u && demo_pick < DEMOS) {   /* K1: the song */
        const uint32_t need = demo_song_room(demo_pick, 0);
        if (song.s.n || song.rec) {
            app_say("SONG", "NOT EMPTY: CLEAR IT");
            return;
        }
        if (need) {
            char t[24];
            t[0] = 0;
            text_num(t, "NEEDS ", (int32_t)need);
            text_cat(t, " MORE EMPTY");
            app_say("SONG", t);
            return;
        }
        demo_load = demo_pick;
        for (uint32_t j = 0; j < load_n(demo_load); j++)
            want |= (uint32_t)(demo_at[load_piece(demo_load, j)] < 0) << j;
        if (!want) {
            demos_song_in();
            return;
        }
    } else if (knob == 2u) {                 /* K3: the new ones over the old */
        demos_find();
        for (uint32_t d = 0; d < DEMOS; d++)
            want |= (uint32_t)demo_old_free(d) << d;
        if (!want || seq.playing) {
            app_say("DEMOS", want ? "STOP TO UPDATE" : "NOTHING TO UPDATE");
            return;
        }
        demo_over = (uint8_t)want;
    } else {
        demos_plan(to, DEMOS);
        for (uint32_t d = 0; d < DEMOS; d++)
            if (demo_at[d] < 0 && to[d] >= 0)
                want |= 1u << d;
        if (!want) {
            uint32_t in = 0;
            for (uint32_t d = 0; d < DEMOS; d++)
                in += demo_at[d] >= 0;
            if (in == DEMOS)
                demos_said_where();
            else
                app_say("DEMOS", "NO EMPTY PATTERN");
            return;
        }
    }
    if (!factory_music()) {                  /* (1.8) an update cut off before its end */
        demo_over = 0;
        app_say("DEMOS", "NOT HERE: INSTALL AGAIN");
        return;
    }
    demo_want = (uint16_t)want;
    demo_said = 0;
    app_say(demo_load < DEMOS ? "SONG" : "DEMOS", "LOADING");
}

static void demos_done(void)                 /* nothing more to put */
{
    demo_want = 0;
    if (demo_load < DEMOS)
        demos_song_in();
    else if (demo_over) {
        demo_over = 0;
        app_say("DEMOS", "UPDATED");
    } else
        demos_said_where();
}

static int demo_ready(uint32_t d)            /* piece d in undo_pat and undo_own */
{
    const int32_t after = FACTORY[d].after;
    const seq_pattern_t *p = 0;
    const uint8_t *own = 0;
    uint32_t n;
    undo_of = -1;                            /* (its room taken) */
    undo_song.on = undo_song.parts = 0;
    undo_done = 0;
    if (!undo_room())
        return 0;
    if (after >= 0) {
        demos_find();
        if (demo_at[after] < 0 || !(p = bank_pattern(&bank, (uint32_t)demo_at[after])) ||
            !(own = bank_own(&bank, (uint32_t)demo_at[after], &n)) || n != sizeof undo_own)
            return 0;
    }
    return factory_unpack(d, &undo_pat, (uint8_t *)&undo_own, sizeof undo_own, p, own);
}

static void demos_next(void)                 /* (patterns: the bank idle, nothing queued) the next one, into the first
                                              * pattern with room */
{
    int8_t to[LOAD_MAX];
    const uint32_t n = load_n(demo_load);
    uint32_t d = 0;
    demos_plan(to, demo_load);
    while (d < n && !(demo_want >> d & 1u && to[d] >= 0))
        d++;
    if (d == n)                              /* (no room left, or each there by now) */
        demos_done();
    else if (bank_begin(&bank, (uint32_t)to[d]) == 0) {
        if (!demo_ready(load_piece(demo_load, d))) {
            bank.w_slot = -1;                /* (its slot left to erase) */
            demo_want = 0;
            demo_over = 0;
            app_say("DEMOS", "FAILED");
            return;
        }
        bank_with(&bank, &undo_own, sizeof undo_own);
        demo_to = (uint8_t)to[d];
        demo_writing = 1;
        demo_want &= (uint16_t)~(1u << d);
    } else if (!seq.playing) {
        bank_tidy(&bank);                    /* stopped: room made now */
    } else if (!demo_said) {
        demo_said = 1;
        app_say("DEMOS", "STOP TO LOAD");
    }
}

static void demo_written(int ok)             /* (patterns: the bank done) the one playing, empty, is the demo now, as
                                              * saved */
{
    demo_writing = 0;
    undo_own.parts = undo_own.more = 0;
    if (!ok) {
        demo_want = 0;
        demo_over = 0;
        app_say("DEMOS", "FAILED");
        return;
    }
    if (demo_to == seq.pattern && seq.edits == seq.saved) {
        const own_rec_t *const its = pown_load(demo_to);   /* (1.7: its own sounds, mixer, MASTER) */
        uint32_t f = plat_lock();
        seq_replace(&seq, &undo_pat);
        pown_in(its, 0);
        pown.sum = its ? pown.next_sum : 0u;
        pattern_replaced();
        seq.saved = seq.edits;
        plat_unlock(f);
    }
    if (!demo_want)
        demos_done();
    ui.redraw = 1;
}

/* Keeps flash reads out of the audio interrupt at the loop boundary: the interrupt only takes this while next_ready is
 * set. (1.10: in the pool: the Wi-Fi's receive buffers must lie under 0x01C20000.) (1.16) Stopped, a sound, the song or
 * the settings come into it from a computer (files.c): the pattern waits, or takes it back with PLAY */
static seq_pattern_t staged PLAT_POOL;
static int files_lent(int take);

/* the pattern queued readied for the audio interrupt: in at the pattern's end; (1.5) stopped, the song's row chosen: in
 * with PLAY */
static void pattern_stage(void)
{
    if (seq.next == SEQ_NO_PATTERN || seq.next_ready || seq.edits != seq.saved || pown_tails() || files_lent(0))
        return;
    const seq_pattern_t *src = bank_pattern(&bank, seq.next);
    if (src) memcpy(&staged, src, sizeof staged);
    const own_rec_t *const its = pown_load(seq.next);
    uint32_t f = plat_lock();
    seq.next_src = src ? &staged : 0;
    pown.next = its;                          /* (1.3: its own sounds and mixer, its arps) */
    pown_arps(its);
    seq.next_ready = 1;
    plat_unlock(f);
}

/* (1.6.1) playing, another pattern waiting, this one changed: saved near its end, once its changes pause, or in its last
 * moments at once (a save and the next one's reading are up to half a second on HOME), a few times a round at most. At
 * every change until 1.6.0: a take or a knob turned in a chain filled the flash's free slots in seconds, and the chain
 * stood still until STOP; and RELOAD had nothing to go back to */
#define SAVE_AHEAD_MS 1200u
#define SAVE_LAST_MS 700u
#define SAVE_LAST_N 5u
static int save_due(uint32_t now)
{
    static uint32_t edits, at, turns;
    static uint8_t busy, n;
    if (edits != seq.edits) {
        edits = seq.edits;
        at = now;
    }
    if (turns != seq.turns) {
        turns = seq.turns;
        n = 0;
    }
    const uint8_t is = (uint8_t)bank_busy(&bank);
    n = (uint8_t)(n + (is && !busy));        /* (the saves begun this round) */
    busy = is;
    if (!seq.playing)
        return 1;
    const uint32_t len = seq_length(&seq.pat), step = seq.pat_steps;
    const uint32_t left = step < len ? (len - step) * ((uint32_t)seq_step_q8(&seq) / 11290u) : 0u;   /* (ms: 44.1 x 256) */
    return left < SAVE_AHEAD_MS && (now - at >= 300u || (left < SAVE_LAST_MS && n < SAVE_LAST_N));
}

/* the patterns, each frame: the one playing saved when it is left (or on SAVE), a few pages a frame (the sound goes
 * on); the next one readied for the audio interrupt (stopped: in at once); the stale copies erased once nothing has
 * sounded for 3 s (an erase stops the sound for a moment) */
static void patterns(void)
{
    const uint32_t now = plat_ms();
    const int dirty = seq.edits != seq.saved, due = save_due(now);
    char t[8];
    song_update();
    if (song.on || song.armed) {             /* (1.5: the song leads) */
        chain.turns = seq.turns;
        chain.playing = 0;
        chain_find();
    } else
        chain_update();
    if (midi_program) {                      /* a program change in: 1..16 the patterns */
        const uint32_t program = midi_program - 1u;
        midi_program = 0;
        if (program < BANK_PATTERNS)
            pattern_pick((int32_t)program);
    }
    if (bank_busy(&bank)) {
        if (!demo_writing && !ui.bank_copy && seq.edits != ui.save_gen)
            bank.w_moved = 1;                /* (1.16) still dirty: saved again; the copy before it stays the newest */
        const int r = bank_step(&bank, demo_writing ? &undo_pat : &seq.pat, 8u);   /* (each page a moment with
                                                                                     * interrupts off) */
        if (r != 0 && demo_writing) {        /* a demo (GLO's DEMOS) */
            demo_written(r > 0);
        } else if (r > 0 && ui.bank_copy && seq.edits != copy_gen && copy_tries < 2u) {
            ui.bank_copy = 0;                /* (0.63) the pattern changed while its copy went into the flash, page by
                                              * page (a step, a lock, a take's notes): part before the change, part
                                              * after (a lock's place moved: no lock pasted at all). Once more,
                                              * twice at most (a take going on: as it is then) */
            ui.copy_req = 1;
            copy_tries++;
        } else if (r > 0 && ui.bank_copy) {         /* the copy: ready to paste */
            ui.bank_copy = 0;
            copy_tries = 0;
            clip_from = copy_from;
            clip_track = copy_track;
            ui.redraw = 1;
        } else if (r > 0) {
            seq.saved = ui.save_gen;
            ui.redraw = 1;
        } else if (r < 0 && ui.bank_copy) {
            ui.bank_copy = 0;
            copy_tries = 0;
            app_say("COPY", "FAILED");
        } else if (r < 0) {
            ui.save_req = 0;
            app_say("SAVE", "FAILED");
        }
    } else if (ui.copy_req) {                /* HOME + OCT-: the pattern as it is, into the copy's slot */
        if (bank_begin(&bank, BANK_CLIP) == 0) {
            ui.copy_req = 0;
            ui.bank_copy = 1;
            ui.full_said = 0;
            copy_gen = seq.edits;
            seq.next_ready = 0;              /* (0.63: a queued pattern waits for the copy: in at the pattern's end
                                              * meanwhile, the copy was part this pattern, part that one. Made ready
                                              * again below, once the bank is idle) */
            pown_save();
        } else if (!seq.playing) {
            bank_tidy(&bank);                /* stopped: room made now */
        } else if (!ui.full_said) {
            ui.full_said = 1;
            app_say("COPY", "STOP TO COPY");
        }
    } else if (dirty && (ui.save_req || (seq.next != SEQ_NO_PATTERN && (!song_cued() || song.go) && due))) {
        if (bank_begin(&bank, seq.pattern) == 0) {
            ui.save_gen = seq.edits;
            ui.full_said = 0;
            pown_save();
        } else if (!seq.playing) {
            bank_tidy(&bank);                /* stopped: room made now */
        } else if (!ui.full_said) {
            ui.full_said = 1;
            app_say("PATTERN", "STOP TO SAVE");
        }
    } else if (demo_want && seq.next == SEQ_NO_PATTERN) {
        demos_next();
    } else if (!dirty) {
        if (ui.save_req) {
            ui.save_req = 0;
            app_say("SAVED", "");
        }
        if (seq.next != SEQ_NO_PATTERN && !seq.playing && !(chain.n && chain.playing) && !song_cued()) {   /* stopped: the next one in
                                                       * now (a chain's: not before it has seen the stop, 0.41.1) */
            pown.next = pown_load(seq.next);
            uint32_t f = plat_lock();
            seq_load(&seq, bank_pattern(&bank, seq.next));
            seq.pattern = seq.next;
            pattern_fx_in();
            pown_change();
            seq.next = SEQ_NO_PATTERN;
            plat_unlock(f);
        } else
            pattern_stage();
    }
    if (song.go && !seq.playing && seq.row_ready && (seq.next == SEQ_NO_PATTERN || seq.next_ready)) {   /* (1.5) */
        song.go = 0;
        seq_play();
    }
    if (seq.pattern + 1u != ui.shown_pattern) {   /* switched: said, shown */
        if (!ui.shown_pattern) pattern_fx_in();
        if (ui.shown_pattern) {
            int_text(seq.pattern + 1, t);
            app_say("PATTERN", t);
        }
        ui.shown_pattern = (uint8_t)(seq.pattern + 1u);
        ui.step_held = -1;
        ui.redraw = 1;
    }
    pattern_fx_keep();
    pown_keep();
    const uint8_t queued = seq.next == SEQ_NO_PATTERN ? 0 : seq.next + 1u;
    if (ui.queued != queued) {
        ui.queued = queued;
        ui.redraw = 1;
    }
    if (queued && now - ui.blink_at >= 250u) {
        ui.blink_at = now;
        if (ui.patterns_until || ui.home_shown) ui.redraw = 1;
        else if (active_page == PAGE_HOME && ui.step_mode) ui.redraw_band = 1;
    }
    if (ui.patterns_until && now >= ui.patterns_until) {
        ui.patterns_until = 0;
        ui.redraw = 1;
    }
    if (ui.home_down && !ui.home_shown && now - ui.home_at >= 300u) {
        ui.home_shown = 1;
        ui.redraw = 1;
    }
    {                                        /* SEQ or EDIT held a while, nothing done with it: its hint (not
                                              * recording live: SEQ erases) */
        const uint8_t h = ui.home_down || ui.preset_down ? 0u :
                          ui.seq_down && !ui.seq_used && !(ui.rec && seq.playing) && now - ui.seq_at >= HINT_MS ?
                          HINT_SEQ : ui.edit_down && !ui.edit_used && now - ui.edit_at >= HINT_MS ?
                          (step_own_down() ? HINT_STEP : HINT_EDIT) : 0u;
        if (h != ui.hint) {
            ui.hint = h;
            ui.redraw = 1;
            if (h)
                hint_say();
        }
    }
    if (seq.playing || ui.keys || !synth_quiet(&synth))
        ui.quiet_at = now;
    else if (!bank_busy(&bank) && bank_count(&bank, BANK_STALE) && now - ui.quiet_at >= 3000u &&
             now - ui.tidy_at >= 250u) {
        ui.tidy_at = now;
        bank_tidy(&bank);
    }
}
