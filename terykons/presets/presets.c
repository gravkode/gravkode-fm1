#include "presets.h"
#include "places.h"
#include "../dsp/grav_plaits.h"
#include <string.h>

_Static_assert(sizeof(preset_t) == 216 && __builtin_offsetof(preset_t, mod_set) == PRESET_SIZE_036 &&
               __builtin_offsetof(preset_t, flt_set) == PRESET_SIZE_051 &&
               __builtin_offsetof(preset_t, chr_set) == PRESET_SIZE_070,
               "expanded preset record layout (0.37: its LFO and envelope after 0.22's; 0.52: its filter; 0.71 its "
               "CHARACTER and SUB)");

const uint8_t *preset_filter(const preset_t *p)
{
    static const uint8_t open[PRESET_FLT_N] = PRESET_FLT_DEFAULT;
    return p->flt_set == PRESET_FLT ? p->flt : open;
}

const uint8_t *preset_chr(const preset_t *p)
{
    static const uint8_t none[PRESET_CHR_N];
    return p->chr_set == PRESET_CHR && !p->drum ? p->chr : none;
}

_Static_assert(PLACES_N < 256u, "a place's number in a byte");
typedef struct { uint8_t place, osc[3], bass; } factory_t;   /* (1.16: its name's number in places.h, PLACE_NONE: INIT;
                                                              * 0.48: bass, its kind) */
#define F(n,a,b,c) {PLACE_##n,{a,b,c},0}
#define FB(n,a,b,c) {PLACE_##n,{a,b,c},1}
#define INIT F(NONE,65,50,75)
/* Starting points, rather than imitations of named instruments. Engine IDs are the saved IDs, not ALGO order.
 * These tables live in flash. Listening and refining the bank on the instrument is a separate musical task.
 * (0.48) Each named after a place of Donetsk oblast (places.h), what it was called before beside it. */
