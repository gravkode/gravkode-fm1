/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The song (1.5, HOME's SONG page): rows, each a pattern, how many times it plays and the tracks muted in it; played
 * from the page, edited there, recorded live, kept in the flash.
 * (A part of app.c, included there in its order: one unit with the parts before it.)
 *
 * PLAY on the page plays it from the row chosen; on another page the pattern or the chain, as ever. The audio interrupt
 * takes a row in (seq_t.row_ready): its pattern and its mutes together, on the first step. Here, each frame, the row
 * after the one playing is readied while that one plays its last time. Stopped on the page, the row chosen waits staged
 * (>2 in the header; the pattern playing before stays until PLAY, so opening the page changes nothing), so a MIDI start
 * begins with it too. */

static int song_here(void) { return active_page == PAGE_SONG; }
static int song_dirty(void) { return song.edits != song.saved; }
static int song_cued(void)                   /* stopped, the row chosen staged: its pattern not loaded before PLAY */
{
    return song.cued && !seq.playing && seq.next == song.cued - 1u;
}

/* ---- playing */
static void song_disarm(void)                /* no row to come: its pattern no longer queued */
{
    uint32_t f = plat_lock();
    if (!seq.playing || seq.turns == song.turns) {   /* (a pattern's end since: seen next frame) */
        if (song.cued && seq.next == song.cued - 1u) {
            seq.next = SEQ_NO_PATTERN;
            seq.next_ready = 0;
        }
        seq.row_ready = SEQ_ROW_NONE;
        song.armed = song.cued = 0;
    }
    plat_unlock(f);
}

static void song_arm(uint32_t row)           /* the row to come with the pattern's end, or the start; past the last: stop */
{
    const song_row_t *const r = row < song.s.n ? &song.s.row[row] : 0;
    uint32_t f = plat_lock();
    if (!seq.playing || seq.turns == song.turns) {
        const uint8_t next = !r || r->pattern == seq.pattern ? SEQ_NO_PATTERN : r->pattern;
        if (seq.next != next) {
            seq.next = next;
            seq.next_ready = 0;
        }
        seq.row_mute = !r ? seq.mute : (uint8_t)(r->mute | (song.on ? mixer_mutes() : 0u));
        seq.row_ready = r ? SEQ_ROW_IN : SEQ_ROW_STOP;
        song.armed = (uint8_t)(row + 1u);
        song.cued = r ? (uint8_t)(r->pattern + 1u) : 0u;
    }
    plat_unlock(f);
}

/* the song let go: the mixer's mutes and solos as they were before it. A pattern picked by hand while it plays (or
 * its last row deleted): the pattern plays on, and those come back with its end */
static void song_off(void)
{
    if (song.on) {
        song.on = 0;
        set.mute = song.mute;
        ui.solo = song.solo;
        song_disarm();
        if (seq.playing) {
            uint32_t f = plat_lock();
            seq.row_mute = mixer_mutes();
            seq.row_ready = SEQ_ROW_IN;
            plat_unlock(f);
        }
        ui.redraw = 1;
    } else if (song.armed)
        song_disarm();
    song.armed = song.cued = song.go = 0;
}

static void song_follow(uint32_t turns, int in)   /* playing, a row in or to come: where it is, and the next one ready */
{
    if (!song.on) {                          /* started with a row waiting: the song's */
        song.on = song.gone = 1;
        song.row = (int8_t)(song.armed - 2);
        song.mute = set.mute;
        song.solo = ui.solo;
        ui.redraw = 1;
    }
    if (song.armed && in) {
        if (!song.lifted) {                  /* its first: from here the rows say what sounds, the mixer's mutes from none */
            song.lifted = 1;
            set.mute = ui.solo = 0;
        }
        song.row = (int8_t)(song.armed - 1);
        song.armed = song.cued = song.gone = song.rep = 0;
        ui.redraw = 1;
    } else if (turns != song.turns) {
        song.rep = (uint8_t)clamp((int32_t)(song.rep + (turns - song.turns)), 0, 200);
        ui.redraw = 1;
    }
    song.turns = turns;
    if (!song.s.n) {
        song_off();
        return;
    }
    if (song.gone || song.rep + 1u >= song.s.row[song.row].reps) {
        const uint32_t next = (uint32_t)(song.row + 1);
        song_arm(next < song.s.n || song.s.stop ? next : 0u);
    } else if (song.armed)                   /* (its repeats turned up meanwhile) */
        song_disarm();
    if (!song.gone)
        song.now = song.s.row[song.row].mute;
    if (song.lifted)
        mutes_apply();
}

/* ---- recorded live: each time a pattern has played, a row (or the last one's repeats). A mute counts for the time it
 * was there at the pattern's middle: pressed in its first half it is this one's, in its second the next one's */
static void song_log(uint32_t times)
{
    song_row_t *r = song.rec_n ? &song.s.row[song.s.n - 1u] : 0;
    if (!r) {                                /* (the first: the rows from the cursor on go) */
        song.undo = song.s;
        song.undo_ok = 1;
        song.s.n = song.rec_from;
    }
    song.edits++;
    ui.redraw = 1;
    if (r && r->pattern == song.rec_pat && r->mute == song.rec_mute && r->reps + times <= SONG_REPS)
        r->reps = (uint8_t)(r->reps + times);
    else if (song.s.n < SONG_ROWS) {
        song.s.row[song.s.n++] = (song_row_t){song.rec_pat, (uint8_t)(times < SONG_REPS ? times : SONG_REPS), song.rec_mute};
        song.rec_n++;
    } else {
        song.rec = 0;
        app_say("SONG", "FULL");
    }
}

static void song_rec_end(void)
{
    char t[16], n[4];
    if (song.rec == 2u && song.rec_half)     /* (the last time, more than half of it: a whole one) */
        song_log(1);
    if (song.rec == 1u)
        app_say("SONG REC", "OFF");
    else if (song.rec) {
        int_text(song.rec_n, n);
        t[0] = 0;
        text_cat(t, n);
        text_cat(t, " ROWS");
        app_say("SONG REC", t);
    }
    if (song.rec == 2u)
        song.at = song.rec_from;
    song.rec = song.rec_half = 0;
    ui.redraw = 1;
}

static void song_take(uint32_t turns, int late)
{
    if (song.rec == 1u) {
        if (late)                            /* (REC in a pattern's second half: from the next one) */
            return;
        song.rec = 2;
        song.rec_from = song.at;
        song.rec_n = 0;
        song.turns = turns;
    }
    if (turns != song.turns)
        song_log(turns - song.turns);
    song.turns = turns;
    song.rec_half = (uint8_t)late;
    if (!late) {
        song.rec_pat = seq.pattern;
        song.rec_mute = seq.mute;
    }
}

static uint32_t song_top(void)               /* the first row shown: around the one playing, or the cursor for 3 s after it
                                              * was used */
{
    const int32_t last = (int32_t)song.s.n - (int32_t)SONG_SHOWN + 1;
    const int32_t at = song.on && plat_ms() - song.touched > 3000u ? song.row : song.rec == 2u ? song.s.n : song.at;
    return (uint32_t)clamp(at - (int32_t)SONG_SHOWN / 2, 0, last > 0 ? last : 0);
}

static void song_clear_held(void)            /* OCT- held on the page: every row */
{
    if (!song.del_at || !(ui.btn >> B_OCTDN & 1u))
        song.del_at = 0;
    else if (plat_ms() - song.del_at >= 900u) {
        song.del_at = 0;
        song.s.n = song.at = 0;
        song.edits++;
        ui.redraw = 1;
        app_say("SONG CLEARED", "HOME+SEQ UNDO");
    }
}

/* each frame, before the patterns' */
static void song_update(void)
{
    uint32_t f = plat_lock();
    const uint32_t turns = seq.turns;
    const int playing = seq.playing, in = seq.row_ready == SEQ_ROW_NONE;
    const int late = song.rec && playing && seq.pat_steps * 2u > seq_length(&seq.pat);
    plat_unlock(f);
    song_clear_held();
    if (!playing) {
        if (song.playing) {                  /* stopped, by hand or at the song's end */
            song_off();
            seq.row_ready = SEQ_ROW_NONE;
            mutes_apply();
            if (song.rec == 2u)
                song_rec_end();
            song.playing = song.lifted = 0;
        }
        song.turns = turns;
        if (!song_here() || !song.s.n || song.rec || files_restart) {
            if (song.armed)
                song_off();
        } else if (seq.next == SEQ_NO_PATTERN || song_cued())
            song_arm(song.at < song.s.n ? song.at : 0u);
    } else {
        song.playing = 1;
        if (song.on || song.armed)
            song_follow(turns, in);
        else if (song.rec)
            song_take(turns, late);
        else
            song.lifted = 0;
    }
    if (song_here() && song.top != song_top()) {
        song.top = (uint8_t)song_top();
        ui.redraw = 1;
    }
}

static int song_go(void)                     /* PLAY on the page: the song, once its row is ready (patterns()) */
{
    if (!song_here() || !song.s.n || song.rec)
        return 0;
    song.go = 1;
    app_say("PLAY", "SONG");
    return 1;
}

/* ---- edited */
static int song_touch(void)                  /* the cursor used: 0 if it was out of sight (shown first, nothing changed) */
{
    const uint32_t top = song_top();
    const int seen = song.at >= top && song.at < top + SONG_SHOWN;
    ui.redraw = 1;
    if (song.rec == 2u) {
        app_say("SONG REC", "REC TO END");
        return 0;
    }
    song.touched = plat_ms();
    return seen;
}

static void song_say(void)                   /* ROW 3: P2 X4; END: LOOP */
{
    char a[8], t[16];
    a[0] = t[0] = 0;
    if (song.at >= song.s.n) {
        app_say("END", song.s.stop ? "STOP" : "LOOP");
        return;
    }
    const song_row_t *r = &song.s.row[song.at];
    text_num(a, "ROW ", song.at + 1);
    text_num(t, "P", r->pattern + 1);
    text_num(t, " X", r->reps);
    app_say(a, t);
}

static void song_select(int32_t e)
{
    if (!song_touch())
        return;
    song.at = (uint8_t)clamp((int32_t)song.at + e, 0, song.s.n);
    song_say();
}

static int song_put(uint32_t at, song_row_t r)   /* a row put in before row at */
{
    if (song.s.n >= SONG_ROWS) {
        app_say("SONG", "FULL");
        return 0;
    }
    for (uint32_t i = song.s.n; i > at; i--)
        song.s.row[i] = song.s.row[i - 1u];
    song.s.row[at] = r;
    song.s.n++;
    if (song.on && song.row >= (int32_t)at)
        song.row++;
    song.edits++;
    return 1;
}

static void song_key(int w, int b)           /* a white key: the row's pattern (at END a row added); black 1..8 its mutes */
{
    if (song.rec == 2u) {                    /* (recording: they play it) */
        if (w >= 0)
            pattern_pick(w);
        else if (b >= 0 && b < (int)SYNTH_TRACKS)
            mute_toggle((uint32_t)b);
        return;
    }
    if (!song_touch())
        return;
    if (song.at >= song.s.n) {
        if (w < 0)
            app_say("END", "WHITE KEY ADDS");
        else if (song_put(song.s.n, (song_row_t){(uint8_t)w, 1, 0})) {
            song_say();
            song.at = song.s.n;              /* (END again, for the next one) */
        }
        return;
    }
    song_row_t *r = &song.s.row[song.at];
    if (w >= 0) {
        r->pattern = (uint8_t)w;
        song_say();
    } else if (b >= 0 && b < (int)SYNTH_TRACKS) {
        r->mute ^= (uint8_t)(1u << b);
        app_say(TRACK_NAME[b], r->mute >> b & 1u ? "MUTE" : "ON");
    } else
        return;
    song.edits++;
}

static void song_turn(uint32_t i, int32_t e)   /* K1 the row's PATTERN, K2 its REPEAT, K3 AT END, K4 the row MOVED */
{
    if (!song_touch())
        return;
    if (i == 2u) {
        const uint8_t was = song.s.stop;
        song.s.stop = e > 0;
        app_say("AT END", song.s.stop ? "STOP" : "LOOP");
        if (song.s.stop == was)
            return;
    } else if (song.at >= song.s.n) {
        app_say("END", "WHITE KEY ADDS");
        return;
    } else if (i == 3u) {
        const uint32_t to = (uint32_t)clamp((int32_t)song.at + (e > 0 ? 1 : -1), 0, song.s.n - 1), from = song.at;
        const song_row_t r = song.s.row[from];
        song.s.row[from] = song.s.row[to];
        song.s.row[to] = r;
        if (song.on && !song.gone)
            song.row = song.row == (int)from ? (int8_t)to : song.row == (int)to ? (int8_t)from : song.row;
        song.at = (uint8_t)to;
        song_say();
    } else {
        song_row_t *r = &song.s.row[song.at];
        if (i)
            r->reps = (uint8_t)clamp((int32_t)r->reps + e, 1, SONG_REPS);
        else
            r->pattern = (uint8_t)clamp((int32_t)r->pattern + e, 0, (int32_t)BANK_PATTERNS - 1);
        song_say();
    }
    song.edits++;
}

static void song_row_press(int add)          /* OCT+: the row again after itself; OCT-: the row out (at END the last one) */
{
    if (!song_touch() || (add && !song.s.n))
        return;
    if (add) {
        const uint32_t at = song.at < song.s.n ? song.at : song.s.n - 1u;
        if (song_put(at + 1u, song.s.row[at])) {
            song.at = (uint8_t)(at + 1u);
            song_say();
        }
        return;
    }
    if (!song.s.n)
        return;
    song.undo = song.s;
    song.undo_ok = 1;
    song.del_at = plat_ms() | 1u;
    const uint32_t at = song.at < song.s.n ? song.at : song.s.n - 1u;
    for (uint32_t i = at; i + 1u < song.s.n; i++)
        song.s.row[i] = song.s.row[i + 1u];
    song.s.n--;
    if (song.on && song.row >= (int32_t)at) {
        song.gone |= song.row == (int)at;
        song.row--;
    }
    if (song.at > song.s.n)
        song.at = song.s.n;
    song.edits++;
    app_say("ROW", "DELETED");
}

static void song_rec_press(void)             /* REC on the page */
{
    if (song.on)
        app_say("SONG REC", "STOP FIRST");
    else if (song.rec)
        song_rec_end();
    else {
        song_off();
        song.rec = 1;
        app_say("SONG REC", seq.playing ? "ON" : "PLAY STARTS");
    }
    ui.redraw = 1;
}

static int song_undo(void)                   /* HOME + SEQ on the page: a row deleted, the song cleared or recorded over */
{
    if (!song_here() || !song.undo_ok || song.rec)
        return 0;
    const song_t now = song.s;
    song.s = song.undo;                      /* (its rows: AT END as it is now) */
    song.s.stop = now.stop;
    song.undo = now;
    if (song.at > song.s.n)
        song.at = song.s.n;
    if (song.on && song.row >= (int32_t)song.s.n) {
        song.gone = 1;
        song.row = (int8_t)(song.s.n - 1);
    }
    song.edits++;
    ui.redraw = 1;
    app_say(song.undo_ok == 1u ? "UNDO" : "REDO", "SONG");
    song.undo_ok ^= 3u;
    return 1;
}

/* ---- kept: SONG_LO's two sectors, a record a page, one after another; the newest whole one counts. A sector's last page
 * is never written (plat.h: the update loader's). A full sector: the other one erased, so there is always one */
#define SONG_PAGES 15u
typedef struct { uint32_t crc, seq; song_t s; } song_rec_t;   /* (crc: of what is after it) */
_Static_assert(sizeof(song_rec_t) <= 256 && SONG_LO >= PRESET_LOG_HI && SONG_LO + 0x2000u <= PLAT_XDATA1_HI, "a page each");

static uint32_t song_place(uint32_t i) { return SONG_LO + i / SONG_PAGES * 0x1000u + i % SONG_PAGES * 256u; }

static int song_valid(const song_t *s)
{
    int ok = s->magic == SONG_MAGIC && s->n <= SONG_ROWS && s->stop <= 1u;
    for (uint32_t i = 0; ok && i < s->n; i++)
        ok = s->row[i].pattern < BANK_PATTERNS && s->row[i].reps && s->row[i].reps <= SONG_REPS;
    return ok;
}

static const song_t *song_stored(void)       /* the newest in the flash (0: none); song.last its page + 1 */
{
    const song_t *found = 0;
    song.last = 0;
    for (uint32_t i = 0; i < 2u * SONG_PAGES; i++) {
        const song_rec_t *r = (const song_rec_t *)plat_data(song_place(i));
        if (r && r->s.magic == SONG_MAGIC && (!found || (int32_t)(r->seq - song.seq) > 0) &&
            r->crc == bank_crc32(&r->seq, sizeof *r - sizeof r->crc, 0) && song_valid(&r->s)) {
            found = &r->s;
            song.seq = r->seq;
            song.last = (uint8_t)(i + 1u);
        }
    }
    return found;
}

static int song_save(void)
{
    song_rec_t r = {.s = song.s};
    uint32_t i = 0;
    if (song_stored())
        i = song.last % (2u * SONG_PAGES);
    r.seq = song.last ? song.seq + 1u : 1u;
    r.crc = bank_crc32(&r.seq, sizeof r - sizeof r.crc, 0);
    for (uint32_t k = 0; k < 2u; k++) {      /* (a page with something else in it: the other sector from its start) */
        const uint32_t *p = (const uint32_t *)plat_data(song_place(i));
        uint32_t used = !p;
        for (uint32_t w = 0; w < 64u && !used; w++)
            used = p[w] != 0xFFFFFFFFu;
        if (!used)
            break;
        if (i % SONG_PAGES)
            i = i < SONG_PAGES ? SONG_PAGES : 0u;
        else if (plat_data_erase(song_place(i)))
            return -1;
    }
    if (plat_data_write(song_place(i), &r, sizeof r) || memcmp(plat_data(song_place(i)), &r, sizeof r))
        return -1;
    song.saved = song.edits;
    return 0;
}

static void song_keep(void)                  /* SAVE's, or stopped a while (settings_autosave) */
{
    if (song_dirty() && song_save()) {
        song.saved = song.edits;             /* (said once; again with the next edit or SAVE) */
        app_say("SONG", "SAVE FAILED");
    }
    ui.redraw = 1;
}

static void song_init(void)
{
    memset(&song, 0, sizeof song);
    const song_t *s = song_stored();
    if (s)
        song.s = *s;
    song.s.magic = SONG_MAGIC;
}
