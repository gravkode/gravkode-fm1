#include "grav_engine.h"
#include "grav_plaits.h"
#include "fastmath.h"
#include "plat.h"
#include <string.h>

/* a sample of 1.0 from an engine, at full MASTER: just under the 24-bit full scale (2^23), the rest the headroom
 * left for an engine's peaks above 1.0 */
#define GRAV_OUT_FULL 8300000.0f
#define GRAV_VOICE_GAIN 0.25f            /* a voice at velocity 127, of that */
#define GRAV_FULL_SCALE 8388607.0f
#define GRAV_LIMIT_KNEE 0.5f             /* the limiter leaves all below half the full scale (-6 dB) untouched */
#define GRAV_ASLEEP_PEAK 1e-5f           /* a voice let go and this quiet (-100 dB) for a block falls asleep */
#define GRAV_SHED_FADE 128u              /* a voice the overload protection takes fades out over 2.9 ms, no click */


#define GRAV_RENDER_FRAMES 256u
#define GRAV_CHUNKS(n) (((n) + GRAV_PLAITS_BLOCK - 1u) / GRAV_PLAITS_BLOCK)
#ifndef FM1B_CPU2
#define FM1B_CPU2 0
#endif

grav_debug_t grav_debug;
volatile uint32_t grav_dual_core = 1;
volatile uint32_t grav_debug_reset;
volatile float grav_track_peak[SYNTH_TRACKS];
volatile float grav_track_load[SYNTH_TRACKS];
int16_t *grav_usb_out;
static inline __attribute__((always_inline)) float soft_limit(float x);

/* The render, on one core or two (CPU0: the audio interrupt; CPU1: the worker, one job at a time).
 *   The effect off: CPU1 renders its share of the voices for the whole block in one job while CPU0 renders the
 *   rest; then CPU0 mixes them and passes the mix through (the effect off is a copy).
 *   The effect on: CPU1 has it, in one job a block (1.7): its own voices first, the whole block, then the mix through
 *   the effect a chunk (24 samples) at a time, each once CPU0 says it has rendered its voices' (voices_done). The
 *   voices go to the core with less to do (the last blocks' timings). Until 1.7 the cores met after every chunk, and
 *   the slower one of each was waited for: 6..8 % of a block's time.
 *   (1.10) While the sound goes to Bluetooth headphones, the last block's SBC frames are encoded here too, all on one
 *   core, one more piece of work to share out among the voices' (it was the feed's, on CPU0 after the render: about an
 *   eighth of the block's time). Those not encoded, the feed does itself.
 * Each voice and the effect keep a random stream of their own, and every sum is made in the same order, so the sound
 * is the same, sample for sample, on one core or two and whatever the split. The workers own disjoint voices and
 * rows. No pointers in the uint32_t mailbox argument (also works on a 64-bit host). */
static struct {
    synth_t *synth;
    const grav_fx_params_t *fx;
    uint32_t n, masks[2], live;          /* the voices each core renders; live: both (the mix) */
    grav_plaits_params_t p[SYNTH_VOICES_MAX];
    float body[SYNTH_VOICES_MAX], soften[SYNTH_VOICES_MAX];
    uint32_t usb_mask[SYNTH_TRACKS];
    float peak[SYNTH_VOICES_MAX];
    int own_envelope[SYNTH_VOICES_MAX];
    uint32_t fade[SYNTH_VOICES_MAX];     /* a voice fading out (shed): its fade's samples left at the block's start */
    float out[SYNTH_VOICES_MAX][GRAV_RENDER_FRAMES];
    /* The serial effects chain consumes its mono send inside each chunk.
     * Only stereo output survives until the full block reaches the limiter. */
    float mix[GRAV_PLAITS_BLOCK], fx_l[GRAV_RENDER_FRAMES], fx_r[GRAV_RENDER_FRAMES];
    float send[SYNTH_VOICES_MAX];        /* (0.26) each voice's track's share through the effect */
    float gain_before[SYNTH_VOICES_MAX], gain_step[SYNTH_VOICES_MAX];
    uint32_t ramp[SYNTH_VOICES_MAX];
    float gain[SYNTH_VOICES_MAX];        /* (0.27) and its fader */
    float pan_l[SYNTH_VOICES_MAX], pan_r[SYNTH_VOICES_MAX];   /* (0.43) and its pan's gains (1, 1 at the centre) */
    float tpan_l[SYNTH_VOICES_MAX], tpan_r[SYNTH_VOICES_MAX];   /* (0.72) its track's (its own SPREAD aside) */
    float uni[SYNTH_VOICES_MAX];         /* (0.72) its share of its UNISON stack: 1 / sqrt(its voices); alone 1 */
    uint8_t flt[SYNTH_VOICES_MAX];       /* (0.52) and its filter (GRAV_FLT_*), its cutoff, the envelope's and the
                                          * note's shares, its damping (grav_sound_t's) */
    float cut[SYNTH_VOICES_MAX], fenv[SYNTH_VOICES_MAX], fkey[SYNTH_VOICES_MAX], damp[SYNTH_VOICES_MAX];
    float fvel[SYNTH_VOICES_MAX];        /* (0.62) the velocity's share */
    float width[SYNTH_S_TRACKS];         /* (0.62) each synth track's WIDTH's gain (0: none) */
    float drive[SYNTH_POLY_VOICES], sub[SYNTH_POLY_VOICES], sub_inc[SYNTH_POLY_VOICES];   /* (0.71) CHARACTER, SUB */
    uint8_t drive_type[SYNTH_POLY_VOICES], sub_wave[SYNTH_POLY_VOICES];
    float drive_l[SYNTH_POLY_VOICES], drive_c[SYNTH_POLY_VOICES];   /* DRIVE's level: its track's (chr_level) */
    float chr_in[SYNTH_POLY_VOICES], chr_out[SYNTH_POLY_VOICES];   /* the block's energy into DRIVE and out of it, */
    float chr_n[SYNTH_POLY_VOICES];      /* over so many samples */
    uint8_t chr_owner[SYNTH_POLY_VOICES];   /* (and whose: its synth track + 1, 0 none) */
    uint32_t chr_on;                     /* the voices with either on, or still gliding to 0 (a bit each) */
    uint32_t widened;                    /* some live voice's track wide */
    uint8_t mix_flt[SYNTH_VOICES_MAX];   /* (0.52) and the mixer's filter on its track (GRAV_FLT_*): its coefficients */
    float mix_g[SYNTH_VOICES_MAX], mix_d[SYNTH_VOICES_MAX];
    uint32_t panned;                     /* some live voice off the centre: the dry sound mixed in stereo */
    uint32_t split;                      /* some voice's share below 1: the rest of its sound goes past the effect */
    uint32_t ticks[2], fx_ticks, voice_ticks[SYNTH_VOICES_MAX];
    uint32_t enc, enc_core, enc_ticks;   /* (1.10) the SBC frames waiting, the core that has them, its time */
} work __attribute__((aligned(32)));

/* a struct cleared from RAM code: the compiler's own memset would be a direct call into the flash */
#define ZERO_FAR(x) ((void)PLAT_FAR(memset)(&(x), 0, sizeof(x)))

/* (0.52) a filter (a TPT state-variable filter, as stmlib's Svf, 12 dB an octave), from block to block: its two
 * integrators, and the coefficients it reached (on: they are its, else the first chunk takes them as they are). Each
 * voice's, only the core rendering the voice touches */
#define FLT_STEP 8u
typedef struct {
    float s1, s2, g, d;
    uint8_t on;
} svf_t;
/* One history per physical voice. The worker owning the voice is the only
 * writer while rendering. No filter state is shared by notes on a track. */
typedef struct { float bass, treble; } tone_t;
static tone_t tone[SYNTH_VOICES_MAX];

/* Join a ringing synth voice to its next attack over 48 samples.
 * One state per voice, carried across chunks and split render spans. */
#define JOIN_SAMPLES 48u
static struct {
    float last, from;
    uint8_t left, revision;
} join_state[SYNTH_POLY_VOICES];

static inline __attribute__((always_inline)) void voice_tone(uint32_t v, float *x, uint32_t n)
{
    const float body = work.body[v], soften = work.soften[v];
    if (body > 0.0f) {
        /* A low shelf around 155 Hz. Roll the lift off with note number so
         * upper chord tones leave room for bass. Keep the original attack. */
        float low = tone[v].bass;
        for (uint32_t i = 0; i < n; ++i) {
            low += 0.02184f * (x[i] - low);
            x[i] += body * low;
        }
        tone[v].bass = fm_fabsf(low) < 1e-20f ? 0.0f : low;
    } else tone[v].bass = 0.0f;
    if (soften > 0.0f) {
        /* FM output shelf. Preserve DC gain and the DX operator ratios. */
        float smooth = tone[v].treble;
        for (uint32_t i = 0; i < n; ++i) {
            smooth += 0.64f * (x[i] - smooth);
            x[i] += soften * (smooth - x[i]);
        }
        tone[v].treble = fm_fabsf(smooth) < 1e-20f ? 0.0f : smooth;
    } else tone[v].treble = 0.0f;
}

static svf_t flt_state[SYNTH_VOICES_MAX];
static svf_t dj_state[2];
static svf_t mix_state[SYNTH_VOICES_MAX];   /* (the mixer's filter's, each voice's: its track's bus) */
/* (0.72) a synth voice's LADDER or ACID: its four stages, the coefficients it reached (g as svf_t's, k its
 * feedback) and the model it ran last (0: none: from rest; DIRTY's is flt_state's) */
typedef struct {
    float s[4], g, k;
    uint8_t type;
} ladder_t;
static ladder_t ladder_state[SYNTH_POLY_VOICES];

/* (0.62) WIDTH: each synth track's sound into a line, read back 4.5 .. 9.5 ms later (its delay moving slowly, each
 * track at its own pace), added to the left and taken from the right, each side at the track's PAN (a track at a
 * side: nothing on the other): the two sides apart, their sum (in the centre) as it was */
#define WIDTH_LEN 512u
#define WIDTH_D0 309.0f                  /* samples: 7 ms */
#define WIDTH_DA 110.0f                  /* +- 2.5 ms */
#define WIDTH_SCALE 16384.0f             /* (0.76) a sample of 1 in the line, 16-bit as ECHO's (headroom: 2 before it
                                          * clips; 4 KB of RAM less than floats, its step 96 dB under full scale) */
static int16_t width_buf[SYNTH_S_TRACKS][WIDTH_LEN];
static float width_ph[SYNTH_S_TRACKS];
static uint32_t width_w;
static uint8_t width_was[SYNTH_S_TRACKS];

/* (1.7: where it reads in whole numbers, 9 bits of the line's place over 23 of its fraction, going round by themselves;
 * between two samples to 1/16384. In floats, a conversion or two a step, it cost twice as much) */
static PLAT_RAM_CODE __attribute__((noinline)) void width_run(const float *const ts[SYNTH_S_TRACKS], const float *gl, const float *gr, float *dl, float *dr,
                      uint32_t count)
{
    const uint32_t w = width_w;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {
        const float g = work.width[t], *x = ts[t];
        if (g <= 0.0f)
            continue;
        int16_t *buf = width_buf[t];
        const float ph0 = width_ph[t];
        float ph1 = ph0 + (0.31f + 0.07f * (float)t) * (float)count * (1.0f / 44100.0f);
        if (ph1 >= 1.0f)
            ph1 -= 1.0f;
        width_ph[t] = ph1;
        const float d0 = WIDTH_D0 + WIDTH_DA * fm_sinf(6.2831853f * ph0);
        const float dd = (WIDTH_D0 + WIDTH_DA * fm_sinf(6.2831853f * ph1) - d0) / (float)count;
        for (uint32_t j = 0; j < count; ++j) {   /* (all in before any is read: the shortest delay is 199) */
            const float y = x ? x[j] * WIDTH_SCALE : 0.0f;
            buf[(w + j) & (WIDTH_LEN - 1u)] = (int16_t)fm_clampf(y + (y < 0.0f ? -0.5f : 0.5f), -32768.0f, 32767.0f);
        }
        uint32_t at = (w << 23) - ((uint32_t)(int32_t)(d0 * 4194304.0f) << 1);
        const uint32_t step = (1u << 23) - (uint32_t)((int32_t)(dd * 4194304.0f) * 2);
        const float y = g * (1.0f / (WIDTH_SCALE * 16384.0f)), yl = y * gl[t], yr = y * gr[t];
        for (uint32_t j = 0; j < count; ++j, at += step) {
            const uint32_t i0 = at >> 23;
            const int32_t a = buf[i0], b = buf[(i0 + 1u) & (WIDTH_LEN - 1u)];
            const float z = (float)(a * 16384 + (b - a) * (int32_t)(at >> 9 & 16383u));
            dl[j] += z * yl;
            dr[j] -= z * yr;
        }
    }
    width_w = (w + count) & (WIDTH_LEN - 1u);
}

/* (1.16) once in RAM, not a copy in each RAM function that asks for them */
static PLAT_RAM_CODE __attribute__((noinline)) float ram_exp2(float x) { return fm_exp2f(x); }
static PLAT_RAM_CODE __attribute__((noinline)) float ram_log2(float x) { return fm_log2f(x); }

