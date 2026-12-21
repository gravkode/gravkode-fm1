#include "synth.h"

void synth_init(synth_t *s)
{
    static const uint8_t ONE_TRACK[SYNTH_S_TRACKS] = {1, 0, 0, 0};
    s->note = -1;
    s->voices = 0;
    s->clock = 0;
    s->steals = s->shed_count = 0;
    for (uint32_t i = 0; i < SYNTH_VOICES_MAX; i++) {
        synth_voice_t *v = &s->voice[i];
        v->note = -1;
        v->velocity = 1.0f;
        v->gate = 0;
        v->shed = 0;
        v->strikes = 0;
        v->age = 0;
        v->uni = 0;
        v->uni_n = 1;
        envelope_init(&v->env);
        s->voice_track[i] = SYNTH_NO_TRACK;
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        s->track[t].first = s->track[t].count = 0;
        s->track[t].unison = 1;
        s->track[t].held_n = 0;
    }
    for (uint32_t d = 0; d < SYNTH_D_TRACKS; d++) {   /* a drum track: its one voice, always */
        s->track[SYNTH_S_TRACKS + d].first = (uint8_t)(SYNTH_POLY_VOICES + d);
        s->track[SYNTH_S_TRACKS + d].count = 1;
        s->voice_track[SYNTH_POLY_VOICES + d] = (uint8_t)(SYNTH_S_TRACKS + d);
    }
    synth_set_tracks(s, ONE_TRACK);
}

/* takes note out of a track's held list; 1 if it was there */
static int held_remove(synth_track_t *k, int32_t note)
{
    for (uint32_t i = 0; i < k->held_n; i++) {
        if (k->held[i] != (uint8_t)note)
            continue;
        for (; i + 1 < k->held_n; i++) {
            k->held[i] = k->held[i + 1];
            k->held_vel[i] = k->held_vel[i + 1];
        }
        k->held_n--;
        return 1;
    }
    return 0;
}

static void held_push(synth_track_t *k, int32_t note, uint32_t velocity)
{
    held_remove(k, note);                    /* (the same note again: it moves to the top) */
    if (k->held_n == SYNTH_HELD_MAX)
        held_remove(k, k->held[0]);
    k->held[k->held_n] = (uint8_t)note;
    k->held_vel[k->held_n] = (uint8_t)velocity;
    k->held_n++;
}

static void voice_start(synth_t *s, synth_voice_t *v, int32_t note, uint32_t velocity, uint32_t uni, uint32_t uni_n)
{
    if (v->note >= 0 && v->note != note && !v->shed && (v->gate || v->env.stage != ENV_IDLE))
        s->steals++;
    v->note = note;
    v->velocity = (float)velocity / 127.0f;
    v->gate = 1;
    v->shed = 0;
    v->strikes++;
    v->age = ++s->clock;
    v->uni = (uint8_t)uni;
    v->uni_n = (uint8_t)uni_n;
    envelope_note_on(&v->env);
}

/* (0.72) the voices a track's note takes: its UNISON, as many as it has at most */
static uint32_t track_unison(const synth_track_t *k)
{
    const uint32_t u = k->unison < k->count ? k->unison : k->count;
    return u > 1u ? u : 1u;
}

/* POLY: the track's voice for a new note: the one already on it, else a free one (quiet), else the one let go
 * with the quietest tail, else the oldest held. (0.72) Its stack's first, u voices (each stack by its first) */
static synth_voice_t *voice_for(synth_t *s, const synth_track_t *k, int32_t note, uint32_t u)
{
    synth_voice_t *free_v = 0, *released = 0, *oldest = 0;
    int free_idle = 0;
    for (uint32_t i = k->first; i + u <= (uint32_t)k->first + k->count; i += u) {
        synth_voice_t *v = &s->voice[i];
        if (v->note == note && (v->gate || v->env.stage != ENV_IDLE))
            return v;
        if (!v->gate && (v->env.stage == ENV_IDLE || v->shed)) {
            const int idle = v->env.stage == ENV_IDLE;   /* (1.3: a quiet one before one still fading out) */
            if (!free_v || idle > free_idle || (idle == free_idle && v->age < free_v->age)) {
                free_v = v;
                free_idle = idle;
            }
        } else if (!v->gate) {
            /* Compare envelope amplitudes before starting the replacement.
             * Age breaks ties, including two silent releases. */
            const float level = v->env.level * v->velocity;
            if (!released || level < released->env.level * released->velocity ||
                (level == released->env.level * released->velocity && v->age < released->age))
                released = v;
        }
        if (!oldest || v->age < oldest->age)
            oldest = v;
    }
    return free_v ? free_v : released ? released : oldest;
}