static const factory_t factory[GRAV_ENGINE_ALL][PRESET_FACTORY] = {
    {INIT,F(OLHYNKA,20,35,35),F(KRAMATORSK,55,30,60),F(MAKIIVKA,85,70,90)},          /* soft, brass, hard fold */
    {INIT,F(SVIATOHIRSK,25,10,35),FB(SHAKHTARSK,40,20,0),F(MARIUPOL,85,70,85)},       /* sine bell, FM bass, metal */
    {INIT,F(DRUZHKIVKA,0,65,20),F(DEBALTSEVE,75,0,15),F(SIVERSK,65,65,85)},           /* saw duo, square duo, detuned */
    {INIT,F(LYMAN,58,42,10),F(YENAKIIEVE,60,70,70),F(KOSTIANTYNIVKA,85,85,95)},       /* wood, metal, glass */
    {INIT,F(HRANITNE,20,30,20),F(VOLNOVAKHA,55,55,50),F(DOKUCHAIEVSK,85,75,85)},      /* low grain, vowel, high grain */
    {INIT,F(DOLYNA,20,20,25),F(KAMIANKA,50,70,50),F(SVITLODARSK,85,40,90)},           /* round, hollow, bright */
    {INIT,F(AMVROSIIVKA,20,20,0),F(BAKHMUT,50,60,35),F(CHASIV_YAR,80,35,80)},         /* tables A, B, C */
    {INIT,F(OLEKSANDRIVKA,20,20,15),F(MARINKA,50,40,45),F(SHYROKYNE,75,75,85)},       /* open, minor, wide */
    {INIT,F(YALTA,30,20,0),F(HORLIVKA,70,65,25),F(SLOVIANSK,50,50,85)},               /* vowel, formant, words */
    {INIT,F(TERNY,20,30,20),F(MYRNOHRAD,55,60,60),F(DONETSK,90,80,85)},               /* sparse, cluster, dense */
    {INIT,F(VUHLEDAR,35,20,20),F(NOVOAZOVSK,65,85,60),F(SNIZHNE,95,15,90)},           /* dark, whistle, air */
    {INIT,F(SOLEDAR,55,54,35),F(VODIANE,65,65,65),F(ZUHRES,95,85,90)},                /* dust, rain, burst */
    {INIT,F(SPIRNE,66,32,20),F(POKROVSK,65,55,50),F(MYKOLAIVKA,63,76,85)},            /* pluck, round, ring */
    {INIT,F(HIRNYK,35,20,35),F(VUHLEHIRSK,50,65,65),F(KALMIUSKE,85,45,95)},           /* short, deep, hard */
    {INIT,F(TORETSK,40,20,45),F(ZALIZNE,65,45,80),F(DOBROPILLIA,80,85,65)},           /* tight, wire, long */
    {INIT,F(ZARICHNE,45,10,40),F(PAVLOPIL,65,80,65),F(BLAHODATNE,90,40,90)},          /* closed, open, bright */
    {INIT,F(SHAKHOVE,20,20,10),F(AVDIIVKA,45,50,85),F(OCHERETYNE,90,75,25)},          /* sub, acid, open */
    {INIT,F(NOVOHRODIVKA,20,25,20),F(KURAKHOVE,60,60,50),F(KHARTSYZK,90,85,85)},      /* round, bent, hard */
    {INIT,F(SELYDOVE,50,50,0),F(BILOZERSKE,65,50,35),F(RODYNSKE,75,60,82)},           /* patches 01, 12, 27 */
    {INIT,F(YASYNUVATA,50,50,0),F(ILOVAISK,65,50,35),F(ZHDANIVKA,75,60,82)},          /* patches 01, 12, 27 */
    {INIT,F(BOHORODYCHNE,50,50,0),F(RAIHORODOK,65,50,35),F(CHERKASKE,75,60,82)},      /* patches 01, 12, 27 */
    {INIT,F(TONENKE,20,25,15),F(NIKOLSKE,55,60,50),F(VELYKA_NOVOSILKA,90,80,85)},     /* small, orbit, wide */
    {INIT,F(SEREBRIANKA,20,20,15),F(NIU_YORK,70,50,50),F(KRASNA_HORA,90,85,85)},      /* soft, ensemble, high */
    {INIT,F(PROHRES,0,25,0),F(MYRONIVSKYI,20,60,45),F(TALAKIVKA,85,40,80)},           /* pulse, chord, arpeggio */
    {INIT,F(BILYTSKE,35,20,35),F(UKRAINSK,50,65,65),F(CHYSTIAKOVE,85,45,95)},         /* short, deep, hard */
    {INIT,F(YAMPIL,40,20,45),F(KHRESTIVKA,65,45,80),F(STAROBESHEVE,80,85,65)},        /* tight, wire, long */
    {INIT,F(ZHELANNE,45,10,40),F(MANHUSH,65,80,65),F(MOSPYNE,90,40,90)}               /* closed, open, bright */
};
/* (0.64) SPEECH's fifth (PRESET_WORDS): a word of Terykons' own bank, its WORD BANK 6 (named after a place of the
 * oblast, as the others, Shevchenko's: the poet's word) */
static const factory_t words_sound = F(SHEVCHENKO,50,50,85);
#undef INIT
#undef F
#undef FB

uint32_t preset_places(void) { return (uint32_t)PLACES_N; }
const char *preset_place(uint32_t i) { return i < PLACES_N ? PLACES[i] : ""; }
static const char *factory_name(const factory_t *f) { return f->place ? PLACES[f->place - 1u] : "INIT"; }

