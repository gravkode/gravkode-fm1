#!/usr/bin/env python3
"""The README's pictures from the simulator's screenshots (tests/screens.txt): every picture here stored
smaller, the playing screen twice its size (pixels kept sharp), and eight pages in a grid, two across. Needs Pillow."""
import io
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
GAP, BACK = 8, (24, 24, 24)


def pack(p):
    """A picture stored smaller, its pixels the same: 256 colours or fewer as a palette."""
    raw = p.read_bytes()
    im = Image.open(io.BytesIO(raw))
    im.load()
    if im.mode not in ("RGB", "P") or "transparency" in im.info:
        return
    rgb = im.convert("RGB")
    tries, few = [rgb], rgb.getcolors(256)
    if few:
        index = {c: i for i, (_, c) in enumerate(few)}
        px = rgb.load()
        q = Image.new("P", rgb.size)
        q.putpalette([v for _, c in few for v in c])
        q.putdata([index[px[x, y]] for y in range(rgb.height) for x in range(rgb.width)])
        tries.append(q)
    for t in tries:
        out = io.BytesIO()
        t.save(out, "PNG", optimize=True)
        if len(out.getvalue()) < len(raw):
            raw = out.getvalue()
    p.write_bytes(raw)


hero = Image.open(HERE / "screen-playing.png")
hero.resize((hero.width * 2, hero.height * 2), Image.NEAREST).save(HERE / "readme-playing.png", optimize=True)

pages = [Image.open(HERE / f"screen-{p}.png") for p in ("seq", "osc", "mod", "env", "fx-hall", "fx-echo", "glo",
                                                         "arp")]
w, h = pages[0].size
grid = Image.new("RGB", (2 * w + GAP, 4 * h + 3 * GAP), BACK)
for i, im in enumerate(pages):
    grid.paste(im, ((i % 2) * (w + GAP), (i // 2) * (h + GAP)))
grid.save(HERE / "readme-pages.png", optimize=True)
print("readme-playing.png, readme-pages.png")

icons = sorted(HERE.glob("icon-*.png"))   # tests/icon_sheet.txt's: each engine's splash, a moment after a note
if icons:
    # (0.28) a poster: each engine's icon at its biggest and its name; the 21 synth engines seven across, the drums a row
    # of their own (1.14)
    tiles = [Image.open(p).convert("RGB").crop((50, 58, 190, 150)) for p in icons]
    tw, th = tiles[0].size
    sheet = Image.new("RGB", (7 * tw + 6 * GAP, 4 * th + 3 * GAP), BACK)
    for i, im in enumerate(tiles):
        sheet.paste(im, ((i % 7) * (tw + GAP) + (i > 20) * (tw + GAP) // 2, (i // 7) * (th + GAP)))
    sheet.save(HERE / "readme-icons.png", optimize=True)
    for p in icons:
        p.unlink()
    print("readme-icons.png")

for p in sorted(HERE.glob("*.png")):     # the simulator writes them uncompressed
    pack(p)
