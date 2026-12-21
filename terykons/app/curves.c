/* SPDX-License-Identifier: MPL-2.0 */
/* Parameter previews. All drawing stays on the UI thread. */
static int curve_page(void)
{
    return !SYNTH_IS_DRUM(track_sel) &&
           (IS_ENV_PAGE(active_page) || active_page == PAGE_FILTER || active_page == PAGE_FLT_MOD);
}

static int32_t curve_value(uint32_t page, uint32_t i)
{
    const int p = lock_param(page, i);
    const int v = p >= 0 ? lock_shown(track_sel, (uint32_t)p) : -1;
    return v >= 0 ? v : param_value(page, i);
}

static void curve_segment(int x, int y, int end, int to, int exp, uint16_t ink)
{
    const int w = end - x;
    for (int i = 1, prev = y; i <= w; ++i) {
        const int h = exp ? to + (int)((float)(y - to) * fm_exp2f(-9.966f * i / w)) :
                            y + (to - y) * i / w;
        cv_line(x + i - 1, prev, x + i, h, ink);
        cv_line(x + i - 1, prev + 1, x + i, h + 1, ink);
        prev = h;
    }
    cv_rect(end - 1, to - 1, 4, 4, C_WHITE);
}

static void draw_curve(int y)
{
    const int l = 12, r = 227, b = y + 38;
    cv_rect(8, y, 224, 43, RGB(16, 16, 21));
    for (int x = l; x <= r; x += 43)
        cv_rect(x, y + 3, 1, 36, C_LINE);
    for (int h = y + 6; h <= b; h += 16)
        cv_rect(l, h, r - l + 1, 1, C_LINE);
    if (IS_ENV_PAGE(active_page)) {
        /* Compress the time axis but leave a visible gate plateau. */
        int ms[3], sum = 0;
        for (int i = 0; i < 3; ++i) {
            ms[i] = (int)env_ms(i, curve_value(PAGE_ENV, i), env_range_shown());
            sum += ms[i];
        }
        const int a = l + 3 + ms[0] * 166 / (sum + 500);
        const int d = a + 3 + ms[1] * 166 / (sum + 500);
        const int off = r - 3 - ms[2] * 166 / (sum + 500);
        const int s = b - curve_value(PAGE_ENV_2, 0) * 32 / 100;
        const int exp = curve_value(PAGE_ENV_2, 1);
        cv_rect(off, y + 3, 1, 36, C_DIM);
        curve_segment(l, b, a, y + 6, 0, C_HI);
        curve_segment(a, y + 6, d, s, exp, C_HI);
        curve_segment(d, s, off, s, 0, C_AMB);
        curve_segment(off, s, r, b, exp, C_HI);
        return;
    }
    /* C4, full velocity. Approximate small-signal shape for nonlinear types. */
    const int type = curve_value(PAGE_FILTER, 2);
    const int cut = curve_value(PAGE_FILTER, 0);
    const int pos = l + (r-l) * cut / 100;
    const int env = curve_value(PAGE_FLT_MOD, 0) - 50;
    const int dest = clamp(pos + env * (r-l) * 16 / 1000, l, r);
    const float damp = 2.0f * fm_exp2f(-0.06f * curve_value(PAGE_FILTER, 1));
    int prev = 0;
    for (int x = l; x <= r; ++x) {
        const float f = fm_exp2f((float)(x-pos) * (10.0f / (r-l)));
        const float f2 = f*f, den = (1-f2)*(1-f2) + damp*damp*f2;
        const float num = type == 1 ? f2 : type == 2 ? f2*f2 : 1.0f;
        float db = 3.0103f * fm_log2f(num / den);
        if (db < 0 && (type == 3 || type == 4)) db *= type == 3 ? 2.0f : 1.5f;
        const int h = clamp(y + 16 - (int)(db * 0.8f), y + 4, b);
        if (x > l) {
            cv_line(x-1, prev, x, h, C_HI);
            cv_line(x-1, prev+1, x, h+1, C_HI);
        }
        prev = h;
    }
    cv_rect(pos, y+3, 1, 36, C_GRAY);
    if (env) {
        cv_rect(dest < pos ? dest : pos, y+2, (dest < pos ? pos-dest : dest-pos)+1, 2, C_AMB);
        cv_rect(dest-1, y+1, 3, 4, C_WHITE);
    }
}
