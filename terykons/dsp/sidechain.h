#pragma once
#include <stdint.h>

/* Pattern bytes, in SEL knob order. Source zero bypasses the compressor. */
enum { SC_SOURCE, SC_DEPTH, SC_THRESHOLD, SC_ATTACK, SC_RELEASE, SC_RATIO, SC_COUNT };
typedef struct { uint8_t knob[SC_COUNT]; } sidechain_t;
#define SC_DEFAULT {{0, 75, 30, 4, 19, 4}}
static inline uint32_t sc_max(uint32_t k)
{
    static const uint8_t limit[SC_COUNT] = {8, 100, 60, 99, 99, 20};
    return limit[k];
}
static inline int sc_valid(const sidechain_t *s)
{
    for (unsigned i = 0; i < SC_COUNT; ++i)
        if (s->knob[i] > sc_max(i) || (i == SC_RATIO && !s->knob[i])) return 0;
    return 1;
}
