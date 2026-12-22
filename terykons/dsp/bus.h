/* (1.4) The master bus after MASTER's saturation: GLUE, a compressor on both sides at once, then EQ, three bands; (1.7)
 * then GAIN, the whole mix up, clean, to the limiter */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The knobs as they are kept, FX's GLUE then EQ, K1..K4 each: LOW, MID and HIGH in half decibels from BUS_FLAT; then
 * MASTER's K4, GAIN, in half decibels from 0 */
enum { BUS_GLUE, BUS_ATTACK, BUS_RELEASE, BUS_MIX, BUS_LOW, BUS_MID, BUS_HIGH, BUS_FREQ, BUS_GAIN, BUS_COUNT };
#define BUS_FLAT 24u                     /* 0 dB; 0 and 48: -12 and +12 */
#define BUS_AUTO 100u                    /* RELEASE at its end: as the music goes */
#define BUS_DEFAULT {0, 81, BUS_AUTO, 100, BUS_FLAT, BUS_FLAT, BUS_FLAT, 50, 0}   /* off and flat; 10 MS, 1 KHZ */
#define BUS_GAIN_MAX 24u                 /* +12 dB */
#define EQ_LOW_HZ 120.0f                 /* the shelves' */
#define EQ_HIGH_HZ 7000.0f
static inline uint32_t bus_max(uint32_t k) { return k >= BUS_LOW && k <= BUS_HIGH ? 2u * BUS_FLAT : k == BUS_GAIN ? BUS_GAIN_MAX : 100u; }
static inline int bus_valid(const uint8_t *knob)
{
    for (uint32_t i = 0; i < BUS_COUNT; i++)
        if (knob[i] > bus_max(i))
            return 0;
    return 1;
}

/* What the engine takes (grav_fx_params_t's): all 0, nothing done, the mix as it is */
typedef struct {
    uint8_t glue, attack, release, mix;  /* 0..100 */
    int8_t band[3];                      /* LOW, MID, HIGH: half decibels, -24..24 */
    uint8_t freq;                        /* MID's, 0..100 */
    uint8_t gain;                        /* (1.7) half decibels, 0..24 */
} grav_bus_t;

float grav_bus_attack(uint32_t v);       /* ATTACK in ms: 0.1..30 */
float grav_bus_release(uint32_t v);      /* RELEASE in ms: 100..1200 (BUS_AUTO: 0) */
float grav_bus_freq(uint32_t v);         /* MID's frequency in Hz: 200..5000 */
float grav_bus_response(const grav_bus_t *b, float hz);   /* what EQ does at hz, in dB: the screen's curve */
extern volatile float grav_glue_db;      /* how much GLUE takes off now, in dB (a block's most) */

#ifdef __cplusplus
}
#endif