static int drum_engine(uint32_t e) { return (e >= 13u && e <= 15u) || (e >= 24u && e < GRAV_ENGINE_ALL); }
/* env_sus and env_curve are the sound's own (preset_valid) */
static int preset_tail(const preset_t *p) { return p->mod_set == PRESET_MOD && p->flt_set == PRESET_FLT; }
int preset_valid(const preset_t *p)
{
    if (p->engine >= GRAV_ENGINE_ALL || p->drum > 1 ||
        (p->drum ? !drum_engine(p->engine) : p->engine >= GRAV_ENGINE_COUNT) || p->tune > 100 ||
        !grav_controls_valid(p->engine, &p->controls))
        return 0;
    for (uint32_t i = 0; i < 3; i++)
        if (p->osc[i] > 100 || p->shape[i] > 100) return 0;
    if (p->mod_set == PRESET_MOD) {          /* (0.37) its LFO and envelope */
        for (uint32_t i = 0; i < 3; i++)
            if (p->drum || p->lfo[i] > (i == 2 ? 101 : 100) || p->env[i] > 100) return 0;   /* (0.52: LFO DEST 101, CUTOFF) */
        /* (0.58 SUSTAIN, CURVE; 0.59 RANGE; 0.62 VEL) in the record's last two bytes, its own with its filter alone
         * (every synth sound saved since 0.52 has one; 0, reserved, until 0.58). A sound 0.37..0.51 saved ends before
         * them: erased flash there, and in the copy tidying the log made of it. Until 0.63 such a sound was
         * refused for it (since 0.58: gone from its slot) */
        if (preset_tail(p) && (p->env_sus > 101u || (p->env_curve >> 2) > PRESET_VEL_MAX / 2u)) return 0;
    }
    if (p->flt_set == PRESET_FLT) {          /* (0.52) its filter */
        if (p->drum || p->flt[PRESET_FLT_TYPE] >= PRESET_FLT_TYPES) return 0;
        for (uint32_t i = 0; i < PRESET_FLT_N; i++)
            if (p->flt[i] > 100) return 0;
    }
    if (p->chr_set == PRESET_CHR) {          /* (0.71) its CHARACTER and SUB (any other byte there: none, a sound
                                              * saved before, its record's erased rest) */
        if (p->drum || p->chr[PRESET_CHR_TYPE] >= PRESET_CHR_TYPES || p->chr[PRESET_CHR_WAVE] >= PRESET_SUB_WAVES ||
            p->chr[PRESET_CHR_OCT] >= PRESET_SUB_OCTS || p->chr[PRESET_CHR_UNISON] >= PRESET_UNISONS ||
            p->chr[PRESET_CHR_MODEL] >= PRESET_FLT_MODELS)   /* (0.72) */
            return 0;
        for (uint32_t i = 0; i < PRESET_CHR_N; i++)
            if (p->chr[i] > 100) return 0;
    }
    for (uint32_t i = 0; i < sizeof p->name; i++) {
        if (!p->name[i]) return i != 0;
        if ((uint8_t)p->name[i] < 32 || (uint8_t)p->name[i] > 126) return 0;
    }
    return 0;
}
void presets_init(preset_bank_t *b)
{
    memset(b, 0, sizeof *b);
    for (uint32_t s = 0; s < PRESET_USERS; s++) b->live[s] = -1;
}
int preset_used(const preset_bank_t *b, uint32_t slot)
{
    return preset_user(b, slot) != 0;
}
int presets_valid(const preset_bank_t *b)
{
    if (b->n_pending > PRESET_PENDING) return 0;
    for (uint32_t i = 0; i < PRESET_USERS; i++)
        if (preset_used(b, i) && !preset_valid(preset_user(b, i))) return 0;
    return 1;
}
int preset_put(preset_bank_t *b, uint32_t slot, const preset_t *p)
{
    if (slot >= PRESET_USERS || !preset_valid(p)) return 0;
    uint32_t n;
    for (n = 0; n < b->n_pending; n++) if (b->pending_slot[n] == slot) break;
    if (n == PRESET_PENDING) return 0;
    if (n == b->n_pending) b->n_pending++;
    b->pending_slot[n] = (uint8_t)slot;
    b->pending[n] = *p;
    return 1;
}
#include "three_pack.h"                    /* (0.70) the factory banks packed (three.h as tools/pack_three.py packs it) */
#include "three_packed.h"

