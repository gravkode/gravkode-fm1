/* (1.4) The master bus (dsp/bus.inc) alone: gone by at rest, EQ as its curve says, GLUE's levels and times, no steps in
 * the sound as the knobs move. run_bus_test.py */
#include "fastmath.h"
#include "plat.h"
#include "dsp/bus.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static float ram_exp2(float x) { return fm_exp2f(x); }
static float ram_log2(float x) { return fm_log2f(x); }
#include "dsp/bus.inc"

#define CHUNK 24u
static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static const grav_bus_t REST = {0, 81, 100, 100, {0, 0, 0}, 50};

static uint32_t seed = 1;
static float noise(void)
{
    seed = seed * 1664525u + 1013904223u;
    return (float)(int32_t)seed * (1.0f / 2147483648.0f);
}

/* a sine through b for secs, its level out against in (dB) over the last half second */
static double through(const grav_bus_t *b, double hz, double level, double secs)
{
    double in = 0, out = 0;
    const uint32_t total = (uint32_t)(secs * 44100.0);
    for (uint32_t at = 0; at < total; at += CHUNK) {
        float l[CHUNK], r[CHUNK], x[CHUNK];
        for (uint32_t i = 0; i < CHUNK; i++)
            x[i] = l[i] = r[i] = (float)(level * sin(2.0 * M_PI * hz * (at + i) / 44100.0));
        bus_run(b, l, r, CHUNK);
        for (uint32_t i = 0; i < CHUNK; i++) {
            CHECK(l[i] == r[i], "the sides differ");
            if (at + 22050u >= total) in += (double)x[i] * x[i], out += (double)l[i] * l[i];
        }
    }
    return 10.0 * log10(out / in);
}

