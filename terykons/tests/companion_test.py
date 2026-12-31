#!/usr/bin/env python3
"""(0.46) Terykons' files over fm1-base's companion services (files.c), in the host simulator through
base/tools/fm1_companion.py, as the site's companion page and the tool use them: the list; a pattern, a sound and the
settings read; a pattern copied to another number (a librarian), the one on screen loaded again, one emptied (none
found after a restart either); a sound copied; damaged or wrong files refused, the old ones kept; nothing written while
playing; the settings in, the restart with them; a whole backup put back after everything changed.
    .venv/bin/python terykons/tests/companion_test.py [OUTDIR]   (after tools/build.py terykons --host)"""
import struct
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "base" / "tools"))
C = __import__("fm1_companion")
HOST = ROOT / "terykons" / "build" / "host" / "terykons_host"
fails = 0


def check(what, ok, got=""):
    global fails
    print(f"  {'ok  ' if ok else 'FAIL'} {what}" + (f": {got}" if not ok and got != "" else ""))
    fails += not ok


BTN = ["FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"]
ENC = ["SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"]
held = 0


def script(link, *lines):
    """script lines as a script has them (tap, press, release, key K VEL / up, turn, wait, expect), in --serve's
    verbs (buttons MASK, key K VEL, turn ROLE N, run MS, expect); an expect's own result checked"""
    global held
    for line in lines:
        w = line.split()
        if w[0] == "tap":
            b = 1 << BTN.index(w[1])
            link.cmd(f"buttons {held | b}")
            link.run(60)
            link.cmd(f"buttons {held}")
            link.run(10)
        elif w[0] in ("press", "release"):
            b = 1 << BTN.index(w[1])
            held = held | b if w[0] == "press" else held & ~b
            link.cmd(f"buttons {held}")
        elif w[0] == "key":
            link.cmd(f"key {w[1]} {0 if w[2] == 'up' else w[3] if w[2] == 'down' else w[2]}")
        elif w[0] == "turn":
            link.cmd(f"turn {ENC.index(w[1])} {w[2]}")
        elif w[0] == "wait":
            link.run(int(w[1]))
        else:
            out = link.cmd(line)
            check(line, bool(out) and out[-1].startswith("  ok"), out[-1] if out else "")


def refused(fn, code):
    try:
        fn()
    except C.CompanionError as e:
        return e.code == code
    return False


def staged(out):
    """(1.16) the song's row chosen, its pattern 2 readied for PLAY; the computer writes another pattern 2: PLAY plays that"""
    out.mkdir(parents=True, exist_ok=True)
    link = C.ServeLink([str(HOST), "--serve", str(out)])
    link.run(700)
    c = C.Client(link, tries=1)
    c.hello()
    script(link, "tap SEQ", "wait 30", "key 0 down 100", "wait 30", "key 0 up", "wait 30", "tap SEQ", "wait 30", "tap SAVE",
           "wait 400", "expect pattern_dirty 0")
    one = c.read(0)
    c.write(1, one)
    script(link, *["tap HOME", "wait 60"] * 4, "expect page 38", "key 2 down 100", "wait 30", "key 2 up", "wait 60",
           "turn SELECT -1", "wait 300", "expect pattern_next 1")
    two = bytearray(one)
    two[8 + 4 + 8 * 2] = 1                   # (S1's third step on)
    c.write(1, bytes(two))
    # a sound and the settings come in through the room of the pattern readied: both whole, and the pattern as it was
    script(link, "press SAVE", "wait 600", "key 0 down 100", "wait 60", "key 0 up", "wait 60", "release SAVE", "wait 600")
    snd = c.read(16)
    check("a sound saved", len(snd) > 0)
    c.write(17, snd)
    check("a sound written with a pattern readied, read back", c.read(17) == snd)
    script(link, "wait 200", "tap PLAY", "wait 400", "expect pattern 1", "expect step0 1", "expect step2 1")
    # a file begun and never finished (its page closed), the files listed meanwhile: PLAY starts the song's row all the same
    script(link, "tap PLAY", "wait 300", "turn SELECT -1", "wait 300", "key 0 down 100", "wait 30", "key 0 up", "wait 60",
           "wait 300", "expect seq_playing 0", "expect pattern 1", "expect pattern_next 0")
    c.file_op(C.OP_BEGIN, 17, struct.pack("<II", len(snd), 1))
    script(link, "tap PLAY", "wait 400", "expect seq_playing 1", "expect pattern 0")
    link.close()