/* (1.10) the packed sounds: the simulator's and the browser's as compiled in, an FM-1's beside the image (app/beside.c) */
#ifdef PLAT_HOST
static const uint8_t *three_blob = THREE_BLOB;
#else
static const uint8_t *three_blob;
#endif
void presets_at(const uint8_t *three) { three_blob = three; }

/* Keep the original factory, user and speech IDs stable in saved locks. A bank's sound, packed (three_unpack) */
static const uint8_t *bank_sound(uint32_t e, int drum, int id)
{
    if (id < PRESET_CLUB || id >= PRESET_END || !three_blob) return 0;
    const uint16_t *row = THREE_AT[(id - PRESET_CLUB) % 3];
    const int first = id >= PRESET_OPEN ? 30 : drum ? 24 : 0;
    const int end = id >= PRESET_OPEN ? 32 : drum ? 30 : 24;
    for (int i = first; i < end; i++) {
        const uint8_t *s = three_blob + row[i];
        if (s[offsetof(preset_t, engine)] == e && s[offsetof(preset_t, drum)] == !!drum) return s;
    }
    return 0;
}

int preset_get(const preset_bank_t *b, uint32_t e, int drum, int id, preset_t *p)
{
    if (e >= GRAV_ENGINE_ALL || (drum ? !drum_engine(e) : e >= GRAV_ENGINE_COUNT) || id < 0) return 0;
    if (id >= PRESET_CLUB) {
        const uint8_t *sound = bank_sound(e, drum, id);
        if (!sound) return 0;
        three_unpack(sound, p);
        return 1;
    }
    const int words = e == GRAV_ENGINE_SPEECH && !drum && id == (int)PRESET_WORDS;   /* (0.64) */
    if (id < (int)PRESET_FACTORY || words) {
        const factory_t *f = words ? &words_sound : &factory[e][id];
        memset(p, 0, sizeof *p);
        grav_controls_init(&p->controls);
        if (words)
            p->controls.value[3] = 6u;       /* (its WORD BANK: Terykons' words) */
        p->engine = (uint8_t)e;
        p->drum = !!drum;
        p->tune = 50;
        memcpy(p->osc, f->osc, 3);
        const char *const name = factory_name(f);
        for (uint32_t i = 0; i < sizeof p->name - 1u && name[i]; i++)
            p->name[i] = name[i];            /* (a long one cut: preset_title has it whole) */
        if (!drum) {                         /* (0.37) a factory sound: the LFO and the envelope as they come; (0.52)
                                              * its filter open */
            static const uint8_t lfo[3] = PRESET_LFO_DEFAULT, env[PRESET_ENV_N] = PRESET_ENV_DEFAULT,
                flt[PRESET_FLT_N] = PRESET_FLT_DEFAULT;
            p->mod_set = PRESET_MOD;
            memcpy(p->lfo, lfo, 3);
            preset_env_put(p, env);
            p->flt_set = PRESET_FLT;
            memcpy(p->flt, flt, PRESET_FLT_N);
            /* Let the exciter through before the outer envelope masks its transient. */
            if ((e == GRAV_ENGINE_STRING && id) || (e == GRAV_ENGINE_MODAL && id == 1) ||
                (e == GRAV_ENGINE_PARTICLE && id == 1))
                p->env[PRESET_ENV_ATTACK] = 1;
            if (e == GRAV_ENGINE_FM && id == 2) {
                static const uint8_t bass[PRESET_ENV_N] = {2, 85, 32, 79, 0, 1};
                preset_env_put(p, bass);
                p->controls.aux = 18;
            }
            if (e == GRAV_ENGINE_SIX_OP_2 && id != 1) {
                p->env[PRESET_ENV_ATTACK] = 1;
                p->osc[1] = 72;
            }
        }
        if (drum) {
            /* Dedicated drums expose these controls independently (synth-track drums retain Plaits' fold). */
            static const uint8_t shape[3][4][3] = {
                {{75,75,0},{35,45,0},{65,80,10},{95,95,55}},
                {{75,0,100},{45,0,100},{90,20,100},{65,30,100}},
                {{75,0,100},{40,0,100},{65,10,100},{90,25,100}}
            };
            const uint32_t kind = e >= 24 ? e - 24 : e - 13;
            memcpy(p->shape, shape[kind][id], 3);
            p->osc[2] = 0;                  /* unused on a dedicated drum */
        }
        return 1;
    }
    const uint32_t slot = (uint32_t)id - PRESET_FACTORY;
    const preset_t *saved = preset_user(b, slot);
    if (!saved || saved->engine != e || saved->drum != !!drum) return 0;
    *p = *saved;
    return 1;
}
const char *preset_title(const preset_bank_t *b, uint32_t e, int drum, int id)
{
    preset_t p;
    if (!preset_get(b, e, drum, id, &p)) return 0;
    if (id >= PRESET_CLUB) {
        const uint8_t *sound = bank_sound(e, drum, id);
        return sound ? (const char *)sound + offsetof(preset_t, name) : 0;
    }
    if (id < (int)PRESET_FACTORY) return factory_name(&factory[e][id]);
    if (id == (int)PRESET_WORDS) return factory_name(&words_sound);   /* (0.64) */
    const preset_t *u = preset_user(b, (uint32_t)id - PRESET_FACTORY);
    return u->place >= 1u && u->place <= PLACES_N ? PLACES[u->place - 1u] : u->name;   /* (0.48: its place's name) */
}

