/* Terykons' effect (0.32): the tracks' sends through ECHO, a delay in time with the tempo, and HALL, Mutable
 * Instruments Beads' reverb, both coloured by TAPE's QUALITY (Beads' media); the dry round them (grav_fx.cpp) */
#pragma once
#include <stdint.h>
#include "bus.h"
#include "cuts.h"

#ifdef __cplusplus
extern "C" {
#endif

/* QUALITY, from the cleanest: Beads' media in reverse order */
enum { GRAV_FX_DIGITAL = 0, GRAV_FX_VINTAGE, GRAV_FX_CLEAN_TAPE, GRAV_FX_DIRTY_TAPE, GRAV_FX_QUALITIES };

/* ECHO's TIME: note values, from a 32nd to a half (T a triplet's, . a dotted one) */
#define GRAV_ECHO_TIMES 12u

typedef struct {
    float hall, time, tone;              /* HALL: AMOUNT (its send), TIME (the tail), TONE (dark to bright), 0..1 */
    float diffuse, mod;                  /* TAPE: DIFFUSE (the reflections' density), MOD (the tail's movement), 0..1 */
    float echo, feedback;                /* ECHO: AMOUNT (its send), FEEDBACK, 0..1 */
    uint8_t echo_time;                   /* ECHO: TIME, 0..GRAV_ECHO_TIMES - 1 */
    uint8_t quality;                     /* TAPE: QUALITY, GRAV_FX_* */
    float drive, warmth, blend;          /* global master, 0..1 */
    grav_bus_t bus;                      /* (1.4) and after it GLUE, EQ */
    grav_cut_t cut;                      /* (1.14) and LIVE's effect: while one is held it has ECHO's line, and ECHO is off */
    float dj;                           /* -100 LP ... 0 dry ... +100 HP */
    float bpm;                           /* the tempo ECHO's TIME counts in */
} grav_fx_params_t;

void grav_fx_init(void);
/* n samples of the mono send (in) through the effect into l and r, the dry in them. ECHO and HALL each run from its
 * AMOUNT up until its tail has died away with it at 0 (0.55; until 0.54 both while either ran); neither: off, l and r
 * are in, and it takes no time */
void grav_fx_process(const grav_fx_params_t *p, const float *in, float *l, float *r, uint32_t n);
int grav_fx_on(void);                    /* running (not off) */
int grav_fx_parts(void);                 /* (0.55) the parts running: 1 ECHO, 2 HALL */
int grav_fx_busy(const grav_fx_params_t *p);   /* running, or to start with p: the render's choice of core */
const char *grav_echo_time_name(uint32_t i);   /* ECHO's TIME on the screen: 1/8, 1/8T, 1/8. ... */
float grav_echo_seconds(uint32_t i, float bpm);   /* ECHO's TIME at a tempo, before it is fitted to the line */
float grav_echo_heard(uint32_t i, float bpm);     /* (0.33) and as it is heard: halved until it fits the line */
/* (1.10) `bytes` (whole words) at the end of ECHO's line lent to something else, until it is asked for 0: the block, 4-aligned,
 * or 0 when it is more than half the line (nothing changes). ECHO starts again, its line that much shorter: a TIME that no
 * longer fits is halved. From the main loop, the audio interrupt held off (plat_lock: the second core's job ends in it) */
void *grav_fx_echo_lend(uint32_t bytes);
/* (1.14) ECHO's line for LIVE's effects, in stereo: how many frames it has now, and (line not 0) where it is */
int32_t grav_fx_line(int16_t **line);
/* (0.33) the screen's lake: the loudest sample since the last take of what was sent in and of HALL's tail; taking
 * them sets them to 0. Measured as the effect runs (off: what is sent in alone), on either core */
void grav_fx_meters(float *in, float *hall);

#ifdef __cplusplus
}
#endif
