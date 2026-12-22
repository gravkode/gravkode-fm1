#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The chosen pictures, made smaller, for the books and the site: docs/art/pick/ (in git; the raw ones in out/ are not).

    pick.py                    every picture named in pick.json
    pick.py NAME ...           those alone

pick.json says for each: the raw file ("from", in out/), its "size" in pixels, "inset", a share of the width cut off all round,
where the crop holds on ("at", 0 0 the upper left corner, 1 1 the lower right one, .5 .5 the middle), "taller" and "move" as below.
Needs Pillow (base/tools/setup_venv.sh's Python has it)."""
import json
import pathlib
import sys

from PIL import Image

HERE = pathlib.Path(__file__).resolve().parent


def main():
    rows = json.loads((HERE / 'pick.json').read_text())
    for name in sys.argv[1:] or rows:
        r = rows[name]
        i = Image.open(HERE / 'out' / r['from']).convert('RGB')
        e = round(i.width * r.get('inset', 0))             # (a frame drawn round the picture, cut away)
        i = i.crop((e, e, i.width - e, i.height - e))
        w, h = r['size']
        for x0, y0, x1, y1, dx, fill in r.get('move', []): # (a thing in a plain sky moved aside: its box, how far, where plain sky is)
            thing = i.crop((x0, y0, x1, y1))
            i.paste(i.crop((x0 + fill, y0, x1 + fill, y1)), (x0, y0))
            i.paste(thing, (x0 + dx, y0))
        if r.get('taller'):                                # (its whole width kept, more plain sky or rock on top)
            more = round(i.width * h / w) - i.height
            tall = Image.new('RGB', (i.width, i.height + more))
            tall.paste(i.crop((0, 0, i.width, 50)).resize((i.width, more), Image.LANCZOS), (0, 0))
            tall.paste(i, (0, more))
            i = tall
        k = min(i.width / w, i.height / h)                 # the largest crop of the wanted shape
        cw, ch = round(w * k), round(h * k)
        ax, ay = r.get('at', [.5, .5])
        x, y = round((i.width - cw) * ax), round((i.height - ch) * ay)
        i.crop((x, y, x + cw, y + ch)).resize((w, h), Image.LANCZOS).save(HERE / 'pick' / f'{name}.jpg', quality=r.get('quality', 82), optimize=True, progressive=False)
        print(f'{name}.jpg {w} x {h}, {(HERE / "pick" / f"{name}.jpg").stat().st_size // 1000} KB')


main()
