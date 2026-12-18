#include "envelope.h"
#include "fastmath.h"            /* (fm_expf: the device has no libm) */

#define ENV_FLOOR 0.0003f                /* (0.58) EXP: this near its end (-70 dB), there */
#define ENV_GLIDE 0.002f                 /* (0.58) SUSTAIN turned while a note holds: the level after it, ~11 ms */

static float clamp01(float x)
{
    if (x < 0.0f) return 0.0f;
    if (x > 1.0f) return 1.0f;
    return x;
}

static float step_for(float seconds, float sample_rate)
{
    if (seconds <= 0.0f || sample_rate <= 0.0f)
        return 1.0f;

    return 1.0f / (seconds * sample_rate);
}

void envelope_init(envelope_t *env)
{
    env->stage = ENV_IDLE;
    env->level = 0.0f;
    env->attack_step = 1.0f;
    env->decay_step = 1.0f;
    env->release_step = 1.0f;
    env->release_samples = 1.0f;
    env->sustain = 0.7f;
    env->retrigger_samples = 1.0f;
    env->retrigger_step = 1.0f;
    env->exp = 0;
    env->decay_coef = env->release_coef = 0.0f;
    env->decay_for = env->release_for = env->rate_for = -1.0f;
}

static float fall_for(float seconds, float sample_rate)   /* a sample's factor: -60 dB in seconds */
{
    if (seconds <= 0.0f || sample_rate <= 0.0f)
        return 0.0f;
    return fm_expf(-6.9077553f / (seconds * sample_rate));
}

void envelope_set(envelope_t *env,
                  float attack_seconds,
                  float decay_seconds,
                  float sustain,
                  float release_seconds,
                  float sample_rate)
{
    env->attack_step = step_for(attack_seconds, sample_rate);
    env->sustain = clamp01(sustain);
    env->decay_step = (1.0f - env->sustain)
                    * step_for(decay_seconds, sample_rate);

    const float samples = release_seconds > 0.0f && sample_rate > 0.0f
        ? release_seconds * sample_rate : 1.0f;
    if (env->stage == ENV_RELEASE && samples != env->release_samples)
        env->release_step *= env->release_samples / samples;
    env->release_samples = samples;
    env->retrigger_samples = sample_rate > 0.0f ? sample_rate * 0.002f : 1.0f;
    if (sample_rate != env->rate_for || decay_seconds != env->decay_for || release_seconds != env->release_for) {
        env->decay_coef = fall_for(decay_seconds, sample_rate);   /* (worked out again only as they change) */
        env->release_coef = fall_for(release_seconds, sample_rate);
        env->decay_for = decay_seconds;
        env->release_for = release_seconds;
        env->rate_for = sample_rate;
    }
}

void envelope_curve(envelope_t *env, int exp)
{
    env->exp = (uint8_t)!!exp;
}

void envelope_note_on(envelope_t *env)
{
    /* A repeated note must start a new attack, even while the old release is still above zero.
     * Fade the remaining level over 2 ms before a nonzero attack, rather than cutting it abruptly. */
    if (env->level > 0.0f && env->attack_step < 1.0f) {
        env->retrigger_step = env->level / env->retrigger_samples;
        env->stage = ENV_RETRIGGER;
    } else {
        env->level = 0.0f;
        env->stage = ENV_ATTACK;
    }
}

void envelope_note_off(envelope_t *env)
{
    if (env->stage != ENV_IDLE) {
        if (env->stage == ENV_ATTACK && env->level <= 0.0f)
            env->level = env->attack_step;
        env->release_step = env->level / env->release_samples;
        env->stage = ENV_RELEASE;
    }
}

float envelope_process(envelope_t *env)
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
