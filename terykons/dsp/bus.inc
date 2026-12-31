/* (1.4) The master bus (bus.h), owned by the effect's worker: after MASTER's saturation, before LIVE's DJ filter. At
 * rest neither part runs: the mix goes by, sample for sample. */
volatile float grav_glue_db;

__attribute__((minsize)) float grav_bus_attack(uint32_t v) { return 0.1f * fm_exp2f(0.08228819f * (float)v); }             /* 300^(v/100) */
__attribute__((minsize)) float grav_bus_release(uint32_t v) { return v >= BUS_AUTO ? 0.0f : 100.0f * fm_exp2f(0.0362117f * (float)v); }
                                                                                                    /* 12^(v/99) */
__attribute__((minsize)) float grav_bus_freq(uint32_t v) { return 200.0f * fm_exp2f(0.04643856f * (float)v); }              /* 25^(v/100) */

/* GLUE. One gain for both sides, from the louder of them: a peak every GLUE_STEP samples with the lows held back (a
 * kick does not duck the whole mix), a soft knee, the level followed up by ATTACK and down by RELEASE in decibels,
 * the gain straight between the steps. GLUE lowers the threshold, steepens the ratio (2:1 to 3:1) and makes up what a
 * mix at GLUE_LEVEL loses: about as loud all the way round */
#define GLUE_STEP 8u
#define GLUE_KNEE 10.0f
#define GLUE_LEVEL (-14.5f)              /* where a mix's peaks mostly are, in dB of full scale (the demos') */
#define GLUE_HOLD 55u                    /* steps the level waits before it falls: over a low note's own waves */
static struct {
    float amount, mix;                   /* GLUE and MIX as they glide, 0..1 */
    float low[2];                        /* the detector's low-pass, taken off what it hears */
    float level, slow, gain;             /* the level as GLUE has it, in dB; AUTO's slower one; the gain a step ended at */
    float attack, release;               /* a step's share of the way */
    uint32_t hold;
    uint8_t knob[2], on;                 /* the ATTACK and RELEASE attack and release are for */
} glue;

static inline __attribute__((always_inline)) float glue_curve(float over)   /* dB over the threshold: how many of them */
{
    if (over <= -0.5f * GLUE_KNEE) return 0.0f;
    if (over >= 0.5f * GLUE_KNEE) return over;
    over += 0.5f * GLUE_KNEE;
    return over * over * (0.5f / GLUE_KNEE);
}

static inline float glue_share(float ms)     /* of the way in a step, for a time constant */
{
    return 1.0f - fm_exp2f(-1.442695f * (float)GLUE_STEP / (44.1f * ms));
}

static void glue_off(void)
{
    glue.on = 0;
    glue.gain = 1.0f;
    glue.level = glue.slow = -120.0f;
    glue.amount = glue.low[0] = glue.low[1] = 0.0f;
    glue.hold = 0;
    grav_glue_db = 0.0f;
}

static PLAT_RAM_CODE __attribute__((noinline)) void glue_run(const grav_bus_t *b, float *l, float *r, uint32_t count)
{
    const float to = 0.01f * (float)b->glue;
    glue.amount += (to - glue.amount) * 0.05f;   /* (11 ms) */
    glue.mix += (0.01f * (float)b->mix - glue.mix) * 0.05f;
    if (fm_fabsf(to - glue.amount) < 0.0005f) glue.amount = to;
    const float slope = (0.5f + 0.167f * glue.amount) * fm_minf(1.0f, 10.0f * glue.amount);
    const float threshold = GLUE_LEVEL + 4.0f - 16.0f * glue.amount, floor = threshold - 0.5f * GLUE_KNEE;
    /* (a quick ATTACK follows the peaks higher, and takes more: made up for) */
    const float usual = GLUE_LEVEL + 0.045f * (81.0f - (float)b->attack), makeup = slope * glue_curve(usual - threshold);
    const int automatic = b->release >= BUS_AUTO;
    float low0 = glue.low[0], low1 = glue.low[1], g = glue.gain, most = 0.0f;
    float level = fm_maxf(glue.level, floor), slow = fm_maxf(glue.slow, floor);
    for (uint32_t j = 0; j < count;) {
        const uint32_t end = j + GLUE_STEP < count ? j + GLUE_STEP : count, n = end - j;
        float peak = 1e-6f;
        for (uint32_t i = j; i < end; ++i) {
            low0 += 0.0114f * (l[i] - low0);     /* (110 Hz) */
            low1 += 0.0114f * (r[i] - low1);
            peak = fm_maxf(peak, fm_maxf(fm_fabsf(l[i] - low0), fm_fabsf(r[i] - low1)));
        }
        const float heard = fm_maxf(6.0206f * ram_log2(peak), floor);
        if (heard >= level) {
            level += (heard - level) * glue.attack;
            glue.hold = GLUE_HOLD;
        } else if (glue.hold)
            --glue.hold;
        else
            level += (heard - level) * glue.release;
        float at = level;
        if (automatic) {                 /* a short peak let go at once, a loud passage over a second */
            const float by = fm_maxf(level - 3.0f, floor);
            slow += (by - slow) * (by > slow ? 0.0006f : 0.00015f);   /* (0.3 s, 1.2 s) */
            at = fm_maxf(at, slow);
        }
        const float take = slope * glue_curve(at - threshold);
        most = fm_maxf(most, take);
        const float next = 1.0f + glue.mix * (ram_exp2((makeup - take) * 0.166096405f) - 1.0f);
        const float dg = (next - g) / (float)n;
        for (; j < end; ++j) {
            g += dg;
            l[j] *= g;
            r[j] *= g;
        }
        g = next;
    }
    glue.low[0] = low0;
    glue.low[1] = low1;
    glue.level = level;
    glue.slow = slow;
    glue.gain = g;
    grav_glue_db = most;
}

