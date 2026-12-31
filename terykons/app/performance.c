/* SPDX-License-Identifier: MPL-2.0 */
/* LIVE (1.14, anew: until 1.13 two scenes, a morph between them, a map of macros and mute groups): four knobs and eight
 * effects over the whole mix. Nothing of it goes into the song, its locks or a sound, nor is kept for the next start. The
 * main loop says where to; the audio callback alone goes there. */
enum { LV_DJ, LV_HALL, LV_ECHO, LV_DRIVE, LV_WARM, LV_N };   /* what FILTER, SPACE (two) and HEAT (two) turn */
static struct {
    uint8_t knob[4];                     /* CUT, FILTER (50: none), SPACE, HEAT */
    uint8_t on;                          /* one of the last three changes the sound */
    volatile uint8_t fx;                 /* the effect held, CUT_* (dsp/cuts.h) */
    uint8_t held;                        /* the effects' keys down, a bit each */
    float from;                          /* where in the two bars it began */
    uint32_t fx_at, at;                  /* and when; the scene's last frame */
    volatile float target[LV_N];
    float add[LV_N];                     /* what they add to the values under them now */
} perf;

static void perf_publish(void)
{
    static const uint8_t KNOB[LV_N] = {1, 2, 2, 3, 3}, DEPTH[LV_N] = {200, 65, 45, 85, 40};
    for (uint32_t i = 0; i < LV_N; i++)
        perf.target[i] = (float)(((int32_t)perf.knob[KNOB[i]] - (i == LV_DJ ? 50 : 0)) * (int32_t)DEPTH[i]) * 0.01f;
    perf.on = perf.knob[1] != 50u || perf.knob[2] || perf.knob[3];
}

static void perf_ramp(uint32_t n)
{
    const float amount = (float)n / (float)(n + 360u);
    for (uint32_t i = 0; i < LV_N; i++) {
        float to = perf.target[i];
        if (i == LV_DJ && to * perf.add[i] < 0.0f)
            to = 0.0f;                       /* (through the dry point, before LP turns into HP) */
        const float d = to - perf.add[i];
        perf.add[i] = fm_fabsf(d) < 0.01f ? to : perf.add[i] + d * amount;
    }
}

static inline float perf_value(uint32_t i, int32_t base)
{
    return perf.add[i] != 0.0f ? fm_clampf((float)base + perf.add[i], 0.0f, 100.0f) : (float)base;
}

/* the effects go by the song's sixteenths: where in this block one begins, which of the two bars' it is, how long it is.
 * Stopped, they come at the song's tempo (the keys, MIDI in and a held arp are cut too) */
static struct {
    int32_t at, left;                    /* its sample in the block (-1: none); stopped, samples to the next */
    uint32_t len;
    uint8_t step;
} cuts = {.at = -1};

static void cuts_clock(uint32_t n, uint32_t count0)   /* after seq_block; count0: seq.count before it */
{
    const int32_t st = seq_step_q8(&seq);
    cuts.len = (uint32_t)st >> 8;
    cuts.at = -1;
    if (seq.playing && !seq.count_in) {
        if (seq.count != count0 && seq.count) {   /* (a clock in's: at the block's start) */
            cuts.at = seq.ext ? 0 : clamp((seq.due_q8 + (int32_t)(n << 8) - st) >> 8, 0, (int32_t)n - 1);
            cuts.step = (uint8_t)((seq.count - 1u) % CUT_STEPS);
        }
        cuts.left = seq.due_q8 < st ? seq.due_q8 >> 8 : (int32_t)cuts.len;
        return;
    }
    if (cuts.left < (int32_t)n) {
        cuts.at = cuts.left > 0 ? cuts.left : 0;
        cuts.step = (uint8_t)((cuts.step + 1u) % CUT_STEPS);
        cuts.left = cuts.at + (int32_t)cuts.len;
    }
    cuts.left -= (int32_t)n;
}

static grav_cut_t cuts_span(uint32_t pos, uint32_t end)   /* for the block's samples pos to end */
{
    const uint32_t v = perf.knob[0];
    const grav_cut_t c = {
        .fx = perf.fx, .fine = v < 25u ? 0u : v < 63u ? 1u : v < 88u ? 2u : 3u, .step = cuts.step, .len = cuts.len,
        .at = (int16_t)(cuts.at >= (int32_t)pos && cuts.at < (int32_t)end ? cuts.at - (int32_t)pos : -1)
    };
    return c;
}