static PLAT_RAM_CODE __attribute__((noinline)) float svf_g(float semis)              /* a cutoff (semitones on the notes' scale) as the filter's coefficient */
{
    const float hz = fm_clampf(8.1757989f * ram_exp2(semis * (1.0f / 12.0f)), 16.0f, 18000.0f);
    return fm_tanf(hz * (3.14159265f / 44100.0f));
}

/* count samples through a filter of type (GRAV_FLT_*), its coefficients moving from where they were to g, d in
 * steps of 8 samples, each step's exact (stable however fast the cutoff moves) */
static PLAT_RAM_CODE __attribute__((noinline)) void svf_run(svf_t *f, uint32_t type, float g, float d, float *x, uint32_t count)
{
    float s1 = f->s1, s2 = f->s2, gg = f->g, dd = f->d;
    if (!f->on) {
        gg = g;
        dd = d;
        f->on = 1;
    }
    const uint32_t steps = (count + FLT_STEP - 1u) / FLT_STEP;
    const float dg = (g - gg) / (float)steps, ddd = (d - dd) / (float)steps;
    for (uint32_t j = 0; j < count;) {
        gg += dg;
        dd += ddd;
        const float h = 1.0f / (1.0f + dd * gg + gg * gg);
        const uint32_t end = j + FLT_STEP < count ? j + FLT_STEP : count;
        for (; j < end; ++j) {
            const float hp = (x[j] - (dd + gg) * s1 - s2) * h;
            const float bp = gg * hp + s1;
            s1 = gg * hp + bp;
            const float lp = gg * bp + s2;
            s2 = gg * bp + lp;
            x[j] = type == GRAV_FLT_LP ? lp : type == GRAV_FLT_HP ? hp : bp * dd;   /* (BP: its peak at 1) */
        }
    }
    f->s1 = fm_fabsf(s1) < 1e-20f ? 0.0f : s1;   /* (no denormals as it dies away) */
    f->s2 = fm_fabsf(s2) < 1e-20f ? 0.0f : s2;
    f->g = g;
    f->d = d;
}

/* (0.72) the filter models' soft clip: x near 0, its slope 0 at +-1.5 and +-1 beyond (x - 4/27 x^3) */
static inline __attribute__((always_inline)) float flt_sat(float x)
{
    x = x > 1.5f ? 1.5f : x < -1.5f ? -1.5f : x;
    return x - 0.14814815f * x * x * x;
}

/* (0.72) LADDER and ACID: four one-pole stages (TPT, as svf_run's) in a ring, the last fed back k times, solved
 * without a sample's delay, the stages' input through flt_sat at its headroom: however hard it is pushed, never above
 * it (each stage an average of the one before). LADDER: 24 dB an octave, its headroom 2 (warm only when loud), its
 * input raised (1 + 0.8 k) times: most of the bass the resonance takes given back (1.5 dB short). ACID: heard after its
 * third stage (18 dB: brighter), its headroom 0.8 (its ring saturating soon: a squelch), less of the bass given back
 * (1 + 0.6 k, 3 dB short: thinner as it resonates). Coefficients moving as svf_run's */
static PLAT_RAM_CODE __attribute__((noinline)) void ladder_run(ladder_t *f, float g, float k, float *x, uint32_t count)
{
    const int acid = f->type == GRAV_FLT_ACID;
    const float room = acid ? 1.0f : 2.0f, comp = acid ? 0.6f : 0.8f, out = acid ? 1.12f : 1.0f;
    float s1 = f->s[0], s2 = f->s[1], s3 = f->s[2], s4 = f->s[3], gg = f->g, kk = f->k;
    if (gg <= 0.0f) {
        gg = g;
        kk = k;
    }
    const uint32_t steps = (count + FLT_STEP - 1u) / FLT_STEP;
    const float dg = (g - gg) / (float)steps, dk = (k - kk) / (float)steps;
    for (uint32_t j = 0; j < count;) {
        gg += dg;
        kk += dk;
        const float G = gg / (1.0f + gg), b = 1.0f - G, G2 = G * G, G3 = G2 * G, G4 = G2 * G2;
        const float h = 1.0f / ((1.0f + kk * G4) * room), in = 1.0f + comp * kk, kb = kk * b;
        const uint32_t end = j + FLT_STEP < count ? j + FLT_STEP : count;
        for (; j < end; ++j) {
            /* the feedback as it will be: the stages' states through the ring */
            const float u = room * flt_sat((in * x[j] - kb * (G3 * s1 + G2 * s2 + G * s3 + s4)) * h);
            float t = (u - s1) * G;
            const float y1 = t + s1;
            s1 = y1 + t;
            t = (y1 - s2) * G;
            const float y2 = t + s2;
            s2 = y2 + t;
            t = (y2 - s3) * G;
            const float y3 = t + s3;
            s3 = y3 + t;
            t = (y3 - s4) * G;
            const float y4 = t + s4;
            s4 = y4 + t;
            x[j] = (acid ? y3 : y4) * out;
        }
    }
    f->s[0] = fm_fabsf(s1) < 1e-20f ? 0.0f : s1;   /* (no denormals as it dies away) */
    f->s[1] = fm_fabsf(s2) < 1e-20f ? 0.0f : s2;
    f->s[2] = fm_fabsf(s3) < 1e-20f ? 0.0f : s3;
    f->s[3] = fm_fabsf(s4) < 1e-20f ? 0.0f : s4;
    f->g = g;
    f->k = k;
}

/* (0.72) DIRTY: svf_run's LP (12 dB), its input pushed 1.5 times into flt_sat and its band's integrator through it
 * (its swing 1.5 at most): the more resonance, the harder its ring is clipped, a growl that keeps its own level; 1.2
 * dB up (what the clipping takes from a loud sound) */
static PLAT_RAM_CODE __attribute__((noinline)) void dirty_run(svf_t *f, float g, float d, float *x, uint32_t count)
{
    float s1 = f->s1, s2 = f->s2, gg = f->g, dd = f->d;
    if (!f->on) {
        gg = g;
        dd = d;
        f->on = 1;
    }
    const uint32_t steps = (count + FLT_STEP - 1u) / FLT_STEP;
    const float dg = (g - gg) / (float)steps, ddd = (d - dd) / (float)steps;
    for (uint32_t j = 0; j < count;) {
        gg += dg;
        dd += ddd;
        const float h = 1.0f / (1.0f + dd * gg + gg * gg), dg2 = dd + gg;
        const uint32_t end = j + FLT_STEP < count ? j + FLT_STEP : count;
        for (; j < end; ++j) {
            const float hp = (flt_sat(1.5f * x[j]) * (1.0f / 1.5f) - dg2 * s1 - s2) * h;
            const float bp = gg * hp + s1;
            s1 = 1.5f * flt_sat((gg * hp + bp) * (1.0f / 1.5f));
            const float lp = gg * bp + s2;
            s2 = gg * bp + lp;
            x[j] = lp * 1.15f;
        }
    }
    f->s1 = fm_fabsf(s1) < 1e-20f ? 0.0f : s1;
    f->s2 = fm_fabsf(s2) < 1e-20f ? 0.0f : s2;
    f->g = g;
    f->d = d;
}

/* a chunk of voice v through its filter: the cutoff from its track's, the envelope's level at the chunk's start and
 * the note */
static inline __attribute__((always_inline)) void voice_filter(uint32_t v, const synth_voice_t *voice, float *x, uint32_t count)
{
    float semis = work.cut[v] + work.fenv[v] * voice->env.level + work.fkey[v] * (work.p[v].note - 60.0f) +
                  work.fvel[v] * voice->velocity;   /* (0.62: VEL) */
    const uint32_t type = work.flt[v];
    const int ladder = type == GRAV_FLT_LADDER || type == GRAV_FLT_ACID;   /* (0.72) the models: their own states,
                                              * from rest when another ran before */
    float d = work.damp[v], k = 0.0f;
    if (ladder) {
        ladder_t *f = &ladder_state[v];
        if (f->type != type) {
            f->s[0] = f->s[1] = f->s[2] = f->s[3] = f->g = f->k = 0.0f;   /* (by hand: no memcpy, RAM code) */
            f->type = (uint8_t)type;
        }
        /* RESONANCE's damping (2 .. 1/32) as the ring's feedback: LADDER's peak over its pass band as the SVF's at
         * the same RESONANCE (k 0 .. 3.95); ACID's more of it sooner (2.6 at 25, 3.5 at 50, 3.9 at the top) */
        k = type == GRAV_FLT_ACID ? 3.98f * (1.0f - 0.5f * d) :
                                    fm_maxf(0.0f, ((4.0f - d) / (1.0f + d) - 0.6666667f) * 1.24f);
        /* its stages above the cutoff by as much as its pass band is narrower than the SVF's (-3 dB at 0.43 of a
         * stage's frequency after four, 0.51 after three, the SVF's at 0.64): 6.8 and 4 semitones, none as the ring
         * comes to resonate (its peak at the cutoff, as the SVF's) */
        semis += (type == GRAV_FLT_ACID ? 4.0f : 6.8f) * (1.0f - 0.25f * k);
    } else if (v < SYNTH_POLY_VOICES && ladder_state[v].type) {   /* (from a model: the SVF from rest) */
        ladder_state[v].type = 0;
        flt_state[v].s1 = flt_state[v].s2 = 0.0f;
        flt_state[v].on = 0;
    }
    const float g = svf_g(semis);            /* (once: its exp2 and tan inline) */
    if (ladder) {
        ladder_run(&ladder_state[v], g, k, x, count);
        return;
    }
    if (type == GRAV_FLT_DIRTY) {            /* (as the SVF's at RESONANCE 0, twice the resonance by 50, four times
                                              * at the top) */
        dirty_run(&flt_state[v], g, d * (0.5f + 0.25f * d), x, count);
        return;
    }
    svf_run(&flt_state[v], type, g, d, x, count);
    /* A continuous soft knee on resonant peaks, outside the feedback loop.
     * Unity slope through the knee. The mixer's filter stays linear. */
    if (work.damp[v] < 0.5f && work.flt[v] != GRAV_FLT_BP) {
        const float amount = 0.75f * (0.5f - work.damp[v]);
        for (uint32_t j = 0; j < count; ++j) {
            const float excess = fm_fabsf(x[j]) - 0.9f;
            if (excess > 0.0f) {
                const float y = 0.9f + excess / (1.0f + amount * excess);
                x[j] = x[j] < 0.0f ? -y : y;
            }
        }
    }
}

/* (0.71) DRIFT: each synth voice's own slow wandering, as an analogue's: its pitch (up to +-6 cents, and up to 3 more
 * apart from the other voices, drawn at each note), its timbre (+-0.02) and its filter's cutoff (+-1.5 semitones),
 * each towards a new random place every quarter to three quarters of a second, gliding there (0.3 s). Worked out
 * with the block, before the voices render: the same on one core or two. DRIFT 0: none, and its wandering from rest */
static struct {
    float pitch, timbre, cut;            /* where each has got to, -1 .. 1 */
    float pitch_to, timbre_to, cut_to;
    float apart;                         /* the voice's own, this note's, -1 .. 1 */
    int32_t left;                        /* samples to the next places */
    uint32_t rng;
} drift_state[SYNTH_POLY_VOICES];

static inline __attribute__((always_inline)) float drift_rand(uint32_t v)          /* -1 .. 1 */
{
    uint32_t r = drift_state[v].rng ? drift_state[v].rng : 0x9E3779B9u * (v + 1u);
    r ^= r << 13;
    r ^= r >> 17;
    r ^= r << 5;
    drift_state[v].rng = r;
    return (float)(r >> 8) * (2.0f / 16777216.0f) - 1.0f;
}

static inline __attribute__((always_inline)) void drift_run(uint32_t v, float amount, int strike, uint32_t n, float *note, float *timbre, float *cut)
{
    if (amount <= 0.0f) {
        const uint32_t rng = drift_state[v].rng;
        ZERO_FAR(drift_state[v]);
        drift_state[v].rng = rng;
        return;
    }
    if (strike)
        drift_state[v].apart = drift_rand(v);
    drift_state[v].left -= (int32_t)n;
    if (drift_state[v].left <= 0) {
        drift_state[v].pitch_to = drift_rand(v);
        drift_state[v].timbre_to = drift_rand(v);
        drift_state[v].cut_to = drift_rand(v);
        drift_state[v].left = 11025 + (int32_t)((drift_rand(v) + 1.0f) * 11025.0f);
    }
    const float k = fm_minf(1.0f, (float)n * (1.0f / 13230.0f));
    drift_state[v].pitch += k * (drift_state[v].pitch_to - drift_state[v].pitch);
    drift_state[v].timbre += k * (drift_state[v].timbre_to - drift_state[v].timbre);
    drift_state[v].cut += k * (drift_state[v].cut_to - drift_state[v].cut);
    *note += amount * (0.06f * drift_state[v].pitch + 0.03f * drift_state[v].apart);
    *timbre = fm_clampf(*timbre + amount * 0.02f * drift_state[v].timbre, 0.0f, 1.0f);
    *cut += amount * 1.5f * drift_state[v].cut;
}

