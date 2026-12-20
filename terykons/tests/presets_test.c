#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include "presets/presets.h"
#include "presets/store.h"
#include "seq/bank.h"
#include "dsp/grav_plaits.h"

static uint8_t flash[PRESET_LOG_HI - PRESET_LOG_LO], saved_flash[sizeof flash];
static int budget = -1;
static unsigned erases[8], writes;
const uint8_t *plat_data(uint32_t off) {
    return off >= PRESET_LOG_LO && off < PRESET_LOG_HI ? flash + (off - PRESET_LOG_LO) : 0;
}
int plat_data_write(uint32_t off, const void *data, uint32_t n) {
    assert(off >= PRESET_LOG_LO && off + n <= PRESET_LOG_HI);
    assert((off & 4095u) + n <= 0xF00u); /* last page is reserved for loader compatibility */
    unsigned take = budget < 0 || (unsigned)budget >= n ? n : (unsigned)budget;
    for (unsigned i = 0; i < take; i++) flash[off - PRESET_LOG_LO + i] &= ((const uint8_t *)data)[i];
    if (budget >= 0) budget -= take;
    writes++;
    return take == n ? 0 : -1;
}
int plat_data_erase(uint32_t off) {
    assert((off & 4095u) == 0 && off >= PRESET_LOG_LO && off + 4096 <= PRESET_LOG_HI);
    unsigned take = budget < 0 || budget >= 4096 ? 4096 : (unsigned)budget;
    memset(flash + (off - PRESET_LOG_LO), 255, take);
    if (budget >= 0) budget -= take;
    erases[(off - PRESET_LOG_LO) / 4096]++;
    return take == 4096 ? 0 : -1;
}
static void save(preset_bank_t *b, unsigned slot, const preset_t *p) {
    assert(preset_put(b, slot, p));
    assert(preset_store_flush(b) == 1);
}
/* the same sound: its bytes up to its CHARACTER and SUB, and those (0.71: one without them saved in 200 bytes, the
 * record's rest erased: none, as all 0 is) */
