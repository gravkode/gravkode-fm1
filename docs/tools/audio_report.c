/* SPDX-License-Identifier: MPL-2.0 */
/* audio_report.c: what a rendered WAV measures, as JSON, for the demos' comparison page and the sound report.
 *   cc -O2 -o audio_report audio_report.c -lm
 *   audio_report FILE.wav [LEFT_CHANNEL [RIGHT_CHANNEL]]   (16 bit PCM; channels from 0; the pair 0 and 1, or a mono one twice)
 *
 * Loudness after ITU-R BS.1770-4 / EBU R128 (K weighting worked out for the file's rate; gates at -70 LUFS and -10 LU;
 * short term 3 s, momentary 0.4 s, range EBU Tech 3342), true peak by 4 times oversampling (48 taps a phase), the
 * rest plain: peak, RMS, crest, DC, samples at full scale, jumps (a click's sign), stereo correlation in all and below
 * 150 Hz, the share of each band of the averaged spectrum, its centroid, 96 log bands of it, 480 peaks of the wave. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846
typedef struct { double b0, b1, b2, a1, a2, x1, x2, y1, y2; } biquad_t;

static double bq(biquad_t *f, double x)
{
    const double y = f->b0 * x + f->b1 * f->x1 + f->b2 * f->x2 - f->a1 * f->y1 - f->a2 * f->y2;
    f->x2 = f->x1; f->x1 = x; f->y2 = f->y1; f->y1 = y;
    return y;
}

static void k_weight(biquad_t f[2], double rate)   /* the shelf and the high pass, for any rate */
{
    double k = tan(PI * 1681.974450955533 / rate), q = 0.7071752369554196;
    const double vh = pow(10., 3.999843853973347 / 20.), vb = pow(vh, 0.4996667741545416);
    double a0 = 1. + k / q + k * k;
    memset(f, 0, 2 * sizeof *f);
    f[0].b0 = (vh + vb * k / q + k * k) / a0; f[0].b1 = 2. * (k * k - vh) / a0; f[0].b2 = (vh - vb * k / q + k * k) / a0;
    f[0].a1 = 2. * (k * k - 1.) / a0; f[0].a2 = (1. - k / q + k * k) / a0;
    k = tan(PI * 38.13547087602444 / rate); q = 0.5003270373238773; a0 = 1. + k / q + k * k;
    f[1].b0 = 1.; f[1].b1 = -2.; f[1].b2 = 1.;
    f[1].a1 = 2. * (k * k - 1.) / a0; f[1].a2 = (1. - k / q + k * k) / a0;
}

static double lufs(double power) { return power > 0. ? -0.691 + 10. * log10(power) : -120.; }
static double db(double v) { return v > 0. ? 20. * log10(v) : -120.; }
static int up(const void *a, const void *b) { const double d = *(const double *)a - *(const double *)b; return (d > 0) - (d < 0); }

static void fft(double *re, double *im, int n)
{
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
    }
    for (int len = 2; len <= n; len <<= 1) {
        const double w = -2. * PI / len, wr = cos(w), wi = sin(w);
        for (int i = 0; i < n; i += len) {
            double cr = 1., ci = 0.;
            for (int k = 0; k < len / 2; k++) {
                const int a = i + k, b = a + len / 2;
                const double tr = re[b] * cr - im[b] * ci, ti = re[b] * ci + im[b] * cr;
                re[b] = re[a] - tr; im[b] = im[a] - ti; re[a] += tr; im[a] += ti;
                const double t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t;
            }
        }
    }
}

static uint32_t u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