/* (0.73) 2x oversampling for the curves (CHARACTER's DRIVE, MASTER's DRIVE): a half-band each way, Laurent de Soras'
 * polyphase IIR (HIIR): two paths of two first-order allpasses, 4 coefficients (a transition of 0.0232 of the
 * doubled rate: flat to 20 kHz). What a curve makes above 22 kHz is mostly taken away before it can fold back into
 * the sound: WAVESHAPE at C5, WARM at DRIVE 100, from -22 to -40 dB of what is not the note's harmonics (2
 * coefficients: -30, for about a quarter less of DRIVE's time). Up and down again, a sound comes out as it went in,
 * about two samples later: what is mixed with it goes through them too, and a curve turned on or off crosses from the
 * dry sound over a chunk */
#define OS_BLOCK GRAV_PLAITS_BLOCK
typedef struct { float x[2], y[4]; } os_half_t;   /* each path's last in, and its two stages' last out */
typedef struct { os_half_t up, down; } os_t;
#define OS_C0 0.175180456f
#define OS_C1 0.510154932f
#define OS_C2 0.772419248f
#define OS_C3 0.935138253f

/* n samples up to 2n: each stage y = c (x - y1) + x1 (C0 then C2 the first path, C1 then C3 the second), both
 * paths taking the same sample */
static PLAT_RAM_CODE __attribute__((noinline)) void os_up(os_half_t *h, const float *in, float *out, uint32_t n)
{
    float x = h->x[0], y0 = h->y[0], y1 = h->y[1], y2 = h->y[2], y3 = h->y[3];
    for (uint32_t j = 0; j < n; ++j) {
        const float v = in[j], a1 = y0, b1 = y1;
        y0 = (v - y0) * OS_C0 + x;
        y1 = (v - y1) * OS_C1 + x;
        x = v;
        y2 = (y0 - y2) * OS_C2 + a1;
        y3 = (y1 - y3) * OS_C3 + b1;
        out[2u * j] = y2;
        out[2u * j + 1u] = y3;
    }
    h->x[0] = h->x[1] = x;
    h->y[0] = y0;
    h->y[1] = y1;
    h->y[2] = y2;
    h->y[3] = y3;
}

/* 2n samples down to n (out may be in: each read before it is written) */
static PLAT_RAM_CODE __attribute__((noinline)) void os_down(os_half_t *h, const float *in, float *out, uint32_t n)
{
    float x0 = h->x[0], x1 = h->x[1], y0 = h->y[0], y1 = h->y[1], y2 = h->y[2], y3 = h->y[3];
    for (uint32_t j = 0; j < n; ++j) {
        const float va = in[2u * j + 1u], vb = in[2u * j], a1 = y0, b1 = y1;
        y0 = (va - y0) * OS_C0 + x0;
        y1 = (vb - y1) * OS_C1 + x1;
        x0 = va;
        x1 = vb;
        y2 = (y0 - y2) * OS_C2 + a1;
        y3 = (y1 - y3) * OS_C3 + b1;
        out[j] = 0.5f * (y2 + y3);
    }
    h->x[0] = x0;
    h->x[1] = x1;
    h->y[0] = y0;
    h->y[1] = y1;
    h->y[2] = y2;
    h->y[3] = y3;
}

/* its states as a steady v leaves them: a curve starting on a sound, from no transient */
static inline __attribute__((always_inline)) void os_prime(os_t *s, float v)
{
    s->up.x[0] = s->up.x[1] = s->down.x[0] = s->down.x[1] = v;
    for (uint32_t i = 0; i < 4u; ++i)
        s->up.y[i] = s->down.y[i] = v;
}

/* (0.71) CHARACTER and SUB: each synth voice's sub-oscillator added to its engine's sound, then its drive, before
 * its filter. Each voice's state only the core rendering it touches; the targets come with the block (work.*), the
 * values glide to them over each chunk (no zipper as a knob turns). Only a voice with either on runs it. A target of 0
 * reached: the voice as before, sample for sample. Measured on the FM-1, one voice with all of it on: as first
 * written (one loop in the flash asking its TYPE and dividing every sample, two powers every chunk, SUB's square
 * looking for its edges every sample) 3.3 % of a block; now (each WAVE and TYPE its own loop, in SRAM: chr_run;
 * DRIVE's gain and level once for each DRIVE; the square's level alone in a chunk with no edge) 0.4 to 1.2 % */
static struct {
    float drive, sub;                    /* where DRIVE and SUB's LEVEL have got to */
    float phase;                         /* the sub-oscillator's, 0..1 */
    float dc_x, dc_y, lp;                /* TUBE's DC blocker, TAPE's low-pass */
    float at, at_l, g, m, a;             /* DRIVE at (the sound's level at_l), its gain, level after, TAPE's low-pass */
    uint32_t rng;                        /* (which chunks DRIVE's level measures: one in four, at random) */
    float u1;                            /* (0.73) DIRTY's curve's last input, at the doubled rate */
    uint8_t type, known;
} chr_state[SYNTH_POLY_VOICES];
static os_t chr_os[SYNTH_POLY_VOICES];   /* (0.73) DRIVE's, each voice's (primed as it is turned on) */

/* DRIVE keeps the level: each synth track's driven voices as loud as they are undriven. A curve takes a quiet sound
 * as it is and holds a loud one down, so its makeup (chr_makeup) follows the sound's level L as well as DRIVE: L, the
 * track's sound's RMS going into DRIVE, measured block by block over about 200 ms (turning DRIVE leaves it as it is:
 * the makeup follows the knob at once). What is left (a sound's shape: the curve was fitted on a sine; TUBE's bias)
 * the same measuring takes out slowly: c, the root of what went in over what came out. Both a track's, kept while
 * none of its voices is driven: the next note starts where the last left off */
static struct {
    float e_in, e_n, e_out;              /* the energies in and out and the samples, smoothed */
    float c;                             /* what is left (0: not known yet, 1) */
} chr_level[SYNTH_S_TRACKS];
#define CHR_LEVEL 0.5f                   /* a sound's L before it is known: an engine's usual (0.46 to 0.5) */

/* a soft clip (tanh's Pade approximant, 1 at 3 and beyond), times m: x (27 + x^2) / (27 + 9 x^2), as (1.7)
 * x (1 + 24 / (3 + x^2)) / 9: the same but for its last bit, two multiplications less, the level in its two constants */
#define SAT_A (1.0f / 9.0f)
#define SAT_B (24.0f / 9.0f)
static inline __attribute__((always_inline)) float sat_by(float x, float a, float b)   /* (a, b: SAT_A, SAT_B times m) */
{
    x = fm_clampf(x, -3.0f, 3.0f);
    return x * (a + b / (3.0f + x * x));
}
static inline __attribute__((always_inline)) float chr_sat(float x) { return sat_by(x, SAT_A, SAT_B); }

/* (0.73) DIRTY's clip with its antiderivative (ADAA): the clip's mean between two samples, not its value at each,
 * what still folds back after the oversampling taken down another 6 to 12 dB. Both inside: their mean; both out on
 * one side: that side; across a corner: the antiderivative's difference over theirs (never 0) */
static inline __attribute__((always_inline)) float clip_adaa(float u, float u1)
{
    if (u >= 1.0f && u1 >= 1.0f) return 1.0f;
    if (u <= -1.0f && u1 <= -1.0f) return -1.0f;
    const float au = fm_fabsf(u), au1 = fm_fabsf(u1);
    if (au <= 1.0f && au1 <= 1.0f) return 0.5f * (u + u1);
    const float f = au <= 1.0f ? 0.5f * u * u : au - 0.5f, f1 = au1 <= 1.0f ? 0.5f * u1 * u1 : au1 - 0.5f;
    return (f - f1) / (u - u1);
}

/* DRIVE d (0..1) of TYPE: the gain into the curve, and the level after it for a sound of level l */
static inline __attribute__((always_inline)) float chr_gain(uint32_t type, float d)
{
    return 1.0f + (type == GRAV_DRIVE_DIRTY ? 15.0f : type == GRAV_DRIVE_TAPE ? 5.0f : 7.0f) * d * d;
}
static inline __attribute__((always_inline)) float chr_makeup(uint32_t type, float g, float l)
{   /* (a sine of RMS u through the curve comes out u (1 + u^p)^(-1/p): p 2 (WARM, TUBE, TAPE; within 0.2 dB but
     * TUBE's bias, 1), 4 (DIRTY, 0.6 dB)) */
    const float u = g * l, u2 = u * u;
    return (type == GRAV_DRIVE_DIRTY ? fm_sqrtf(fm_sqrtf(1.0f + u2 * u2)) : fm_sqrtf(1.0f + u2)) / g;
}

/* chr_state[v]'s g, m and a for DRIVE d, its sound's level l (TAPE: its highs rounded off, the more the harder it is
 * driven) */
static __attribute__((noinline, minsize)) void chr_drive_calc(uint32_t v, uint32_t type, float d, float l)
{
    chr_state[v].at = d;
    chr_state[v].at_l = l;
    chr_state[v].known = 1;
    chr_state[v].g = chr_gain(type, d);
    chr_state[v].m = chr_makeup(type, chr_state[v].g, l);
    chr_state[v].a = type == GRAV_DRIVE_TAPE ? 1.0f - fm_expf(-6.2831853f * (18000.0f - 10000.0f * d) / 44100.0f)
                                             : 0.0f;
}

static inline __attribute__((always_inline)) void chr_drive_at(uint32_t v, uint32_t type, float d, float l)
{
    if (!chr_state[v].known || chr_state[v].at != d || chr_state[v].at_l != l)
        PLAT_FAR(chr_drive_calc)(v, type, d, l);
}

/* SUB's square: its edges band-limited, a polyBLEP each (as loud as the sine) */
static inline __attribute__((always_inline)) float sub_square(float ph, float inc)
{
    float y = ph < 0.5f ? 1.0f : -1.0f;
    float t = ph;
    if (t < inc) { t /= inc; y += t + t - t * t - 1.0f; }
    else if (t > 1.0f - inc) { t = (t - 1.0f) / inc; y += t * t + t + t + 1.0f; }
    t = ph - 0.5f;
    if (t < 0.0f) t += 1.0f;
    if (t < inc) { t /= inc; y -= t + t - t * t - 1.0f; }
    else if (t > 1.0f - inc) { t = (t - 1.0f) / inc; y -= t * t + t + t + 1.0f; }
    return y * 0.7071f;
}
static inline __attribute__((always_inline)) float sub_sine(float ph)   /* (within 0.1 %) */
{
    const float p = ph < 0.5f ? 4.0f * ph : 4.0f * ph - 4.0f;   /* -2 .. 2 */
    const float q = p * (2.0f - fm_fabsf(p));   /* -1 .. 1 */
    return 0.225f * (q * fm_fabsf(q) - q) + q;
}

/* one WAVE's loop: LEVEL from s gliding by ds a sample (0: held), squared (100 %: as loud as a full engine) */
#define SUB_LOOP(WAVE)                                   \
    for (uint32_t j = 0; j < count; ++j) {               \
        s += ds;                                         \
        const float amp = s * s, y = WAVE;               \
        x[j] += amp * y;                                 \
        ph += inc;                                       \
        if (ph >= 1.0f) ph -= 1.0f;                      \
    }

typedef struct {                         /* what voice_character worked out for chr_run */
    float s, ds, inc;                    /* SUB: its LEVEL, gliding by ds a sample; its phase's step */
    float g, m, bias, off, a;            /* DRIVE held: its gain, level after, TUBE's bias (and its curve's), TAPE's */
    float mc;                            /* and m with its track's correction */
    float sx, sh;                        /* (back: the energy into DRIVE held, and out of it, mc times its curve's) */
    uint8_t sub, wave, held, type;       /* (sub: SUB on; held: DRIVE on and held, its TYPE) */
    uint8_t measure;                     /* (and this chunk measured for its level) */
} chr_job_t;

/* (0.73) the curve of DRIVE's TYPE on 2n samples at the doubled rate (gain g; TUBE's bias and its curve's there, off;
 * DIRTY with its last input u1), its level mc there too: what the half-band down holds the same held or turned */
static inline __attribute__((always_inline)) void chr_curve(uint32_t v, float *w, uint32_t n, uint32_t type, float g,
                                                           float bias, float off, float mc)
{
    if (type == GRAV_DRIVE_DIRTY) {
        float u1 = chr_state[v].u1;
        for (uint32_t i = 0; i < n; ++i) {
            const float u = g * w[i];
            w[i] = clip_adaa(u, u1) * mc;
            u1 = u;
        }
        chr_state[v].u1 = u1;
    } else if (type == GRAV_DRIVE_TUBE) {
        const float a = SAT_A * mc, b = SAT_B * mc, rest = off * mc;
        for (uint32_t i = 0; i < n; ++i)
            w[i] = sat_by(g * w[i] + bias, a, b) - rest;
    } else {
        const float a = SAT_A * mc, b = SAT_B * mc;
        for (uint32_t i = 0; i < n; ++i)
            w[i] = sat_by(g * w[i], a, b);
    }
}

/* DRIVE held: the curve and its level (m with its track's correction) at the doubled rate (0.73), then at the
 * sound's rate TUBE's DC taken away (3.5 Hz) or TAPE's highs rounded off; the energy in measured (a chunk in four)
 * and out (mc times what the curve made) */
