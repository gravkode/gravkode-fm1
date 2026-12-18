#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Terykons' brand explorations on fal.ai (Nano Banana Pro): three directions as posters, a logo sheet, the
FM-1's screens (no valve handwheels: tried and dropped, 2026-12-18), the headframe as a pixel sprite for the HOME
scene. Pictures to choose a direction by and to draw
from; the brand's own graphics are then drawn as vectors and code, not taken from here.

    gen.py                  every job not yet made
    gen.py a-planes logo    those jobs (made again if they are there)
    gen.py --dry            what would be made, and its cost

The key: $FAL_KEY, else ~/.config/fal/key (one line). It is never printed. The references are in refs/ (not kept
in git: the photographs and the murals are others' work), the pictures go to out/ with out/manifest.json, which
index.html shows."""

import base64
import json
import os
import pathlib
import sys
import time
import urllib.error
import urllib.request

HERE = pathlib.Path(__file__).resolve().parent
REFS, OUT = HERE / 'refs', HERE / 'out'
MODEL = 'fal-ai/nano-banana-pro'
PRICE = 0.15          # per picture, 1K and 2K (fal.ai's page, December 2026)

TERRICON = ('realistic Donbas spoil heaps (terykony) exactly like the attached photograph: broad cones with '
            'slightly rounded tops, the slopes cut by many fine erosion gullies running straight down, rust-brown '
            'and ash-grey rock')
MURAL = ('the visual language of the attached mural photographs: large flat planes of colour shaped like blades, '
         'leaves and swooshes with sharp pointed ends, overlapping translucently so that every overlap makes a '
         'new, third colour; clean hard edges, matte wall paint, no gradients inside a plane; here and there thin '
         'white line drawings laid over the colour field')
NO = 'No people, no faces, no text, no letters, no logos, no watermark.'

JOBS = {
    'a-planes': dict(
        title='A · Площини / Planes', aspect='16:9', n=2,
        refs=['terricon.jpg', 'mural-green.jpg', 'mural-profiles.jpg', 'mural-school.jpg'],
        prompt=('Wide poster artwork for TERYKONS, an open-source synthesizer firmware from Donbas, Ukraine. '
                f'Use {MURAL}. A white primed wall covered with big overlapping translucent blade-shaped planes '
                'of orange, saffron yellow, magenta, violet, lime, leaf green, teal and sky blue, sweeping '
                f'diagonally with the energy of music. Through the middle stand three {TERRICON}, painted in the '
                'same flat mural technique but keeping their gullies. Over the colour, thin navy-blue line '
                'drawings: a mine headframe with two spoked sheave wheels. '
                f'Flat matte paint, seen straight on. {NO}')),
    'b-night': dict(
        title='B · Нічне місто / Night city', aspect='16:9', n=2,
        refs=['terricon.jpg', 'mural-toretsk.jpg', 'headframe.jpg'],
        prompt=('Wide poster artwork for TERYKONS, an open-source synthesizer firmware from Donbas, Ukraine. '
                'Night: a deep navy sky with a few stars. Across the upper half, a futuristic mining town drawn in '
                'thin cyan line art: headframes with spoked sheave wheels, towers, cables, as in the attached '
                'mural. A thin yellow ribbon line runs through the sky. In the lower half, big translucent '
                'overlapping blade-shaped planes of violet, magenta, orange, yellow, lime and lilac flow from left '
                f'to right like sound. In the middle, {TERRICON}, under moonlight, their edges catching a neon pink '
                f'and cyan glow. Graphic mural painting, not a photograph. {NO}')),
    'c-works': dict(
        title='C · Завод / Works', aspect='16:9', n=2,
        refs=['terricon.jpg', 'headframe.jpg', 'mural-school.jpg'],
        prompt=('Wide poster artwork for TERYKONS, an open-source synthesizer firmware from Donbas, Ukraine. '
                'Industrial, warm dusk. In the foreground, close up, a mine headframe\'s steel tower and its two '
                'big red spoked sheave wheels, as in the attached photograph, worn paint with rust. Behind it, '
                f'{TERRICON}, at dusk, and a brick chimney. On a concrete wall at the '
                'left, flat overlapping translucent planes of magenta, orange, yellow, violet and lime, painted '
                f'like a fresh mural. Graphic and poster-like, slightly flat, not photoreal. {NO}')),
    'logo': dict(
        title='Логотип / Logo', aspect='1:1', n=2,
        refs=['terricon.jpg', 'mural-profiles.jpg'],
        prompt=('A clean logo exploration sheet on a white background: six different logo concepts for the brand '
                'name "TERYKONS" (spelled exactly T-E-R-Y-K-O-N-S), a synthesizer firmware named after the spoil '
                'heaps (terricons) of Donbas. Each concept is a symbol plus the wordmark. Ideas: a terricon cone '
                'whose erosion gullies form a sound spectrum; a terricon built from overlapping translucent '
                'blade-shaped planes, as in the attached mural; the O of the word as a spoked mine sheave wheel; '
                'a miner\'s lamp with a terricon glowing inside; a bold condensed '
                'sans-serif wordmark. Flat vector, 2 to 4 colours each from: navy #0B1533, magenta #E5007D, orange '
                '#FF7A1C, saffron #FFB81F, lime #B8D432, violet #7D3FB0, cyan #59C8F2. A 3 x 2 grid, generous '
                'white space, no mockups, no other text.')),
    'screen': dict(
        title='Екран FM-1 / The FM-1\'s screen', aspect='1:1', n=2,
        refs=['screen-home.png', 'terricon.jpg', 'mural-toretsk.jpg'],
        prompt=('Redesign the attached small synthesizer screen (240 x 240 pixels, square, shown enlarged with '
                'visible pixels) as pixel art in the visual language of the attached mural, keeping its terricons '
                'with their erosion gullies, the night sky and the headframes on the horizon, and adding the '
                'mural\'s flat overlapping translucent colour planes. Show four variant screens in a 2 x 2 grid: '
                'HOME (eight terricons, one per track, a clean top status bar reading CHORDS 118 P01 and a bottom '
                'bar reading HOME); a knob page whose three knobs are arcs drawn as the mural\'s pointed blades of colour; a power-on '
                'screen with the word TERYKONS; a full-screen visualizer of terricons rising to the music. Crisp '
                'pixel art, a limited palette, easy to read.')),
    'hf-photo': dict(
        title='Копер, спрайт: як на фото / Headframe sprite, as the photograph', aspect='3:4', n=2,
        refs=['headframe.jpg'],
        prompt=('Pixel art sprite of the coal mine headframe in the attached photograph, Donbas, Ukraine, seen from '
                'the side: the riveted steel lattice tower with X bracing, its lower part clad in rusty steel '
                'sheets, two big red spoked sheave wheels on two levels (the upper one at the top platform with '
                'its railing, the lower one lower and to the left), the long inclined back strut, the hoist cables '
                'running down and away to the left. Faithful to the photograph\'s proportions, simplified for a '
                'tiny screen: about 110 pixels tall, every pixel a crisp square, shown enlarged, a limited palette '
                'of dark steel greys, rust browns and the sheaves\' red, one or two highlight tones. Isolated on a '
                'plain flat pure white background: no ground, no sky, no chimney, no shadow, no outline glow. '
                f'{NO}')),
    'hf-classic': dict(
        title='Копер, спрайт: класичний / Headframe sprite, classic', aspect='3:4', n=2,
        refs=['headframe.jpg'],
        prompt=('Pixel art sprite of a classic Soviet-era Donbas coal mine headframe, in the spirit of the '
                'attached photograph: a tall tapering four-legged steel lattice tower with X bracing, a head '
                'platform with railings on top, two big red spoked sheave wheels side by side at slightly different '
                'heights, a long inclined back-leg strut down to the right, two hoist cables leaving the sheaves to '
                'the right. Seen from the side, as on the skyline behind spoil heaps. Crisp pixel art about 110 '
                'pixels tall, every pixel a crisp square, shown enlarged, like a 16-bit game background, a limited '
                'palette of dark steel greys and the sheaves\' rust red, one highlight tone. Isolated on a plain '
                f'flat pure white background: no ground, no sky, no shadow. {NO}')),
    'wh-house': dict(
        title='Будівля підйомної машини, спрайт / Winding house sprite', aspect='4:3', n=2,
        refs=['headframe.jpg'],
        prompt=('Pixel art sprite of a Donbas coal mine winding engine house (the building of the hoist engine that '
                'pulls the cables of the headframe in the attached photograph), Soviet industrial architecture of '
                'the 1950s: a long red-brick hall with a low gabled roof of grey slate, a row of tall narrow '
                'windows with small panes, pilasters between them, a plain cornice, two hoist cables entering a '
                'slot high in the end wall, soot and weathering. Seen from the side and a little from the front, '
                'as on the skyline behind spoil heaps. Crisp pixel art about 50 pixels tall and 70 wide, every '
                'pixel a crisp square, shown enlarged, like a 16-bit game background, a limited palette of brick '
                'reds, slate greys and dark window glass. Isolated on a plain flat pure white background: no '
                f'ground, no sky, no shadow, no people. {NO}')),
}


def key():
    k = os.environ.get('FAL_KEY', '').strip()
    if not k:
        f = pathlib.Path.home() / '.config' / 'fal' / 'key'
        k = f.read_text().strip() if f.exists() else ''
    if not k:
        sys.exit('no key: set FAL_KEY, or put it in ~/.config/fal/key')
    return k


def data_uri(name):
    p = REFS / name
    mime = 'image/png' if p.suffix == '.png' else 'image/jpeg'
    return f'data:{mime};base64,' + base64.b64encode(p.read_bytes()).decode()


def run(name, job, k):
    body = {'prompt': job['prompt'], 'num_images': job['n'], 'aspect_ratio': job['aspect'],
            'resolution': '2K', 'output_format': 'png'}
    url = f'https://fal.run/{MODEL}'
    if job['refs']:
        body['image_urls'] = [data_uri(r) for r in job['refs']]
        url += '/edit'
    for attempt in range(3):
        req = urllib.request.Request(url, json.dumps(body).encode(), method='POST', headers={
            'Authorization': f'Key {k}', 'Content-Type': 'application/json'})
        try:
            with urllib.request.urlopen(req, timeout=300) as r:
                res = json.load(r)
            break
        except urllib.error.HTTPError as e:
            msg = e.read().decode(errors='replace')[:400]
            if e.headers.get('X-Fal-Needs-Retry') == '1' and attempt < 2:
                time.sleep(4)
                continue
            sys.exit(f'{name}: HTTP {e.code}: {msg}')
    files = []
    for i, im in enumerate(res.get('images', [])):
        f = OUT / f'{name}-{int(time.time())}-{i}.png'
        with urllib.request.urlopen(im['url'], timeout=120) as r:
            f.write_bytes(r.read())
        files.append(f.name)
    return files, res.get('description', '')


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    dry = '--dry' in sys.argv
    OUT.mkdir(exist_ok=True)
    mf = OUT / 'manifest.json'
    man = json.loads(mf.read_text()) if mf.exists() else {}
    todo = args or [n for n in JOBS if n not in man]
    bad = [n for n in todo if n not in JOBS]
    if bad:
        sys.exit(f'no such job: {bad}; jobs: {list(JOBS)}')
    n = sum(JOBS[j]['n'] for j in todo)
    print(f'{len(todo)} jobs, {n} pictures, about ${n * PRICE:.2f}: {" ".join(todo)}')
    if dry or not todo:
        return
    k = key()
    for name in todo:
        job = JOBS[name]
        t = time.time()
        files, desc = run(name, job, k)
        prev = man.get(name, {}).get('files', [])
        man[name] = {'title': job['title'], 'prompt': job['prompt'], 'refs': job['refs'], 'files': prev + files,
                     'note': desc}
        mf.write_text(json.dumps(man, ensure_ascii=False, indent=1))
        print(f'{name}: {len(files)} in {time.time() - t:.0f} s')


if __name__ == '__main__':
    main()
