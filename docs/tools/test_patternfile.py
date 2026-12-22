#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""patternfile.py against the firmware's own simulator: python3 docs/tools/test_patternfile.py
(TERYKONS_HOST: the simulator, else terykons/build/host/terykons_host; without one only the file tests run.)"""
import gzip
import random
import sys
import tempfile
import unittest
import wave
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import patternfile as pf
from patternfile import ALL, FlashImage, FormatError, Fx, Mix, Own, Pattern, Row, Song, Sound

try:
    pf.host()
    HOST = True
except FileNotFoundError as e:
    print(e)
    HOST = False


def composed():
    """one of everything a pattern can hold"""
    p = Pattern(bpm=126, swing=54, fx=Fx(hall=21, echo=17, echo_time="1/8.", quality="CLEAN TAPE"))
    s1 = p["S1"]
    s1.play(0, "C3 Eb3 G3 Bb3", vel=110, len=6, cutoff=40, flt_type="ACID", curve="EXP")
    s1.play(8, 60, cutoff=80, slide=4, micro=-20)
    s1.length, s1.swing, s1.speed = 32, 60, "1/8"
    s1.sidechain = {"source": "D1", "depth": 60, "ratio": 8}
    p["S2"].sound("VA VCF", "CLUB").line("0..0..C--.03..7.", root="C1", vel=118).ramp("cutoff", 20, 80).lock_all(vol=90)
    d = p["D1"].sound("KICK", "INDUSTRIAL").hits("X...X...X...X..o")
    d.lock(4, tune=60, decay=30, punch=70, click=10)
    d.step[12].cond, d.step[12].ratchet, d.step[15].cond = "1:2", 3, "FILL"
    p["D3"].sound("HI-HAT", "CLUB").hits("x.x.x.x.x.x.x.x.")
    p["D3"].sound("HI-HAT", "CLUB OPEN", step=14)
    return p


def owned():
    p = Pattern(bpm=100)
    sounds = [pf.factory(e, "WARM") for e in ("CHORDS", "FM 2-OP", "WAVETABLE", "STRING")] + \
             [pf.factory(e, "CLUB", drum=True) for e in ("KICK", "SNARE", "HI-HAT")] + [pf.factory("HI-HAT", "CLUB OPEN")]
    sounds[0].arp("UP", octaves=2, rate="1/16", gate=60)
    p.own = Own(sounds=sounds, voices=[2, 1, 1, 0], mixer=[Mix(vol=70 + t, pan=10 * t) for t in range(8)])
    p["S1"].play(0, "C3 E3 G3", len=8)
    p["D1"].hits("X...X...X...X...")
    return p


class Files(unittest.TestCase):
    def same(self, d):
        self.assertEqual(Pattern.parse(d).to_bytes(), d)

    def test_round_trip(self):
        for p in (Pattern(), composed(), owned()):
            self.same(p.to_bytes())
            self.assertEqual(p.copy().to_bytes(), p.to_bytes())
        self.assertEqual(len(composed().to_bytes()), 6240)
        self.assertEqual(len(owned().to_bytes()), 7885)
        p, m = owned(), pf.Master(drive=30, glue=40, low=1.5, high=-2, freq=20)
        for own in (Own(master=m), Own(sounds=p.own.sounds, mixer=p.own.mixer, master=m)):
            p.own = own
            self.same(p.to_bytes())
            self.assertEqual(len(p.to_bytes()), 7897)
            self.assertEqual(Pattern.parse(p.to_bytes()).own.master.__dict__, m.__dict__)

    def test_every_byte_kept(self):
        """whatever is in the bytes no value is kept in: reserved ones, notes past a chord, locks past the last, tails"""
        rnd = random.Random(1)
        d = bytearray(composed().to_bytes())
        n = len(composed().locks)
        d[7] |= 0xF0                                         # flags of a later version
        for t in range(8):
            d[8 + t * 516 + 2:8 + t * 516 + 4] = rnd.randbytes(2)
            for i in range(64):
                at = 8 + t * 516 + 4 + 8 * i
                d[at + 2 + d[at + 1]:at + 6] = rnd.randbytes(4 - d[at + 1])
        d[4144 + 4 * n:6192] = rnd.randbytes(6192 - 4144 - 4 * n)
        self.same(bytes(d))
        o = bytearray(owned().to_bytes())
        self.same(bytes(o) + rnd.randbytes(51))              # a later version's end of the own part
        self.same(bytes(d) + rnd.randbytes(300))             # an own part this Terykons could not read
        o[6240 + 2:6240 + 4] = b"\x12\x34"
        self.same(bytes(o))
        o[6240 + 1] = 2                                      # a mixer alone: the sounds' bytes as they were
        self.same(bytes(o))
        self.assertIsNone(Pattern.parse(bytes(o)).own.sounds)
        for size in (4140, 6192):                            # as older versions saved them
            self.same(bytes(d[:size]))

    def test_older_versions(self):
        """what eleven versions from 0.45 on saved (terykons/tests/migrate) comes back the same"""
        n = 0
        for f in sorted((pf.ROOT / "terykons/tests/migrate").glob("v*.img.gz")):
            img = FlashImage(gzip.decompress(f.read_bytes()))
            for k, p in img.patterns().items():
                self.assertEqual(p.to_bytes(), img.pattern_bytes(k), f"{f.name} pattern {k}")
                n += 1
        self.assertGreater(n, 0)

    def test_old_ones_grow(self):
        p = Pattern.parse(Pattern().to_bytes()[:4140])
        p["S1"].play(0, "C4", cutoff=30)
        self.assertEqual(len(p.to_bytes()), 6192)
        p["S1"].sidechain = {"source": "D1"}
        self.assertEqual(len(p.to_bytes()), 6240)

    def test_values(self):
        p = Pattern.parse(composed().to_bytes())
        s = p["S1"]
        self.assertEqual((s.length, s.swing, s.speed, s.step[0].notes), (32, 60, "1/8", [48, 51, 55, 58]))
        self.assertEqual((s.step[8].micro, s.step[8].slide, s.step[8].cond, s.step[8].ratchet), (-20, 4, None, 1))
        self.assertEqual(s.locks(0), {"cutoff": 40, "flt_type": 4, "curve": 1})
        self.assertEqual(s.sidechain["source"], "D1")
        self.assertEqual((p["D1"].step[12].cond, p["D1"].step[12].ratchet), ("1:2", 3))
        self.assertEqual(p["D1"].locks(4), {"tune": 60, "morph": 30, "shape0": 70, "click": 10})
        self.assertEqual(p["S2"].locks(ALL), {"sound": ("VA VCF", 69), "vol": 90})
        self.assertEqual((p.bpm, p.own_tempo, p.fx.hall, p.fx.quality), (126, True, 21, 2))
        self.assertEqual(p.bars(), 4)                        # (32 steps of an 8th)
        p["S1"].step[8].micro = 0
        p["S1"].step[8].slide = 0
        self.assertNotIn((0, 8, "cond"), p.locks)
        self.assertNotIn((0, 8, "slide"), p.locks)

    def test_refused(self):
        p = Pattern()
        for bad in (lambda: p["S1"].lock(0, tune=3), lambda: p["D1"].lock(0, cutoff=3), lambda: p["S1"].lock(0, vol=101),
                    lambda: p["D1"].sound("CHORDS"), lambda: p["S1"].play(0, "H3"), lambda: p["S1"].play(0, [1, 2, 3, 4, 5, 6]),
                    lambda: p["S1"].lock(0, sound=("KICK", "CLUB OPEN")), lambda: Fx(hal=3), lambda: Pattern(bpm=20).to_bytes(),
                    lambda: Pattern.parse(b"x" * 6240), lambda: Song([Row(17)]).to_bytes(), lambda: Song([Row(1, 33)]).to_bytes(),
                    lambda: Pattern(own=Own(sounds=[Sound()] * 8)).to_bytes(),
                    lambda: Pattern(own=Own(mixer=[Mix(vol=120)] * 8)).to_bytes()):
            with self.assertRaises(FormatError):
                bad()

    def test_song(self):
        s = Song([Row(1, 4, "D1 D2"), Row(16, 32), Row(2)], "STOP")
        d = s.to_bytes()
        self.assertEqual(len(d), 200)
        t = Song.parse(d)
        self.assertEqual((t.rows[0].mute, t.rows[1].pattern, t.at_end), (["D1", "D2"], 16, "STOP"))
        b = bytearray(d)
        b[6:8], b[17:] = b"\1\2", random.Random(2).randbytes(200 - 17)
        self.assertEqual(Song.parse(bytes(b)).to_bytes(), bytes(b))

    def test_image(self):
        img = FlashImage()
        a, b, s = composed(), owned(), Song([Row(1), Row(2, 3)])
        img.put_pattern(1, a)
        img.put_pattern(2, a)
        img.put_pattern(2, b)
        img.put_song(Song())
        img.put_song(s)
        self.assertEqual(img.pattern_bytes(1), a.to_bytes())
        self.assertEqual(img.pattern_bytes(2), b.to_bytes())
        self.assertEqual(sorted(img.patterns()), [1, 2])
        self.assertEqual(img.song().to_bytes(), s.to_bytes())


def frames(path):
    with wave.open(str(path)) as w:
        return w.readframes(w.getnframes())


@unittest.skipUnless(HOST, "no simulator")
class Simulator(unittest.TestCase):
    def run_sim(self, image, script, out=None):
        rc, text = pf.simulate(image, script, out)
        self.assertEqual(rc, 0, text)
        return text

    def test_the_firmwares_own(self):
        """patterns the firmware wrote (its six demos, everything of their own; a song) come back the same"""
        with tempfile.TemporaryDirectory() as t:
            self.run_sim(FlashImage(), "demos_new 1\npower\nwait 1500\nexpect bank_live 6\nflash_dump out:demos.bin\n", t)
            img = FlashImage.load(Path(t) / "demos.bin")
            self.assertEqual(sorted(img.patterns()), [1, 2, 3, 4, 5, 6])
            for n, p in img.patterns().items():
                self.assertEqual(p.to_bytes(), img.pattern_bytes(n))
                self.assertTrue(p.own_tempo and p.fx)
            self.run_sim(img, "wait 600\ntap HOME\ntap HOME\nwait 60\nturn K1 1\nturn K2 1\nwait 60\nexpect own_parts 31\n"
                              "tap SAVE\nwait 1500\n" + pf.SONG_PAGE.replace("tap HOME\ntap HOME\ntap HOME", "tap HOME") +
                         "key 4 down 100 0\nwait 30\nkey 4 up\nwait 30\nkey 0 down 100 0\nwait 30\nkey 0 up\nwait 30\n"
                         "tap SAVE\nwait 300\nflash_dump out:own.bin\n", t)
            img = FlashImage.load(Path(t) / "own.bin")
            d = img.pattern_bytes(1)
            self.assertEqual(len(d), 7897)               # (1.7: a demo has everything of its own, MASTER too)
            p = Pattern.parse(d)
            self.assertEqual(p.to_bytes(), d)
            was = FlashImage.load(Path(t) / "demos.bin").patterns()[1]
            self.assertEqual([s.engine for s in p.own.sounds], [s.engine for s in was.own.sounds])
            self.assertEqual(p.own.master.to_bytes(), was.own.master.to_bytes())
            self.assertEqual([r.pattern for r in img.song().rows], [3, 1])

    def test_composed_plays(self):
        """what is written here is what the firmware has: the pattern's values, its notes heard"""
        with tempfile.TemporaryDirectory() as t:
            wav = Path(t) / "c.wav"
            p = composed()
            pf.play({1: p}, seconds=6, wav=wav, more=(
                f"expect locks {len(p.locks)}\nexpect bpm 126\nexpect fx0 21\nexpect own_parts 12\nexpect seq_playing 1\n"
                "expect pattern 0\nexpect seq_hits >1\n"))
            pcm = frames(wav)
            self.assertGreater(max(abs(int.from_bytes(pcm[i:i + 2], "little", signed=True)) for i in range(0, len(pcm), 2)),
                               1000)

    def test_own_plays(self):
        pf.play({3: owned(), 1: Pattern()}, seconds=0.1, more="press HOME\nkey 4 down 100 0\nwait 30\nkey 4 up\n"
                "release HOME\nwait 2500\nexpect pattern 2\nexpect own_parts 11\nexpect vol 70\nexpect bpm 100\n"
                "expect engine 7\nexpect seq_hits >0\n")

    def test_own_master_plays(self):
        """(1.7) MASTER, GLUE and EQ of its own, alone and with the rest; the next pattern has the song's"""
        p = composed()
        p.own = Own(master=pf.Master(drive=30, glue=40, low=1.5, high=-2, freq=20))
        go = "press HOME\nkey {0} down 100 0\nwait 30\nkey {0} up\nrelease HOME\nwait 9000\n"
        pf.play({1: p, 3: Pattern()}, seconds=0.1, more="expect own_parts 28\nexpect master.0 30\nexpect master.3 40\n"
                "expect master.7 27\nexpect master.9 20\nexpect master.10 20\nexpect song_master.0 0\n" + go.format(4) +
                "expect pattern 2\nexpect own_parts 0\nexpect master.0 0\nexpect master.7 24\n")

    def test_factory_is_the_firmwares(self):
        """factory()'s 96 sounds byte for byte as the firmware puts them on a track (each chosen with PRESET, saved with
        the pattern as its own)"""
        got = {}
        for track, turns in (("S1", 168), ("D1", 60)):
            with tempfile.TemporaryDirectory() as t:
                self.run_sim(FlashImage(), f"wait 600\nturn SELECT {pf.track_id(track)}\nwait 30\ntap HOME\ntap HOME\nwait 60\n"
                             "turn K1 1\nwait 60\nexpect own_parts 1\n" + "".join(
                                 f"turn PRESET 1\nwait 40\ntap SAVE\nwait 700\nflash_dump out:{i}.bin\n" for i in range(turns)), t)
                for i in range(turns):
                    own = FlashImage.load(Path(t) / f"{i}.bin").patterns()[1].own
                    k = pf.track_id(track)
                    if own.preset[k] >= 69:
                        got[own.preset[k], own.sounds[k].engine, track] = own.sounds[k]
        self.assertEqual(len(got), 24 * 3 + 6 * 3 + 2 * 3)
        names = {v: k for k, v in pf.BANKS.items()}
        for (preset, engine, track), snd in got.items():
            self.assertEqual(pf.factory(engine, names[preset], drum=track == "D1"), snd)

    def test_song_plays(self):
        """two patterns of two tempos, a row's mutes, STOP at the end, as many seconds as Song.seconds says"""
        a, b = composed(), Pattern(bpm=150)
        b["D1"].hits("X...X...X...X...")
        s = Song([Row(1, 1, "S1"), Row(2, 2)], at_end="STOP")
        pats = {1: a, 2: b}
        sec = s.seconds(pats)
        self.assertAlmostEqual(sec, 4 * 16 * 15 / 126 + 2 * 1.6)
        pf.play(pats, s, seconds=1, more=(
            "expect song_on 1\nexpect song_row 0\nexpect seq_mute 1\nexpect bpm 126\n"
            f"wait {int(4 * 16 * 15 / 126 * 1000) - 1000 + 200}\nexpect song_row 1\nexpect pattern 1\nexpect bpm 150\n"
            "expect seq_mute 0\nwait 2800\nexpect seq_playing 1\nwait 400\nexpect seq_playing 0\n"))

    def test_preset_slot(self):
        """a user's preset in the image, its slot played by a pattern"""
        with tempfile.TemporaryDirectory() as t:
            d = bytearray(216)
            snd = pf.factory("GRAIN", "WARM")
            d[0], d[1:4], d[4], d[8:14], d[20:184] = snd.engine, bytes(snd.osc), 50, b"MINE\0\0", snd.controls
            d[184:192] = bytes((0xA5, *snd.lfo, *snd.env[:3], 0))
            d[192:200] = bytes((0x5A, *snd.flt, snd.env[3] + 1, snd.env[4] | snd.env[5] << 1 | snd.vel // 2 << 2))
            d[200:216] = bytes((0xC4, *snd.chr))
            self.assertEqual(Sound.from_preset(d), snd)
            a, b = Pattern(120), Pattern(120)
            a["S1"].sound("GRAIN", pf.user_preset(9)).line("0---5---7---3---")
            b["S1"].sound("GRAIN", "WARM").line("0---5---7---3---")
            self.assertEqual(a.user_presets(), [9])
            pf.play({1: a}, seconds=3, wav=Path(t) / "a.wav", presets={9: d})
            pf.play({1: b}, seconds=3, wav=Path(t) / "b.wav")
            self.assertEqual(frames(Path(t) / "a.wav"), frames(Path(t) / "b.wav"))


if __name__ == "__main__":
    unittest.main()