static inline __attribute__((always_inline)) void chr_held(uint32_t v, float *x, uint32_t count, chr_job_t *job)
{
    float w[2u * OS_BLOCK], sx = 0.0f, sh = 0.0f;   /* (count: a voice's chunk, OS_BLOCK at most) */
    if (job->measure)
        for (uint32_t j = 0; j < count; ++j)
            sx += x[j] * x[j];
    os_up(&chr_os[v].up, x, w, count);
    chr_curve(v, w, 2u * count, job->type, job->g, job->bias, job->off, job->mc);
    os_down(&chr_os[v].down, w, x, count);
    if (job->type == GRAV_DRIVE_TUBE) {
        float dc_x = chr_state[v].dc_x, dc_y = chr_state[v].dc_y;
        for (uint32_t j = 0; j < count; ++j) {
            const float y = x[j], h = y - dc_x + 0.9995f * dc_y;
            dc_x = y;
            dc_y = h;
            x[j] = h;
        }
        chr_state[v].dc_x = fm_flush(dc_x);
        chr_state[v].dc_y = fm_flush(dc_y);
    } else if (job->type == GRAV_DRIVE_TAPE) {
        const float a = job->a;
        float lp = chr_state[v].lp;
        for (uint32_t j = 0; j < count; ++j) {
            lp += a * (x[j] - lp);
            x[j] = lp;
        }
        chr_state[v].lp = fm_flush(lp);
    }
    if (job->measure)                    /* (1.7: only then, as what goes in) */
        for (uint32_t j = 0; j < count; ++j)
            sh += x[j] * x[j];
    job->sx = sx;
    job->sh = sh;
}

/* SUB, then DRIVE held: the loops, in SRAM beside finish_voice (from the flash, fetched again every chunk after the
 * engine, they cost a voice as much again) */
static PLAT_RAM_CODE __attribute__((noinline)) void chr_run(uint32_t v, float *x, uint32_t count, chr_job_t *job)
{
    if (job->sub) {
        const float ds = job->ds, inc = job->inc;
        float ph = chr_state[v].phase, s = job->s;
        const float end = ph + inc * (float)count;   /* (past the chunk's last sample) */
        if (job->wave == GRAV_SUB_SQUARE && ph >= inc + inc && end <= 0.5f - inc - inc)
            SUB_LOOP(0.7071f)                /* (no edge near this chunk, as most: its level alone) */
        else if (job->wave == GRAV_SUB_SQUARE && ph >= 0.5f + inc + inc && end <= 1.0f - inc - inc)
            SUB_LOOP(-0.7071f)
        else if (job->wave == GRAV_SUB_SQUARE)
            SUB_LOOP(sub_square(ph, inc))
        else if (job->wave == GRAV_SUB_TRIANGLE)
            SUB_LOOP(1.2247f * (4.0f * fm_fabsf(ph - 0.5f) - 1.0f))
        else
            SUB_LOOP(sub_sine(ph))
        chr_state[v].phase = ph;
    }
    if (job->held)
        chr_held(v, x, count, job);
}

#undef SUB_LOOP

/* DRIVE turned: gliding there, the dry sound back as it nears 0 (0.73: at the doubled rate, the dry sound through
 * the same half-bands; turned on from 0 and back to it, the sound as it was crossed over the chunk) (1.8: in the
 * flash, a chunk now and then; the rest of voice_character in RAM) */
static __attribute__((noinline)) void chr_turned(uint32_t v, float *x, uint32_t count, const chr_job_t *job, uint32_t type,
                                                 float g0, float m0, float d0, float d1)
{
    const float k = 1.0f / (float)count, dg = (job->g - g0) * k, dm = (job->m - m0) * k, dd = (d1 - d0) * k;
    const float bias = job->bias, off = job->off, a = job->a, c = work.drive_c[v];
    const int from = d0 == 0.0f, to = d1 == 0.0f, measure = d0 >= 0.05f && d1 >= 0.05f;
    float g = g0, m = m0, d = d0, sx = 0.0f, sw = 0.0f;
    float w[2u * OS_BLOCK];              /* (count: a voice's chunk, OS_BLOCK at most) */
    if (from) {
        os_prime(&chr_os[v], x[0]);
        chr_state[v].u1 = g0 * x[0];
    }
    PLAT_FAR(os_up)(&chr_os[v].up, x, w, count);
    float u1 = chr_state[v].u1;
    for (uint32_t j = 0; j < count; ++j) {
        g += dg;
        m += dm;
        d += dd;
        const float mc = m * c, mix = d >= 0.05f ? 1.0f : d * 20.0f;
        for (uint32_t i = 2u * j; i < 2u * j + 2u; ++i) {
            const float in = w[i];
            float y;
            if (type == GRAV_DRIVE_DIRTY) {
                const float u = g * in;
                y = clip_adaa(u, u1);
                u1 = u;
            } else if (type == GRAV_DRIVE_TUBE)
                y = chr_sat(g * in + bias) - off;
            else
                y = chr_sat(g * in);
            w[i] = in + (y * mc - in) * mix;
        }
    }
    chr_state[v].u1 = u1;
    PLAT_FAR(os_down)(&chr_os[v].down, w, w, count);
    float dc_x = chr_state[v].dc_x, dc_y = chr_state[v].dc_y, lp = chr_state[v].lp;
    for (uint32_t j = 0; j < count; ++j) {
        const float dry = x[j];
        float y = w[j];
        if (type == GRAV_DRIVE_TAPE) {
            lp += a * (y - lp);
            y = lp;
        } else if (type == GRAV_DRIVE_TUBE) {
            const float h = y - dc_x + 0.9995f * dc_y;
            dc_x = y;
            dc_y = h;
            y = h;
        }
        if (measure) {
            sx += dry * dry;
            sw += y * y;
        }
        const float t = (float)(j + 1u) * k;
        x[j] = from ? dry + (y - dry) * t : to ? y + (dry - y) * t : y;   /* (at 0: exactly it) */
    }
    chr_state[v].dc_x = fm_flush(dc_x);
    chr_state[v].dc_y = fm_flush(dc_y);
    chr_state[v].lp = fm_flush(lp);
    if (measure) {
        work.chr_in[v] += sx;
        work.chr_out[v] += sw / (c * c);
        work.chr_n[v] += (float)count;
    }
}

/* a voice's CHARACTER and SUB for a chunk: what each comes to worked out here (DRIVE's gain and level once for each
 * DRIVE), the loops in chr_run; (0.73) its own frame, not under the effect beside it */
static PLAT_RAM_CODE __attribute__((noinline)) void voice_character(uint32_t v, float *x, uint32_t count)
{
    if (v >= SYNTH_POLY_VOICES)
        return;
    const float drive_to = work.drive[v], sub_to = work.sub[v];
    const uint32_t type = work.drive_type[v];
    chr_job_t job;
    if (chr_state[v].type != type) {        /* (another TYPE: its filters from rest) */
        chr_state[v].type = (uint8_t)type;
        chr_state[v].known = 0;
        chr_state[v].dc_x = chr_state[v].dc_y = chr_state[v].lp = 0.0f;
    }
    job.sub = sub_to > 0.0f || chr_state[v].sub > 0.0f;   /* SUB: one or two octaves under the note */
    if (job.sub) {
        const float s0 = chr_state[v].sub;
        job.s = s0;
        job.ds = s0 == sub_to ? 0.0f : (sub_to - s0) / (float)count;
        job.inc = work.sub_inc[v];
        job.wave = work.sub_wave[v];
        chr_state[v].sub = sub_to;
    }
    const float d0 = chr_state[v].drive, d1 = drive_to;
    const int drive = d1 > 0.0f || d0 > 0.0f;
    job.held = drive && d0 == d1 && d1 >= 0.05f;
    float g0 = 1.0f, m0 = 1.0f;
    if (drive) {
        const float l = work.drive_l[v];
        chr_drive_at(v, type, d0, l);
        g0 = chr_state[v].g;
        m0 = chr_state[v].m;
        chr_drive_at(v, type, d1, l);
        job.g = chr_state[v].g;
        job.m = chr_state[v].m;
        job.a = chr_state[v].a;
        job.bias = type == GRAV_DRIVE_TUBE ? 0.35f * d1 : 0.0f;
        job.off = chr_sat(job.bias);
        job.type = (uint8_t)type;
        job.mc = job.m * work.drive_c[v];
        uint32_t r = chr_state[v].rng ? chr_state[v].rng : 0x9E3779B9u + v;
        r ^= r << 13;
        r ^= r >> 17;
        r ^= r << 5;
        chr_state[v].rng = r;
        job.measure = (r & 3u) == 0u;
    }
    if (job.sub || job.held)
        chr_run(v, x, count, &job);
    if (job.held && job.measure) {
        const float c = work.drive_c[v];
        work.chr_in[v] += job.sx;
        work.chr_out[v] += job.sh / (c * c);
        work.chr_n[v] += (float)count;
    } else if (drive && !job.held)
        PLAT_FAR(chr_turned)(v, x, count, &job, type, g0, m0, d0, d1);
    if (drive)
        chr_state[v].drive = d1;
}

/* Keep the common post-oscillator loop in SRAM. Both cores run it on
 * every active voice, concurrently with oscillator fetches from flash. */
static PLAT_RAM_CODE __attribute__((noinline)) void finish_voice(uint32_t v, uint32_t base, uint32_t count, float *out)
{
    synth_voice_t *voice = &work.synth->voice[v];
    const uint32_t fade = work.fade[v];
    float *row = &work.out[v][base];
    float peak = work.peak[v];
    voice_tone(v, out, count);
    if (work.flt[v])                 /* (0.52) */
        voice_filter(v, voice, out, count);
    const float gain = base < work.ramp[v] ? 1.0f : work.gain[v];
    const float loud = GRAV_VOICE_GAIN * voice->velocity * work.uni[v];
    envelope_run(&voice->env, row, count);   /* (1.7: the chunk's at once, its levels where the sound then goes) */
    if (work.own_envelope[v])
        for (uint32_t j = 0; j < count; ++j)
            row[j] = out[j] * loud * gain;
    else
        for (uint32_t j = 0; j < count; ++j)
            row[j] = out[j] * (row[j] * loud) * gain;   /* (x 1: exact) */
    if (fade)
        for (uint32_t j = 0; j < count; ++j) {
            const uint32_t i = base + j;
            row[j] *= i < fade ? (float)(fade - i) * (1.0f / (float)GRAV_SHED_FADE) : 0.0f;
        }
    if (base < work.ramp[v]) {
        const uint32_t left = work.ramp[v] - base;
        const uint32_t stop = left < count ? left : count;
        for (uint32_t j = 0; j < stop; ++j)
            row[j] *= work.gain_before[v] + work.gain_step[v] * (float)(base + j + 1u);
        for (uint32_t j = stop; j < count; ++j)
            row[j] *= work.gain[v];
    }
    if (work.mix_flt[v])             /* (0.52) the mixer's filter: as on its track's bus */
        svf_run(&mix_state[v], work.mix_flt[v], work.mix_g[v], work.mix_d[v], row, count);
    if (v < SYNTH_POLY_VOICES) {
        uint32_t left = join_state[v].left;
        if (left) {
            const float from = join_state[v].from;
            for (uint32_t j = 0; j < count && left; ++j, --left) {
                const float u = (float)left * (1.0f / JOIN_SAMPLES);
                row[j] += (from - row[j]) * (u * u * (3.0f - 2.0f * u));
            }
            join_state[v].left = (uint8_t)left;
        }
        join_state[v].last = row[count - 1];
    }
    for (uint32_t j = 0; j < count; ++j) {
        const float a = fm_fabsf(row[j]);
        if (a > peak) peak = a;
    }
    work.peak[v] = peak;
}

#define JOB_BLOCK 1u                     /* a job: its voices' whole block, */
#define JOB_EFFECT 2u                    /* and the effect after them, a chunk at a time behind CPU0's voices */
#define JOB_ENCODE 4u                    /* (1.10) between the two: Bluetooth audio's frames (encode) */

/* (1.7) how far CPU0 is with its voices: the block's number << 8 | its chunks rendered, and that inverted: some FM-1s'
 * CPU1 misreads shared RAM now and then, and a chunk taken too soon would be heard. CPU0 alone writes them */
static volatile uint32_t voices_block, voices_done[2];
static inline void voices_say(uint32_t chunks)
{
#if FM1B_CPU2
    plat_cpu2_sync();                    /* (the samples first) */
#endif
    voices_done[0] = voices_block << 8 | chunks;
    voices_done[1] = ~(voices_block << 8 | chunks);
#if FM1B_CPU2
    plat_cpu2_sync();
#endif
}
static inline __attribute__((always_inline)) void voices_wait(uint32_t chunks)     /* until CPU0 has rendered so many (it always does: it waits for nothing) */
{
    for (;;) {
#if FM1B_CPU2
        plat_cpu2_sync();
#endif
        const uint32_t a = voices_done[0], b = voices_done[1];
        if (a == ~b && a >> 8 == (voices_block & 0xFFFFFFu) && (a & 0xFFu) >= chunks)
            return;
    }
}
#ifdef PLAT_HOST
uint32_t grav_cpu2_async = 0;            /* the simulator runs a job at once, as it is handed over: CPU0's voices go first
                                          * there; tests/dual_core_test.cpp has a second core in earnest, and sets it */
#else
#define grav_cpu2_async 1
#endif

