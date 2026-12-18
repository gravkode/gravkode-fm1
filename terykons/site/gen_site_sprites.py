#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The front page's hero draws HOME's scene as the firmware does (site/index.html): its sprites, the mine's, from
ui/scene_sprites.h (made by ui/gen_scene_sprites.py), into the page between /*SPRITES*/ and /*END SPRITES*/.

    .venv/bin/python terykons/site/gen_site_sprites.py

Each: its width and height, its 15 colours (RGB, index 0 see-through) and its pixels, two a byte as in the header
(the left in the high nibble, each row starting on a byte), in base64."""

import base64
import pathlib
import re

HERE = pathlib.Path(__file__).resolve().parent
HEADER = HERE.parent / 'ui' / 'scene_sprites.h'
PAGE = HERE / 'index.html'


def main():
    src = HEADER.read_text(encoding='utf-8')
    arrays = {m.group(1): bytes(int(b, 16) for b in re.findall(r'0x([0-9A-Fa-f]{2})\b', m.group(2)))
              for m in re.finditer(r'static const uint8_t (\w+)_PX\[\d+\] = \{(.*?)\};', src, re.S)}
    parts = []
    for m in re.finditer(r'static const scene_sprite_t (\w+) = \{(\d+), (\d+), \{([^}]*)\}', src):
        name, w, h = m.group(1), int(m.group(2)), int(m.group(3))
        pal = []
        for c in (int(v, 16) for v in m.group(4).split(',')):
            r, g, b = c >> 11, (c >> 5) & 63, c & 31
            pal.append([(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)])
        px = arrays[name]
        assert len(px) == (w + 1) // 2 * h, name
        parts.append(f'{name}: {{w: {w}, h: {h}, pal: {pal}, px: "{base64.b64encode(px).decode()}"}}'.replace(' ', '')
                     .replace('w:', 'w: ', 1))
    block = '/*SPRITES*/ var SPRITES = {' + ', '.join(parts) + '}; /*END SPRITES*/'
    page = PAGE.read_text(encoding='utf-8')
    new, n = re.subn(r'/\*SPRITES\*/.*?/\*END SPRITES\*/', lambda _: block, page, flags=re.S)
    if n != 1:
        raise SystemExit(f'{PAGE}: no /*SPRITES*/ ... /*END SPRITES*/')
    PAGE.write_text(new, encoding='utf-8')
    print(f'{PAGE.name}: {len(parts)} sprites, {len(block)} bytes')


if __name__ == '__main__':
    main()
