#!/usr/bin/env python3
"""Make tests/migrate's flash images again: each tag's simulator built from the repository (git archive, with base/
and base/bsp at the tag's commits), make.txt played in it, its flash dumped, then the state read back after a power-on
by that version and by today's (built in terykons/build/host). Where both agree (or differ as KNOWN says) the image
and what today's reads are written here: vX.Y.Z.img.gz and vX.Y.Z.txt, which run_migrate_test.py checks.

  make_images.py [TAG ...]       (default: TAGS) needs the tags, this worktree's submodules, and the .venv
make.txt's lines after "# since X.Y" are played by that version and newer ones alone; a setting newer than the image
(NEW) is checked for what it is on an FM-1 updated from it.

The state is read with expectations bound to fail (expect NAME -12345: the host says what it got), so no version's
values are typed by hand; a name a version doesn't know is left out of its file."""
import gzip, json, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
APP = HERE.parents[1]
ROOT = APP.parent
TAGS = ['v0.45.0', 'v0.52.0', 'v0.58.1', 'v0.62.0', 'v0.67.0', 'v0.70.0', 'v0.72.0', 'v0.75.0', 'v0.76.0', 'v0.77.0', 'v1.3.0',
        'v1.9.1', 'v1.14.0', 'v1.15.0']
# differences that are as meant: (the key, a predicate on the tag's version) -> why
KNOWN = {'P1.D1.osc2': (lambda v: v < (0, 61), "a drum's third OSC knob was HARMONICS, unread since 0.19; 0.61 made it "
                                                "BODY/CLEAN, 0 for settings saved before (the manual, Saving)")}
NAMES = (['pattern', 'seq_bpm', 'seq_length', 'seq_swing', 'engine', 'track', 'locks', 'octave', 'metro', 'sky',
          'theme', 'patterns_used', 'chain_n', 'vol', 'pan', 'send', 'mute', 'track_swing', 'bpm', 'level'] +
         [f'trk_engine{i}' for i in range(8)] + [f'trk_voices{i}' for i in range(4)] +
         [f'{k}{i}' for k in ('step', 'stepnote', 'steplen', 'stepvel') for i in range(16)] +
         [f'preset_used{i}' for i in range(4)] + [f'osc{i}' for i in range(4)] + [f'fx{i}' for i in range(8)] +
         [f'lk{s}_{p}' for s in (1, 3) for p in range(31)] + [f'lkall{p}' for p in range(31)] +
         [f'lkon{p}' for p in range(31)])
SINCE = (1, 9)                                             # NAMES2 and SECTIONS2 for images from this version on
NAMES2 = ['micro2', 'ratchet2', 'scale', 'scale_root', 'chord', 'quantize']
NEW = {'quantize': 1, 'scale': 0, 'scale_root': 0, 'chord': 0}   # as they are once an older version's settings are read
PICK1 = ['press HOME', 'wait 400', 'key 0 down 100 0', 'wait 30', 'key 0 up', 'wait 30', 'release HOME', 'wait 1600']
SECTIONS = [('P2.S1', [], 'as it starts: pattern 2 (the last SAVE was on it), S1'),
            ('P1.S1', PICK1, 'pattern 1 (HOME and its key), S1'),
            ('P1.S2', ['turn SELECT 1', 'wait 1600'], 'S2'),
            ('P1.D1', ['turn SELECT 3', 'wait 1600'], 'D1')]
SECTIONS2 = [('GLUE', ['tap FX', 'wait 60'] * 5 + ['wait 300'], "FX's GLUE"), ('EQ', ['tap FX', 'wait 360'], "FX's EQ")]
PARAMS = ['param0', 'param1', 'param2', 'param3']


def plan(v):
    """[(section, what is pressed first, what it is, the names read)]"""
    more = v >= SINCE
    return ([(*s, NAMES + (NAMES2 if more else [])) for s in SECTIONS] + [(*s, PARAMS) for s in SECTIONS2 if more])


def script(v):
    """make.txt's lines for version v"""
    out, on = [], True
    for l in (HERE / 'make.txt').read_text().splitlines():
        m = re.match(r'# since (\d+)\.(\d+)', l)
        if m:
            on = v >= (int(m[1]), int(m[2]))
        elif l and l[0] != '#' and on:
            out.append(l)
    return out


def git_dir(path):
    return subprocess.run(['git', '-C', str(path), 'rev-parse', '--absolute-git-dir'], check=True, capture_output=True,
                          text=True).stdout.strip()