void synth_track_note_on(synth_t *s, uint32_t track, int32_t note, uint32_t velocity)
{
    if (track >= SYNTH_TRACKS || note < 0 || note > 127)
        return;
    synth_track_t *k = &s->track[track];
    if (!k->count)
        return;                              /* a track without voices is silent */
    if (velocity > 127u)
        velocity = 127u;
    held_push(k, note, velocity);
    s->note = note;
    const uint32_t u = track_unison(k);
    synth_voice_t *v = k->count / u > 1u ? voice_for(s, k, note, u) : &s->voice[k->first];
    for (uint32_t i = 0; i < u; i++) {       /* (0.72: its UNISON stack, the voices in a row) */
        s->voice_track[(uint32_t)(v - s->voice) + i] = (uint8_t)track;   /* (1.3: one moved to it, its tail not out yet) */
        voice_start(s, v + i, note, velocity, i, u);
    }
}

void synth_track_note_off(synth_t *s, uint32_t track, int32_t note)
{
    if (track >= SYNTH_TRACKS)
        return;
    synth_track_t *k = &s->track[track];
    if (!held_remove(k, note))
        return;
    s->note = k->held_n ? k->held[k->held_n - 1] : -1;
    if (k->count / track_unison(k) > 1u) {   /* POLY: its voice lets go (0.72: its stack's) */
        for (uint32_t i = k->first; i < (uint32_t)k->first + k->count; i++) {
            synth_voice_t *v = &s->voice[i];
            if (v->gate && v->note == note) {
                v->gate = 0;
                envelope_note_off(&v->env);
            }
        }
        return;
    }
    for (uint32_t i = k->first; i < (uint32_t)k->first + k->count; i++) {   /* MONO (0.72: its stack) */
        synth_voice_t *v = &s->voice[i];
        if (!v->gate || v->note != note)
            continue;                        /* held under the one sounding */
        if (k->held_n) {                     /* back to the note held before, as it is (no new attack) */
            v->note = k->held[k->held_n - 1];
            v->velocity = (float)k->held_vel[k->held_n - 1] / 127.0f;
            continue;
        }
        v->gate = 0;
        envelope_note_off(&v->env);
    }
}

void synth_note_on(synth_t *s, int32_t note, uint32_t velocity) { synth_track_note_on(s, 0, note, velocity); }
void synth_note_off(synth_t *s, int32_t note) { synth_track_note_off(s, 0, note); }

void synth_panic(synth_t *s)
{
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        s->track[t].held_n = 0;
    s->note = -1;
    for (uint32_t i = 0; i < SYNTH_VOICES_MAX; i++) {
        s->voice[i].gate = 0;
        envelope_note_off(&s->voice[i].env);
    }
}

void synth_set_tracks(synth_t *s, const uint8_t counts[SYNTH_S_TRACKS])
{
    uint32_t total = 0, changed = 0;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)
        total += counts[t];
    if (total > SYNTH_POLY_VOICES)
        return;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)
        changed |= s->track[t].count != counts[t];
    if (!changed && s->voices == total)
        return;
    synth_panic(s);
    uint32_t first = 0;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {
        s->track[t].first = (uint8_t)first;
        s->track[t].count = counts[t];
        for (uint32_t i = 0; i < counts[t]; i++)
            s->voice_track[first + i] = (uint8_t)t;
        first += counts[t];
    }
    for (uint32_t i = first; i < SYNTH_POLY_VOICES; i++)   /* (the drums' voices stay theirs) */
        s->voice_track[i] = SYNTH_NO_TRACK;
    s->voices = total;
}