/* (0.71) chr_level from the last block's energies (n frames: about 200 ms; c itself glides, about 30 ms) */
static inline __attribute__((always_inline)) void chr_level_update(uint32_t n)
{
    float in[SYNTH_S_TRACKS] = {0}, out[SYNTH_S_TRACKS] = {0}, cnt[SYNTH_S_TRACKS] = {0};
    for (uint32_t v = 0; v < SYNTH_POLY_VOICES; v++) {
        const uint32_t t = work.chr_owner[v];
        if (t && t <= SYNTH_S_TRACKS) {
            in[t - 1u] += work.chr_in[v];
            out[t - 1u] += work.chr_out[v];
            cnt[t - 1u] += work.chr_n[v];
        }
        work.chr_in[v] = work.chr_out[v] = work.chr_n[v] = 0.0f;
    }
    const float k = fm_minf(1.0f, (float)n * (1.0f / 8820.0f));
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {
        if (!(cnt[t] > 0.0f && out[t] > 0.0f && out[t] < 1e9f && in[t] > 0.0f && in[t] < 1e9f))
            continue;                        /* (none driven, silent, or a bad number: as it was) */
        chr_level[t].e_in = fm_flush(chr_level[t].e_in + k * (in[t] - chr_level[t].e_in));
        chr_level[t].e_out = fm_flush(chr_level[t].e_out + k * (out[t] - chr_level[t].e_out));
        chr_level[t].e_n += k * (cnt[t] - chr_level[t].e_n);
        const float c = chr_level[t].c > 0.0f ? chr_level[t].c : 1.0f;
        if (chr_level[t].e_out > 1e-12f)
            chr_level[t].c = c + fm_minf(1.0f, 5.0f * k) *
                                 (fm_clampf(fm_sqrtf(chr_level[t].e_in / chr_level[t].e_out), 0.25f, 4.0f) - c);
    }
}

/* a synth track's sound's level going into DRIVE (CHR_LEVEL until it is known), its makeup's what is left */
static inline __attribute__((always_inline)) float chr_level_l(uint32_t t)
{
    return chr_level[t].e_n > 0.0f && chr_level[t].e_in > 0.0f ?
           fm_clampf(fm_sqrtf(chr_level[t].e_in / chr_level[t].e_n), 0.001f, 4.0f) : CHR_LEVEL;
}

/* (0.63) a chunk of voice v that ends in no number, or none finite: an engine's state gone wrong, and it stays so. The
 * chunk silent, the engine and the voice's filters from nothing: the other voices play on, where one such voice had the
 * whole mix silent, and HALL's loop until it was turned off */
static __attribute__((noinline)) void voice_lost(uint32_t v, float *row, uint32_t count)
{
    memset(row, 0, count * sizeof *row);
    grav_plaits_reset_voice(v);
    if (v < SYNTH_POLY_VOICES) join_state[v].last = join_state[v].left = 0;
    tone[v] = (tone_t){0};
    if (v < SYNTH_POLY_VOICES) chr_state[v] = (__typeof__(chr_state[0])){0};
    flt_state[v].s1 = flt_state[v].s2 = 0.0f;
    mix_state[v].s1 = mix_state[v].s2 = 0.0f;
    if (v < SYNTH_POLY_VOICES) ladder_state[v].type = 0;   /* (0.72) */
}

/* (1.8) A voice's chunk, and the effect's, all of it from RAM: each core goes through all its voices 24 samples at a time,
 * and by the next chunk the cache had other code in it. Only what a knob or a new note asks for is left in the flash */
static PLAT_RAM_CODE __attribute__((noinline)) void render_chunk(uint32_t core, uint32_t c)
{
    float out[GRAV_PLAITS_BLOCK];
    const uint32_t base = c * GRAV_PLAITS_BLOCK;
    uint32_t count = work.n - base;
    if (count > GRAV_PLAITS_BLOCK) count = GRAV_PLAITS_BLOCK;
    for (uint32_t v = 0; v < SYNTH_VOICES_MAX; ++v) {
        if (!(work.masks[core] & (1u << v)))
            continue;
        const uint32_t start = PLAT_FAR(plat_ticks24)();
        const uint32_t fade = work.fade[v];
        float *row = &work.out[v][base];
        if (fade && base >= fade) {      /* faded out: silence, and no engine to run */
            for (uint32_t j = 0; j < count; ++j) row[j] = 0.0f;
        } else {
            work.own_envelope[v] = grav_plaits_render(v, &work.p[v], out, NULL, count);
            work.p[v].strike = 0;
            if (v < SYNTH_POLY_VOICES && (work.chr_on >> v & 1u))   /* (0.71) SUB, DRIVE */
                voice_character(v, out, count);
            finish_voice(v, base, count, out);
            if (!(row[count - 1] - row[count - 1] == 0.0f))   /* (0.63) no number, or none finite (one test a chunk:
                                              * its end shows it) */
                PLAT_FAR(voice_lost)(v, row, count);
        }
        const uint32_t t = PLAT_FAR(plat_ticks24)() - start;
        work.voice_ticks[v] += t;
        work.ticks[core] += t;
    }
}

/* (0.63) a chunk of the effects' send with no sample that is not a number in it: such a one silent (an engine's,
 * between good ones; a voice that stays so is silenced in render_chunk), not kept in HALL's and the tape's filters */
static inline __attribute__((always_inline)) void finite_chunk(float *x, uint32_t count)
{
    float sum = 0.0f;
    for (uint32_t j = 0; j < count; ++j)
        sum += x[j] - x[j];              /* (0 for a number, not a number for the rest) */
    if (sum != 0.0f)
        for (uint32_t j = 0; j < count; ++j)
            if (!(x[j] - x[j] == 0.0f))
                x[j] = 0.0f;
}

/* The effect worker owns these states. A soft knee with unity slope at
 * zero, a small gain correction and a high shelf on the wet path only.
 * Smooth the controls at 44.1 kHz. A zero drive or blend settles to exact bypass.
 * (0.73) The knee at the doubled rate (os), the dry mix through the same half-bands and mixed there (BLEND: no
 * comb); WARMTH's low-pass there too (its pole where it was). From bypass and back to it, the mix as it was crossed
 * over a chunk. The controls glide a chunk at a time, each where 0.003 a sample would take it by the chunk's end, the
 * knee's gains worked out at both ends and straight between them (on the FM-1, per sample they cost what the knee
 * did) */
static struct { float drive, warmth, wet, low[2]; os_t os[2]; uint8_t on; } color_bus;

/* the knee's gain in and its makeup out at a DRIVE: extra gain in the final third flattens transients into a hard
 * grind */
static inline __attribute__((always_inline)) void color_gains(float drive, float *pre, float *post)
{
    const float grit = fm_maxf(0.0f, (drive - 0.65f) * 2.857143f);
    *pre = 1.0f + 4.5f * drive + 12.0f * grit * grit;
    *post = (1.0f + 0.58f * drive + 2.0f * grit * grit) / *pre;
}

static PLAT_RAM_CODE __attribute__((noinline)) void color_mix(uint32_t base, uint32_t count)
{
    const grav_fx_params_t *p = work.fx;
    if (!p) return;
    const float amount = p->drive * 3.0f;
    const float wet = p->blend * (1.0f < amount ? 1.0f : amount);
    const int off = wet == 0.0f && color_bus.wet < 0.00001f;
    if (off && !color_bus.on) {
        color_bus.wet = color_bus.low[0] = color_bus.low[1] = 0.0f;
        color_bus.drive = p->drive;
        color_bus.warmth = p->warmth;
        return;
    }
    const int from = !color_bus.on;      /* (turned on: from the dry mix; off: back to it, then bypassed) */
    if (from) {
        os_prime(&color_bus.os[0], work.fx_l[base]);
        os_prime(&color_bus.os[1], work.fx_r[base]);
        color_bus.on = 1;
    }
    /* the glide: (1 - 0.003)^count of the way left at the chunk's end */
    const float left = ram_exp2(-0.0043345f * (float)count), k = 1.0f / (float)count, k2 = 0.5f * k;
    const float drive = p->drive + (color_bus.drive - p->drive) * left;
    const float warmth = p->warmth + (color_bus.warmth - p->warmth) * left;
    const float wt1 = wet + (color_bus.wet - wet) * left;
    float pre0, post0, pre1, post1;
    color_gains(color_bus.drive, &pre0, &post0);
    color_gains(drive, &pre1, &post1);
    const float dpre = (pre1 - pre0) * k2, dpost = (post1 - post0) * k2;
    const float wm0 = color_bus.warmth * 0.72f, dwm = (warmth * 0.72f - wm0) * k2, dwt = (wt1 - color_bus.wet) * k2;
    float w[2u * OS_BLOCK];              /* (count: a chunk, OS_BLOCK at most) */
    for (uint32_t ch = 0; ch < 2u; ++ch) {
        float *x = ch ? &work.fx_r[base] : &work.fx_l[base];
        float low = color_bus.low[ch], pre = pre0, post = post0, wm = wm0, wt = color_bus.wet;
        os_up(&color_bus.os[ch].up, x, w, count);
        if (dpre == 0.0f && dpost == 0.0f && dwm == 0.0f && dwt == 0.0f) {   /* (1.7) the controls at rest, as most of
                                              * the time: the same with everything held worked out before the loop */
            const float a = SAT_A * post, b = SAT_B * post, dry = 1.0f - wt, wy = wt * (1.0f - wm), wl = wt * wm;
            for (uint32_t i = 0; i < 2u * count; ++i) {
                const float in = w[i], y = sat_by(in * pre, a, b);
                low += 0.169338f * (y - low);
                w[i] = in * dry + y * wy + low * wl;
            }
        } else
        for (uint32_t i = 0; i < 2u * count; ++i) {
            pre += dpre;
            post += dpost;
            wm += dwm;
            wt += dwt;
            const float in = w[i], z = fm_clampf(in * pre, -3.0f, 3.0f), z2 = z * z;
            const float y = z * (27.0f + z2) / (27.0f + 9.0f * z2) * post;
            low += 0.169338f * (y - low);    /* (1 - sqrt(1 - 0.31): 0.31 at the sound's rate) */
            w[i] = in + wt * (y + wm * (low - y) - in);
        }
        color_bus.low[ch] = low;
        os_down(&color_bus.os[ch].down, w, w, count);
        if (from || off)
            for (uint32_t j = 0; j < count; ++j) {
                const float t = (float)(j + 1u) * k;
                x[j] += (w[j] - x[j]) * (from ? t : 1.0f - t);
            }
        else
            for (uint32_t j = 0; j < count; ++j)
                x[j] = w[j];
    }
    color_bus.drive = drive;
    color_bus.warmth = warmth;
    color_bus.wet = wt1;
    if (off) {
        color_bus.on = 0;
        color_bus.wet = color_bus.low[0] = color_bus.low[1] = 0.0f;
    }
}

#include "sidechain.inc"
#include "bus.inc"
#include "cuts.inc"

/* Split stems directly into the interleaved USB buffer. A single voice
 * needs no temporary mix. Preserve sum order for polyphonic tracks. */
#define USB_SCALE (GRAV_USB_GAIN * GRAV_OUT_FULL / GRAV_FULL_SCALE)
static inline __attribute__((always_inline)) int16_t usb16(float x)   /* (1.7: under the limiter's knee a multiply and no more:
                                              * ten channels of it are 2% of a block) */
{
    const int32_t v = (int32_t)(x * (USB_SCALE * 32767.0f));
    if (v < (int32_t)(GRAV_LIMIT_KNEE * 32767.0f) && v > -(int32_t)(GRAV_LIMIT_KNEE * 32767.0f))
        return (int16_t)v;
    return (int16_t)(soft_limit(x * USB_SCALE) * 32767.0f);
}
static PLAT_RAM_CODE __attribute__((noinline)) void usb_chunk(uint32_t base, uint32_t count)
{
    int16_t *o = grav_usb_out + GRAV_USB_CH * base;
    for (uint32_t j = 0; j < count; ++j) {
        o[j * GRAV_USB_CH] = usb16(work.fx_l[base + j]);
        o[j * GRAV_USB_CH + 1u] = usb16(work.fx_r[base + j]);
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS; ++t) {
        float sum[GRAV_PLAITS_BLOCK];
        const float *src = 0;
        for (uint32_t bits = work.usb_mask[t]; bits; bits &= bits - 1u) {
            const uint32_t v = (uint32_t)__builtin_ctz(bits);
            const float *row = &work.out[v][base];
            if (!src) {
                src = row;
                continue;
            }
            for (uint32_t j = 0; j < count; ++j)
                sum[j] = src[j] + row[j];
            src = sum;
        }
        int16_t *dst = o + 2u + t;
        if (src)
            for (uint32_t j = 0; j < count; ++j)
                dst[j * GRAV_USB_CH] = usb16(src[j]);
        else
            for (uint32_t j = 0; j < count; ++j)
                dst[j * GRAV_USB_CH] = 0;
    }
}