def build(tag, out):
    """the tag's tree into out (base/ and base/bsp at its commits), its host built: the host's path"""
    g, gb, gs = git_dir(ROOT), git_dir(ROOT / 'base'), git_dir(ROOT / 'base' / 'bsp')
    def extract(gd, rev, dest):
        dest.mkdir(parents=True, exist_ok=True)
        a = subprocess.run(['git', '--git-dir', gd, 'archive', rev], check=True, capture_output=True).stdout
        subprocess.run(['tar', '-x', '-C', str(dest)], input=a, check=True)
    def tree(gd, rev, path):
        r = subprocess.run(['git', '--git-dir', gd, 'ls-tree', rev, path], capture_output=True, text=True).stdout.split()
        return r[2] if len(r) > 2 else None
    extract(g, tag, out)
    b = tree(g, tag, 'base')
    extract(gb, b, out / 'base')
    p = tree(gb, b, 'bsp')
    if p:
        extract(gs, p, out / 'base' / 'bsp')
    (out / '.venv').symlink_to(ROOT / '.venv')
    subprocess.run([str(out / '.venv' / 'bin' / 'python'), 'base/tools/build.py', 'terykons', '--host'], cwd=out,
                   check=True, capture_output=True)
    return out / 'terykons' / 'build' / 'host' / 'terykons_host'


def read_back(host, tmp, img, v, make):
    """the state after a power-on with the flash (made first when make): {SECTION.NAME: value}"""
    lines, env = [], dict(os.environ)
    if make:
        lines += script(v) + [f'flash_dump {img}', 'reboot', 'wait 4500']
    else:
        env['FM1B_FLASH'] = str(img)
        lines += ['wait 4500']
    for _, pre, _, names in plan(v):
        lines += pre + [f'expect {n} -12345' for n in names]
    scr = tmp / ('make.txt' if make else 'load.txt')
    scr.write_text('\n'.join(lines) + '\n')
    r = subprocess.run([str(host), str(scr), str(tmp)], capture_output=True, text=True, env=env)
    fails = [l for l in (r.stdout + r.stderr).splitlines() if l.startswith('FAIL')]
    res, k = {}, 0
    for name, _, _, names in plan(v):
        for n in names:
            pat = re.compile(rf'(expect {re.escape(n)} == -12345|unknown expect {re.escape(n)}$)')
            while k < len(fails) and not pat.search(fails[k]):
                k += 1
            if k < len(fails):
                m = re.search(r'got (-?\d+)', fails[k])
                if m and 'unknown expect' not in fails[k]:
                    res[f'{name}.{n}'] = int(m.group(1))
                k += 1
    other = [l for l in fails if '-12345' not in l and 'unknown expect' not in l]
    if other:
        raise SystemExit(f'{host}: {other[:3]}')
    return res


def main():
    tags = sys.argv[1:] or TAGS
    today = APP / 'build' / 'host' / 'terykons_host'
    for tag in tags:
        v = tuple(int(x) for x in tag.lstrip('v').split('.')[:2])
        with tempfile.TemporaryDirectory() as t:
            tmp = Path(t)
            host = build(tag, tmp / 'tree')
            img = tmp / 'flash.img'
            old = read_back(host, tmp, img, v, True)
            new = read_back(today, tmp, img, v, False)
            bad = [k for k in old if old[k] != new.get(k) and not (k in KNOWN and KNOWN[k][0](v))]
            if bad:
                raise SystemExit(f'{tag}: today reads otherwise: ' + ', '.join(f'{k} {old[k]} -> {new.get(k)}' for k in bad))
            (HERE / f'{tag}.img.gz').write_bytes(gzip.compress(img.read_bytes(), 9, mtime=0))
            out = [f'# Terykons {tag[1:]}\'s flash ({tag}.img.gz: make.txt played in it, then flash_dump), at power-on in',
                   f'# today\'s: what {tag[1:]} itself read back ({len(old)} values; made by make_images.py, not typed)',
                   'wait 4500']
            for name, pre, what, names in plan(v):
                out += [f'# {what}'] + pre
                for n in names:
                    k = f'{name}.{n}'
                    if k in old:
                        if old[k] != new.get(k):
                            out.append(f'# {k}: {old[k]} in {tag[1:]}; {KNOWN[k][1]}')
                        out.append(f'expect {n} {new[k]}')
                    elif n in NEW:
                        out += [f'# {k}: newer than {tag[1:]}', f'expect {n} {NEW[n]}']
            (HERE / f'{tag}.txt').write_text('\n'.join(out) + '\n')
            print(f'{tag}: {len(old)} values, {sum(old[k] != new.get(k) for k in old)} known differences')


if __name__ == '__main__':
    main()