/* EQ. LOW and HIGH shelves, MID a wide bell: Andrew Simper's trapezoidal state-variable filter, its gain (and MID's
 * frequency) gliding a chunk at a time */
typedef struct { float g, c, gh, m0, m1, m2; } eq_coef_t;   /* gh: g / (1 + g c), c: g and the damping */
static struct {
    float gain, hz;                      /* dB and octaves over 1 Hz, as they glide */
    eq_coef_t c;
    float s[2][2];
} eq[3];

/* band k at gain dB, its frequency as tan(pi f / 44100): g, damping and what is mixed of the input, band and low */
__attribute__((minsize)) static float eq_shape(uint32_t k, float db, float t, float *q, float m[3])
{
    const float a = fm_exp2f(db * 0.0830482f), a2 = a * a;   /* 10^(dB / 40) */
    if (k == 1u) {
        *q = 1.25f / a;                  /* (Q 0.8) */
        m[0] = 1.0f;
        m[1] = *q * (a2 - 1.0f);
        m[2] = 0.0f;
        return t;
    }
    *q = 1.4142f;
    const float root = fm_exp2f(db * 0.0415241f);
    m[0] = k ? a2 : 1.0f;
    m[1] = k ? 1.4142f * (1.0f - a) * a : 1.4142f * (a - 1.0f);
    m[2] = k ? 1.0f - a2 : a2 - 1.0f;
    return k ? t * root : t / root;
}

__attribute__((minsize)) static float eq_tan(uint32_t k, uint32_t freq)
{
    return fm_tanf((k == 0u ? EQ_LOW_HZ : k == 2u ? EQ_HIGH_HZ : grav_bus_freq(freq)) * (3.14159265f / 44100.0f));
}

__attribute__((minsize)) float grav_bus_response(const grav_bus_t *b, float hz)
{
    const float at = fm_tanf(hz * (3.14159265f / 44100.0f));
    float power = 1.0f;
    for (uint32_t k = 0; k < 3u; ++k) {
        if (!b->band[k]) continue;
        float q, m[3];
        const float w = at / eq_shape(k, 0.5f * (float)b->band[k], eq_tan(k, b->freq), &q, m), w2 = w * w;
        const float re = m[0] + m[2] - m[0] * w2, im = (m[0] * q + m[1]) * w, x = 1.0f - w2, y = q * w;
        power *= (re * re + im * im) / (x * x + y * y);
    }
    return 3.0103f * fm_log2f(power);
}

/* both sides at once: a side's next sum waits on its last, the other's goes meanwhile */
static PLAT_RAM_CODE __attribute__((noinline)) void eq_run(uint32_t k, float *l, float *r, uint32_t count)
{
    const eq_coef_t c = eq[k].c;
    float a1 = eq[k].s[0][0], a2 = eq[k].s[0][1], b1 = eq[k].s[1][0], b2 = eq[k].s[1][1];
#define EQ_STEP(x, s1, s2, y) do { \
        const float in = (x), d = c.gh * (in - s2 - c.c * s1), v1 = s1 + d, e = c.g * v1, v2 = s2 + e; \
        s1 = v1 + d; \
        s2 = v2 + e; \
        (x) = (y); \
    } while (0)
    if (k == 1u)                         /* (a bell: the input and the band) */
        for (uint32_t j = 0; j < count; ++j) {
            EQ_STEP(l[j], a1, a2, in + c.m1 * v1);
            EQ_STEP(r[j], b1, b2, in + c.m1 * v1);
        }
    else
        for (uint32_t j = 0; j < count; ++j) {
            EQ_STEP(l[j], a1, a2, c.m0 * in + c.m1 * v1 + c.m2 * v2);
            EQ_STEP(r[j], b1, b2, c.m0 * in + c.m1 * v1 + c.m2 * v2);
        }
