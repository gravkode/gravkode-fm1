#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The site of Terykons, whole, into a folder. Standard library only.

    python3 terykons/site/build.py --out DIR [--pkg PKG --version V] [--check]

  1. base/tools/make_site.py makes the tools as it always has (install/, wifi/, emu/, companion/, manual/, words/, fonts/,
     firmware/), in a temporary folder; what no page asks for is left there
  2. those pages get the site's header, colours and languages (gen/tools.py: every string it changes is found once, or it stops)
  3. the site's own pages are made from theme/ (templates), strings/ (the header's and footer's words), content/LANG/ (the
     pages' words) and docs/ (data, drawings, chapters), one set a language
  4. sitemap, robots, 404, search

PKG is a release package (.fwsc), V its version; without them the newest terykons/build/terykons-X.Y.Z.fwsc. --check looks the
result over (links, anchors, old addresses, missing words) and fails if anything is wrong. Look at it with
    python3 -m http.server -d DIR 8000"""
import argparse
import json
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from gen import check, pages, parts, tools        # noqa: E402
from gen.site import APP, ROOT, Site              # noqa: E402


def newest():
    found = [(tuple(map(int, m.group(1).split('.'))), f) for f in (APP / 'build').glob('terykons-*.fwsc') if (m := re.fullmatch(r'terykons-(\d+\.\d+\.\d+)\.fwsc', f.name))]
    if not found:
        raise SystemExit('no terykons/build/terykons-X.Y.Z.fwsc: give --pkg and --version')
    v, f = max(found)
    return f, '.'.join(map(str, v))


def main():
    a = argparse.ArgumentParser(description='make the site')
    a.add_argument('--out', required=True, type=pathlib.Path)
    a.add_argument('--pkg', type=pathlib.Path)
    a.add_argument('--version')
    a.add_argument('--check', action='store_true')
    a = a.parse_args()
    if bool(a.pkg) != bool(a.version):
        raise SystemExit('--pkg and --version go together')
    pkg, version = (a.pkg.resolve(), a.version) if a.pkg else newest()
    out = a.out.resolve()
    if out.exists() and any(out.iterdir()) and not (out / '.terykons-site').exists():
        raise SystemExit(f'{out} is not empty and is not a site this made')
    if ROOT in out.parents and 'build' not in out.relative_to(ROOT).parts:
        raise SystemExit(f'{out} is inside the work tree: choose a folder outside it, or terykons/build/')
    with tempfile.TemporaryDirectory(prefix='terykons-site-') as tmp:
        old = pathlib.Path(tmp) / 'old'
        r = subprocess.run([sys.executable, str(ROOT / 'base/tools/make_site.py'), str(APP), str(pkg), version, str(old)], capture_output=True, text=True)
        if r.returncode:
            raise SystemExit('make_site.py: ' + (r.stderr or r.stdout).strip())
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
        (out / '.terykons-site').write_text(version + '\n')
        site = Site(out, version, pkg.name)
        parts.register(site)
        tools.take(site, old)
        pages.make(site)
        tools.patch(site, old)
        pages.finish(site)
    wrong = check.run(site) if a.check else []
    for t in dict.fromkeys(site.notes):
        print('  note:', t)
    for t in dict.fromkeys(site.problems + wrong):
        print('  WRONG:', t)
    size = sum(f.stat().st_size for f in out.rglob('*') if f.is_file())
    print(f'{out}: {len(site.made)} pages, {len(site.langs)} languages, {size / 1e6:.1f} MB; {len(site.problems) + len(wrong)} faults')
    if a.check and (site.problems or wrong):
        raise SystemExit(1)


main()
