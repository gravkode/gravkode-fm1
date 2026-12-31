/* Terykons' work as files for a computer: fm1-base's companion services (fm1.toml companion = true,
 * base/docs/COMPANION.md). Its page (the site's companion/) and tools/fm1_companion.py list them, back them all up
 * into one zip and put them back, or one at a time: a librarian.
 *
 *   pattern01..16  each pattern as saved (seq.h's seq_pattern_t; SEQ_PATTERN_V018 bytes if saved by 0.18..0.34 and
 *                  never since), read from the bank; written into a free slot of the bank as it comes, its header last
 *                  (seq/bank.c bank_ext_*): a cable pulled leaves the pattern as it was. Deleted: empty (every copy's
 *                  header erased). The one on screen is loaded again, its unsaved edits gone with it: the list marks it
 *                  (1.7: PLAT_FF_OPEN), and the packs page (web/packs) leaves it alone. (1.3) One with
 *                  sounds or a mixer of its own (app/own.c own_rec_t) has them after its seq_pattern_t.
 *   preset01..64   each user sound as saved (presets.h's preset_t), from the log; written to it whole at the end
 *                  (presets/store.c preset_store_write). An empty one sent leaves the slot as it is (the log has no
 *                  way to empty one).
 *   song           (1.5) the song's rows as saved (song_t), from its own two sectors; deleted: none.
 *   settings       GLO's and the mixer's settings, the song's tempo, the pattern it was on (settings_t), from the
 *                  store; written whole, checked as at power-on. The FM-1 restarts with them once the computer has
 *                  been quiet FILES_QUIET_MS (it is the list's last file, so a restore sends it last).
 *
 * Writes and deletes only while stopped (app_file_busy: an erase may make room). A computer's write never sees the
 * edits not yet saved: a backup is what SAVE kept. Part of app.c (after its patterns and presets, before app_frame). */

#define FILES_PATTERNS BANK_PATTERNS
#define FILES_PRESETS PRESET_USERS
#define FILES_SONG (FILES_PATTERNS + FILES_PRESETS)
#define FILES_SETTINGS (FILES_SONG + 1u)
#define FILES_N (FILES_SETTINGS + 1u)


static char files_name[12];
typedef union {                              /* a preset, the song or the settings on their way in (whole at the commit) */
    uint8_t b[sizeof(settings_t)];
    preset_t p;
    song_t song;
    settings_t s;
} files_in_t;
_Static_assert(sizeof(files_in_t) <= sizeof(seq_pattern_t) && _Alignof(files_in_t) <= _Alignof(seq_pattern_t), "room for a file");
#define files_in (*(files_in_t *)(void *)&staged)   /* (1.16: 1.8 KB of its own before) */

/* that room lent to the file under way: take 1 from now on (its beginning, each piece), -1 no longer. Lost once a pattern
 * may need it (PLAY, the song's too: its row waits for the room), or no piece of the file has come for a while */
static int files_lent(int take)
{
    static uint8_t lent;
    static uint32_t at;
    if (take > 0) {
        seq.next_ready = 0;
        at = plat_ms();
    }
    if (take)
        lent = take > 0;
    else if (seq.playing || song.go || plat_ms() - at >= FILES_QUIET_MS)
        lent = 0;
    return lent;
}

static void files_named(const char *what, uint32_t n)
{
    files_name[0] = 0;
    text_cat(files_name, what);
    if (n) {
        char t[3] = {(char)('0' + n / 10u), (char)('0' + n % 10u), 0};
        text_cat(files_name, t);
    }
}

uint32_t app_file_count(void) { return FILES_N; }