/* chunk c of the mix (every voice rendered, in order) through the effect */
static PLAT_RAM_CODE __attribute__((noinline)) void effect_chunk(uint32_t c)
{
    const uint32_t start = PLAT_FAR(plat_ticks24)();
    const uint32_t base = c * GRAV_PLAITS_BLOCK;
    uint32_t count = work.n - base;
    if (count > GRAV_PLAITS_BLOCK) count = GRAV_PLAITS_BLOCK;
    if (sc_targets) sc_process(base, count);
    float past[GRAV_PLAITS_BLOCK];       /* (0.26) the voices' sound not sent through the effect: added after it */
    if (work.panned) {                   /* (0.43) each voice's dry sound in its place; the effect's send mono, its
                                          * own sound (its out less its in) on top */
        float dl[GRAV_PLAITS_BLOCK], dr[GRAV_PLAITS_BLOCK];
        float ts[SYNTH_S_TRACKS][GRAV_PLAITS_BLOCK];   /* (0.62) the wide tracks' sound, for WIDTH, and their pans */
        float gl[SYNTH_S_TRACKS] = {1.0f, 1.0f, 1.0f, 1.0f}, gr[SYNTH_S_TRACKS] = {1.0f, 1.0f, 1.0f, 1.0f};
        const float *wide[SYNTH_S_TRACKS] = {0};   /* (1.7: a track's only voice as it lies, more of them summed) */
        float centre[GRAV_PLAITS_BLOCK]; /* (1.7) the voices in the middle: into both sides at once */
        float *mix = work.mix;
        for (uint32_t j = 0; j < count; ++j)
            mix[j] = dl[j] = dr[j] = centre[j] = 0.0f;
        for (uint32_t bits = work.live; bits; bits &= bits - 1u) {
            const uint32_t v = (uint32_t)__builtin_ctz(bits);
            const float *row = &work.out[v][base];
            const float send = work.send[v], l = work.pan_l[v], r = work.pan_r[v];
            if (send != 0.0f)            /* (1.7: a drum past the effect, as most, has nothing to add) */
                for (uint32_t j = 0; j < count; ++j)
                    mix[j] += row[j] * send;
            if (l == r)
                for (uint32_t j = 0; j < count; ++j)
                    centre[j] += row[j] * l;
            else
                for (uint32_t j = 0; j < count; ++j) {
                    dl[j] += row[j] * l;
                    dr[j] += row[j] * r;
                }
            const uint32_t t = work.synth->voice_track[v];
            if (work.widened && t < SYNTH_S_TRACKS && work.width[t] > 0.0f) {
                if (!wide[t])
                    wide[t] = row;
                else {
                    const float *had = wide[t];
                    for (uint32_t j = 0; j < count; ++j)
                        ts[t][j] = had[j] + row[j];
                    wide[t] = ts[t];
                }
                gl[t] = work.tpan_l[v];          /* (0.72: the track's, its voices spread or not) */
                gr[t] = work.tpan_r[v];
            }
        }
        if (work.widened)
            width_run(wide, gl, gr, dl, dr, count);
        for (uint32_t j = 0; j < count; ++j) {
            dl[j] += centre[j];
            dr[j] += centre[j];
        }
        finite_chunk(work.mix, count);
        grav_fx_process(work.fx, work.mix, &work.fx_l[base], &work.fx_r[base], count);
        for (uint32_t j = 0; j < count; ++j) {
            work.fx_l[base + j] = dl[j] + (work.fx_l[base + j] - work.mix[j]);
            work.fx_r[base + j] = dr[j] + (work.fx_r[base + j] - work.mix[j]);
        }
        goto usb;
    }
    for (uint32_t j = 0; j < count; ++j) {
        float sample = 0.0f, dry = 0.0f;
        for (uint32_t v = 0; v < SYNTH_VOICES_MAX; ++v)
            if (work.live & (1u << v)) {
                const float x = work.out[v][base + j];
                if (work.split) {
                    sample += x * work.send[v];
                    dry += x * (1.0f - work.send[v]);
                } else
                    sample += x;         /* (every track sent whole: the sum as before, sample for sample) */
            }
        work.mix[j] = sample;
        past[j] = dry;
    }
    finite_chunk(work.mix, count);
    grav_fx_process(work.fx, work.mix, &work.fx_l[base], &work.fx_r[base], count);
    if (work.split)
        for (uint32_t j = 0; j < count; ++j) {
            work.fx_l[base + j] += past[j];
            work.fx_r[base + j] += past[j];
        }
usb:
    color_mix(base, count);
    if (work.fx) {
        bus_run(&work.fx->bus, &work.fx_l[base], &work.fx_r[base], count);   /* (1.4) GLUE, EQ */
        cut_run(&work.fx->cut, work.fx->cut.at - (int32_t)base, &work.fx_l[base], &work.fx_r[base], count);   /* (1.14) */
    }
    /* Post-FX stereo DJ sweep. Crossfade through dry around the centre.
     * The individual USB stems remain available before the master. */
    const float dj = work.fx ? work.fx->dj : 0.0f;
    if (dj != 0.0f) {
        const float g = svf_g(dj < 0 ? 135.0f + dj * 1.05f : 15.0f + dj * 1.05f);
        const float wet = fm_minf(fm_fabsf(dj) * 0.1f, 1.0f);
        for (unsigned ch = 0; ch < 2; ++ch) {
            float *x = (ch ? work.fx_r : work.fx_l) + base;
            float dry[GRAV_PLAITS_BLOCK];
            for (unsigned j = 0; j < count; ++j) dry[j] = x[j];
            svf_run(&dj_state[ch], dj < 0 ? GRAV_FLT_LP : GRAV_FLT_HP, g, 1.4142f, x, count);
            if (wet < 1.0f)
                for (unsigned j = 0; j < count; ++j) x[j] = dry[j] + wet * (x[j] - dry[j]);
        }
    } else if (dj_state[0].on) ZERO_FAR(dj_state);
    if (grav_usb_out) {                  /* (0.42) USB audio MULTI: the mix as it is here (MASTER aside) and each
                                          * track's voices alone, 16-bit, at GRAV_USB_GAIN, the master's limiter on
                                          * each (here, on the core the effect has: the first core's render is not
                                          * longer for it) */
        usb_chunk(base, count);
    }
    work.fx_ticks += PLAT_FAR(plat_ticks24)() - start;
}

/* (1.10) the last block's SBC frames, in order. One the other core has in hand, or a lock not had, is passed over: the
 * feed takes what is left (plat.h plat_bta_job) */
static void encode(void)
{
    const uint32_t start = plat_ticks24();
    for (uint32_t i = 0; i < work.enc; ++i)
        plat_bta_job();
    work.enc_ticks = plat_ticks24() - start;
}

/* CPU1's job (or CPU0's, when CPU1 cannot take it: the same work, in the same order) */
static void worker(uint32_t job)
{
    const uint32_t chunks = GRAV_CHUNKS(work.n);
    if (job & JOB_BLOCK)
        for (uint32_t c = 0; c < chunks; ++c)
            PLAT_FAR(render_chunk)(1, c);
    if (job & JOB_ENCODE)                /* (before the effect, which would wait for CPU0's voices meanwhile) */
        encode();
    if (job & JOB_EFFECT)
        for (uint32_t c = 0; c < chunks; ++c) {
            voices_wait(c + 1u);
            PLAT_FAR(effect_chunk)(c);
        }
}

/* hand a job to CPU1, or do it here: 1 handed over, 0 done here */
static int hand_over(uint32_t job)
{
#if FM1B_CPU2
    return plat_cpu2_run(worker, job);
#else
    (void)job;
    return 0;
#endif
}
static int dispatch(int dual, uint32_t job)
{
    if (dual && hand_over(job))
        return 1;
    worker(job);
    return 0;
}

/* wait for CPU1's job: 0 done; -1 it was given up and the job dropped (cpu2_fallback): the block is lost */
static int join(int dispatched)
{
    if (!dispatched)
        return 0;
    const uint32_t start = plat_ticks24();
    int r = 0;
#if FM1B_CPU2
    r = plat_cpu2_wait();
    grav_debug.jobs++;
#endif
    grav_debug.wait_us += (plat_ticks24() - start) / PLAT_TICKS_PER_US;
    return r < 0 ? -1 : 0;
}

_Static_assert(SYNTH_VOICES_MAX == GRAV_VOICES, "a Plaits engine for each of the synth's voices");
_Static_assert(GRAV_CHUNKS(GRAV_RENDER_FRAMES) <= 0xFFu, "the chunks rendered fit voices_done's byte");

__attribute__((minsize)) void grav_engine_init(grav_engine_t *e)
{
    sc_reset();
    bus_reset();
    memset(&cut, 0, sizeof cut);
    memset(&work, 0, sizeof work);
    memset(join_state, 0, sizeof join_state);
    memset(tone, 0, sizeof tone);
    memset(flt_state, 0, sizeof flt_state);
    memset(ladder_state, 0, sizeof ladder_state);
    memset(dj_state, 0, sizeof dj_state);
    memset(mix_state, 0, sizeof mix_state);
    memset(width_buf, 0, sizeof width_buf);  /* (0.62) WIDTH's lines, from the start */
    memset(width_ph, 0, sizeof width_ph);
    memset(width_was, 0, sizeof width_was);
    memset(chr_state, 0, sizeof chr_state);   /* (0.71) CHARACTER, SUB, DRIVE's level, DRIFT from rest (DRIFT's */
    memset(chr_level, 0, sizeof chr_level);   /* random from its seed: the same each time) */
    memset(drift_state, 0, sizeof drift_state);
    width_w = 0;
    memset(&grav_debug, 0, sizeof grav_debug);
    grav_dual_core = 1;
    grav_debug_reset = 0;
    grav_plaits_init();
    grav_fx_init();
    memset(&color_bus, 0, sizeof color_bus);
    e->gain = 0.0f;
    e->fx_cost = 30000u;
    e->enc_cost = 6000u;
    memset(e->cost, 0, sizeof e->cost);
    memset(e->ramp, 0, sizeof e->ramp);
    memset(e->fader, 0, sizeof e->fader);
    for (uint32_t v = 0; v < SYNTH_VOICES_MAX; v++) {
        e->strikes_seen[v] = 0;
        e->asleep[v] = 1;
        e->fade_left[v] = 0;
    }
}

/* x in full scales (1.0: 0 dBFS): linear up to the knee, then bending smoothly towards the full scale (slope 1 at
 * the knee), so that voices adding up never clip hard */
static inline __attribute__((always_inline)) float soft_limit(float x)
{
    float a = fm_fabsf(x);
    if (a <= GRAV_LIMIT_KNEE)
        return x;
    if (!(a < 1e9f))                     /* (0.63) not a number, or none finite: silence and the full scale, where
                                          * what came out went to an integer as the processor pleased */
        return x > 0.0f ? 1.0f : x < 0.0f ? -1.0f : 0.0f;
    const float room = 1.0f - GRAV_LIMIT_KNEE;
    float over = a - GRAV_LIMIT_KNEE;
    float y = GRAV_LIMIT_KNEE + room * over / (over + room);
    return x < 0.0f ? -y : y;
}

void grav_engine_render(
    grav_engine_t *e,
    int32_t *lr,
    uint32_t n,
    synth_t *synth,
    uint32_t engine,
    uint32_t master_q12,
    float timbre,
    float morph,
    float harmonics,
    float pitch_offset,
    const grav_fx_params_t *fx
) {
    grav_sound_t sound[SYNTH_TRACKS];
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        sound[t].engine = engine;
        sound[t].timbre = timbre;
        sound[t].morph = morph;
        sound[t].harmonics = harmonics;
        sound[t].pitch = 0.0f;
        sound[t].controls = 0;
        sound[t].send = 1.0f;                /* (every voice through the effect, at its full level) */
        sound[t].gain = 1.0f;
        sound[t].sc = (sidechain_t)SC_DEFAULT;
        sound[t].sound_revision = 0;
        sound[t].manual_gain = 0;
        sound[t].click[0] = sound[t].click[1] = 0.0f;
        sound[t].pan = 0.0f;
        sound[t].flt = GRAV_FLT_OFF;
        sound[t].cutoff = sound[t].flt_env = sound[t].flt_key = sound[t].flt_vel = sound[t].width = 0.0f;
        sound[t].damp = 2.0f;
        sound[t].mix_flt = GRAV_FLT_OFF;
        sound[t].mix_cut = 0.0f;
        sound[t].mix_damp = 2.0f;
        sound[t].drive = sound[t].sub = sound[t].drift = 0.0f;   /* (0.71: no CHARACTER, no SUB) */
        sound[t].drive_type = sound[t].sub_wave = sound[t].sub_oct = 0;
        grav_drum_shape(engine, harmonics, sound[t].shape);   /* (a drum's, as Plaits folds them on HARMONICS) */
    }
    grav_engine_render_tracks(e, lr, n, synth, master_q12, sound, pitch_offset, fx);
}

static inline __attribute__((always_inline)) int is_six_op(uint32_t engine)
{
    return engine >= GRAV_ENGINE_SIX_OP_1 && engine <= GRAV_ENGINE_SIX_OP_3;
}

/* (1.7) What a render does once a block, before the voices and after them, from RAM and small (minsize): 12 KB of code
 * that ran once a block came from the flash anew each time, the voices' code having taken its place in the cache: 8 %
 * of a block's time, most of it waiting for the flash */
#ifdef PLAT_HOST
#define ONCE_A_BLOCK __attribute__((noinline))
#else
#define ONCE_A_BLOCK PLAT_RAM_CODE __attribute__((noinline, minsize))
#endif