static int same(const preset_t *a, const preset_t *b) {
    return !memcmp(a, b, PRESET_SIZE_070) && !memcmp(preset_chr(a), preset_chr(b), PRESET_CHR_N);
}
static void check_slots(preset_bank_t *b, const preset_t expected[64]) {
    assert(presets_valid(b));
    for (unsigned s = 0; s < 64; s++) {
        const preset_t *p = preset_user(b, s);
        assert(p && same(p, &expected[s]));
    }
}
int main(void) {
    preset_bank_t b;
    preset_t p, q, expected[64];
    memset(flash, 255, sizeof flash);
    preset_store_init(&b);
    assert(b.ok && presets_valid(&b));
    unsigned added = 0;
    for (unsigned drum = 0; drum < 2; drum++)
        for (unsigned e = 0; e < GRAV_ENGINE_ALL; e++)
            for (int id = PRESET_CLUB; id < PRESET_END; id++)
                if (preset_get(&b, e, drum, id, &p)) {
                    assert(preset_valid(&p) && preset_match(&b, &p) == id);
                    assert(!strcmp(p.name, preset_title(&b, e, drum, id)));
                    added++;
                }
    assert(added == 96);
    unsigned factories = 0;
    for (unsigned drum = 0; drum < 2; drum++)
        for (unsigned e = 0; e < GRAV_ENGINE_ALL; e++)
            for (int id = 0; id < (int)PRESET_FACTORY; id++)
                if (preset_get(&b, e, drum, id, &p)) {
                    assert(preset_valid(&p));
                    assert(preset_put(&b, 63, &p));
                    assert(preset_get(&b, e, drum, 67, &q));
                    assert(!memcmp(&p, &q, sizeof p));
                    assert(preset_match(&b, &p) == 67);
                    ++factories;
                }
    assert(factories == 120);
    flash[0xF06] = 'A'; flash[0xF07] = 'T';
    preset_store_init(&b);
    save(&b, 63, &p);
    assert(b.live[63] >= 15);             /* a dirty loader guard page makes its sector unavailable */
    memset(flash, 255, sizeof flash);
    presets_init(&b);
    for (unsigned s = 0; s < 8; s++) assert(preset_put(&b, s, &p));
    assert(!preset_put(&b, 8, &p)); /* a full pending queue explicitly refuses a ninth distinct slot */
    assert(preset_put(&b, 7, &p));
    preset_store_init(&b);
    for (unsigned s = 0; s < 64; s++) {
        assert(preset_get(&b, s % 24, 0, s % 4, &p));
        p.osc[0] = s;
        p.controls.level = 100 - s;
        snprintf(p.name, sizeof p.name, "USER %02u", s + 1);
        save(&b, s, &p);
        expected[s] = p;
    }
    preset_store_init(&b);
    check_slots(&b, expected);
    for (unsigned s = 0; s < 64; s++) {
        assert(preset_get(&b, s % 24, 0, s + 4, &p));
        assert(preset_match(&b, &p) == (int)s + 4);
        assert(!preset_get(&b, (s + 1) % 24, 0, s + 4, &q));
    }
    assert(!preset_put(&b, 64, &p));
    assert(!preset_get(&b, 0, 0, INT_MAX, &p));
    assert(!preset_get(&b, GRAV_ENGINE_ALL, 0, 0, &p));
    assert(!preset_get(&b, GRAV_ENGINE_SYN_KICK, 0, 0, &p));
    assert(!preset_get(&b, GRAV_ENGINE_FM, 1, 0, &p));
    assert(!preset_used(&b, 64));
    /* (0.64) SPEECH's fifth factory sound, past the users' slots: its WORD BANK 6 (Terykons' words); SPEECH's alone */
    assert(preset_get(&b, GRAV_ENGINE_SPEECH, 0, (int)PRESET_WORDS, &p) && preset_valid(&p));
    assert(p.controls.value[3] == 6 && p.osc[2] > 33);
    assert(!strcmp(preset_title(&b, GRAV_ENGINE_SPEECH, 0, (int)PRESET_WORDS), "SHEVCHENKO"));
    assert(preset_category(GRAV_ENGINE_SPEECH, (int)PRESET_WORDS, p.name) == PRESET_CAT_FX);
    assert(preset_match(&b, &p) == PRESET_CUSTOM);
    assert(!preset_get(&b, GRAV_ENGINE_FM, 0, (int)PRESET_WORDS, &q));
    assert(!preset_title(&b, GRAV_ENGINE_FM, 0, (int)PRESET_WORDS));
    assert(!preset_get(&b, GRAV_ENGINE_SPEECH, 0, PRESET_END, &q));
    /* Every cut within payload/header leaves the previous committed sound available after boot. */
    memcpy(saved_flash, flash, sizeof flash);
    p = expected[0]; p.osc[0] = 100; save(&b, 0, &p);
    const unsigned damaged = (unsigned)b.live[0];
    flash[damaged / 15 * 4096 + damaged % 15 * 256 + 32] ^= 1;
    preset_store_init(&b); check_slots(&b, expected); /* bad newest CRC falls back to the previous commit */
    for (int cut = 0; cut < 204; cut++) {
        memcpy(flash, saved_flash, sizeof flash);
        preset_store_init(&b);
        p = expected[0]; p.osc[0] = 100;
        assert(preset_put(&b, 0, &p));
        budget = cut;
        assert(preset_store_flush(&b) < 0);
        budget = -1;
        preset_store_init(&b);
        check_slots(&b, expected);
    }
    memcpy(flash, saved_flash, sizeof flash);
    preset_store_init(&b);
    /* Compaction, wear and reboot under sustained replacement of all 64 slots. */
    for (unsigned n = 0; n < 2000; n++) {
        const unsigned s = n % 64;
        p = expected[s]; p.osc[0] = n % 101;
        save(&b, s, &p); expected[s] = p;
        if (n % 67 == 0) { preset_store_init(&b); check_slots(&b, expected); }
    }
    preset_store_init(&b); check_slots(&b, expected);
    for (unsigned s = 0; s < 8; s++) {
        assert(erases[s]);
        for (unsigned j = 0xF00; j < 4096; j++) assert(flash[s * 4096 + j] == 255);
    }
    /* Interrupted compaction: cuts span copied records, commit headers and the sector erase. */
    for (;;) {
        unsigned free = 0;
        for (unsigned r = 0; r < PRESET_LOG_RECORDS; r++) free += b.state[r] == PRESET_FREE;
        if (free <= 15) break;
        save(&b, 0, &expected[0]);
    }
    memcpy(saved_flash, flash, sizeof flash);
    for (int cut = 0; cut < 7000; cut += 37) {
        memcpy(flash, saved_flash, sizeof flash);
        preset_store_init(&b);
        p = expected[0]; p.osc[0] = 99;
        assert(preset_put(&b, 0, &p));
        budget = cut; const int rc = preset_store_flush(&b); budget = -1;
        preset_store_init(&b);
        for (unsigned s = 0; s < 64; s++) {
            const preset_t *loaded = preset_user(&b, s);
            assert(loaded);
            assert(same(loaded, rc == 1 && s == 0 ? &p : &expected[s]));
        }
    }
    /* Legacy bank import survives interruption, retains all 64 slots and never replaces newer sounds. */
    typedef struct { uint8_t engine, osc[3], tune, shape[3]; char name[11]; uint8_t drum; } old_p;
    struct { uint32_t magic; uint16_t version, reserved; uint32_t used[2]; old_p slot[64]; } old = {0};
    old.magic = 0x47525031u; old.version = 1; old.used[0] = old.used[1] = UINT_MAX;
    for (unsigned s = 0; s < 64; s++) memcpy(&old.slot[s], &expected[s], sizeof(old_p));
    memset(flash, 255, sizeof flash); preset_store_init(&b);
    budget = 500; assert(preset_store_import_021(&b, &old, sizeof old) < 0); budget = -1;
    preset_store_init(&b);
    assert(preset_store_import_021(&b, &old, sizeof old) == 1);
    for (unsigned s = 0; s < 64; s++) {
        const preset_t *loaded = preset_user(&b, s);
        assert(loaded && !memcmp(loaded, &old.slot[s], sizeof(old_p)));
        assert(loaded->controls.level == 100 && loaded->controls.value[0] == GRAV_AUTO);
    }
    p = *preset_user(&b, 0); p.osc[0] = 100; save(&b, 0, &p);
    assert(preset_store_import_021(&b, &old, sizeof old) == 1);
    assert(preset_user(&b, 0)->osc[0] == 100);
    q = p; q.osc[0] = 101; assert(!preset_valid(&q));
    q = p; q.controls.level = 101; assert(!preset_valid(&q));
    q = p; q.controls.flags = GRAV_CUSTOM_FM; assert(!preset_valid(&q));
    q = p; memset(q.name, 'A', 11); assert(!preset_valid(&q));
    q = p; q.name[0] = 1; assert(!preset_valid(&q));
    assert(!preset_get(&b, 0, 0, INT_MIN, &q));
    /* (0.71) a synth sound's CHARACTER and SUB: saved whole (216 bytes) with any of them on, read back so; all 0,
     * saved as 0.52..0.70 saved a sound (200 bytes, the record's rest erased), which a Terykons before reads too,
     * read back as none; a sound 0.70 saved, read, none; out of range, or a drum's, refused; the factory's none */
    memset(flash, 255, sizeof flash);
    {
        typedef struct { uint32_t magic; uint16_t slot, size; uint32_t seq, crc, hcrc; } head_t;
        preset_t s;
        preset_store_init(&b);
        assert(preset_get(&b, 0, 0, 1, &s) && s.mod_set == PRESET_MOD && s.chr_set != PRESET_CHR);
        for (unsigned i = 0; i < PRESET_CHR_N; i++) assert(preset_chr(&s)[i] == 0);
        assert(preset_match(&b, &s) == 1);
        s.chr_set = PRESET_CHR;
        memset(s.chr, 0, sizeof s.chr);
        assert(preset_valid(&s) && preset_match(&b, &s) == 1);   /* (all 0: the factory sound still) */
        s.chr[PRESET_CHR_DRIVE] = 40;
        s.chr[PRESET_CHR_TYPE] = 3;
        s.chr[PRESET_CHR_DRIFT] = 100;
        s.chr[PRESET_CHR_SUB] = 70;
        s.chr[PRESET_CHR_WAVE] = 2;
        s.chr[PRESET_CHR_OCT] = 1;
        s.chr[PRESET_CHR_UNISON] = 2;        /* (0.72) UNISON 3, DETUNE, SPREAD, LADDER */
        s.chr[PRESET_CHR_DETUNE] = 40;
        s.chr[PRESET_CHR_SPREAD] = 70;
        s.chr[PRESET_CHR_MODEL] = 1;
        assert(preset_valid(&s) && preset_match(&b, &s) != 1);
        save(&b, 3, &s);
        p = s;
        memset(p.chr, 0, sizeof p.chr);
        save(&b, 4, &p);
        const head_t *h3 = (const head_t *)flash, *h4 = (const head_t *)(flash + 256);
        assert(h3->slot == 3 && h3->size == sizeof(preset_t) && h4->slot == 4 && h4->size == PRESET_SIZE_070);
        for (unsigned i = sizeof(head_t) + PRESET_SIZE_070; i < 256; i++) assert(flash[256 + i] == 255);
        preset_store_init(&b);
        assert(presets_valid(&b));
        assert(!memcmp(preset_user(&b, 3), &s, sizeof s));
        assert(preset_user(&b, 4)->chr_set != PRESET_CHR);
        assert(same(preset_user(&b, 4), &p));
        q = s; q.chr[PRESET_CHR_TYPE] = PRESET_CHR_TYPES; assert(!preset_valid(&q));
        q = s; q.chr[PRESET_CHR_WAVE] = PRESET_SUB_WAVES; assert(!preset_valid(&q));
        q = s; q.chr[PRESET_CHR_OCT] = PRESET_SUB_OCTS; assert(!preset_valid(&q));
        q = s; q.chr[PRESET_CHR_UNISON] = PRESET_UNISONS; assert(!preset_valid(&q));   /* (0.72) */
        q = s; q.chr[PRESET_CHR_MODEL] = PRESET_FLT_MODELS; assert(!preset_valid(&q));
        q = s; q.chr[PRESET_CHR_UNISON] = PRESET_UNISONS - 1; q.chr[PRESET_CHR_DETUNE] = 100;
        q.chr[PRESET_CHR_SPREAD] = 100; q.chr[PRESET_CHR_MODEL] = PRESET_FLT_MODELS - 1; assert(preset_valid(&q));
        q = s; q.chr[PRESET_CHR_N - 1] = 101; assert(!preset_valid(&q));
        q = s; q.chr_set = 0x3C; q.chr[PRESET_CHR_TYPE] = 200; assert(preset_valid(&q) && preset_chr(&q)[1] == 0);
        assert(preset_get(&b, GRAV_ENGINE_BASS_DRUM, 1, 0, &q) && q.drum && preset_valid(&q));
        q.chr_set = PRESET_CHR; memset(q.chr, 0, sizeof q.chr); assert(!preset_valid(&q));
    }
    /* (0.63) a synth sound 0.37..0.51 saved (its 192 bytes: its LFO and envelope, no filter, the record's rest
     * erased) is read and valid, its SUSTAIN, CURVE, RANGE and VEL as they were then; so is the copy 0.52..0.57 made
     * of it tidying the log (200 bytes, the erased ones with it). 0.58..0.62 refused both for those erased bytes:
     * the sound gone from its slot */
    memset(flash, 255, sizeof flash);
    {
        typedef struct { uint32_t magic; uint16_t slot, size; uint32_t seq, crc, hcrc; } head_t;
        preset_t s;
        uint8_t rec[256], e[PRESET_ENV_N];
        assert(preset_get(&b, 0, 0, 1, &s) && s.mod_set == PRESET_MOD);
        s.env[0] = 12;
        s.lfo[1] = 34;
        memset((uint8_t *)&s + PRESET_SIZE_051, 255, sizeof s - PRESET_SIZE_051);
        for (unsigned full = 0; full < 2; full++) {
            const uint16_t size = full ? (uint16_t)sizeof s : (uint16_t)PRESET_SIZE_051;
            head_t h = {0x50525332u, (uint16_t)(9u + full), size, 1u + full, bank_crc32(&s, size, 0), 0};
            h.hcrc = bank_crc32(&h, offsetof(head_t, hcrc), 0);
            memset(rec, 255, sizeof rec);
            memcpy(rec, &h, sizeof h);
            memcpy(rec + sizeof h, &s, size);
            assert(plat_data_write(PRESET_LOG_LO + full * 256u, rec, sizeof h + size) == 0);
        }
        preset_store_init(&b);
        assert(presets_valid(&b));
        for (unsigned slot = 9; slot < 11; slot++) {
            const preset_t *u = preset_user(&b, slot);
            assert(u && u->mod_set == PRESET_MOD && u->env[0] == 12 && u->lfo[1] == 34 && u->flt_set != PRESET_FLT);
            preset_env(u, e);
            assert(e[0] == 12 && e[PRESET_ENV_SUSTAIN] == PRESET_SUSTAIN_DEFAULT && e[PRESET_ENV_CURVE] == 0 &&
                   e[PRESET_ENV_RANGE] == 0 && preset_vel(u) == 0u);
        }
        s.flt_set = PRESET_FLT;              /* (with a filter the two bytes are its own: out of range, refused) */
        memset(s.flt, 0, sizeof s.flt);
        assert(!preset_valid(&s));
        s.env_sus = 0;
        s.env_curve = 0;
        assert(preset_valid(&s));
    }
    /* (0.37) a sound saved before (its 184 bytes, the record's rest erased: no LFO, no envelope) is read and valid,
     * its LFO and envelope none; one saved now brings them back; out of range, refused */
    memset(flash, 255, sizeof flash);
    {
        typedef struct { uint32_t magic; uint16_t slot, size; uint32_t seq, crc, hcrc; } head_t;
        preset_t s;
        uint8_t rec[256];
        assert(preset_get(&b, 0, 0, 1, &s) && s.mod_set == PRESET_MOD);
        head_t h = {0x50525332u, 5, PRESET_SIZE_036, 1, bank_crc32(&s, PRESET_SIZE_036, 0), 0};
        h.hcrc = bank_crc32(&h, offsetof(head_t, hcrc), 0);
        memset(rec, 255, sizeof rec);
        memcpy(rec, &h, sizeof h);
        memcpy(rec + sizeof h, &s, PRESET_SIZE_036);
        assert(plat_data_write(PRESET_LOG_LO, rec, sizeof h + PRESET_SIZE_036) == 0);
        preset_store_init(&b);
        const preset_t *before = preset_user(&b, 5);
        assert(before && before->mod_set != PRESET_MOD && !memcmp(before->osc, s.osc, 3) && presets_valid(&b));
        p = s;
        p.env[0] = 77;
        p.lfo[1] = 33;
        save(&b, 6, &p);
        preset_store_init(&b);
        assert(preset_user(&b, 6)->mod_set == PRESET_MOD && preset_user(&b, 6)->env[0] == 77 &&
               preset_user(&b, 6)->lfo[1] == 33 && preset_user(&b, 5)->mod_set != PRESET_MOD);
        q = p; q.env[2] = 101; assert(!preset_valid(&q));
        q = p; q.drum = 1; assert(!preset_valid(&q));
        /* (0.58) SUSTAIN and CURVE in the two bytes reserved before: a factory sound's 70, LIN; one saved before
         * (0, 0) the same; saved now, as they were; a sound the same but for them another (not slot 5's: saved
         * before 0.37, any envelope its); out of range, refused. (0.59) RANGE, CURVE's byte's bit 1: LONG as before,
         * SHORT kept and read back, a sound the same but for it another; past it refused */
        uint8_t e[PRESET_ENV_N], e70[PRESET_ENV_N];
        preset_env(&p, e);
        assert(e[PRESET_ENV_SUSTAIN] == 70 && e[PRESET_ENV_CURVE] == 0 && e[PRESET_ENV_RANGE] == 0);
        q = p; q.env_sus = 0; q.env_curve = 0; preset_env(&q, e);
        assert(preset_valid(&q) && e[PRESET_ENV_SUSTAIN] == 70 && e[PRESET_ENV_CURVE] == 0 && e[0] == 77);
        memcpy(e70, e, sizeof e70);
        p.osc[0] = (uint8_t)(p.osc[0] ^ 1u);
        save(&b, 8, &p);
        e[PRESET_ENV_SUSTAIN] = 0;
        e[PRESET_ENV_CURVE] = 1;
        e[PRESET_ENV_RANGE] = 1;
        preset_env_put(&p, e);
        assert(p.env_curve == 3u && preset_valid(&p));
        save(&b, 7, &p);
        preset_store_init(&b);
        preset_env(preset_user(&b, 7), e);
        assert(e[PRESET_ENV_SUSTAIN] == 0 && e[PRESET_ENV_CURVE] == 1 && e[PRESET_ENV_RANGE] == 1 && e[0] == 77);
        assert(preset_match(&b, &p) == (int)PRESET_FACTORY + 7);
        q = p; preset_env_put(&q, e70);
        assert(preset_match(&b, &q) == (int)PRESET_FACTORY + 8);
        q = p; q.env_sus = 102; assert(!preset_valid(&q));
        q = p; q.env_curve = 2; preset_env(&q, e);
        assert(preset_valid(&q) && e[PRESET_ENV_CURVE] == 0 && e[PRESET_ENV_RANGE] == 1);
        assert(preset_match(&b, &q) != (int)PRESET_FACTORY + 7);
        q = p; q.env_curve = 4; assert(preset_valid(&q) && preset_vel(&q) == 2u);   /* (0.62: VEL 2) */
        preset_env(&q, e);
        assert(e[PRESET_ENV_CURVE] == 0 && e[PRESET_ENV_RANGE] == 0);
        assert(preset_match(&b, &q) == PRESET_CUSTOM);
        q = p; preset_vel_put(&q, 64);       /* VEL kept beside CURVE, RANGE; the envelope put back keeps it */
        assert(q.env_curve == (3u | 32u << 2) && preset_vel(&q) == 64u && preset_valid(&q));
        preset_env_put(&q, e70);
        assert(preset_vel(&q) == 64u);
        preset_vel_put(&q, 100);
        assert(preset_vel(&q) == 100u && preset_valid(&q));
        q.env_curve = (uint8_t)(51u << 2); assert(!preset_valid(&q));
        q = p; q.mod_set = 0; q.env_curve = 8; assert(preset_vel(&q) == 0u);   /* (one with no envelope: none) */
    }
    puts("PASS: 216 factory sounds, 64 expanded slots, queue bounds, record cuts, compaction, wear, legacy import, LFO and envelope (SUSTAIN, CURVE, RANGE), VEL, CHARACTER and SUB (200 bytes without them)");
    return 0;
}