def main(out):
    link = C.ServeLink([str(HOST), "--serve", str(out)])
    link.run(700)
    c = C.Client(link, tries=1)
    h = c.hello()
    check("files in the services", "files" in h["services"], h["services"])
    check("name, and the site among the tags", h["name"] == "TERYKONS" and "site" in h["extras"], (h["name"], h["extras"]))
    fs = c.files()
    names = [f["name"] for f in fs]
    check("82 files: pattern01..16, preset01..64, song, settings last",
          names == [f"pattern{n:02}" for n in range(1, 17)] + [f"preset{n:02}" for n in range(1, 65)] + ["song", "settings"],
          names[:3] + names[-3:])
    check("kinds and room", (fs[0]["kind"], fs[0]["room"], fs[16]["kind"], fs[80]["kind"], fs[80]["room"], fs[81]["kind"]) ==
          ("pattern", 7936, "preset", "project", 200, "settings"), (fs[0], fs[16], fs[80], fs[81]))
    check("a first start: no pattern, no sound, no song saved", all(f["size"] == 0 for f in fs[:81]))
    P = lambda n: n - 1                      # (the files' indices)
    U = lambda n: 15 + n
    SONG, S = 80, 81

    # pattern 1: steps 1 and 5, saved; a sound saved into user slot 1 (SAVE held, the first white key)
    script(link, "tap SEQ", "wait 30", "key 0 down 100 0", "wait 30", "key 0 up", "key 7 down 100 0", "wait 30",
           "key 7 up", "wait 30", "tap SEQ", "wait 30", "tap SAVE", "wait 300", "expect pattern_dirty 0",
           "expect patterns_used 1")
    script(link, "turn K1 7", "wait 30", "tap SEQ", "wait 30", "press SAVE", "wait 400", "key 0 down 100 0", "wait 30",
           "release SAVE", "wait 30", "key 0 up", "wait 300", "expect preset_dirty 0", "tap SEQ",
           "wait 30")
    fs = c.files()
    check("pattern01 and preset01 there now", (fs[P(1)]["size"], fs[U(1)]["size"]) == (6240, fs[U(1)]["room"]),
          (fs[P(1)]["size"], fs[U(1)]["size"]))
    pat1 = c.read(P(1))
    check("pattern01 read whole, its CRC-32 as the FM-1 sums it", c.sum(P(1)) == (6240, zlib.crc32(pat1)))
    c.write(P(6), pat1[:6192])
    check("0.67 patterns still import", c.read(P(6)) == pat1[:6192])
    c.delete(P(6))
    snd1 = c.read(U(1))
    sets = c.read(S)
    check("the settings read (1764 bytes)", len(sets) == 1764, len(sets))

    # a librarian: pattern 1 as pattern 5, sound 1 as sound 10
    c.write(P(5), pat1)
    check("pattern05 written, read back", c.read(P(5)) == pat1)
    script(link, "expect patterns_used 17")
    c.write(U(10), snd1)
    check("preset10 written, read back", c.read(U(10)) == snd1)

    # the one on screen replaced: its unsaved edits gone, the steps as sent
    script(link, "tap SEQ", "wait 30", "key 4 down 100 0", "wait 30", "key 4 up", "wait 30", "tap SEQ", "wait 30",
           "expect step2 1", "expect pattern_dirty 1")
    script(link, "press HOME", "wait 60", "tap REC", "wait 30", "tap REC", "wait 30", "release HOME", "wait 30",
           "expect step2 0", "expect undo 0")   # (emptied: UNDO would bring its steps back)
    c.write(P(1), c.read(P(5)))
    script(link, "expect step2 0", "expect step0 1", "expect pattern_dirty 0", "expect undo -1")   # (1.6.1: not over it)

    # (1.3) a pattern with its own sounds and mixer: they are in its file, after the pattern, and go where it goes
    script(link, "tap HOME", "wait 30", "tap HOME", "wait 30", "expect tab 2", "turn K1 1", "turn K2 1", "wait 30",
           "turn ALGO 3", "wait 30", "tap SEL", "wait 30", "turn K1 -40", "wait 30", "expect vol 60",
           "expect song_vol 100", "tap SAVE", "wait 700", "expect pattern_dirty 0", "expect own_parts 3")
    own = c.read(P(1))
    check("its file is longer by its own part", 6240 < len(own) <= 7936, len(own))
    check("its sum is of the whole file", c.sum(P(1)) == (len(own), zlib.crc32(own)))
    check("the settings are the song's", c.read(S)[:4] == sets[:4])
    c.write(P(7), own)
    check("pattern07 written, read back whole", c.read(P(7)) == own)
    script(link, "press HOME", "wait 30", "key 11 down 100 0", "wait 30", "key 11 up", "release HOME", "wait 400",
           "expect pattern 6", "expect own_parts 3", "expect vol 60", "expect song_vol 100", "expect engine 5")
    torn = bytearray(own)
    torn[6240 + 40] = 250                    # (a value past its range: the pattern plays, with the song's)
    c.write(P(7), bytes(torn))
    script(link, "wait 60", "expect own_parts 0", "expect vol 100", "expect engine 0", "expect step0 1")
    check("one longer than the room refused", refused(lambda: c.write(P(8), own + bytes(7937 - len(own))), "too-big") or
          c.files()[P(8)]["size"] == 0)
    script(link, "press HOME", "wait 30", "key 0 down 100 0", "wait 30", "key 0 up", "release HOME", "wait 400",
           "expect pattern 0", "expect own_parts 3", "expect vol 60")
    c.write(P(1), pat1)                      # (one without, on the one on screen: the song's again)
    script(link, "wait 60", "expect own_parts 0", "expect vol 100", "expect engine 0", "expect pattern_dirty 0")
    c.delete(P(7))

    # refused: a wrong CRC-32, a damaged pattern (its magic), a sound out of range, too big; the old ones kept
    st, _ = c.file_op(C.OP_BEGIN, P(5), struct.pack("<II", 6240, 0x12345678))
    for off in range(0, 6240, 512):
        c.file_op(C.OP_DATA, P(5), struct.pack("<I", off) + pat1[off:off + 512])
    st3, _ = c.file_op(C.OP_COMMIT, P(5))
    check("a wrong CRC-32: refused at commit", st3 == 5, st3)
    bad = bytearray(pat1)
    bad[0] ^= 0x55
    check("a damaged pattern refused (the flash's status)", refused(lambda: c.write(P(5), bytes(bad)), "failed"))
    badsnd = bytearray(snd1)
    badsnd[0] = 0xEE
    check("a sound with no such engine refused", refused(lambda: c.write(U(10), bytes(badsnd)), "failed"))
    check("the old pattern05 and preset10 still", c.read(P(5)) == pat1 and c.read(U(10)) == snd1)
    check("a pattern of another size refused", refused(lambda: c.write(P(6), pat1[:5000]), "failed"))

    # nothing written while playing; reads go on
    script(link, "tap PLAY", "wait 100")
    check("playing: a write refused (busy)", refused(lambda: c.write(P(6), pat1), "busy"))
    check("playing: a delete refused (busy)", refused(lambda: c.delete(P(5)), "busy"))
    check("playing: reads go on", c.read(P(5)) == pat1)
    script(link, "tap PLAY", "wait 300")

    # pattern 5 emptied: none found after a restart either (its older copies' headers erased too)
    c.write(P(5), pat1)                      # (a second copy of 5 in the bank)
    c.delete(P(5))
    check("pattern05 deleted: empty", c.files()[P(5)]["size"] == 0 and c.read(P(5)) == b"")
    script(link, "expect patterns_used 1")

    # (1.16) deleted: the patterns' list knows (its mark of sounds of its own stayed)
    c.write(P(5), own)
    script(link, "wait 50", "expect patterns_own 16")
    c.delete(P(5))
    script(link, "wait 50", "expect patterns_own 0")
    # (1.5) the song: read as saved, a damaged one refused, written back (a restart keeps it), deleted
    song = bytearray(struct.pack("<4sBB2x", b"SNG1", 2, 1) + bytes((0, 4, 0, 8, 2, 0x81)) + bytes(186))
    c.write(SONG, bytes(song))
    check("the song written, read back", c.read(SONG) == bytes(song) and c.files()[SONG]["size"] == 200)
    script(link, "expect song_n 2", "expect song_stop 1", "expect song_pat1 8", "expect song_reps1 2",
           "expect song_mute1 129", "expect song_dirty 0")
    for at, v in ((4, 65), (5, 2), (8, 16), (9, 0), (9, 33), (0, 0)):
        bad = bytearray(song)
        bad[at] = v
        check(f"a song with byte {at} = {v} refused", refused(lambda: c.write(SONG, bytes(bad)), "failed"))
    check("the old song still", c.read(SONG) == bytes(song))
    c.delete(SONG)
    check("the song deleted: none", c.read(SONG) == b"")
    script(link, "expect song_n 0")
    c.write(SONG, bytes(song))

    # the whole backup, then everything changed, then the backup put back (as the page does: only what changed)
    backup = {i: c.read(i) for i, f in enumerate(c.files()) if f["size"]}
    c.write(P(9), pat1)
    c.delete(P(1))
    c.write(SONG, bytes(song[:4]) + b"\x01" + bytes(song[5:]))
    snd2 = bytearray(snd1)
    snd2[1] = (snd2[1] + 10) % 100           # (OSC's first knob)
    c.write(U(1), bytes(snd2))
    for i, data in backup.items():
        size, crc = c.sum(i)
        if (size, crc) != (len(data), zlib.crc32(data)):
            c.write(i, data)
    for i in range(80):                       # (files the backup had empty: patterns deleted)
        if i not in backup and c.files()[i]["size"] and i < 16:
            c.delete(i)
    after = {i: c.read(i) for i, f in enumerate(c.files()) if f["size"]}
    check("put back: every file as in the backup", after == backup, sorted(set(after) ^ set(backup)))

    # the settings in: the tempo of the backup's settings changed to 133, then the restart once the computer is quiet
    s = bytearray(sets)
    struct.pack_into("<H", s, 72, 133)
    damaged = bytearray(s)
    damaged[0] ^= 1
    check("settings with a wrong magic refused", refused(lambda: c.write(S, bytes(damaged)), "failed"))
    c.write(S, bytes(s))
    script(link, "wait 1000")
    check("not before the computer is quiet: no restart yet", link.cmd("expect seq_bpm 133")[-1].startswith("FAIL"))
    script(link, "wait 3000", "wait 700", "expect seq_bpm 133")
    check("the settings read back as sent", c.read(S) == bytes(s))
    fs = c.files()
    check("after the restart: pattern05 still empty", fs[P(5)]["size"] == 0, fs[P(5)])
    diff = [fs[i]["name"] for i, d in backup.items() if i != S and c.read(i) != d]
    check("after the restart: the patterns and sounds as put back", not diff, diff)
    script(link, "expect song_n 2", "expect song_pat1 8")
    link.close()
    staged(Path(out) / "staged")
    print(f"companion_test: {'all ok' if not fails else f'{fails} FAILED'}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(Path(sys.argv[1]) if len(sys.argv) > 1 else Path(tempfile.mkdtemp())))
