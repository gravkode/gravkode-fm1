# SPDX-License-Identifier: MPL-2.0
"""HTML -> PDF by the Chrome that is installed ($CHROME, else the usual places), and what the PDF says of itself."""
import os
import pathlib
import re
import shutil
import subprocess
import tempfile
import zlib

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


def shorter(m):
    return b'%s' % (f'{float(m.group(0)):.2f}'.rstrip('0').rstrip('.').encode() or b'0')


def drawing(o, body):
    """a page's drawing (a stream object) with its coordinates to a hundredth, 0.0075 of a point, instead of to eight digits"""
    head, z = body.split(b'stream\n', 1)
    try:
        s = zlib.decompress(z[:z.rindex(b'\nendstream')])
    except zlib.error:
        return o
    if not s.startswith(b'.23999999 0 0 -.23999999'):     # (Chrome's pages begin so; pictures and fonts stay)
        return o
    s = b'\n'.join(l if l.endswith((b' cm', b' Tm', b' rg', b' RG')) else re.sub(rb'-?\d*\.\d{3,}', shorter, l) for l in s.split(b'\n'))
    z = zlib.compress(s, 9)
    return o[:o.index(b'obj') + 3] + b'\n' + re.sub(rb'/Length \d+', b'/Length %d' % len(z), head) + b'stream\n' + z + b'\nendstream\nendobj'


def squeeze(path):
    """the same PDF, smaller: the small objects (the tags of a screen reader, links, bookmarks: tens of thousands) packed in
    object streams (PDF 1.5), the drawings with shorter numbers; pictures and fonts as they were. After facts(), which reads them plain."""
    d = pathlib.Path(path).read_bytes()
    x = int(d[d.rindex(b'startxref') + 9:].split()[0])
    first, n = map(int, d[x + 4:x + 40].split()[:2])
    table = d.index(b'\n', x + 5) + 1
    at = {first + i: int(d[table + 20 * i:table + 20 * i + 10]) for i in range(n) if d[table + 20 * i + 17:table + 20 * i + 18] == b'n'}
    trailer = d[d.index(b'trailer', x) + 7:d.rindex(b'startxref')]
    order = sorted(at, key=at.get)
    ends = [at[k] for k in order[1:]] + [x]
    out, where, small = bytearray(b'%PDF-1.5\n%\xd3\xeb\xe9\xe1\n'), {}, []
    for k, end in zip(order, ends):
        o = d[at[k]:end]
        body = o[o.index(b'obj') + 3:o.rindex(b'endobj')].strip()
        if body.endswith(b'endstream'):
            where[k] = (1, len(out), 0)
            out += (drawing(o, body) if b'/Filter /FlateDecode' in body[:200] and b'/Type' not in body[:200] else o).rstrip() + b'\n'
        else:
            small.append((k, body))
    size = max(at) + 1
    for i in range(0, len(small), 200):
        part, head, text = small[i:i + 200], [], b''
        for j, (k, body) in enumerate(part):
            head.append(b'%d %d' % (k, len(text)))
            text += body + b'\n'
            where[k] = (2, size, j)
        head = b' '.join(head) + b'\n'
        z = zlib.compress(head + text, 9)
        where[size] = (1, len(out), 0)
        out += b'%d 0 obj\n<</Type /ObjStm /N %d /First %d /Filter /FlateDecode /Length %d>>\nstream\n' % (size, len(part), len(head), len(z)) + z + b'\nendstream\nendobj\n'
        size += 1
    start = len(out)
    where[size] = (1, start, 0)
    rows = b''.join(bytes([t]) + a.to_bytes(4, 'big') + b.to_bytes(2, 'big') for t, a, b in (where.get(k, (0, 0, 65535 if k == 0 else 0)) for k in range(size + 1)))
    z = zlib.compress(rows, 9)
    keep = b' '.join(m.group(0) for m in re.finditer(rb'/(?:Root|Info) \d+ 0 R|/ID\s*\[.*?\]', trailer, re.S))
    out += b'%d 0 obj\n<</Type /XRef /Size %d /W [1 4 2] %s /Filter /FlateDecode /Length %d>>\nstream\n' % (size, size + 1, keep, len(z)) + z + b'\nendstream\nendobj\nstartxref\n%d\n%%%%EOF\n' % start
    pathlib.Path(path).write_bytes(out)
    return len(out)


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
