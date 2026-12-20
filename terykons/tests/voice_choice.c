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
    return 0;
}