const char *const PRESET_CATEGORY[PRESET_CATEGORIES] = {"BASS", "LEAD", "PAD", "PLUCK", "KEYS", "SYNTH", "FX", "MINE",
                                                        "DRUM"};

uint32_t preset_category(uint32_t e, int id)
{
    if (id >= (int)PRESET_FACTORY && id < (int)PRESET_WORDS) return PRESET_CAT_USER;
    if (id >= PRESET_CLUB && e == GRAV_ENGINE_FM) return PRESET_CAT_BASS;
    /* a bass first (0.48: the table says, its name a place's now) */
    if (e < GRAV_ENGINE_ALL && id >= 0 && id < (int)PRESET_FACTORY && factory[e][id].bass)
        return PRESET_CAT_BASS;
    switch (e) {                             /* then by its engine */
    case GRAV_ENGINE_VA_VCF: return PRESET_CAT_BASS;
    case GRAV_ENGINE_WAVESHAPING: case GRAV_ENGINE_PHASE_DISTORTION: case GRAV_ENGINE_CHIPTUNE: return PRESET_CAT_LEAD;
    case GRAV_ENGINE_CHORDS: case GRAV_ENGINE_SWARM: case GRAV_ENGINE_STRING_MACHINE: case GRAV_ENGINE_WAVE_TERRAIN:
        return PRESET_CAT_PAD;
    case GRAV_ENGINE_STRING: case GRAV_ENGINE_MODAL: return PRESET_CAT_PLUCK;
    case GRAV_ENGINE_FM: case GRAV_ENGINE_ADDITIVE: case GRAV_ENGINE_SIX_OP_1: case GRAV_ENGINE_SIX_OP_2:
    case GRAV_ENGINE_SIX_OP_3: return PRESET_CAT_KEYS;
    case GRAV_ENGINE_GRAIN: case GRAV_ENGINE_SPEECH: case GRAV_ENGINE_NOISE: case GRAV_ENGINE_PARTICLE:
        return PRESET_CAT_FX;
    case GRAV_ENGINE_BASS_DRUM: case GRAV_ENGINE_SNARE_DRUM: case GRAV_ENGINE_HI_HAT: case GRAV_ENGINE_SYN_KICK:
    case GRAV_ENGINE_SYN_SNARE: case GRAV_ENGINE_RING_HAT: return PRESET_CAT_DRUM;
    default: return PRESET_CAT_SYNTH;
    }
}

