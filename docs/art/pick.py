#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The chosen pictures, made smaller, for the books and the site: docs/art/pick/ (in git; the raw ones in out/ are not).

    pick.py                    every picture named in pick.json
    pick.py NAME ...           those alone

pick.json says for each: the raw file ("from", in out/), its size in pixels, and where the crop holds on ("at", 0 0 the upper left
corner, 1 1 the lower right one, .5 .5 the middle). Needs Pillow (base/tools/setup_venv.sh's Python has it)."""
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
        w, h = r['size']
        k = min(i.width / w, i.height / h)                 # the largest crop of the wanted shape
        cw, ch = round(w * k), round(h * k)
        ax, ay = r.get('at', [.5, .5])
        x, y = round((i.width - cw) * ax), round((i.height - ch) * ay)
        i.crop((x, y, x + cw, y + ch)).resize((w, h), Image.LANCZOS).save(HERE / 'pick' / f'{name}.jpg', quality=r.get('quality', 82), optimize=True, progressive=False)
        print(f'{name}.jpg {w} x {h}, {(HERE / "pick" / f"{name}.jpg").stat().st_size // 1000} KB')


main()
