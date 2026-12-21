#!/usr/bin/env python3
"""What older versions saved, read by today's (tests/migrate): each vX.Y.Z.img.gz, a flash that version wrote
(make.txt), powered on in the simulator (terykons/build/host: build it first), checked by vX.Y.Z.txt."""
import gzip, os, subprocess, sys, tempfile
from pathlib import Path

app = Path(__file__).resolve().parents[1]
host = app / 'build' / 'host' / 'terykons_host'
here = app / 'tests' / 'migrate'
if not host.exists():
    sys.exit(f'{host}: build the simulator first (base/tools/build.py terykons --host)')
bad, n = [], 0
for img in sorted(here.glob('v*.img.gz'), key=lambda p: [int(x) for x in p.name[1:-7].split('.')]):
    tag = img.name[:-7]
    with tempfile.TemporaryDirectory() as t:
        f = Path(t) / 'flash.img'
        f.write_bytes(gzip.decompress(img.read_bytes()))
        r = subprocess.run([str(host), str(here / f'{tag}.txt'), t], capture_output=True, text=True,
                           env=dict(os.environ, FM1B_FLASH=str(f)))
    fails = [l for l in (r.stdout + r.stderr).splitlines() if 'FAIL' in l]
    n += 1
    if r.returncode or fails:
        bad.append(f'{tag}: ' + '; '.join(fails[:3]))
if bad or not n:
    print('FAIL: ' + ('\n'.join(bad) if bad else 'no images'))
    sys.exit(1)
print(f'PASS: what {n} versions saved ({", ".join(p.name[1:-7] for p in sorted(here.glob("v*.img.gz")))}) loads as they read it')