void preset_env(const preset_t *p, uint8_t *env)
{
    static const uint8_t ENV[PRESET_ENV_N] = PRESET_ENV_DEFAULT;
    memcpy(env, ENV, PRESET_ENV_N);
    if (p->mod_set != PRESET_MOD)
        return;
    memcpy(env, p->env, 3);
    if (!preset_tail(p))                     /* (one 0.37..0.51 saved: SUSTAIN, CURVE and RANGE as they were then) */
        return;
    env[PRESET_ENV_SUSTAIN] = p->env_sus && p->env_sus <= 101u ? (uint8_t)(p->env_sus - 1u) : PRESET_SUSTAIN_DEFAULT;
    const uint8_t c = p->env_curve;
    env[PRESET_ENV_CURVE] = c & 1u;
    env[PRESET_ENV_RANGE] = (uint8_t)(c >> 1 & 1u);
}

void preset_env_put(preset_t *p, const uint8_t *env)   /* (its VEL kept) */
{
    memcpy(p->env, env, 3);
    p->env_sus = (uint8_t)(env[PRESET_ENV_SUSTAIN] + 1u);
    p->env_curve = (uint8_t)((env[PRESET_ENV_CURVE] & 1u) | (env[PRESET_ENV_RANGE] & 1u) << 1 | (p->env_curve & ~3u));
}

uint32_t preset_vel(const preset_t *p)
{
    const uint32_t v = (uint32_t)(p->env_curve >> 2) * 2u;
    return preset_tail(p) && v <= PRESET_VEL_MAX ? v : 0u;
}

void preset_vel_put(preset_t *p, uint32_t vel)
{
    p->env_curve = (uint8_t)((p->env_curve & 3u) | ((vel > PRESET_VEL_MAX ? PRESET_VEL_MAX : vel) / 2u) << 2);
}

static int preset_env_same(const preset_t *p, const preset_t *q)
{
    uint8_t a[PRESET_ENV_N], b[PRESET_ENV_N];
    preset_env(p, a);
    preset_env(q, b);
    return !memcmp(a, b, PRESET_ENV_N);
}

int preset_match(const preset_bank_t *b, const preset_t *p)
{
    preset_t q;
    /* A saved sound takes precedence over an identical factory starting point. Ignore its name. */
    for (int k = 0; k < PRESET_END; k++) {
        if (k == (int)PRESET_WORDS) continue;
        const int id = k >= PRESET_CLUB ? k : k < (int)PRESET_USERS ? k + (int)PRESET_FACTORY : k - (int)PRESET_USERS;
        if (preset_get(b, p->engine, p->drum, id, &q) && !memcmp(p->osc, q.osc, 3) &&
            !memcmp(&p->controls, &q.controls, sizeof p->controls) &&
            (!p->drum || (p->tune == q.tune && !memcmp(p->shape, q.shape, 3))) &&
            (p->mod_set != PRESET_MOD || q.mod_set != PRESET_MOD ||   /* (0.37: one saved before: any LFO, envelope) */
             (!memcmp(p->lfo, q.lfo, 3) && preset_env_same(p, &q) && preset_vel(p) == preset_vel(&q))) &&   /* (0.58:
                                                                      * SUSTAIN, CURVE too; 0.62 VEL) */
            !memcmp(preset_filter(p), preset_filter(&q), PRESET_FLT_N) &&   /* (0.52) */
            !memcmp(preset_chr(p), preset_chr(&q), PRESET_CHR_N)) return id;   /* (0.71) */
    }
    return PRESET_CUSTOM;
}