#undef EQ_STEP
    eq[k].s[0][0] = fm_fabsf(a1) < 1e-20f ? 0.0f : a1;
    eq[k].s[0][1] = fm_fabsf(a2) < 1e-20f ? 0.0f : a2;
    eq[k].s[1][0] = fm_fabsf(b1) < 1e-20f ? 0.0f : b1;
    eq[k].s[1][1] = fm_fabsf(b2) < 1e-20f ? 0.0f : b2;
}

/* (1.7) GAIN: gliding in about 11 ms, straight inside a chunk; at 0 dB gone by */
static float bus_gain = 1.0f;
static PLAT_RAM_CODE __attribute__((noinline)) void gain_run(float to, float *l, float *r, uint32_t count)
{
    float g = bus_gain;
    const float next = fm_fabsf(to - g) < 0.0005f ? to : g + (to - g) * 0.05f, dg = (next - g) / (float)count;
    for (uint32_t j = 0; j < count; ++j) {
        g += dg;
        l[j] *= g;
        r[j] *= g;
    }
    bus_gain = next;
}

static void bus_reset(void)
{
    bus_gain = 1.0f;
    memset(eq, 0, sizeof eq);
    glue_off();
}

/* (1.8) what a turned knob asks for, in the flash: bus_run is part of the effect's chunk, in RAM */
static __attribute__((noinline, minsize)) void glue_set(const grav_bus_t *b)
{
    const float release = grav_bus_release(b->release);
    glue.attack = glue_share(grav_bus_attack(b->attack));
    glue.release = glue_share(release > 0.0f ? release : 80.0f);
    glue.knob[0] = b->attack;
    glue.knob[1] = b->release;
}

static __attribute__((noinline, minsize)) void eq_set(uint32_t k, float to, float hz)   /* a chunk's way to the knobs */
{
    const float from = eq[k].gain;
    if (from == 0.0f) {                      /* (from flat: its own state, nothing of it heard yet) */
        memset(eq[k].s, 0, sizeof eq[k].s);
        eq[k].hz = hz;
    }
    /* 0.06 dB and an 80th of an octave a chunk at most: 12 dB in 0.12 s */
    const float d = (to - from) * 0.1f, dh = (hz - eq[k].hz) * 0.1f;
    eq[k].gain = fm_fabsf(to - from) < 0.01f ? to : from + fm_clampf(d, -0.06f, 0.06f);
    eq[k].hz = fm_fabsf(hz - eq[k].hz) < 0.001f ? hz : eq[k].hz + fm_clampf(dh, -0.012f, 0.012f);
    if (eq[k].gain == 0.0f)
        return;
    float q, m[3];
    const float t = k == 1u ? fm_tanf(200.0f * fm_exp2f(eq[k].hz) * (3.14159265f / 44100.0f)) : eq_tan(k, 0);
    const float g = eq_shape(k, eq[k].gain, t, &q, m), c = g + q;
    eq[k].c = (eq_coef_t){g, c, g / (1.0f + g * c), m[0], m[1], m[2]};
}

static inline __attribute__((always_inline)) void bus_run(const grav_bus_t *b, float *l, float *r, uint32_t count)
{
    if (b->glue || glue.on) {
        if (!glue.on || glue.knob[0] != b->attack || glue.knob[1] != b->release)
            PLAT_FAR(glue_set)(b);
        if (!glue.on)
            glue.mix = 0.01f * (float)b->mix;
        glue.on = 1;
        glue_run(b, l, r, count);
        if (!b->glue && glue.amount == 0.0f && fm_fabsf(glue.gain - 1.0f) < 0.00002f)
            PLAT_FAR(glue_off)();
    }
    for (uint32_t k = 0; k < 3u; ++k) {
        const float to = 0.5f * (float)b->band[k];
        if (to == 0.0f && eq[k].gain == 0.0f)
            continue;                    /* (flat: gone by) */
        const float hz = k == 1u ? 0.04643856f * (float)b->freq : 0.0f;
        if (eq[k].gain != to || eq[k].hz != hz) {
            PLAT_FAR(eq_set)(k, to, hz);
            if (eq[k].gain == 0.0f)
                continue;
        }
        eq_run(k, l, r, count);
    }
    if (b->gain || bus_gain != 1.0f)
        gain_run(b->gain ? PLAT_FAR(fm_db2lin)(0.5f * (float)b->gain) : 1.0f, l, r, count);
}