/* (1.8) the big engines' places (grav_plaits.h GRAV_BIG_PLACES), before the voices are prepared: each voice about to play
 * one has its place, or waits (its bit in what is returned): the voice it takes it from, one let go before one held, the
 * quietest or the oldest of them, fades out as the overload protection fades one (3 ms), and its note begins in the next
 * block. Never one that begins in this block: of a chord across the tracks the first two sound, the rest stay silent */
static __attribute__((noinline, minsize)) uint32_t voices_room(grav_engine_t *e, synth_t *synth, const grav_sound_t *sound)
{
    uint32_t asleep = 0, begin = 0, wait = 0;
    for (uint32_t v = 0; v < SYNTH_POLY_VOICES; v++) {
        const uint32_t track = synth->voice_track[v];
        asleep |= (uint32_t)(e->asleep[v] != 0) << v;
        if (track < SYNTH_S_TRACKS && GRAV_ENGINE_BIG(sound[track].engine) && synth->voice[v].strikes != e->strikes_seen[v])
            begin |= 1u << v;
    }
    for (uint32_t v = 0; v < SYNTH_POLY_VOICES; v++) {
        synth_voice_t *const voice = &synth->voice[v];
        const uint32_t track = synth->voice_track[v];
        if (track >= SYNTH_S_TRACKS || !GRAV_ENGINE_BIG(sound[track].engine) || (!(begin >> v & 1u) && e->asleep[v]) ||
            grav_plaits_room(v, sound[track].engine, asleep & ~begin))
            continue;
        wait |= 1u << v;
        synth_voice_t *take = 0;
        for (uint32_t i = 0; i < SYNTH_POLY_VOICES && begin >> v & 1u; i++) {
            synth_voice_t *const o = &synth->voice[i];
            if (i == v || (begin >> i & 1u) || !grav_plaits_has_big(i))
                continue;
            if (!take || o->shed > take->shed || (o->shed == take->shed && (o->gate < take->gate || (o->gate == take->gate &&
                (o->gate ? o->age < take->age : o->env.level * o->velocity < take->env.level * take->velocity)))))
                take = o;
        }
        if (take)
            take->shed = 1;
        else {                               /* (none to take: silent until its next note; or its engine changed as it
                                              * sounds: it fades out) */
            voice->shed = 1;
            e->strikes_seen[v] = voice->strikes;
            if (e->asleep[v])
                envelope_init(&voice->env);
        }
    }
    return wait;
}

/* every voice's sound for this block, and the cores' shares; the voices awake */
static ONCE_A_BLOCK uint32_t voices_prepare(grav_engine_t *e, uint32_t n, synth_t *synth, const grav_sound_t *sound,
                                            float pitch_offset, int dual, uint32_t fx_core, uint8_t *six_op)
{
    /* the cores' work so far this block, by the last blocks' timings: the effect, then each voice to the core with
     * less (a tie: CPU0, CPU1 every other voice with the effect off) */
    uint8_t order[SYNTH_VOICES_MAX];
    uint32_t active = 0;
    chr_level_update(n);                 /* (0.71) DRIVE's level, from the last block */
    uint32_t wait = 0;                   /* (1.8) the voices a big engine's place is not there for yet */
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)
        if (GRAV_ENGINE_BIG(sound[t].engine)) {
            wait = PLAT_FAR(voices_room)(e, synth, sound);
            break;
        }
    for (uint32_t v = 0; v < SYNTH_VOICES_MAX; v++) {
        synth_voice_t *voice = &synth->voice[v];
        const uint32_t track = synth->voice_track[v];
        const grav_sound_t *snd = &sound[track < SYNTH_TRACKS ? track : 0];
        const uint32_t late = wait >> v & 1u;
        int strike = !late && voice->strikes != e->strikes_seen[v];   /* a note began on it since the last block */
        /* a track's engine changed: built anew in its voices, only with the previous block's worker joined; (0.90)
         * an asleep one's as it wakes (all of them in one block, at a pattern's change, went over the budget) */
        if (track < SYNTH_TRACKS && !late) {
            if (strike || !e->asleep[v])
                PLAT_FAR(grav_plaits_voice_engine)(v, snd->engine);
            else
                PLAT_FAR(grav_plaits_voice_engine_later)(v, snd->engine);
        }
        six_op[v] = (uint8_t)is_six_op(PLAT_FAR(grav_plaits_voice_engine_id)(v));
        if (v < SYNTH_POLY_VOICES && strike && e->asleep[v])   /* (0.71: waking, from silence: the sub from its start,
                                              * the drive's filters from rest) */
            ZERO_FAR(chr_state[v]);
        if (!late)
            e->strikes_seen[v] = voice->strikes;
        if (v < SYNTH_POLY_VOICES) {
            if (e->asleep[v] || track == SYNTH_NO_TRACK) {   /* (1.3: one fading out joins too: its track's sound may
                                              * change as it does, at a pattern's change) */
                join_state[v].left = 0;
            } else if (strike || e->engine[v] != snd->engine || join_state[v].revision != snd->sound_revision) {
                join_state[v].from = join_state[v].last;
                join_state[v].left = JOIN_SAMPLES;
            }
            join_state[v].revision = snd->sound_revision;
        }
        work.flt[v] = track < SYNTH_S_TRACKS ? snd->flt : (uint8_t)GRAV_FLT_OFF;   /* (0.52) a synth track's filter */
        if (!work.flt[v] || (strike && e->asleep[v])) {   /* (off, or waking: from silence) */
            flt_state[v].s1 = flt_state[v].s2 = 0.0f;
            flt_state[v].on = 0;
            if (v < SYNTH_POLY_VOICES) ladder_state[v].type = 0;   /* (0.72: LADDER's, ACID's too) */
        }
        work.mix_flt[v] = track < SYNTH_TRACKS ? snd->mix_flt : (uint8_t)GRAV_FLT_OFF;   /* (0.52) the mixer's */
        if (!work.mix_flt[v] || (strike && e->asleep[v])) {
            mix_state[v].s1 = mix_state[v].s2 = 0.0f;
            mix_state[v].on = 0;
        }
        if (work.mix_flt[v]) {
            work.mix_g[v] = svf_g(snd->mix_cut);
            work.mix_d[v] = snd->mix_damp;
        }
        work.cut[v] = snd->cutoff;
        work.fenv[v] = snd->flt_env;
        work.fkey[v] = snd->flt_key;
        work.fvel[v] = snd->flt_vel;
        work.damp[v] = snd->damp;
        /* Only manual volume edits glide. A note or a sequencer lock starts at
         * its exact level. Carry an unfinished 2 ms ramp across split spans. */
        const float target = track < SYNTH_TRACKS ? snd->gain : 1.0f;
        if (strike || e->asleep[v] || !snd->manual_gain || track == SYNTH_NO_TRACK) {
            e->fader[v] = target;
            e->ramp[v] = 0;
        } else if (e->fader[v] != target && !e->ramp[v]) {
            e->ramp[v] = 88;
        }
        work.ramp[v] = e->ramp[v];
        if (e->ramp[v]) {
            work.gain_before[v] = e->fader[v];
            work.gain_step[v] = (target - e->fader[v]) / (float)e->ramp[v];
            if (n >= e->ramp[v]) {
                e->ramp[v] = 0;
                e->fader[v] = target;
            } else {
                e->ramp[v] -= n;
                e->fader[v] += (float)n * work.gain_step[v];
            }
        }
        if (strike) {
            e->asleep[v] = 0;
            e->fade_left[v] = 0;
        }
        if (track == SYNTH_NO_TRACK) {   /* (no track: VOICES left it free, every note let go) */
            if (six_op[v] && !e->asleep[v])
                PLAT_FAR(grav_plaits_reset_voice)(v);
            e->asleep[v] = 1;
            e->fade_left[v] = 0;
        } else if (voice->shed && !e->asleep[v] && !e->fade_left[v]) {
            e->fade_left[v] = GRAV_SHED_FADE;   /* the overload protection took it: it fades out, then sleeps */
        }
        work.p[v].note = (float)voice->note + pitch_offset + snd->pitch;
        work.p[v].timbre = snd->timbre;
        work.p[v].morph = snd->morph;
        work.p[v].harmonics = voice->chord ? (float)(voice->chord - 1u) * 0.01f : snd->harmonics;   /* (1.12) */
        work.p[v].shape[0] = snd->shape[0];
        work.p[v].shape[1] = snd->shape[1];
        work.p[v].shape[2] = snd->shape[2];
        work.p[v].click[0] = snd->click[0];
        work.p[v].click[1] = snd->click[1];
        work.p[v].accent = voice->velocity;
        work.p[v].controls = snd->controls;
        work.send[v] = track < SYNTH_TRACKS ? snd->send : 1.0f;
        work.gain[v] = track < SYNTH_TRACKS ? snd->gain : 1.0f;
        /* (0.72) UNISON: its place in its note's stack, -1 .. 1 (the ends), and its share */
        const uint32_t uni_n = v < SYNTH_POLY_VOICES && track < SYNTH_S_TRACKS && voice->uni_n > 1u &&
                               voice->uni < voice->uni_n ? voice->uni_n : 1u;
        const float uni_at = uni_n > 1u ? 2.0f * (float)voice->uni / (float)(uni_n - 1u) - 1.0f : 0.0f;
        work.uni[v] = uni_n == 2u ? 0.70710678f : uni_n == 3u ? 0.57735027f : uni_n == 4u ? 0.5f : 1.0f;
        {   /* (0.43) its pan: constant power, unity on both sides at the centre (the mix as before), +3 dB at an end */
            const float tp = track < SYNTH_TRACKS ? fm_clampf(snd->pan, -1.0f, 1.0f) : 0.0f;
            for (int k = 0; k < 2; k++) {    /* (0.72) the track's; then the voice's, its stack's SPREAD on it */
                const float p = k && uni_n > 1u ? fm_clampf(tp + fm_clampf(snd->spread, 0.0f, 1.0f) * uni_at, -1.0f, 1.0f)
                                                : tp;
                float l = 1.0f, r = 1.0f;
                if (p != 0.0f) {
                    const float a = (p + 1.0f) * 0.78539816f;   /* (0 .. pi/2) */
                    l = 1.41421356f * fm_cosf(a);
                    r = 1.41421356f * fm_sinf(a);
                }
                if (k) {
                    work.pan_l[v] = l;
                    work.pan_r[v] = r;
                } else {
                    work.tpan_l[v] = l;
                    work.tpan_r[v] = r;
                    if (uni_n == 1u) {
                        work.pan_l[v] = l;
                        work.pan_r[v] = r;
                        break;
                    }
                }
            }
        }
        if (snd->controls && track < SYNTH_S_TRACKS)
            work.p[v].note += ((int32_t)snd->controls->tune - 50) * 0.5f;
        if (uni_n > 1u)                      /* (0.72) DETUNE: the stack's voices apart */
            work.p[v].note += fm_clampf(snd->detune, 0.0f, 1.0f) * uni_at;
        if (v < SYNTH_POLY_VOICES) {         /* (0.71) CHARACTER and SUB: a synth track's */
            const int synth_track = track < SYNTH_S_TRACKS;
            drift_run(v, synth_track ? fm_clampf(snd->drift, 0.0f, 1.0f) : 0.0f, strike, n, &work.p[v].note,
                      &work.p[v].timbre, &work.cut[v]);
            work.drive[v] = synth_track ? fm_clampf(snd->drive, 0.0f, 1.0f) : 0.0f;
            work.drive_type[v] = synth_track && snd->drive_type <= GRAV_DRIVE_DIRTY ? snd->drive_type : 0u;
            work.chr_owner[v] = synth_track ? (uint8_t)(track + 1u) : 0u;
            work.drive_c[v] = synth_track && chr_level[track].c > 0.0f ? chr_level[track].c : 1.0f;
            work.drive_l[v] = synth_track ? chr_level_l(track) : CHR_LEVEL;
            work.sub[v] = synth_track ? fm_clampf(snd->sub, 0.0f, 1.0f) : 0.0f;
            work.sub_wave[v] = synth_track && snd->sub_wave <= GRAV_SUB_SQUARE ? snd->sub_wave : 0u;
            work.sub_inc[v] = fm_minf(0.25f, 440.0f / 44100.0f *
                                      ram_exp2((work.p[v].note - 69.0f) * (1.0f / 12.0f) - (synth_track && snd->sub_oct ? 2.0f : 1.0f)));
            if (track == SYNTH_NO_TRACK || (!work.sub[v] && !work.drive[v] && !chr_state[v].sub && !chr_state[v].drive))
                work.chr_on &= ~(1u << v);
            else
                work.chr_on |= 1u << v;
        }
        const uint32_t engine = snd->engine;
        if (strike || e->asleep[v] || e->engine[v] != engine) ZERO_FAR(tone[v]);
        const int kick = engine == GRAV_ENGINE_BASS_DRUM || engine == GRAV_ENGINE_SYN_KICK;
        const int pitched = engine == GRAV_ENGINE_FM || six_op[v] || engine == GRAV_ENGINE_VIRTUAL_ANALOG ||
                            engine == GRAV_ENGINE_WAVESHAPING || engine == GRAV_ENGINE_VA_VCF ||
                            engine == GRAV_ENGINE_WAVETABLE || engine == GRAV_ENGINE_PHASE_DISTORTION;
        work.body[v] = kick ? 0.14f : pitched ?
            0.20f * fm_clampf((56.0f - work.p[v].note) / 16.0f, 0.0f, 1.0f) : 0.0f;
        work.soften[v] = engine == GRAV_ENGINE_FM || six_op[v] ?
            0.16f + 0.36f * work.p[v].timbre + 0.12f * fm_clampf((work.p[v].note - 60.0f) / 24.0f, 0.0f, 1.0f) : 0.0f;
        /* Let the outer ENV own the six-op note's release. Releasing the DX gate here would
         * also start its short patch release and cut off the app's longer release. */
        work.p[v].gate = voice->gate || (six_op[v] && voice->env.stage != ENV_IDLE);
        work.p[v].strike = (uint8_t)strike;
        work.peak[v] = 0.0f;
        work.own_envelope[v] = 0;
        work.fade[v] = e->fade_left[v];
        work.voice_ticks[v] = 0;
        if (!e->asleep[v]) {
            if (!e->cost[v] || e->engine[v] != snd->engine) {
                e->engine[v] = (uint8_t)snd->engine;
                e->cost[v] = 4800u * PLAT_FAR(grav_engine_cost)(snd->engine);
            }
            /* Longest measured voice first. Preserve voice order in the mix. */
            uint32_t j = active++;
            while (j && e->cost[order[j-1]] < e->cost[v]) {
                order[j] = order[j-1];
                --j;
            }
            order[j] = (uint8_t)v;
        }
    }
    /* (the effect's last chunk comes after CPU0's last: its time goes to CPU0's side) */
    uint32_t load[2] = {fx_core ? e->fx_cost / GRAV_CHUNKS(GRAV_RENDER_FRAMES) : 0u, fx_core ? e->fx_cost : 0u};
    uint32_t enc = work.enc * e->enc_cost;   /* (1.10: in its place among them) */
    for (uint32_t i = 0; i <= active; ++i) {
        if (enc && (i == active || e->cost[order[i]] < enc)) {
            work.enc_core = dual && load[1] < load[0];
            load[work.enc_core] += enc;
            enc = 0;
        }
        if (i == active)
            break;
        const uint32_t v = order[i];
        const uint32_t core = dual && load[1] < load[0];
        work.masks[core] |= 1u << v;
        load[core] += e->cost[v];
    }
    work.live = work.masks[0] | work.masks[1];
    if (grav_usb_out) {
        PLAT_FAR(memset)(work.usb_mask, 0, sizeof work.usb_mask);
        for (uint32_t bits = work.live; bits; bits &= bits - 1u) {
            const uint32_t v = (uint32_t)__builtin_ctz(bits), t = synth->voice_track[v];
            if (t < SYNTH_TRACKS) work.usb_mask[t] |= 1u << v;
        }
    }
    work.split = work.panned = work.widened = 0;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {   /* (0.62) WIDTH: its line clear as it comes on */
        const float wd = fm_clampf(sound[t].width, 0.0f, 1.0f) * 0.7f;
        if (wd > 0.0f && !width_was[t]) {
            PLAT_FAR(memset)(width_buf[t], 0, sizeof width_buf[t]);
            width_ph[t] = 0.25f * (float)t;
        }
        width_was[t] = wd > 0.0f;
        work.width[t] = wd;
    }
    for (uint32_t v = 0; v < SYNTH_VOICES_MAX; v++) {
        if ((work.live & (1u << v)) && work.send[v] < 1.0f)
            work.split = 1;
        if ((work.live & (1u << v)) && (work.pan_l[v] != 1.0f || work.pan_r[v] != 1.0f))
            work.panned = 1;
        if ((work.live & (1u << v)) && work.synth->voice_track[v] < SYNTH_S_TRACKS &&
            work.width[work.synth->voice_track[v]] > 0.0f)
            work.widened = work.panned = 1;
    }
    {                                        /* (0.63) the wide tracks' lines clear once none of them sounds: they
                                              * run while one does, so the last 4.5 .. 9.5 ms of a note cut short
                                              * (a short release, a voice taken, PANIC) stayed in its line, and
                                              * were heard at the next note's start, the two sides in opposition */
        static uint8_t width_ran;
        if (work.widened)
            width_ran = 1;
        else if (width_ran) {
            PLAT_FAR(memset)(width_buf, 0, sizeof width_buf);
            width_ran = 0;
        }
    }

    sc_prepare(sound);
    return active;
}

