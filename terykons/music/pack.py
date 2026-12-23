#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The factory music for the firmware: pieces (studio.py) packed small, unpacked by app/demos.c.

    pack.py size FILE.py ..       what each would take
    pack.py write                 the songs named in factory.json into ../app/factory_packed.h and factory_bits.h
    pack.py check                 those files are what they give, and unpack to them
    pack.py region FILE.bin       (the build's: fm1.toml gen) the bits as they go into the flash, whole sectors

(1.8) What tells of the music is in the image (factory_packed.h); the music itself, its bits, goes into the flash beside it:
the package carries it (fm1.toml extras) and the update loader writes it. The simulator and the browser have it compiled
in (factory_bits.h).

A pattern as it is saved (6,240 bytes) and what it owns after it (its sounds, mixer, MASTER: 1,657) are put in another
order first, like by like: each track's steps a column at a time (all its ONs, all its notes ..), the locks' four bytes
likewise and only as many as there are. Then what came before is told by where and how long, the rest byte by byte.

The bits, from the top of each byte; a number n > 0 as (its bits - 1) zeros and then its bits (Elias' gamma):
    first, and after a match with a 0:    a number, that many bytes as they are
    after those: 0 a match from as far back as the last one; 1 a match from a new place
    after a match: 0 bytes as they are; 1 a match from a new place
    a match: (a new place: a number h, then 7 bits l: (h - 1) * 128 + l + 1 back), its length - 1 (a new place), its length (the last)
"Back" goes on into the pattern unpacked before (a song's: its reference), after its last byte. Until all is there."""
import argparse
import json
import multiprocessing
import re
import sys
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE.parent / "app" / "factory_packed.h"
BITS = HERE.parent / "app" / "factory_bits.h"
SECTOR = 4096
PAT, OWN, LOCKS_AT, SC_AT, TRACK = 6240, 1657, 8 + 8 * 516 + 8, 6240 - 48, 516


def columns(raw):
    """a pattern's bytes (and its own) in the order they are packed in"""
    assert len(raw) in (PAT, PAT + OWN), len(raw)
    out = bytearray(raw[:8])
    for t in range(8):
        k = raw[8 + t * TRACK:8 + (t + 1) * TRACK]
        out += k[:4]
        for c in range(8):
            out += k[4 + c::8]
    out += raw[LOCKS_AT - 8:LOCKS_AT]
    n = raw[LOCKS_AT - 4] | raw[LOCKS_AT - 3] << 8
    lk = raw[LOCKS_AT:LOCKS_AT + 4 * n]
    assert not any(raw[LOCKS_AT + 4 * n:SC_AT]), "locks past their number"
    for c in range(4):
        out += lk[c::4]
    out += raw[SC_AT:]
    return bytes(out)


def restore(col):
    n = col[LOCKS_AT - 4] | col[LOCKS_AT - 3] << 8
    raw = bytearray(PAT)
    raw[:8] = col[:8]
    for t in range(8):
        k = col[8 + t * TRACK:8 + (t + 1) * TRACK]
        raw[8 + t * TRACK:12 + t * TRACK] = k[:4]
        for c in range(8):
            raw[12 + t * TRACK + c:8 + (t + 1) * TRACK:8] = k[4 + 64 * c:68 + 64 * c]
    raw[LOCKS_AT - 8:LOCKS_AT] = col[LOCKS_AT - 8:LOCKS_AT]
    for c in range(4):
        raw[LOCKS_AT + c:LOCKS_AT + 4 * n:4] = col[LOCKS_AT + c * n:LOCKS_AT + (c + 1) * n]
    rest = col[LOCKS_AT + 4 * n:]
    raw[SC_AT:] = rest
    return bytes(raw)


def gamma(n):
    return 2 * n.bit_length() - 1


def crunch(data, ref=b"", tries=48):
    """the bits; the cheapest way through data, one way kept for each place and kind (after bytes, after a match)"""
    buf, base, end = ref + data, len(ref), len(ref) + len(data)
    heads, prev = {}, [0] * len(buf)
    INF = 1 << 30
    # state: cost, last distance, how it was reached (from, kind, distance, length)
    lit = [(INF, 0, None)] * (end + 1)
    mat = [(INF, 0, None)] * (end + 1)
    mat[base] = (0, 0, None)                 # (begins as after a match, but its first flag is not written: a 0 is known)
    for i in range(len(buf) - 1):
        k = buf[i:i + 2]
        prev[i] = heads.get(k, -1)
        heads[k] = i
    for i in range(base, end):
        cm, dm, _ = mat[i]
        # bytes as they are: from a match, any number of them
        if cm < INF:
            c0 = cm + (1 if i > base else 0)
            for n in range(1, min(end - i, 400) + 1):
                c = c0 + gamma(n) + 8 * n
                if c < lit[i + n][0]:
                    lit[i + n] = (c, dm, (i, "L", 0, n))
                if n > 40 and c > lit[i + n][0] + 24:
                    break
        cl, dl, _ = lit[i]
        for cost, last, kind in ((cl, dl, "l"), (cm, dm, "m")):
            if cost >= INF:
                continue
            if kind == "l" and last and i - last >= 0:          # from as far back as the last
                n = 0
                while i + n < end and buf[i + n] == buf[i + n - last]:
                    n += 1
                for m in _lengths(n):
                    c = cost + 1 + gamma(m)
                    if c < mat[i + m][0]:
                        mat[i + m] = (c, last, (i, "R", last, m))
        cost, src = min((cl, "l"), (cm, "m"))
        if i == base or cost >= INF:
            if i == base:
                cost = INF
            if cost >= INF:
                continue
        # from a new place
        j, k, best = prev[i] if i < len(buf) - 1 else -1, 0, 1
        while j >= 0 and k < tries:
            n = 2
            while i + n < end and buf[i + n] == buf[j + n]:
                n += 1
            if n > best:
                d = i - j
                head = cost + 1 + gamma((d - 1) // 128 + 1) + 7
                for m in _lengths(n):
                    if m < 2:
                        continue
                    c = head + gamma(m - 1)
                    if c < mat[i + m][0]:
                        mat[i + m] = (c, d, (i, "N", d, m, src))
                best = n
            j = prev[j]
            k += 1
    return lit, mat, base, end, buf


def _lengths(n):
    if n <= 24:
        return range(1, n + 1)
    s = set(range(1, 17)) | {n, n - 1, n - 2, n - 3}
    k = 16
    while k <= n:
        s |= {k - 1, k, k + 1}
        k *= 2
    return sorted(m for m in s if 0 < m <= n)


class Bits:
    def __init__(self):
        self.out, self.acc, self.n = bytearray(), 0, 0

    def put(self, v, n):
        for i in range(n - 1, -1, -1):
            self.acc = self.acc << 1 | v >> i & 1
            self.n += 1
            if self.n == 8:
                self.out.append(self.acc)
                self.acc = self.n = 0

    def number(self, v):
        self.put(v, 2 * v.bit_length() - 1)

    def bytes(self):
        if self.n:
            self.put(0, 8 - self.n)
        return bytes(self.out)


def pack(data, ref=b""):
    lit, mat, base, end, buf = crunch(data, ref)
    steps, at, kind = [], end, "l" if lit[end][0] < mat[end][0] else "m"
    while at > base:
        how = (lit if kind == "l" else mat)[at][2]
        steps.append(how)
        at = how[0]
        kind = "m" if how[1] == "L" else "l" if how[1] == "R" else how[4]
    b, after = Bits(), None
    for how in reversed(steps):
        i, k, d, n = how[:4]
        if k == "L":
            if after is not None:
                b.put(0, 1)
            b.number(n)
            for x in buf[i:i + n]:
                b.put(x, 8)
        elif k == "R":
            b.put(0, 1)
            b.number(n)
        else:
            b.put(1, 1)
            b.number((d - 1) // 128 + 1)
            b.put((d - 1) % 128, 7)
            b.number(n - 1)
        after = k
    out = b.bytes()
    assert unpack(out, len(data), ref) == data
    return out


def unpack(z, size, ref=b""):
    at = 0

    def bit():
        nonlocal at
        v = z[at >> 3] >> (7 - (at & 7)) & 1
        at += 1
        return v

    def bits(n):
        v = 0
        for _ in range(n):
            v = v << 1 | bit()
        return v

    def number():
        n = 0
        while not bit():
            n += 1
        return 1 << n | bits(n)
    out, last, raw = bytearray(ref), 0, True
    while len(out) < len(ref) + size:
        if raw:
            for _ in range(number()):
                out.append(bits(8))
            raw = False
            if len(out) >= len(ref) + size:
                break
            new = bit()
        else:
            new = bit()
            if not new:
                raw = True
                continue
        if new:
            last = (number() - 1) * 128 + bits(7) + 1
        n = number() + new
        for _ in range(n):
            out.append(out[-last])
    return bytes(out[len(ref):])


def pieces(files):
    sys.path.insert(0, str(HERE))
    import studio
    import patternfile
    for f in files:
        p = studio.load(HERE / f if not Path(f).exists() else f)
        for q in p.patterns.values():        # (its MASTER, which studio.py turns up by hand, the pattern's own)
            q.own.master = patternfile.Master(**{k: getattr(p.master, k) for k in patternfile.Master.REST})
        yield f, p


def factory():
    """[(style's name, its title, the song, the song's pattern that is the demo)], as factory.json has them"""
    want = json.loads((HERE / "factory.json").read_text())["styles"]
    return [(w["name"], w["title"], p, w["demo"]) for w, (_, p) in zip(want, pieces([w["song"] for w in want]))]


def guess(data, ref):
    """about what pack() would make of it (only to choose the pattern it goes after)"""
    c = zlib.compressobj(9, 8, -15, 9, zdict=ref) if ref else zlib.compressobj(9, 8, -15)
    return len(c.compress(data) + c.flush())


def plan(patterns):
    """[(bytes, reference: -1 none)]: a song's patterns, each after the earlier one it is most like"""
    out = []
    for i, d in enumerate(patterns):
        k = min(range(-1, i), key=lambda k: guess(d, patterns[k] if k >= 0 else b"") + (60 if k < 0 else 0))
        out.append((d, k))
    return out


def _pack(job):
    return pack(*job)


def packed(jobs):
    with multiprocessing.get_context("fork").Pool(min(6, len(jobs))) as pool:
        return pool.map(_pack, jobs)


def fnv(raw):
    """app/demos.c's demo_sum_of: swing, steps and locks, whatever the tempo"""
    n = raw[LOCKS_AT - 4] | raw[LOCKS_AT - 3] << 8
    h = 2166136261 ^ raw[6]
    for b in raw[8:8 + 8 * TRACK] + raw[LOCKS_AT:LOCKS_AT + 4 * n]:
        h = (h ^ b) * 16777619 & 0xFFFFFFFF
    return h ^ n


# ---- the LIVE sets (live.json; app/live_controls.c reads them) ---
TRACK8 = ("VOL", "SEND", "PAN", "TIMBRE", "MORPH", "DRIVE")          # (app/state.c's PF_*: eight tracks each)
WHOLE = {"HALL": 56, "TIME": 57, "ECHO": 58, "FEEDBACK": 59, "MASTER": 60, "WARMTH": 61, "BLEND": 62, "DJ": 63}


def live_place(name):
    if name in WHOLE:
        return WHOLE[name]
    track, what = name.split()
    t = ("S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4").index(track)
    if what in ("CUTOFF", "RES"):
        assert t < 4, name
        return {"CUTOFF": 48, "RES": 52}[what] + t
    return TRACK8.index(what) * 8 + t


def live_value(q, i):
    """what the pattern plays there (app/performance.c, perf_base)"""
    from patternfile import ENGINE_NAMES
    t, o = i % 8, q.own
    if i < 24:
        return getattr(o.mixer[t], ("vol", "send", "pan")[i // 8])
    if i < 40:
        return o.sounds[t].osc[i // 8 - 3]
    if i < 48:
        return o.sounds[t].chr[0] if t < 4 else o.sounds[t].shape[2 if ENGINE_NAMES[o.sounds[t].engine].endswith("KICK") else 1]
    if i < 56:
        return o.sounds[i % 4].flt[i // 4 - 12]
    return ((q.fx.hall, q.fx.hall_time, q.fx.echo, q.fx.feedback) + tuple(o.master.to_bytes()[:3]))[i - 56]


def live_set(q, d):
    """a set's bytes: how many controls the scenes move, each (control, A's offset, B's); how many macro targets, each
    (macro << 6 | control, depth); the four groups' mutes"""
    def offsets(k):
        out = {}
        for n, v in d[k].items():
            i = live_place(n)
            now = live_value(q, i)
            out[i] = int(v[1:]) - now if isinstance(v, str) else v
            assert 0 <= now + out[i] <= 100 or not isinstance(v, str), n
            out[i] = max(-now, min(100 - now, out[i]))
        return out
    a, b = offsets("A"), offsets("B")
    moved = [(i, a.get(i, 0), b.get(i, 0)) for i in sorted({*a, *b}) if a.get(i, 0) != b.get(i, 0)]
    routes = [(k << 6 | live_place(n), v) for k, m in enumerate(("MORPH", "FILTER", "SPACE", "HEAT")) for n, v in d.get(m, {}).items()]
    assert all(len(d.get(m, {})) <= 4 for m in ("MORPH", "FILTER", "SPACE", "HEAT"))
    mutes = [sum(1 << ("S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4").index(t) for t in d[g].split()) for g in ("DRUMS", "BASS", "BREAK", "FULL")]
    return [len(moved), *(v & 255 for m in moved for v in m), len(routes), *(v & 255 for r in routes for v in r), *mutes]


def live_text(styles):
    sets = json.loads((HERE / "live.json").read_text())
    out = [(name, live_set(p.patterns[demo], sets[name])) for name, _, p, demo in styles]
    rows = "".join(f"    {','.join(map(str, z))},   /* {f} */\n" for f, z in out)
    return f"static const uint8_t FACTORY_LIVE[{sum(len(z) for _, z in out)}] = {{   /* a LIVE set for each demo (live.json) */\n{rows}}};"


def laid(styles):
    """(names, bytes, what each goes after, songs): the demos first, then each song's other patterns; a song: the first of
    those, how many, its rows by piece"""
    names, raws, refs, songs = [], [], [], []
    for name, title, p, demo in styles:
        assert demo in p.patterns and p.song, name
        names.append(f"{name}, {title}: the demo, its song's pattern {demo}")
        raws.append(p.patterns[demo].to_bytes())
        refs.append(-1)
    for k, (name, title, p, demo) in enumerate(styles):
        rest = [n for n in sorted(p.patterns) if n != demo]
        first, at = len(raws), {demo: k} | {n: len(raws) + i for i, n in enumerate(rest)}
        its = [raws[k]] + [p.patterns[n].to_bytes() for n in rest]
        assert len(its) <= 16 and len(p.song.rows) <= 64, name
        for n, (d, r) in list(zip([demo] + rest, plan([columns(b) for b in its])))[1:]:
            names.append(f"{name}: its song's pattern {n}")
            refs.append(k if r <= 0 else first + r - 1)
        raws += its[1:]
        songs.append((first, len(rest), [(at[r.pattern], r.repeats, r._mute) for r in p.song.rows],
                      round(p.song.seconds(p.patterns)), int(p.song.at_end == "STOP")))
    return names, raws, refs, songs


def make():
    """the header's text"""
    styles = factory()
    names, raws, refs, songs = laid(styles)
    demos = len(styles)
    assert all(len(r) == PAT + OWN for r in raws) and len(set(map(fnv, raws))) == len(raws)
    cols = [columns(r) for r in raws]
    z = packed([(c, cols[k] if k >= 0 else b"") for c, k in zip(cols, refs)])
    out = ["/* Made by terykons/music/pack.py from the songs in terykons/music/factory.json: do not edit, compose. */",
           f"#define DEMOS {demos}u                             /* the styles: a demo each, and a song it is a pattern of */",
           f"#define FACTORY_N {len(raws)}u                        /* the demos, then each song's other patterns */",
           f"static const char *const DEMO_NAME[DEMOS] = {{{', '.join(json.dumps(n) for n, *_ in styles)}}};",
           f"static const char *const DEMO_SHOWS[DEMOS] = {{{', '.join(json.dumps(t) for _, t, *_ in styles)}}};",
           "typedef struct {", "    uint16_t at;                         /* its bits in FACTORY_BITS */",
           "    int8_t after;                        /* the one it is told from (in the flash by then), -1 none */",
           "    uint32_t sum, crc;                   /* demo_sum_of it; all its bytes' CRC-32 */", "} factory_t;",
           "static const factory_t FACTORY[FACTORY_N] = {"]
    at = 0
    for n, r, k, b in zip(names, raws, refs, z):
        out.append(f"    {{{at}u, {k}, 0x{fnv(r):08X}u, 0x{zlib.crc32(r):08X}u}},   /* {n}: {len(b)} bytes */")
        at += len(b)
    assert at < 65536
    all_ = b"".join(z)
    pad = next(k for k in range(256) if flash_right(region(all_, k)))
    out += ["};", f"#define FACTORY_LEN {at}u                    /* their bits, all of them, and the CRC-32 of those */",
            f"#define FACTORY_CRC 0x{zlib.crc32(all_):08X}u",
            f"#define FACTORY_PAD {pad}u                        /* bytes before them in the flash (pack.py, flash_right) */"]
    bits = ["/* Made by terykons/music/pack.py from the songs in terykons/music/factory.json: do not edit, compose.",
            " * The simulator's and the browser's; an FM-1 has them in the flash beside the image (fm1.toml extras). */",
            f"static const uint8_t FACTORY_BITS[{at}] = {{"]
    bits += ["    " + ",".join(map(str, all_[i:i + 32])) + "," for i in range(0, at, 32)] + ["};"]
    out += ["typedef struct {", "    uint8_t first, n;                    /* its patterns but the demo */",
            "    uint8_t row, rows, stop;             /* in FACTORY_ROWS; at its end: stop */",
            "    uint16_t seconds;", "} factory_song_t;", "static const factory_song_t FACTORY_SONG[DEMOS] = {"]
    k = 0
    for (first, n, rows, seconds, stop), (name, *_) in zip(songs, styles):
        out.append(f"    {{{first}, {n}, {k}, {len(rows)}, {stop}, {seconds}}},   /* {name} */")
        k += len(rows)
    out += ["};", f"static const song_row_t FACTORY_ROWS[{k}] = {{   /* (pattern: the piece) */"]
    out += ["    " + " ".join(f"{{{a}, {b}, 0x{c:02X}}}," for a, b, c in rows) for _, _, rows, _, _ in songs] + ["};"]
    out.append(live_text(styles))
    return "\n".join(out) + "\n", "\n".join(bits) + "\n", at


def region(bits, pad):
    """the sectors they take in the flash; what is over, erased"""
    raw = b"\xff" * pad + bits
    return raw + b"\xff" * (-len(raw) % SECTOR)


def flash_right(raw):
    """no sector reads as an update's record ("AT" 0xF06 bytes in), which the update loader would strike out"""
    return all(raw[s + 0xF06:s + 0xF08] != b"AT" for s in range(0, len(raw), SECTOR))


def saved():
    """(the bits, the bytes before them) as the two files have them"""
    text = OUT.read_text()
    bits = bytes(map(int, re.search(r"FACTORY_BITS\[\d+\] = \{([^}]*)\}", BITS.read_text()).group(1).replace("\n", "").strip().strip(",").split(",")))
    n, crc, pad = (int(re.search(rf"#define FACTORY_{k} (\w+?)u", text).group(1), 0) for k in ("LEN", "CRC", "PAD"))
    if len(bits) != n or zlib.crc32(bits) != crc or not flash_right(region(bits, pad)):
        raise SystemExit(f"{BITS.name} is not {OUT.name}'s: python3 terykons/music/pack.py write")
    return bits, pad


def places():
    """where the package puts them (fm1.toml) is where the app looks (app/demos.c)"""
    put = re.search(r'^extras = \["\{gen\}/factory_music\.bin@(0x[0-9A-Fa-f]+)"\]', (HERE.parent / "fm1.toml").read_text(), re.M)
    look = re.search(r"^#define MUSIC_LO (0x[0-9A-Fa-f]+)u", (HERE.parent / "app" / "demos.c").read_text(), re.M)
    if not put or not look or int(put.group(1), 16) != int(look.group(1), 16):
        raise SystemExit("fm1.toml's extras and app/demos.c's MUSIC_LO: not the same place")


def check():
    """factory_packed.h and factory_bits.h unpacked against the pieces (the packing itself may change: what comes out may
    not)"""
    places()
    text = OUT.read_text()
    its = [(int(a), int(k), int(s, 16), int(c, 16)) for a, k, s, c in
           re.findall(r"^    \{(\d+)u, (-?\d+), 0x(\w+)u, 0x(\w+)u\},", text, re.M)]
    bits, _ = saved()
    styles = factory()
    names, raws, _, songs = laid(styles)
    cols = [columns(r) for r in raws]
    if len(its) != len(raws):
        raise SystemExit(f"{OUT.name}: {len(its)} patterns, the songs have {len(raws)}")
    for name, (at, after, s, c), raw, col in zip(names, its, raws, cols):
        if unpack(bits[at:], len(col), cols[after] if after >= 0 else b"") != col or restore(col) != raw or s != fnv(raw) or c != zlib.crc32(raw):
            raise SystemExit(f"{OUT.name}: {name} is not what its piece gives: python3 terykons/music/pack.py write")
    if live_text(styles) not in text or any(" ".join(f"{{{a}, {b}, 0x{c:02X}}}," for a, b, c in s[2]) not in text for s in songs):
        raise SystemExit(f"{OUT.name}: its LIVE sets or rows are not live.json's, the songs': python3 terykons/music/pack.py write")
    print(f"{OUT.name}: {len(styles)} songs, {len(raws)} patterns, {len(styles)} LIVE sets, each what its piece gives")


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("what", choices=("size", "write", "check", "region"))
    a.add_argument("files", nargs="*")
    o = a.parse_args()
    if o.what == "size":
        for f, p in pieces(o.files):
            cols = [columns(p.patterns[n].to_bytes()) for n in sorted(p.patterns)]
            its = plan(cols)
            z = packed([(d, cols[k] if k >= 0 else b"") for d, k in its])
            print(f"{f}: {sum(map(len, z))} bytes: " + ", ".join(f"{len(b)}" + (f" (after {k + 1})" if k >= 0 else "") for b, (_, k) in zip(z, its)))
        return
    if o.what == "write":
        text, bits, n = make()
        OUT.write_text(text)
        BITS.write_text(bits)
        print(f"{OUT.name}, {BITS.name}: {n} bytes of music")
    elif o.what == "region":
        Path(o.files[0]).write_bytes(region(*saved()))
    else:
        check()


if __name__ == "__main__":
    main()
