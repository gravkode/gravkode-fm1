/* LIVE's effects alone (dsp/cuts.inc) over a random hand: every effect, CUT and tempo, keys pressed, changed and let go
 * anywhere, ECHO's line shorter meanwhile (Bluetooth's share). Built with the address and undefined-behaviour checks:
 * nothing is read or written outside the line, no value is lost; at rest the mix goes by untouched. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../dsp/cuts.h"
#define PLAT_RAM_CODE
#define PLAT_FAR(f) f
static int16_t *line;
static int32_t frames;
static int32_t grav_fx_line(int16_t **l)
{
    if (l)
        *l = line;
    return frames;
}
#include "../dsp/cuts.inc"

static uint32_t seed = 1;
static uint32_t rnd(uint32_t n) { seed = seed * 1664525u + 1013904223u; return (seed >> 8) % n; }

static void shared(void)                     /* another length, exactly as long: a step past its end is seen */
{
    static const int32_t SIZE[] = {24576, 24576, 14336, 12288};
    const int32_t n = SIZE[rnd(4)];
    if (n == frames)
        return;
    free(line);
    line = calloc((size_t)n, 4u);
    frames = n;
}

int main(void)
{
    static const uint32_t BPM[] = {30, 41, 60, 90, 120, 132, 174, 240, 300};
    float l[24], r[24], phase = 0.0f;
    uint32_t held = 0, seen = 0, quiet = 0;
    for (uint32_t run = 0; run < 60; run++) {
        grav_cut_t c = {0};
        shared();
        uint32_t len = 661500u / BPM[rnd(9)], next = rnd(len), step = 0;
        for (uint32_t chunk = 0; chunk < 24000; chunk++) {
            if (!rnd(300)) {
                c.fx = (uint8_t)(rnd(3) ? 1 + rnd(CUTS - 1) : 0);
                c.fine = (uint8_t)rnd(4);
            }
            if (!rnd(4000))                  /* the headphones on or off */
                shared();
            if (!rnd(6000))
                len = 661500u / BPM[rnd(9)];
            c.len = len;
            c.step = (uint8_t)(step % CUT_STEPS);
            const int32_t at = next < 24u ? (int32_t)next : -1;
            for (uint32_t j = 0; j < 24; j++) {
                phase += 0.037f;
                if (phase > 6.2831853f) phase -= 6.2831853f;
                l[j] = 0.8f * sinf(phase);
                r[j] = -l[j];
            }
            float a[24];
            memcpy(a, l, sizeof a);
            const int rest = !c.fx && !cut.fx && !cut.tail;
            cut_run(&c, at, l, r, 24);
            for (uint32_t j = 0; j < 24; j++)
                if (!(fabsf(l[j]) < 3.0f) || fabsf(l[j] + r[j]) > 0.001f)
                    return printf("FAIL: run %u chunk %u fx %u: %f %f\n", run, chunk, c.fx, l[j], r[j]), 1;
            held += c.fx != 0;
            seen |= 1u << c.fx;
            if (rest) {
                if (memcmp(a, l, sizeof a))
                    return printf("FAIL: at rest and changed\n"), 1;
                quiet++;
            }
            if (at >= 0) {
                next += len;
                step++;
            }
            next -= 24;
        }
    }
    if (seen != (1u << CUTS) - 1u || !held || !quiet)
        return puts("FAIL: not every effect came"), 1;
    printf("PASS: %u chunks with an effect, %u at rest\n", held, quiet);
    return 0;
}
