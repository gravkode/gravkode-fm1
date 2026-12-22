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
/* Keep the per-sample state machine with its caller. */
#include "fastmath.h"
#define ENV_FLOOR 0.0003f
#define ENV_GLIDE 0.002f
static inline __attribute__((always_inline)) float envelope_process(envelope_t *env)
{
    switch (env->stage) {
    case ENV_RETRIGGER:
        env->level -= env->retrigger_step;
        if (env->level <= 0.0f) {
            env->level = 0.0f;
            env->stage = ENV_ATTACK;
        }
        break;
    case ENV_ATTACK:
        env->level += env->attack_step;
        if (env->level >= 1.0f) {
            env->level = 1.0f;
            env->stage = ENV_DECAY;
        }
        break;

    case ENV_DECAY:
        if (env->exp) {                  /* (0.58) EXP: towards SUSTAIN, a factor a sample */
            env->level = env->sustain + (env->level - env->sustain) * env->decay_coef;
            if (fm_fabsf(env->level - env->sustain) < ENV_FLOOR) {
                env->level = env->sustain;
                env->stage = ENV_SUSTAIN;
            }
        } else {
            const float was = env->level;
            env->level -= env->decay_step;
            if (env->level <= env->sustain) {   /* (SUSTAIN turned up past the level: it glides there) */
                env->level = was < env->sustain ? was : env->sustain;
                env->stage = ENV_SUSTAIN;
            }
        }
        break;

    case ENV_SUSTAIN:                    /* (0.58) SUSTAIN turned: there in ~11 ms, not at once (a click) */
        if (fm_fabsf(env->sustain - env->level) < 1e-6f)
            env->level = env->sustain;
        else
            env->level += (env->sustain - env->level) * ENV_GLIDE;
        break;

    case ENV_RELEASE:
        if (env->exp) {
            env->level *= env->release_coef;
            if (env->level < ENV_FLOOR) {
                env->level = 0.0f;
                env->stage = ENV_IDLE;
            }
            break;
        }
        env->level -= env->release_step;
        if (env->level <= 0.0f) {
            env->level = 0.0f;
            env->stage = ENV_IDLE;
        }
        break;

    case ENV_IDLE:
    default:
        env->level = 0.0f;
        break;
    }

    return env->level;
}

/* (1.7) n samples of it at once into out, to the bit what envelope_process gives one by one: a stage's loop keeps its
 * numbers in registers (asked for every sample, the stage and its fields were read from memory and written back each
 * time: on the FM-1 as much as a voice's filter) */
static inline __attribute__((always_inline)) void envelope_run(envelope_t *env, float *out, uint32_t n)
{
    float level = env->level;
    const float sustain = env->sustain;
    for (uint32_t j = 0; j < n;) {
        const envelope_stage_t stage = env->stage;
        if (stage == ENV_SUSTAIN) {
            for (; j < n && !(fm_fabsf(sustain - level) < 1e-6f); ++j)
                out[j] = level += (sustain - level) * ENV_GLIDE;
            if (j < n)
                level = sustain;
            for (; j < n; ++j)
                out[j] = level;
        } else if (stage == ENV_DECAY && env->exp) {
            const float k = env->decay_coef;
            for (; j < n && env->stage == ENV_DECAY; ++j) {
                level = sustain + (level - sustain) * k;
                if (fm_fabsf(level - sustain) < ENV_FLOOR) {
                    level = sustain;
                    env->stage = ENV_SUSTAIN;
                }
                out[j] = level;
            }
        } else if (stage == ENV_DECAY) {
            const float step = env->decay_step;
            for (; j < n && env->stage == ENV_DECAY; ++j) {
                const float was = level;
                level -= step;
                if (level <= sustain) {
                    level = was < sustain ? was : sustain;
                    env->stage = ENV_SUSTAIN;
                }
                out[j] = level;
            }
        } else if (stage == ENV_RELEASE) {
            const float k = env->release_coef, step = env->release_step, end = env->exp ? ENV_FLOOR : 0.0f;
            const int curve = env->exp;
            for (; j < n && env->stage == ENV_RELEASE; ++j) {
                level = curve ? level * k : level - step;
                if (curve ? level < end : level <= end) {
                    level = 0.0f;
                    env->stage = ENV_IDLE;
                }
                out[j] = level;
            }
        } else if (stage == ENV_ATTACK) {
            const float step = env->attack_step;
            for (; j < n && env->stage == ENV_ATTACK; ++j) {
                level += step;
                if (level >= 1.0f) {
                    level = 1.0f;
                    env->stage = ENV_DECAY;
                }
                out[j] = level;
            }
        } else if (stage == ENV_RETRIGGER) {
            const float step = env->retrigger_step;
            for (; j < n && env->stage == ENV_RETRIGGER; ++j) {
                level -= step;
                if (level <= 0.0f) {
                    level = 0.0f;
                    env->stage = ENV_ATTACK;
                }
                out[j] = level;
            }
        } else {
            level = 0.0f;
            for (; j < n; ++j)
                out[j] = 0.0f;
        }
    }
    env->level = level;
}
