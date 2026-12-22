# SPDX-License-Identifier: MPL-2.0
"""HTML -> PDF by the Chrome that is installed ($CHROME, else the usual places), and what the PDF says of itself."""
import os
import pathlib
import re
import shutil
import subprocess
import tempfile

PLACES = ['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome', '/Applications/Chromium.app/Contents/MacOS/Chromium',
          'google-chrome', 'chromium', 'chromium-browser']


def chrome():
    for c in [os.environ.get('CHROME', '')] + PLACES:
        if c and (pathlib.Path(c).exists() or shutil.which(c)):
            return c
    raise SystemExit('no Chrome or Chromium: set CHROME')


def make(page, out):
    """prints the page (a path) into out; tagged, with bookmarks, its fonts inside"""
    with tempfile.TemporaryDirectory() as prof:
        r = subprocess.run([chrome(), '--headless=new', f'--user-data-dir={prof}', '--no-first-run', '--disable-gpu',
                            '--allow-file-access-from-files', '--generate-pdf-document-outline', '--no-pdf-header-footer',
                            '--virtual-time-budget=20000', f'--print-to-pdf={out}', pathlib.Path(page).resolve().as_uri()],
                           capture_output=True, text=True, timeout=300)
    if not pathlib.Path(out).exists():
        raise SystemExit(r.stderr[-800:])


def facts(path):
    """{'pages': N, 'dests': {id: page}, 'tops': {id: points from the page's foot}, 'marks': N bookmarks, 'fonts': [names], 'bytes': N}"""
    d = pathlib.Path(path).read_bytes()
    objs = {int(m.group(1)): m.group(2) for m in re.finditer(rb'(?:^|\n)(\d+) 0 obj\n(.*?)\nendobj', d, re.S)}
    root = next(v for v in objs.values() if b'/Type /Catalog' in v)
    order = []

    def walk(n):
        v = objs[n]
        kids = re.search(rb'/Kids \[(.*?)\]', v, re.S)
        if b'/Type /Pages' in v and kids:
            for k in re.findall(rb'(\d+) 0 R', kids.group(1)):
                walk(int(k))
        else:
            order.append(n)
    walk(int(re.search(rb'/Pages (\d+) 0 R', root).group(1)))
    at = {n: i + 1 for i, n in enumerate(order)}
    dests, tops = {}, {}
    m = re.search(rb'/Dests (\d+) 0 R', root)
    if m:
        for name, page, top in re.findall(rb'/([^\s\[\]/<>]+) \[(\d+) 0 R(?: /XYZ [\d.-]+ ([\d.-]+))?', objs[int(m.group(1))]):
            name = re.sub(rb'#([0-9A-Fa-f]{2})', lambda x: bytes([int(x.group(1), 16)]), name).decode('utf-8', 'replace')
            dests[name] = at.get(int(page), 0)
            tops[name] = float(top or 0)
    return {'pages': len(order), 'dests': dests, 'tops': tops, 'marks': len(re.findall(rb'/Title [<(]', d)) - 1,
            'fonts': sorted({f.decode() for f in re.findall(rb'/BaseFont /([^\s/]+)', d)}), 'bytes': len(d)}
