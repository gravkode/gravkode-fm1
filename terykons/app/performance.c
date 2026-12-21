/* SPDX-License-Identifier: MPL-2.0 */
/* Live controls never write through to the song, locks or step sounds.
 * The UI publishes a target bank. Only the audio callback touches the ramps. */
static struct {
    uint8_t knob[4], on, scene_on, macro, slot;
    volatile float target[PERF_N];
    float delta[PERF_N];
    volatile uint8_t moving;
    uint32_t at;
    int32_t cart;
} perf;

static void perf_defaults(perf_bank_t *p)
{
    memset(p, 0, sizeof *p);
    p->route[1][0] = (perf_route_t){PF_DJ, 100};
    p->route[2][0] = (perf_route_t){PF_HALL, 65};
    p->route[2][1] = (perf_route_t){PF_ECHO, 45};
    p->route[3][0] = (perf_route_t){PF_MASTER, 85};
    p->route[3][1] = (perf_route_t){PF_WARM, 40};
}

static int perf_valid(const perf_bank_t *p)
{
    if (p->saved > 3 || p->groups > 15) return 0;
    for (unsigned i = 0; i < 2; ++i)
        for (unsigned j = 0; j < PF_DJ; ++j)
            if (p->scene[i][j] > 100) return 0;
    for (unsigned i = 0; i < 4; ++i)
        for (unsigned j = 0; j < 4; ++j) {
            const perf_route_t r = p->route[i][j];
            if (r.dest >= PERF_N || r.depth < -100 || r.depth > 100) return 0;
        }
    return 1;
}

static int perf_base(unsigned i)
{
    const unsigned t = i % 8;
    if (i < PF_SEND) return set.vol[t];
    if (i < PF_PAN) return set.send[t];
    if (i < PF_TONE) return set.pan[t];
    if (i < PF_DECAY) return osc_params[t][0];
    if (i < PF_DRIVE) return osc_params[t][1];
    if (i < PF_CUT) return t < 4 ? trk_chr[t][PRESET_CHR_DRIVE] :
        drum_shape[t-4][grav_drum_kind(*track_engine(t)) == 0 ? 2 : 1];
    if (i < PF_RES) return trk_flt[i-PF_CUT][PRESET_FLT_CUTOFF];
    if (i < PF_HALL) return trk_flt[i-PF_RES][PRESET_FLT_RES];
    if (i < PF_MASTER) {
        static const uint8_t idx[] = {FX_HALL, FX_HALL_TIME, FX_ECHO, FX_FEEDBACK};
        return fx_params[idx[i-PF_HALL]];
    }
    return i < PF_DJ ? master_color[i-PF_MASTER] : 0;
}

static void perf_publish(void)
{
    const perf_bank_t *p = &set.performance;
    float target[PERF_N] = {0};
    if (perf.on) {
        if (perf.scene_on && p->saved == 3)
            for (unsigned i = 0; i < PF_DJ; ++i) {
                int a = p->scene[0][i], b = p->scene[1][i];
                if (a != b) target[i] = (a - perf_base(i)) + (b-a) * perf.knob[0] * 0.01f;
            }
        for (unsigned k = 0; k < 4; ++k)
            for (unsigned j = 0; j < 4; ++j) {
                perf_route_t r = p->route[k][j];
                int pos = k == 1 ? 2 * ((int)perf.knob[k] - 50) : perf.knob[k];
                target[r.dest] += pos * r.depth * 0.01f;
            }
    }
    const uint32_t f = plat_lock();
    for (unsigned i = 0; i < PERF_N; ++i) perf.target[i] = target[i];
    perf.moving = 1;
    plat_unlock(f);
}

static void perf_ramp(uint32_t n)
{
    if (!perf.moving) return;
    const float amount = (float)n / (n + 360.0f);
    perf.moving = 0;
    for (unsigned i = 0; i < PERF_N; ++i) {
        float target = perf.target[i];
        if (i == PF_DJ && target * perf.delta[i] < 0) {
            target = 0;  /* cross the dry point before switching LP/HP */
            perf.moving = 1;
        }
        float d = target - perf.delta[i];
        if (fm_fabsf(d) < 0.01f) perf.delta[i] = target;
        else {
            perf.delta[i] += d * amount;
            perf.moving = 1;
        }
    }
}

static inline float perf_value(unsigned i, float base)
{
    if (!perf.delta[i]) return base;
    return fm_clampf(base + perf.delta[i], 0.0f, 100.0f);
}
