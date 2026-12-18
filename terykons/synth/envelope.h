#pragma once
#include <stdint.h>

typedef enum {
    ENV_IDLE = 0,
    ENV_ATTACK,
    ENV_DECAY,
    ENV_SUSTAIN,
    ENV_RELEASE,
    ENV_RETRIGGER
} envelope_stage_t;

typedef struct {
    envelope_stage_t stage;
    float level;
    float release_step;
    float release_samples;
    float attack_step;
    float decay_step;
    float sustain;
    float retrigger_samples;
    float retrigger_step;
    /* (0.58) CURVE EXP: the decay and the release fall by a factor a sample, to -60 dB in their time (envelope_curve;
     * 0, LIN: in a straight line, as before) */
    uint8_t exp;
    float decay_coef, release_coef;
    float decay_for, release_for, rate_for;   /* (the times and the rate the factors are for) */
} envelope_t;

void envelope_init(envelope_t *env);
void envelope_note_on(envelope_t *env);
void envelope_note_off(envelope_t *env);
void envelope_set(envelope_t *env,
                  float attack_seconds,
                  float decay_seconds,
                  float sustain,
                  float release_seconds,
                  float sample_rate);
void envelope_curve(envelope_t *env, int exp);
float envelope_process(envelope_t *env);