int app_file(uint32_t i, plat_file_info_t *f)
{
    files_at = plat_ms();
    if (i >= FILES_N)
        return -1;
    f->name = files_name;
    if (i < FILES_PATTERNS) {
        files_named("pattern", i + 1u);
        f->kind = PLAT_FK_PATTERN;
        f->flags = PLAT_FF_READ | PLAT_FF_WRITE | PLAT_FF_DELETE | (i == seq.pattern ? PLAT_FF_OPEN : 0u);   /* (1.7) */
        f->size = bank_size(&bank, i);
        f->room = sizeof(seq_pattern_t) + BANK_OWN_MAX;
    } else if (i < FILES_SONG) {
        files_named("preset", i - FILES_PATTERNS + 1u);
        f->kind = PLAT_FK_PRESET;
        f->flags = PLAT_FF_READ | PLAT_FF_WRITE;
        f->size = preset_store_saved(&user_presets, i - FILES_PATTERNS) ? sizeof(preset_t) : 0u;
        f->room = sizeof(preset_t);
    } else if (i == FILES_SONG) {
        const song_t *s = song_stored();
        files_named("song", 0);
        f->kind = PLAT_FK_PROJECT;
        f->flags = PLAT_FF_READ | PLAT_FF_WRITE | PLAT_FF_DELETE;
        f->size = s && s->n ? sizeof *s : 0u;
        f->room = sizeof *s;
    } else {
        const int n = plat_store_size(OBJ_SETTINGS);
        files_named("settings", 0);
        f->kind = PLAT_FK_SETTINGS;
        f->flags = PLAT_FF_READ | PLAT_FF_WRITE;
        f->size = n > 0 ? (uint32_t)n : 0u;
        f->room = sizeof(settings_t);
    }
    return 0;
}

int app_file_read(uint32_t i, uint32_t off, uint8_t *dst, uint32_t n)
{
    files_at = plat_ms();
    if (i < FILES_PATTERNS) {
        const seq_pattern_t *p = bank_pattern(&bank, i);
        if (!p || off + n > bank_size(&bank, i))
            return -1;
        memcpy(dst, (const uint8_t *)p + off, n);
        return 0;
    }
    if (i <= FILES_SONG) {
        const void *p = i == FILES_SONG ? (const void *)song_stored() :
                                          (const void *)preset_store_saved(&user_presets, i - FILES_PATTERNS);
        if (!p || off + n > (i == FILES_SONG ? sizeof(song_t) : sizeof(preset_t)))
            return -1;
        memcpy(dst, (const uint8_t *)p + off, n);
        return 0;
    }
    if (i == FILES_SETTINGS) {
        settings_t s;
        const int got = plat_store_load(OBJ_SETTINGS, &s, sizeof s);
        if (got < 0 || off + n > (uint32_t)got)
            return -1;
        memcpy(dst, (const uint8_t *)&s + off, n);
        return 0;
    }
    return -1;
}

int app_file_busy(void)
{
    return seq.playing || seq_starting() || song.go || bank_busy(&bank);
}

int app_file_begin(uint32_t i, uint32_t size)
{
    files_at = plat_ms();
    if (i < FILES_PATTERNS)
        return bank_ext_begin(&bank, i, size);
    files_lent(1);
    if (i == FILES_SONG)
        return size == sizeof(song_t) ? 0 : -1;
    if (i < FILES_SONG) {
        memset(&files_in, 0xFF, sizeof files_in);   /* (a sound saved before 0.37: no LFO, no envelope; 0.52: no
                                                     * filter) */
        return size == sizeof(preset_t) || size == PRESET_SIZE_070 || size == PRESET_SIZE_051 ||
               size == PRESET_SIZE_036 || size == 0u ? 0 : -1;
    }
    if (i == FILES_SETTINGS) {
        memset(&files_in, 0, sizeof files_in);
        return set_size_known((int)size) ? 0 : -1;
    }
    return -1;
}

int app_file_write(uint32_t i, uint32_t off, const uint8_t *src, uint32_t n)
{
    files_at = plat_ms();
    if (i < FILES_PATTERNS)
        return bank_ext_write(&bank, off, src, n);
    if (!files_lent(0) || i > FILES_SETTINGS || off > sizeof files_in.b || n > sizeof files_in.b - off)
        return -1;
    files_lent(1);
    memcpy(files_in.b + off, src, n);
    return 0;
}

