/* cc -std=c99 -I. -I../base/include tests/voice_choice.c synth/{synth,envelope}.c -o build/voice_choice */
#include <assert.h>
#include "synth/synth.h"

int main(void)
{
    synth_t s;
    synth_init(&s);
    synth_set_voices(&s, 3);
    for (unsigned i = 0; i < 3; i++) {
        synth_note_on(&s, 60 + i, i == 1 ? 20 : 120);
        s.voice[i].env.level = i == 1 ? 0.75f : 0.3f;
    }
    synth_note_off(&s, 60);
    synth_note_off(&s, 61);
    assert(s.voice[0].env.stage == ENV_RELEASE && s.voice[1].env.stage == ENV_RELEASE);
    synth_note_on(&s, 65, 100);
    assert(s.voice[1].note == 65 && s.voice[0].note == 60 && s.voice[2].note == 62);
    synth_note_on(&s, 65, 95);
    assert(s.voice[1].strikes == 3 && s.steals == 1);
    synth_note_on(&s, 66, 100);
    assert(s.voice[0].note == 66);
    synth_note_on(&s, 67, 100);
    assert(s.voice[2].note == 67);

    /* (0.72) UNISON: a stack of voices a note, in a row; as many as the track has at most */
    synth_init(&s);
    synth_set_voices(&s, 1);
    s.track[0].unison = 3;                   /* (MONO: one voice, the stack of one) */
    synth_note_on(&s, 60, 100);
    assert(synth_voices_held(&s) == 1 && s.voice[0].uni == 0 && s.voice[0].uni_n == 1);
    synth_note_off(&s, 60);
    synth_init(&s);
    synth_set_voices(&s, 2);
    s.track[0].unison = 2;                   /* one stack of two: MONO, as one voice */
    synth_note_on(&s, 60, 100);
    assert(synth_voices_held(&s) == 2 && s.voice[0].note == 60 && s.voice[1].note == 60);
    assert(s.voice[0].uni == 0 && s.voice[1].uni == 1 && s.voice[1].uni_n == 2);
    synth_note_on(&s, 64, 90);               /* the last note wins: the stack moves (a new attack) */
    assert(synth_voices_held(&s) == 2 && s.voice[0].note == 64 && s.voice[1].note == 64);
    synth_note_off(&s, 64);                  /* back to the one held, no new attack */
    assert(synth_voices_held(&s) == 2 && s.voice[0].note == 60 && s.voice[1].note == 60 && s.voice[0].strikes == 2);
    synth_note_off(&s, 64);                  /* (not held: nothing) */
    assert(synth_voices_held(&s) == 2);
    synth_note_off(&s, 60);
    assert(synth_voices_held(&s) == 0 && s.voice[0].env.stage == ENV_RELEASE && s.voice[1].env.stage == ENV_RELEASE);
    synth_init(&s);
    synth_set_voices(&s, 4);
    s.track[0].unison = 2;                   /* two stacks of two: two notes at once */
    synth_note_on(&s, 60, 100);
    synth_note_on(&s, 64, 100);
    assert(synth_voices_held(&s) == 4 && s.voice[0].note == 60 && s.voice[1].note == 60 && s.voice[2].note == 64 &&
           s.voice[3].note == 64 && s.voice[2].uni == 0 && s.voice[3].uni == 1);
    synth_note_on(&s, 67, 100);              /* a third: the oldest stack */
    assert(s.voice[0].note == 67 && s.voice[1].note == 67 && s.voice[2].note == 64);
    synth_note_off(&s, 64);                  /* its stack lets go */
    assert(!s.voice[2].gate && !s.voice[3].gate && s.voice[0].gate && s.voice[1].gate);
    synth_note_off(&s, 67);
    synth_note_off(&s, 60);
    s.track[0].unison = 3;                   /* 4 voices, stacks of 3: one (MONO), the fourth idle */
    synth_note_on(&s, 70, 100);
    synth_note_on(&s, 72, 100);
    assert(synth_voices_held(&s) == 3 && s.voice[0].note == 72 && s.voice[2].note == 72 && s.voice[2].uni == 2 &&
           s.voice[2].uni_n == 3 && !s.voice[3].gate);
    synth_panic(&s);
    s.track[0].unison = 9;                   /* (past the track's voices: all of them) */
    synth_note_on(&s, 50, 100);
    assert(synth_voices_held(&s) == 4 && s.voice[3].uni == 3 && s.voice[3].uni_n == 4);
    const uint8_t none[SYNTH_S_TRACKS] = {0, 4, 0, 0};   /* (S1 OFF: silent, whatever its UNISON) */
    synth_set_tracks(&s, none);
    synth_note_on(&s, 50, 100);
    assert(synth_voices_held(&s) == 0);
    return 0;
}