static PLAT_RAM_CODE __attribute__((noinline)) void out_limit(grav_engine_t *e, int32_t *lr, uint32_t n, float gain)
{
    /* MASTER and the limiter on each side */
    for (uint32_t i = 0; i < n; i++) {
        e->gain += (gain - e->gain) * 0.004f;   /* MASTER glides: no step in the sound */
        lr[2 * i] = (int32_t)(soft_limit(work.fx_l[i] * e->gain / GRAV_FULL_SCALE) * GRAV_FULL_SCALE);
        lr[2 * i + 1] = (int32_t)(soft_limit(work.fx_r[i] * e->gain / GRAV_FULL_SCALE) * GRAV_FULL_SCALE);
    }
}

/* the block rendered: its timings, the meters, the voices that fall asleep */
static ONCE_A_BLOCK void voices_finish(grav_engine_t *e, uint32_t n, synth_t *synth, uint32_t fx_core,
                                       uint32_t active, const uint8_t *six_op)
{
    grav_debug.voice_us[0] = work.ticks[0] / PLAT_TICKS_PER_US;
    grav_debug.voice_us[1] = work.ticks[1] / PLAT_TICKS_PER_US;
    grav_debug.fx_us = work.fx_ticks / PLAT_TICKS_PER_US;
    grav_debug.fx_core = fx_core;
    grav_debug.masks[0] = work.masks[0];
    grav_debug.masks[1] = work.masks[1];
    grav_debug.active = active;
    grav_debug.steals = synth->steals;
    grav_debug.shed = synth->shed_count;

    {                                    /* (0.26) each track's loudest sample: the mixer's meters */
        float peak[SYNTH_TRACKS] = {0};
        for (uint32_t v = 0; v < SYNTH_VOICES_MAX; v++) {
            const uint32_t track = synth->voice_track[v];
            if ((work.live & (1u << v)) && track < SYNTH_TRACKS && work.peak[v] > peak[track])
                peak[track] = work.peak[v];
        }
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
            grav_track_peak[t] = peak[t];
    }

    {                                    /* (0.62) each track's share of the block's time, smoothed */
        uint32_t tk[SYNTH_TRACKS] = {0};
        for (uint32_t v = 0; v < SYNTH_VOICES_MAX; v++) {
            const uint32_t track = synth->voice_track[v];
            if ((work.live & (1u << v)) && track < SYNTH_TRACKS)
                tk[track] += work.voice_ticks[v];
        }
        const float per = 100.0f * 44100.0f / ((float)PLAT_TICKS_PER_US * 1000000.0f * (float)n);
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
            grav_track_load[t] += ((float)tk[t] * per - grav_track_load[t]) * 0.03f;
    }

    /* Tiny spans may only drain a FIFO. Learn ticks per full block from
     * representative spans and retain estimates across silent releases. */
    if (n >= 96u) {
        for (uint32_t v = 0; v < SYNTH_VOICES_MAX; ++v)
            if ((work.live & (1u << v)) && !work.fade[v]) {
                uint32_t ticks = work.voice_ticks[v] * GRAV_RENDER_FRAMES / n;
                e->cost[v] = (3u * e->cost[v] + ticks + 2u) / 4u;
            }
        if (fx_core)
            e->fx_cost = (3u * e->fx_cost + work.fx_ticks * GRAV_RENDER_FRAMES / n + 2u) / 4u;
        if (work.enc)
            e->enc_cost = (3u * e->enc_cost + work.enc_ticks / work.enc + 2u) / 4u;
    }

    for (uint32_t v = 0; v < SYNTH_VOICES_MAX; v++) {
        synth_voice_t *voice = &synth->voice[v];
        if (e->asleep[v])
            continue;
        if (e->fade_left[v]) {           /* fading out: asleep once it is silent, its envelope at rest */
            e->fade_left[v] = e->fade_left[v] > n ? e->fade_left[v] - n : 0;
            if (!e->fade_left[v]) {
                if (six_op[v])
                    PLAT_FAR(grav_plaits_reset_voice)(v);
                PLAT_FAR(envelope_init)(&voice->env);
                e->asleep[v] = 1;
            }
            continue;                    /* (or the rest of its fade next block) */
        }
        /* a voice let go falls asleep once it is silent: its envelope done, or (an engine with its own) its sound */
        if (voice->gate || PLAT_FAR(grav_plaits_pending)(v))
            continue;
        if (work.own_envelope[v] ? work.peak[v] < GRAV_ASLEEP_PEAK :
            (voice->env.stage == ENV_IDLE && (!work.mix_flt[v] || work.peak[v] < GRAV_ASLEEP_PEAK))) {
            if (six_op[v])
                PLAT_FAR(grav_plaits_reset_voice)(v);   /* no deferred old DX release on the next note */
            /* A self-enveloped drum can finish before the outer release. Sleeping stops processing that
             * release too: finish it here, otherwise synth_quiet stays false forever and idle saves stall. */
            if (work.own_envelope[v]) {
                voice->env.stage = ENV_IDLE;
                voice->env.level = 0.0f;       /* retain its configured attack/decay/release for the next note */
            }
            e->asleep[v] = 1;
        }
    }
}

void grav_engine_render_tracks(grav_engine_t *e, int32_t *lr, uint32_t n, synth_t *synth, uint32_t master_q12,
                               const grav_sound_t sound[SYNTH_TRACKS], float pitch_offset,
                               const grav_fx_params_t *fx)
{
    const float gain = (float)master_q12 / 4096.0f * GRAV_OUT_FULL;
    uint8_t six_op[SYNTH_VOICES_MAX];
    if (grav_debug_reset) {
        memset(&grav_debug, 0, sizeof grav_debug);
        synth->steals = synth->shed_count = 0;
        grav_debug_reset = 0;
    }
    /* The platform calls with APP_BLOCK <= 256. Reject an invalid call before any buffer access. */
    if (!n) return;
    if (n > GRAV_RENDER_FRAMES) {
        memset(lr, 0, 2u * n * sizeof *lr);
        return;
    }
    work.synth = synth;
    work.fx = fx;
    work.n = n;
    work.masks[0] = work.masks[1] = 0;
    work.ticks[0] = work.ticks[1] = work.fx_ticks = 0;
    grav_debug.wait_us = 0;
    int dual = 0;
#if FM1B_CPU2
    dual = grav_dual_core && plat_cpu2_on();
#endif
    plat_bta_job_keep(dual);             /* (one core: at the feed, as it was) */
    work.enc = dual ? (uint32_t)plat_bta_job_pending() : 0u;
    work.enc_core = work.enc_ticks = 0;
    /* the effect on CPU1 while it runs (or fades); off, it is a copy: CPU0's */
    const uint32_t fx_core = dual && grav_fx_busy(fx) ? 1u : 0u;
    const uint32_t active = PLAT_FAR(voices_prepare)(e, n, synth, sound, pitch_offset, dual, fx_core, six_op);
    const uint32_t chunks = GRAV_CHUNKS(n);
    const uint32_t mine = (work.masks[1] ? JOB_BLOCK : 0u) | (work.enc && work.enc_core ? JOB_ENCODE : 0u);   /* CPU1's */
    int failed = 0;
    if (!fx_core) {
        /* CPU1 renders its voices' whole block; CPU0 its own, then the mix through the effect */
        const int dispatched = mine ? dispatch(dual, mine) : 0;
        for (uint32_t c = 0; c < chunks; ++c)
            PLAT_FAR(render_chunk)(0, c);
        if (work.enc && !work.enc_core)
            encode();
        failed = join(dispatched);
        for (uint32_t c = 0; c < chunks && !failed; ++c)
            PLAT_FAR(effect_chunk)(c);
    } else {
        /* CPU1 has the whole block's job at once: its voices, then the effect behind CPU0's voices */
        const uint32_t job = JOB_EFFECT | mine;
        voices_block++;
        voices_say(0);
        int dispatched = grav_cpu2_async ? hand_over(job) : 0;
        for (uint32_t c = 0; c < chunks; ++c) {
            PLAT_FAR(render_chunk)(0, c);
            voices_say(c + 1u);
        }
        if (!dispatched)                 /* (not taken: now, or here, its voices there already) */
            dispatched = dispatch(dual, job);
        if (work.enc && !work.enc_core)  /* (after its voices, which CPU1's effect waits for) */
            encode();
        failed = join(dispatched);
    }
    if (failed) {                        /* CPU1 given up mid-job (cpu2_fallback): this block is lost, one core on */
        memset(lr, 0, 2u * n * sizeof *lr);
        if (grav_usb_out)
            memset(grav_usb_out, 0, GRAV_USB_CH * n * sizeof *grav_usb_out);
        return;
    }
    PLAT_FAR(out_limit)(e, lr, n, gain);
    PLAT_FAR(voices_finish)(e, n, synth, fx_core, active, six_op);
}
