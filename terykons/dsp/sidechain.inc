/* Mixer stage, owned by the effect worker. Both cores have finished the
 * voices for this chunk. Read every detector before touching the rows so
 * mutual routing and self compression never introduce feedback. */
volatile uint8_t grav_reduction[SYNTH_TRACKS];
static struct {
    sidechain_t settings;
    float slope, threshold, attack, release, reduction, gain;
    uint32_t hold;
} compressor[SYNTH_TRACKS];
static uint32_t sc_targets, sc_sources, sc_rows[SYNTH_TRACKS];

static void sc_reset(void)
{
    memset(compressor, 0, sizeof compressor);
    for (unsigned t = 0; t < SYNTH_TRACKS; ++t) {
        compressor[t].gain = 1.0f;
        grav_reduction[t] = 0;
    }
}

static inline __attribute__((always_inline)) void sc_prepare(const grav_sound_t *sound)
{
    sc_targets = sc_sources = 0;
    for (unsigned t = 0; t < SYNTH_TRACKS; ++t) {
        const uint8_t *k = sound[t].sc.knob;
        if (!k[SC_SOURCE] || !k[SC_DEPTH] || k[SC_RATIO] <= 1 || !sc_valid(&sound[t].sc)) {
            if (compressor[t].reduction > 0.0f) {
                sc_targets |= 1u << t;   /* fade back to unity on bypass */
                compressor[t].settings.knob[SC_SOURCE] = 0;
            }
            continue;
        }
        unsigned same = 0;                   /* (no memcmp, no memset below: from RAM they would be far calls) */
        while (same < SC_COUNT && compressor[t].settings.knob[same] == k[same]) same++;
        if (same < SC_COUNT) {
            PLAT_FAR(memcpy)(&compressor[t].settings, &sound[t].sc, sizeof compressor[t].settings);
            compressor[t].slope = (1.0f - 1.0f / k[SC_RATIO]) * (0.01f * k[SC_DEPTH]);
            compressor[t].threshold = (float)k[SC_THRESHOLD] - 60.0f;
            compressor[t].attack = 44.1f * (1 + k[SC_ATTACK]);
            compressor[t].release = 441.0f * (1 + k[SC_RELEASE]);
            compressor[t].hold = 0;
        }
        sc_targets |= 1u << t;
        sc_sources |= 1u << (k[SC_SOURCE] - 1u);
    }
    if (!sc_targets) return;
    PLAT_FAR(memset)(sc_rows, 0, sizeof sc_rows);
    for (unsigned v = 0; v < SYNTH_VOICES_MAX; ++v) {
        unsigned t = work.synth->voice_track[v];
        if (t < SYNTH_TRACKS) sc_rows[t] |= work.live & (1u << v);
    }
}

static inline __attribute__((always_inline)) float sc_peak(uint32_t rows, uint32_t base, uint32_t count)
{
    if (!rows) return -120.0f;
    float peak = 0, sum[GRAV_PLAITS_BLOCK];
    const float *src = &work.out[__builtin_ctz(rows)][base];
    for (rows &= rows - 1u; rows; rows &= rows - 1u) {
        const float *next = &work.out[__builtin_ctz(rows)][base];
        for (unsigned j = 0; j < count; ++j) sum[j] = src[j] + next[j];
        src = sum;
    }
    for (unsigned j = 0; j < count; ++j) peak = fm_maxf(peak, fm_fabsf(src[j]));
    return peak > 1e-6f && peak < 1e9f ? 6.0206f * ram_log2(peak) : -120.0f;
}

static PLAT_RAM_CODE __attribute__((noinline)) void sc_process(uint32_t base, uint32_t count)
{
    float db[SYNTH_TRACKS];
    for (unsigned mask = sc_sources; mask; mask &= mask - 1u) {
        unsigned t = __builtin_ctz(mask);
        db[t] = sc_peak(sc_rows[t], base, count);
    }
    for (unsigned mask = sc_targets; mask; mask &= mask - 1u) {
        unsigned t = __builtin_ctz(mask);
        const unsigned src = compressor[t].settings.knob[SC_SOURCE];
        const float old = compressor[t].reduction;
        float target = src ? fm_maxf(0, db[src - 1] - compressor[t].threshold) * compressor[t].slope : 0;
        if (target > old) compressor[t].hold = 441;   /* bridge bass waveform troughs */
        else if (src && compressor[t].hold) {
            compressor[t].hold -= compressor[t].hold < count ? compressor[t].hold : count;
            target = old;
        }
        if (!old && !target) continue;
        const float tau = !src ? 44.1f : target > old ? compressor[t].attack : compressor[t].release;
        float next = old + (target - old) * (count / (tau + count));
        if (!target && next < 0.001f) next = 0;
        compressor[t].reduction = next;
        grav_reduction[t] = (uint8_t)(next + 0.5f);
        const float start = compressor[t].gain;
        compressor[t].gain = next == old ? start : ram_exp2(-next * 0.166096405f);
        if (!sc_rows[t]) continue;
        const float step = (compressor[t].gain - start) / count;
        for (unsigned rows = sc_rows[t]; rows; rows &= rows - 1u) {
            float *row = &work.out[__builtin_ctz(rows)][base];
            float gain = start;
            for (unsigned j = 0; j < count; ++j) {
                gain += step;
                row[j] *= gain;
            }
        }
    }
}