void synth_move_tracks(synth_t *s, const uint8_t counts[SYNTH_S_TRACKS])
{
    uint32_t total = 0, first = 0;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)
        total += counts[t];
    if (total > SYNTH_POLY_VOICES)
        return;
    for (uint32_t t = 0; t <= SYNTH_S_TRACKS; t++) {   /* (the last: the voices no track has) */
        const uint32_t n = t < SYNTH_S_TRACKS ? counts[t] : SYNTH_POLY_VOICES - first;
        synth_track_t *k = t < SYNTH_S_TRACKS ? &s->track[t] : 0;
        if (k && k->first == first && k->count == n) {
            first += n;                      /* (its voices where they were: they sound on) */
            continue;
        }
        if (k) {
            k->first = (uint8_t)first;
            k->count = (uint8_t)n;
            k->held_n = 0;
        }
        for (uint32_t i = first; i < first + n; i++) {
            const uint8_t to = k ? (uint8_t)t : SYNTH_NO_TRACK;
            if (s->voice[i].env.stage == ENV_IDLE || s->voice_track[i] == to) {
                s->voice_track[i] = to;
                s->voice[i].gate = 0;
                envelope_note_off(&s->voice[i].env);
            } else {
                s->voice[i].gate = 0;        /* (a tail: out in 3 ms, still its old track's: synth_moved) */
                s->voice[i].shed = 1;
            }
        }
        first += n;
    }
    s->voices = total;
}

void synth_moved(synth_t *s)
{
    uint32_t i = 0;
    for (uint32_t t = 0; t <= SYNTH_S_TRACKS; t++) {   /* (the last: the voices no track has) */
        const uint32_t end = t < SYNTH_S_TRACKS ? (uint32_t)s->track[t].first + s->track[t].count : SYNTH_POLY_VOICES;
        for (; i < end; i++)
            if (s->voice[i].env.stage == ENV_IDLE)
                s->voice_track[i] = t < SYNTH_S_TRACKS ? (uint8_t)t : SYNTH_NO_TRACK;
    }
}

void synth_set_voices(synth_t *s, uint32_t voices)
{
    uint8_t counts[SYNTH_S_TRACKS] = {0, 0, 0, 0};
    if (voices < 1)
        voices = 1;
    if (voices > SYNTH_POLY_VOICES)
        voices = SYNTH_POLY_VOICES;
    counts[0] = (uint8_t)voices;
    synth_set_tracks(s, counts);
}

void synth_envelopes(synth_t *s, float attack, float decay, float sustain, float release, float sample_rate)
{
    for (uint32_t i = 0; i < SYNTH_VOICES_MAX; i++)
        envelope_set(&s->voice[i].env, attack, decay, sustain, release, sample_rate);
}

void synth_track_envelopes(synth_t *s, uint32_t track, float attack, float decay, float sustain, float release, int exp,
                           float sample_rate)
{
    for (uint32_t i = 0; i < SYNTH_VOICES_MAX; i++)
        if (s->voice_track[i] == track) {
            envelope_set(&s->voice[i].env, attack, decay, sustain, release, sample_rate);
            envelope_curve(&s->voice[i].env, exp);
        }
}

void synth_shed(synth_t *s)
{
    synth_voice_t *oldest = 0;
    uint32_t sounding = 0;
    for (uint32_t i = 0; i < SYNTH_VOICES_MAX; i++) {
        synth_voice_t *v = &s->voice[i];
        if (s->voice_track[i] == SYNTH_NO_TRACK || v->shed || (!v->gate && v->env.stage == ENV_IDLE))
            continue;                        /* quiet already */
        sounding++;
        const int drum = i >= SYNTH_POLY_VOICES, oldest_drum = oldest && oldest >= &s->voice[SYNTH_POLY_VOICES];
        if (!oldest || (oldest_drum && !drum) ||
            (drum == oldest_drum && ((!v->gate && oldest->gate) || (v->gate == oldest->gate && v->age < oldest->age))))
            oldest = v;                      /* a synth track's first; one let go first, then the oldest */
    }
    if (!oldest || sounding < 2)
        return;                              /* the last one sounding stays: cutting it would only lose the note */
    oldest->shed = 1;
    s->shed_count++;
    oldest->gate = 0;                        /* the render fades it out (dsp/grav_engine.c), then its envelope rests */
}

int synth_quiet(const synth_t *s)
{
    for (uint32_t i = 0; i < SYNTH_VOICES_MAX; i++) {
        const synth_voice_t *v = &s->voice[i];
        if (s->voice_track[i] != SYNTH_NO_TRACK && !v->shed && (v->gate || v->env.stage != ENV_IDLE))
            return 0;
    }
    return 1;
}

uint32_t synth_voices_held(const synth_t *s)
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < SYNTH_VOICES_MAX; i++)
        if (s->voice_track[i] != SYNTH_NO_TRACK)
            n += s->voice[i].gate;
    return n;
}