int main(int argc, char **argv)
{
    if (argc < 2) return fprintf(stderr, "audio_report FILE.wav [LEFT_CHANNEL [RIGHT_CHANNEL]]\n"), 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return perror(argv[1]), 1;
    fseek(f, 0, SEEK_END); const long size = ftell(f); rewind(f);
    uint8_t *raw = malloc((size_t)size + 4u);
    if (!raw || fread(raw, 1, (size_t)size, f) != (size_t)size) return 1;
    fclose(f);
    uint32_t rate = 0, channels = 0, bits = 0; const int16_t *pcm = 0; long frames = 0;
    for (long at = 12; at + 8 <= size;) {
        const uint32_t n = u32(raw + at + 4);
        if (!memcmp(raw + at, "fmt ", 4)) { channels = raw[at + 10]; rate = u32(raw + at + 12); bits = raw[at + 22]; }
        else if (!memcmp(raw + at, "data", 4)) {
            const long have = n > (uint32_t)(size - at - 8) ? size - at - 8 : (long)n;
            pcm = (const int16_t *)(raw + at + 8); frames = have / (long)(channels * 2u); break;
        }
        at += 8 + (long)n + (n & 1u);
    }
    const uint32_t left = argc > 2 ? (uint32_t)atoi(argv[2]) : 0u;
    const uint32_t right = argc > 3 ? (uint32_t)atoi(argv[3]) : left + 1u;      /* (the same twice: a mono channel) */
    if (!pcm || bits != 16u || channels <= left || channels <= right || frames < 4096) return fprintf(stderr, "%s: no 16 bit pair\n", argv[1]), 1;
    double *x[2]; for (int c = 0; c < 2; c++) x[c] = malloc((size_t)frames * sizeof(double));
    for (long i = 0; i < frames; i++) for (int c = 0; c < 2; c++) x[c][i] = pcm[i * channels + (c ? right : left)] / 32768.;

    double peak = 0., sum = 0., dc[2] = {0, 0}, lr = 0., ll = 0., rr = 0.; long clipped = 0, jumps = 0; double jump = 0.;
    double low_lr = 0., low_ll = 0., low_rr = 0.;
    biquad_t lp[2]; const double w0 = 2. * PI * 150. / rate, al = sin(w0) / 1.41421356, a0 = 1. + al;
    for (int c = 0; c < 2; c++) lp[c] = (biquad_t){ (1. - cos(w0)) / 2. / a0, (1. - cos(w0)) / a0, (1. - cos(w0)) / 2. / a0, -2. * cos(w0) / a0, (1. - al) / a0, 0, 0, 0, 0 };
    for (long i = 0; i < frames; i++) {
        const double l = x[0][i], r = x[1][i], a = bq(&lp[0], l), b = bq(&lp[1], r);
        for (int c = 0; c < 2; c++) {
            const double v = fabs(x[c][i]); if (v > peak) peak = v;
            clipped += v >= 32766. / 32768.; sum += v * v; dc[c] += x[c][i];
            if (i) { const double d = fabs(x[c][i] - x[c][i - 1]); if (d > jump) jump = d; jumps += d > 0.5; }
        }
        lr += l * r; ll += l * l; rr += r * r; low_lr += a * b; low_ll += a * a; low_rr += b * b;
    }
    const double rms = sqrt(sum / (2. * frames));

    double true_peak = 0.;                        /* 4 phases of a windowed sinc, 48 taps each */
    static double taps[4][48];
    for (int p = 0; p < 4; p++) { double s = 0.;
        for (int k = 0; k < 48; k++) { const double t = k - 23.5 + (p - 1.5) / 4., u = PI * t; const double win = 0.5 + 0.5 * cos(PI * t / 24.5);
            taps[p][k] = (fabs(u) < 1e-9 ? 1. : sin(u) / u) * win; s += taps[p][k]; }
        for (int k = 0; k < 48; k++) taps[p][k] /= s; }
    for (int c = 0; c < 2; c++) for (long i = 47; i < frames; i++) {
        double near = 0.; for (int k = 20; k < 28; k++) { const double v = fabs(x[c][i - k]); if (v > near) near = v; }
        if (near < 0.7 * peak) continue;          /* (only by the high samples can it pass the peak) */
        for (int p = 0; p < 4; p++) { double v = 0.; for (int k = 0; k < 48; k++) v += taps[p][k] * x[c][i - k]; if (fabs(v) > true_peak) true_peak = fabs(v); }
    }
    if (true_peak < peak) true_peak = peak;

    const long hop = rate / 10; const long hops = frames / hop;   /* 100 ms of K weighted power */
    double *pw = calloc((size_t)hops + 1u, sizeof *pw); biquad_t kw[2][2]; k_weight(kw[0], rate); k_weight(kw[1], rate);
    for (long i = 0; i < hops * hop; i++) for (int c = 0; c < 2; c++) { const double v = bq(&kw[c][1], bq(&kw[c][0], x[c][i])); pw[i / hop] += v * v / hop; }
    double *mo = calloc((size_t)hops + 1u, sizeof *mo), *st = calloc((size_t)hops + 1u, sizeof *st); long nm = 0, ns = 0; double max_m = -120., max_s = -120.;
    for (long i = 0; i + 4 <= hops; i++) { double p = 0.; for (int k = 0; k < 4; k++) p += pw[i + k] / 4.; mo[nm++] = p; if (lufs(p) > max_m) max_m = lufs(p); }
    for (long i = 0; i + 30 <= hops; i++) { double p = 0.; for (int k = 0; k < 30; k++) p += pw[i + k] / 30.; st[ns++] = p; if (lufs(p) > max_s) max_s = lufs(p); }
    double acc = 0.; long n = 0;
    for (long i = 0; i < nm; i++) if (lufs(mo[i]) > -70.) { acc += mo[i]; n++; }
    double gate = n ? lufs(acc / n) - 10. : -70.; acc = 0.; n = 0;
    for (long i = 0; i < nm; i++) if (lufs(mo[i]) > -70. && lufs(mo[i]) > gate) { acc += mo[i]; n++; }
    const double integrated = n ? lufs(acc / n) : -120.;
    acc = 0.; n = 0; for (long i = 0; i < ns; i++) if (lufs(st[i]) > -70.) { acc += st[i]; n++; }
    gate = n ? lufs(acc / n) - 20. : -70.; long k = 0; for (long i = 0; i < ns; i++) if (lufs(st[i]) > -70. && lufs(st[i]) > gate) st[k++] = st[i];
    qsort(st, (size_t)k, sizeof *st, up);
    const double range = k > 10 ? lufs(st[(long)(0.95 * (k - 1))]) - lufs(st[(long)(0.10 * (k - 1))]) : 0.;

    enum { N = 8192 }; static double re[N], im[N], win[N], spec[N / 2]; long blocks = 0;
    for (int i = 0; i < N; i++) win[i] = 0.5 - 0.5 * cos(2. * PI * i / N);
    for (long at = 0; at + N <= frames; at += N / 2, blocks++) {
        for (int i = 0; i < N; i++) { re[i] = x[0][at + i] * win[i]; im[i] = x[1][at + i] * win[i]; }
        fft(re, im, N);
        for (int i = 1; i < N / 2; i++) spec[i] += (re[i] * re[i] + im[i] * im[i] + re[N - i] * re[N - i] + im[N - i] * im[N - i]) / 2.;
    }
    static const double edge[] = { 20, 45, 90, 180, 350, 700, 1400, 2800, 5600, 11200, 20000 }; enum { BANDS = 10 };
    double band[BANDS] = {0}, all = 0., centre = 0.; const double bin = (double)rate / N;
    for (int i = 1; i < N / 2; i++) { const double h = i * bin; if (h < 20. || h > 20000.) continue; all += spec[i]; centre += spec[i] * h;
        for (int b = 0; b < BANDS; b++) if (h >= edge[b] && h < edge[b + 1]) band[b] += spec[i]; }

    printf("{\"seconds\":%.2f,\"rate\":%u,\"peak_db\":%.2f,\"true_peak_db\":%.2f,\"rms_db\":%.2f,\"crest_db\":%.2f,", (double)frames / rate, rate, db(peak), db(true_peak), db(rms), db(peak) - db(rms));
    printf("\"lufs_i\":%.2f,\"lufs_s_max\":%.2f,\"lufs_m_max\":%.2f,\"lra\":%.2f,\"plr\":%.2f,", integrated, max_s, max_m, range, db(true_peak) - integrated);
    printf("\"dc_l\":%.5f,\"dc_r\":%.5f,\"clipped\":%ld,\"jump_max\":%.3f,\"jumps\":%ld,", dc[0] / frames, dc[1] / frames, clipped, jump, jumps);
    printf("\"correlation\":%.3f,\"correlation_low\":%.3f,\"balance_db\":%.2f,", ll * rr > 0. ? lr / sqrt(ll * rr) : 1., low_ll * low_rr > 0. ? low_lr / sqrt(low_ll * low_rr) : 1., ll > 0. && rr > 0. ? 10. * log10(ll / rr) : 0.);
    printf("\"centroid_hz\":%.0f,\"bands\":{", all > 0. ? centre / all : 0.);
    for (int b = 0; b < BANDS; b++) printf("%s\"%.0f\":%.2f", b ? "," : "", edge[b], all > 0. && band[b] > 0. ? 10. * log10(band[b] / all) : -120.);
    printf("},\"spectrum\":[");
    for (int b = 0; b < 96; b++) { const double lo = 20. * pow(1000., b / 96.), hi = 20. * pow(1000., (b + 1) / 96.); int a = (int)ceil(lo / bin), z = (int)floor(hi / bin); double p = 0.; int m = 0;
        if (z < a) a = z = (int)(sqrt(lo * hi) / bin + 0.5); for (int i = a; i <= z && i < N / 2; i++) { p += spec[i]; m++; }
        printf("%s%.1f", b ? "," : "", m && p > 0. ? 10. * log10(p / m / (blocks ? blocks : 1)) - 20. * log10(N / 4.) : -120.); }
    printf("],\"wave\":[");
    for (int b = 0; b < 480; b++) { double hi = 0.; for (long i = frames * b / 480; i < frames * (b + 1) / 480; i++) { const double v = fmax(fabs(x[0][i]), fabs(x[1][i])); if (v > hi) hi = v; } printf("%s%.3f", b ? "," : "", hi); }
    printf("]}\n");
    return 0;
}
