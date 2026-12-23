/* SPDX-License-Identifier: MPL-2.0 */
/* Live controls never write through to the song, locks or step sounds.
 * The UI publishes a target bank. Only the audio callback touches the ramps. */
static struct {
    uint8_t knob[4], on, scene_on, macro, slot;
    volatile float target[PERF_N];       /* the macros' offsets asked for */
    volatile float hold[PF_DJ];          /* the scenes' value for a control, 0..100; under 0: not the scenes' */
    float turned[PERF_N], held[PF_DJ], share[PF_DJ];   /* as the audio reached them (share: 0 the song's value, 1 the
                                          * scene's) */
    float delta[PERF_N];                 /* what perf_value adds */
    volatile uint8_t moving, holding;
    uint32_t at;
    int32_t cart;
} perf;

/* LIVE's ready sets (live_controls.c), from the power-on */
static uint8_t perf_kept_on;                 /* a set to bring back */
static uint8_t perf_ready, perf_kept_ready;  /* the one in use, the one kept: a factory one, turned by hand or not */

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
    float target[PERF_N] = {0}, hold[PF_DJ];
    for (unsigned i = 0; i < PF_DJ; ++i) hold[i] = -1.0f;
    if (perf.on) {
        if (perf.scene_on && p->saved == 3)
            for (unsigned i = 0; i < PF_DJ; ++i) {
                int a = p->scene[0][i], b = p->scene[1][i];
                if (a != b) hold[i] = a + (b-a) * perf.knob[0] * 0.01f;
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
    for (unsigned i = 0; i < PF_DJ; ++i) perf.hold[i] = hold[i];
    perf.moving = 1;
    plat_unlock(f);
}

static void perf_ease(float *x, float target, float amount, float close)
{
    const float d = target - *x;
    if (fm_fabsf(d) < close) *x = target;
    else {
        *x += d * amount;
        perf.moving = 1;
    }
}

/* What the scenes and macros add to the values now under them. A scene holds its own value: a pattern's effect, a
 * preset or a fader that changes the one under it changes the offset with it, in the same block. */
static void perf_follow(void)
{
    if (!perf.holding) return;
    for (unsigned i = 0; i < PF_DJ; ++i)
        perf.delta[i] = perf.turned[i] + (perf.share[i] ? perf.share[i] * (perf.held[i] - perf_base(i)) : 0.0f);
}

static void perf_ramp(uint32_t n)
{
    if (perf.moving) {
        const float amount = (float)n / (n + 360.0f);
        uint8_t holding = 0;
        perf.moving = 0;
        for (unsigned i = 0; i < PERF_N; ++i) {
            float target = perf.target[i];
            if (i == PF_DJ && target * perf.turned[i] < 0) {
                target = 0;  /* cross the dry point before switching LP/HP */
                perf.moving = 1;
            }
            perf_ease(&perf.turned[i], target, amount, 0.01f);
            perf.delta[i] = perf.turned[i];
            if (i == PF_DJ) break;
            const float hold = perf.hold[i];
            if (hold >= 0.0f) {
                if (!perf.share[i]) perf.held[i] = hold;
                perf_ease(&perf.held[i], hold, amount, 0.01f);
            }
            perf_ease(&perf.share[i], hold >= 0.0f ? 1.0f : 0.0f, amount, 0.0001f);
            holding |= perf.share[i] != 0.0f;
        }
        perf.holding = holding;
    }
    perf_follow();
}

static inline __attribute__((always_inline)) float perf_value(unsigned i, float base)
{
    if (!perf.delta[i]) return base;
    return fm_clampf(base + perf.delta[i], 0.0f, 100.0f);
}