int main(void)
{
    /* at rest: every sample as it was; and again once everything turned has been turned back */
    bus_reset();
    for (uint32_t pass = 0; pass < 2u; pass++) {
        grav_bus_t b = REST;
        for (uint32_t c = 0; c < 4000u; c++) {
            float l[CHUNK], r[CHUNK], l0[CHUNK], r0[CHUNK];
            for (uint32_t i = 0; i < CHUNK; i++) l0[i] = l[i] = noise(), r0[i] = r[i] = noise();
            bus_run(&b, l, r, CHUNK);
            CHECK(!memcmp(l, l0, sizeof l) && !memcmp(r, r0, sizeof r), "not the same at rest (pass %u, chunk %u)", pass, c);
            if (bad) return 1;
        }
        b = (grav_bus_t){100, 0, 0, 100, {24, -24, 24}, 100};
        float l[CHUNK], r[CHUNK];
        for (uint32_t c = 0; c < 1000u; c++) {
            for (uint32_t i = 0; i < CHUNK; i++) l[i] = noise(), r[i] = noise();
            bus_run(&b, l, r, CHUNK);
        }
        CHECK(glue.on && eq[0].gain == 12.0f && eq[1].gain == -12.0f && eq[2].gain == 12.0f, "not there after 0.5 s");
        for (uint32_t c = 0; c < 460u; c++) {   /* 250 ms */
            for (uint32_t i = 0; i < CHUNK; i++) l[i] = noise(), r[i] = noise();
            bus_run(&REST, l, r, CHUNK);
        }
        CHECK(!glue.on && !eq[0].gain && !eq[1].gain && !eq[2].gain && grav_glue_db == 0.0f, "still running 250 ms after");
    }

    /* EQ: what a sine comes out at is what the curve says; the bands' own numbers */
    static const grav_bus_t EQS[] = {{0, 81, 100, 100, {24, 0, 0}, 50}, {0, 81, 100, 100, {0, -24, 0}, 50}, {0, 81, 100, 100, {0, 0, 24}, 50},
                                     {0, 81, 100, 100, {-13, 9, -24}, 0}, {0, 81, 100, 100, {7, 24, 5}, 100}, {0, 81, 100, 100, {24, 24, 24}, 25}};
    static const double HZ[] = {30, 60, 120, 250, 1000, 2500, 5000, 7000, 12000, 18000};
    double worst = 0;
    for (uint32_t e = 0; e < sizeof EQS / sizeof *EQS; e++)
        for (uint32_t h = 0; h < sizeof HZ / sizeof *HZ; h++) {
            bus_reset();
            const double is = through(&EQS[e], HZ[h], 0.1, 1.2), says = grav_bus_response(&EQS[e], (float)HZ[h]);
            worst = fmax(worst, fabs(is - says));
            CHECK(fabs(is - says) < 0.1, "EQ %u at %g Hz: %.2f dB, the curve %.2f", e, HZ[h], is, says);
        }
    CHECK(fabs(grav_bus_response(&EQS[0], 120.0f) - 6.0f) < 0.1f && fabs(grav_bus_response(&EQS[0], 20.0f) - 12.0f) < 0.3f, "LOW");
    CHECK(fabs(grav_bus_response(&EQS[1], 1000.0f) + 12.0f) < 0.05f && fabs(grav_bus_response(&EQS[1], 20.0f)) < 0.1f, "MID");
    CHECK(fabs(grav_bus_response(&EQS[2], 7000.0f) - 6.0f) < 0.1f && fabs(grav_bus_response(&EQS[2], 100.0f)) < 0.1f, "HIGH");
    CHECK(grav_bus_response(&REST, 1000.0f) == 0.0f, "flat");
    CHECK(fabsf(grav_bus_freq(0) - 200.0f) < 0.1f && fabsf(grav_bus_freq(50) - 1000.0f) < 0.5f && fabsf(grav_bus_freq(100) - 5000.0f) < 2.0f, "MID FREQ");
    CHECK(fabsf(grav_bus_attack(0) - 0.1f) < 0.001f && fabsf(grav_bus_attack(100) - 30.0f) < 0.05f && fabsf(grav_bus_attack(81) - 10.0f) < 0.3f, "ATTACK");
    CHECK(fabsf(grav_bus_release(0) - 100.0f) < 0.1f && fabsf(grav_bus_release(99) - 1200.0f) < 1.0f && grav_bus_release(100) == 0.0f, "RELEASE");

    /* GLUE: louder in never quieter out, less than it went up; a usual level about as it was; the lows let by */
    for (uint32_t g = 10; g <= 100u; g += 30u) {
        const grav_bus_t b = {(uint8_t)g, 81, 100, 100, {0, 0, 0}, 50};
        double was = -200, first = 0, last = 0;
        for (int db = -50; db <= 0; db += 5) {
            bus_reset();
            const double out = db + through(&b, 1000, pow(10, db / 20.0), 3.0);
            CHECK(out > was, "GLUE %u: %d dB in, %.2f out, 5 less in %.2f", g, db, out, was);
            if (db == -50) first = out - db;
            if (db == 0) last = out - db;
            if (db == -15) CHECK(fabs(out - db) < 1.5, "GLUE %u: a usual level %.2f dB off", g, out - db);
            was = out;
        }
        printf("GLUE %3u: %+.1f dB quiet, %+.1f dB at full scale\n", g, first, last);
        CHECK(first > 0 && last < 0 && first < 9.0, "GLUE %u: %+.1f .. %+.1f dB", g, first, last);
    }
    bus_reset();
    const grav_bus_t full = {100, 81, 100, 100, {0, 0, 0}, 50}, half = {100, 81, 100, 50, {0, 0, 0}, 50}, none = {100, 81, 100, 0, {0, 0, 0}, 50};
    through(&full, 1000, 0.5, 2.0);
    const float mid = grav_glue_db;
    bus_reset();
    through(&full, 40, 0.5, 2.0);
    CHECK(grav_glue_db < mid - 3.0f, "a low note takes %.1f dB, a middle one %.1f", grav_glue_db, mid);
    bus_reset();
    const double f = pow(10, through(&full, 1000, 1.0, 2.0) / 20);
    bus_reset();
    const double h = pow(10, through(&half, 1000, 1.0, 2.0) / 20);
    bus_reset();
    CHECK(fabs(h - 0.5 - 0.5 * f) < 0.01, "MIX 50: %.3f, all of it %.3f", h, f);
    CHECK(fabs(through(&none, 1000, 1.0, 2.0)) < 0.001, "MIX 0");

    /* its times: how long until 63 % of the way down, and back */
    static const struct { uint8_t attack, release; } T[] = {{0, 0}, {50, 50}, {81, 99}, {100, 0}};
    for (uint32_t t = 0; t < 4u; t++) {
        const grav_bus_t b = {100, T[t].attack, T[t].release, 100, {0, 0, 0}, 50};
        bus_reset();
        through(&b, 2000, 0.03, 0.5);
        const float low = glue.level;
        uint32_t up = 0, down = 0;
        for (uint32_t i = 0; glue.level < low + 0.632f * (0.0f - low) && i < 100000u; i += CHUNK, up += CHUNK) {
            float l[CHUNK], r[CHUNK];
            for (uint32_t j = 0; j < CHUNK; j++) l[j] = r[j] = 1.0f;
            glue.low[0] = glue.low[1] = 0.0f;
            bus_run(&b, l, r, CHUNK);
        }
        glue.level = 0.0f;
        glue.hold = 0;
        for (uint32_t i = 0; glue.level > 0.368f * -27.5f - 0.632f * 27.5f + 0.368f * 27.5f && i < 200000u; i += CHUNK, down += CHUNK) {
            float l[CHUNK] = {0}, r[CHUNK] = {0};
            bus_run(&b, l, r, CHUNK);
        }
        const float a = grav_bus_attack(T[t].attack), rel = grav_bus_release(T[t].release);
        CHECK((float)up / 44.1f <= a * 1.3f + 0.6f && (float)up / 44.1f >= a * 0.7f, "ATTACK %.1f ms: %.1f", a, (float)up / 44.1f);
        CHECK(fabsf((float)down / 44.1f - rel) < rel * 0.35f, "RELEASE %.0f ms: %.0f", rel, (float)down / 44.1f);
    }

    /* a knob thrown from end to end under a steady tone: no step in it (the sine's own: 0.0007, four times that at +12 dB) */
    for (uint32_t k = 0; k < 6u; k++) {
        bus_reset();
        float was = 0, most = 0;
        for (uint32_t at = 0; at < 88200u; at += CHUNK) {
            const int end = at / 11025u & 1u;
            grav_bus_t b = {60, 81, 100, 100, {0, 0, 0}, 50};
            if (k == 0u) b.glue = end ? 100 : 0;
            else if (k == 1u) b.mix = end ? 100 : 0;
            else if (k == 5u) b.band[1] = 24, b.freq = end ? 100 : 0;
            else b.band[k - 2u] = end ? 24 : -24;
            float l[CHUNK], r[CHUNK];
            for (uint32_t i = 0; i < CHUNK; i++) l[i] = r[i] = 0.05f * sinf(2.0f * 3.14159265f * 100.0f * (float)(at + i) / 44100.0f);
            bus_run(&b, l, r, CHUNK);
            for (uint32_t i = 0; i < CHUNK; i++) most = fmaxf(most, fabsf(l[i] - was)), was = l[i];
        }
        CHECK(most < (k < 2u ? 0.0022f : 0.004f), "knob %u: a step of %.4f", k, most);
    }

    /* anything turned at any time, much too loud too: a number always, no more than its bands can make of it */
    bus_reset();
    grav_bus_t b = REST;
    float top = 0;
    for (uint32_t c = 0; c < 400000u; c++) {
        if (!(c % 7u)) {
            const uint32_t v = (uint32_t)(fabsf(noise()) * 100.99f);
            switch ((uint32_t)(fabsf(noise()) * 7.99f)) {
            case 0: b.glue = (uint8_t)(v < 20u ? 0u : v); break;
            case 1: b.attack = (uint8_t)v; break;
            case 2: b.release = (uint8_t)v; break;
            case 3: b.mix = (uint8_t)v; break;
            case 4: b.band[0] = (int8_t)((int)(v % 49u) - 24); break;
            case 5: b.band[1] = (int8_t)((int)(v % 49u) - 24); break;
            case 6: b.band[2] = (int8_t)(v < 30u ? 0 : (int)(v % 49u) - 24); break;
            default: b.freq = (uint8_t)v;
            }
        }
        const float loud = c / 5000u % 4u == 0u ? 0.0f : c / 5000u % 4u == 1u ? 1.0f : c / 5000u % 4u == 2u ? 8.0f : 0.001f;
        float l[CHUNK], r[CHUNK];
        const uint32_t n = c % 11u ? CHUNK : 1u + c % 23u;
        for (uint32_t i = 0; i < n; i++) l[i] = loud * noise(), r[i] = loud * noise();
        bus_run(&b, l, r, n);
        for (uint32_t i = 0; i < n; i++) {
            CHECK(isfinite(l[i]) && isfinite(r[i]), "not a number, chunk %u", c);
            top = fmaxf(top, fmaxf(fabsf(l[i]), fabsf(r[i])));
        }
        if (bad) return 1;
    }
    CHECK(top < 8.0f * 63.0f * 3.0f, "up to %.1f", top);
    printf("bus: EQ within %.3f dB of its curve; %s\n", worst, bad ? "FAILED" : "ok");
    return bad != 0;
}
