#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Terykons' art on fal.ai: covers, section plates, demo covers. Every picture is kept with its prompt, so nothing is
paid for twice.

    gen.py SET                 the pictures of a set (docs/art/SET.json) that are not there yet
    gen.py SET NAME ...        those alone (--again: made anew, the old ones kept)
    gen.py SET --dry           what would be made and what it would cost
    gen.py --spent             what has been spent so far (docs/art/ledger.json)

A set asks at most its own "budget" (dollars) in all; past it the script stops. The key: $FAL_KEY, else the line
FAL_KEY=... in a .env of this folder's parents. It is never printed and never written. Only the prompt goes to fal.ai,
and pictures of our own named in "refs". Raw pictures go to docs/art/out/ (not in git); those chosen are made smaller
into docs/art/pick/ by pick.py and are."""
import base64
import concurrent.futures
import json
import os
import pathlib
import sys
import time
import urllib.error
import urllib.request

HERE = pathlib.Path(__file__).resolve().parent
OUT, LEDGER = HERE / 'out', HERE / 'ledger.json'
PRICE = {'fal-ai/nano-banana-pro': 0.15, 'fal-ai/nano-banana-2': 0.12}   # a 2K picture (fal.ai's pages, 2026-12-22)


def key():
    if os.environ.get('FAL_KEY'):
        return os.environ['FAL_KEY'].strip()
    for d in HERE.parents:
        f = d / '.env'
        if f.is_file():
            for line in f.read_text().splitlines():
                if line.startswith('FAL_KEY='):
                    return line.split('=', 1)[1].strip().strip('"\'')
    sys.exit('no FAL_KEY: set it, or put it into a .env above this folder')


def ledger():
    return json.loads(LEDGER.read_text()) if LEDGER.exists() else []


def ask(model, body, secret):
    req = urllib.request.Request('https://fal.run/' + model, json.dumps(body).encode(), {
        'Authorization': 'Key ' + secret, 'Content-Type': 'application/json', 'User-Agent': 'art-gen/1'})
    try:
        with urllib.request.urlopen(req, timeout=300) as r:
            return json.load(r)
    except urllib.error.HTTPError as e:
        sys.exit(f'{model}: HTTP {e.code}: {e.read()[:300].decode("utf-8", "replace")}')


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    flags = {a for a in sys.argv[1:] if a.startswith('--')}
    if '--spent' in flags or not args:
        rows = ledger()
        print(f'{len(rows)} pictures, ${sum(r["price"] for r in rows):.2f}')
        return
    name, only = args[0], args[1:]
    spec = json.loads((HERE / f'{name}.json').read_text())
    done = {(r['set'], r['name'], r['model']) for r in ledger()}
    jobs = [(n, m) for n, j in spec['pictures'].items() for m in j.get('models', spec['models'])
            if (not only or n in only) and ('--again' in flags or (name, n, m) not in done)]
    cost = sum(PRICE[m] for _, m in jobs)
    spent = sum(r['price'] for r in ledger() if r['set'] == name)
    print(f'{name}: {len(jobs)} to make, ${cost:.2f}; spent on it ${spent:.2f} of ${spec["budget"]:.2f}')
    if '--dry' in flags or not jobs:
        return
    if spent + cost > spec['budget'] + 1e-9:
        sys.exit('over the budget: raise it in the set only with the owner\'s word')
    secret = key()
    OUT.mkdir(exist_ok=True)

    def make(job):
        n, model = job
        j = spec['pictures'][n]
        shape, layout = spec.get('kinds', {}).get(j.get('as'), (spec.get('aspect', '3:4'), ''))   # (a kind: its aspect and how it is laid out)
        accent = f'One accent colour carries this picture: {j["accent"]}.' if 'accent' in j else ''
        prompt = ' '.join(filter(None, [j['prompt'], layout, spec.get('style'), accent, spec.get('never')]))
        body = {'prompt': prompt, 'num_images': 1, 'aspect_ratio': j.get('aspect', shape),
                'output_format': 'png', 'resolution': j.get('resolution', '2K')}
        refs = [HERE / r for r in j.get('refs', spec.get('refs', []))]
        if refs:
            body['image_urls'] = ['data:image/png;base64,' + base64.b64encode(r.read_bytes()).decode() for r in refs]
        t = time.time()
        answer = ask(model + ('/edit' if refs else ''), body, secret)
        file = f'{name}-{n}-{model.split("/")[-1]}-{int(t)}.png'
        with urllib.request.urlopen(answer['images'][0]['url'], timeout=120) as r:
            (OUT / file).write_bytes(r.read())
        return {'set': name, 'name': n, 'model': model, 'file': file, 'price': PRICE[model],
                'date': time.strftime('%Y-%m-%d'), 'prompt': prompt}, time.time() - t

    with concurrent.futures.ThreadPoolExecutor(8) as pool:      # (eight at once; the ledger written as each comes)
        for done_job in concurrent.futures.as_completed([pool.submit(make, j) for j in jobs]):
            row, secs = done_job.result()
            rows = ledger() + [row]
            LEDGER.write_text(json.dumps(rows, indent=1, ensure_ascii=False) + '\n')
            print(f'  {row["file"]}  {secs:.0f} s', flush=True)


main()
