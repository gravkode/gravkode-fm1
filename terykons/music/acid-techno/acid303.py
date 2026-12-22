# SPDX-License-Identifier: MPL-2.0
"""303 phrasing on a one-voice track, built on what the firmware does.

- A new note always starts the envelope again (synth/envelope.c); a note held under a shorter one comes back without an
  attack when the shorter one ends (synth/synth.c, MONO): a legato fall, the pitch at once.
- A glide of the pitch: ANALOG with SQR LEVEL 0 is its saw alone, and DETUNE moves that saw by up to +-24 semitones
  (virtual_analog_engine.cc, ComputeDetuning). A step without a note under a held one that locks DETUNE with SLIDE 1 carries
  the note to another pitch in one step, no attack: the 303's slide. The curve between two intervals is an S, so the pitch
  moves in the middle of the step. Fifths and octaves are exact, the other intervals used here within 16 cents.

    acid(track, "0! . 0 12! >0 . 3, .", root="F#2")
        n a note n semitones over the root, n! an accent, n, a soft one; >n the note before slides there and is held;
        - held as it is; . a rest; | nothing"""
from studio import note

STEPS = (0.0, 7.01, 12.01, 19.01, 24.01)


def interval(k):
    """how far DETUNE at k (0..100) moves ANALOG's saw, in semitones"""
    d = max(-1.0, min(1.0, 2.05 * k / 100 - 1.025))
    x = abs(d) * 3.9999
    i, f = int(x), x - int(x)
    f = f * f * (3 - 2 * f)
    f = f * f * (3 - 2 * f)
    return (STEPS[i] + (STEPS[i + 1] - STEPS[i]) * f) * (-1 if d < 0 else 1)


DETUNE = {}
for _n in range(-24, 25):
    _k = min(range(101), key=lambda k: abs(interval(k) - _n))
    if abs(interval(_k) - _n) <= .16:
        DETUNE[_n] = _k


def chain(pitches):
    """the note to play and DETUNE for each pitch of a slide: from the note itself if every interval is in tune, else from
    another note with DETUNE already on"""
    best = None
    for o in sorted(DETUNE, key=abs):
        if all(p - pitches[0] + o in DETUNE for p in pitches):
            err = sum(abs(interval(DETUNE[p - pitches[0] + o]) - (p - pitches[0] + o)) for p in pitches)
            if best is None or err + .15 < best[0]:
                best = err, o
    if best is None:
        raise ValueError(f"no slide in tune over {pitches}")
    return best[1], [DETUNE[p - pitches[0] + best[1]] for p in pitches]


def acid(track, text, root, vel=94, hard=127, soft=72, at=0, accent=None, slid=None, plain=None, micro=-12, slides=True):
    """the line on the track; accent, slid, plain: locks for an accented note, one that slides, the others. slides=False: an
    engine without DETUNE (the slides become holds). Returns the steps with notes"""
    tokens = [t for t in text.replace("|", " ").split()]
    base, out, i = note(root), [], 0
    while i < len(tokens):
        t = tokens[i]
        if t == ".":
            i += 1
            continue
        n = int(t.rstrip("!,"))
        pitches, where, j = [n], [], i + 1
        while j < len(tokens) and (tokens[j] == "-" or tokens[j][0] == ">"):
            if tokens[j][0] == ">":
                pitches.append(int(tokens[j][1:]))
                where.append(j)
            j += 1
        o, ks = chain(pitches) if slides and where else (0, [50])
        v = hard if t.endswith("!") else soft if t.endswith(",") else vel
        track.play(at + i, base + n - o, v, j - i)
        locks = dict((accent if t.endswith("!") else plain) or {})
        if where and slides:
            locks.update(slid or {})
        if o:
            locks["harmonics"] = ks[0]
        if locks:
            track.lock(at + i, **locks)
        for w, k in zip(where, ks[1:]):
            if slides:
                track.lock(at + w, harmonics=k, slide=1, micro=micro)
        out.append(at + i)
        i = j
    if not at:
        track.length = len(tokens)
    return out