static void files_said(const char *what, uint32_t n)
{
    char t[16];
    files_named(what, n);
    t[0] = 0;
    text_cat(t, files_name);
    app_say("USB", t);
}

static int files_song_in(void)               /* (1.5) the song from a computer, or none: kept at once */
{
    song.at = song.undo_ok = 0;
    song.edits++;
    ui.redraw = 1;
    files_said("SONG", 0);
    return song_save();
}

/* pattern n changed under the app: the one on screen loaded again (as saved), the patterns' dots afresh */
static void files_pattern_changed(uint32_t n)
{
    if (n == seq.pattern) {
        const own_rec_t *const its = pown_saved(n);   /* (1.3) */
        const uint32_t sum = its ? pown_sum(its, own_parts(its)) : 0u;
        uint32_t f = plat_lock();
        seq_load(&seq, bank_pattern(&bank, n));
        pown_in(its, 0);
        pown.sum = sum;
        pattern_fx_in();
        seq.saved = seq.edits;               /* (as saved: nothing to save) */
        undo_of = -1;                        /* (1.6.1: what UNDO kept was of the pattern it replaced) */
        plat_unlock(f);
        ui.step_held = -1;
    }
    seq.next_ready = 0;                      /* (1.16: it may be the one readied to play next: read again) */
    ui.redraw = 1;
}

int app_file_commit(uint32_t i, uint32_t size, uint32_t crc)
{
    files_at = plat_ms();
    if (i < FILES_PATTERNS) {
        if (bank_ext_commit(&bank, crc))
            return -1;
        files_pattern_changed(i);
        files_said("PATTERN ", i + 1u);
        return 0;
    }
    if (!files_lent(0))
        return -1;
    files_lent(-1);                          /* (read below at once: nothing takes the room before it returns) */
    if (i == FILES_SONG) {
        if (size != sizeof(song_t) || !song_valid(&files_in.song))
            return -1;
        song.s = files_in.song;
        return files_song_in();
    }
    if (i < FILES_SONG) {
        if (!size)                           /* (an empty one: the slot as it is) */
            return 0;
        if (preset_store_write(&user_presets, i - FILES_PATTERNS, &files_in.p))
            return -1;
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {   /* (each track's sound matched again) */
            preset_t p;
            preset_capture(t, &p);
            preset_id[t] = (int8_t)preset_match(&user_presets, &p);
        }
        sound_gen++;  /* Refresh step sounds that reference the replaced slot. */
        preset_dirty = user_presets.n_pending != 0;
        ui.redraw = 1;
        files_said("PRESET ", i - FILES_PATTERNS + 1u);
        return 0;
    }
    if (i == FILES_SETTINGS) {
        settings_t s = files_in.s;           /* (checked as at power-on; saved as it came) */
        if (!set_size_known((int)size) || s.magic != SET_MAGIC || s.engine_id >= GRAV_ENGINE_COUNT ||
            s.octave < -2 || s.octave > 2)
            return -1;
        settings_upgrade(&s, (int)size);
        if (!settings_valid(&s, (int)size) || plat_store_save(OBJ_SETTINGS, files_in.b, size))
            return -1;
        files_restart = 1;
        app_say("SETTINGS IN", "RESTARTING");
        return 0;
    }
    return -1;
}

int app_file_delete(uint32_t i)
{
    files_at = plat_ms();
    if (i == FILES_SONG) {
        song.s.n = song.s.stop = 0;
        return files_song_in();
    }
    if (i >= FILES_PATTERNS || bank_remove(&bank, i))
        return -1;
    files_pattern_changed(i);
    files_said("EMPTY ", i + 1u);
    return 0;
}

/* (app_frame) settings in: the restart once the computer is quiet and the FM-1 stopped */
static void files_poll(uint32_t now)
{
    if (files_restart && now - files_at >= FILES_QUIET_MS && !seq.playing)
        plat_restart();
}
