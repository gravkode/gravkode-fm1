/* (1.14) LIVE's effects: the whole mix cut up in time with the song while a key is held (cuts.inc) */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { CUT_NONE, CUT_1, CUT_2, CUT_3, CUT_4, CUT_LOOP_8, CUT_LOOP_16, CUT_REV, CUT_STOP, CUTS };
#define CUT_STEPS 32u                    /* their patterns' length: two bars of sixteenths */

typedef struct {
    uint8_t fx;                          /* the effect held, CUT_* */
    uint8_t fine;                        /* how finely it cuts, 0..3: 1 as its pattern says, each next twice as fine */
    uint8_t step;                        /* of the two bars, the sixteenth that begins at `at` */
    int16_t at;                          /* samples from the span's start to there; -1: none begins in it */
    uint32_t len;                        /* a sixteenth's length in samples */
} grav_cut_t;

/* what an effect does with a sixteenth: '.' nothing, 'r' and 'R' its start two and four times, 'b' the one before it
 * backwards, 'u' and 'd' an octave up and down, 'g' its first half alone */
char grav_cut_mark(uint32_t fx, uint32_t step);

#ifdef __cplusplus
}
#endif
