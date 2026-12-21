# SPDX-License-Identifier: MPL-2.0
"""A QR code (byte mode, versions 1..10, error correction M) as an SVG. svg('https://...')"""
_BLOCKS = {1: (10, [16]), 2: (16, [28]), 3: (26, [44]), 4: (18, [32] * 2), 5: (24, [43] * 2), 6: (16, [27] * 4),
           7: (18, [31] * 4), 8: (22, [38] * 2 + [39] * 2), 9: (22, [36] * 3 + [37] * 2), 10: (26, [43] * 4 + [44])}
_ALIGN = {1: [], 2: [6, 18], 3: [6, 22], 4: [6, 26], 5: [6, 30], 6: [6, 34], 7: [6, 22, 38], 8: [6, 24, 42], 9: [6, 26, 46],
          10: [6, 28, 50]}
_EXP, _LOG = [0] * 512, [0] * 256
_x = 1
for _i in range(255):
    _EXP[_i], _LOG[_x] = _x, _i
    _x = _x << 1 ^ (0x11D if _x & 0x80 else 0)
for _i in range(255, 512):
    _EXP[_i] = _EXP[_i - 255]


def _mul(a, b):
    return _EXP[_LOG[a] + _LOG[b]] if a and b else 0


def _rs(data, n):
    gen = [1]
    for i in range(n):
        gen = [a ^ b for a, b in zip(gen + [0], [0] + [_mul(g, _EXP[i]) for g in gen])]
    rem = [0] * n
    for d in data:
        f = d ^ rem[0]
        rem = [r ^ _mul(gen[k + 1], f) for k, r in enumerate(rem[1:] + [0])]
    return rem


def matrix(text):
    raw = text.encode()
    for v, (ec, blocks) in _BLOCKS.items():
        if 4 + (16 if v > 9 else 8) + 8 * len(raw) <= 8 * sum(blocks):
            break
    else:
        raise ValueError('too long for a QR code: ' + text)
    bits = '0100' + format(len(raw), '016b' if v > 9 else '08b') + ''.join(format(b, '08b') for b in raw)
    room = 8 * sum(blocks)
    bits += '0' * min(4, room - len(bits))
    bits += '0' * (-len(bits) % 8)
    data = [int(bits[i:i + 8], 2) for i in range(0, len(bits), 8)]
    data += [(0xEC, 0x11)[i % 2] for i in range(sum(blocks) - len(data))]
    parts, at = [], 0
    for b in blocks:
        parts.append(data[at:at + b])
        at += b
    codes = [_rs(p, ec) for p in parts]
    stream = [p[i] for i in range(max(blocks)) for p in parts if i < len(p)] + [c[i] for i in range(ec) for c in codes]
    n = 17 + 4 * v
    m, fixed = [[0] * n for _ in range(n)], [[False] * n for _ in range(n)]

    def put(r, c, on):
        if 0 <= r < n and 0 <= c < n:
            m[r][c], fixed[r][c] = int(on), True
    for r0, c0 in ((0, 0), (0, n - 7), (n - 7, 0)):
        for r in range(-1, 8):
            for c in range(-1, 8):
                put(r0 + r, c0 + c, 0 <= r < 7 and 0 <= c < 7 and (r in (0, 6) or c in (0, 6) or 2 <= r <= 4 and 2 <= c <= 4))
    for r0 in _ALIGN[v]:
        for c0 in _ALIGN[v]:
            if not (r0 == 6 and c0 in (6, n - 7) or c0 == 6 and r0 == n - 7):
                for r in range(-2, 3):
                    for c in range(-2, 3):
                        put(r0 + r, c0 + c, max(abs(r), abs(c)) != 1)
    for i in range(8, n - 8):
        put(6, i, i % 2 == 0)
        put(i, 6, i % 2 == 0)
    put(n - 8, 8, 1)
    for i in range(9):
        for r, c in ((8, i), (i, 8), (8, n - 1 - i if i < 8 else 8), (n - 1 - i if i < 7 else 8, 8)):
            fixed[r][c] = True
    if v >= 7:
        rem = v
        for _ in range(12):
            rem = rem << 1 ^ (0x1F25 if rem >> 11 else 0)
        info = v << 12 | rem
        for i in range(18):
            put(n - 11 + i % 3, i // 3, info >> i & 1)
            put(i // 3, n - 11 + i % 3, info >> i & 1)
    seq = ''.join(format(b, '08b') for b in stream)
    k, up, c = 0, True, n - 1
    while c > 0:
        c -= c == 6
        for r in (range(n - 1, -1, -1) if up else range(n)):
            for cc in (c, c - 1):
                if not fixed[r][cc]:
                    m[r][cc] = int(seq[k]) if k < len(seq) else 0
                    k += 1
        up, c = not up, c - 2
    masks = [lambda r, c: (r + c) % 2, lambda r, c: r % 2, lambda r, c: c % 3, lambda r, c: (r + c) % 3,
             lambda r, c: (r // 2 + c // 3) % 2, lambda r, c: r * c % 2 + r * c % 3, lambda r, c: (r * c % 2 + r * c % 3) % 2,
             lambda r, c: ((r + c) % 2 + r * c % 3) % 2]
    best = None
    for num, f in enumerate(masks):
        t = [[m[r][c] ^ (not fixed[r][c] and f(r, c) == 0) for c in range(n)] for r in range(n)]
        rem = num                                              # (level M: 00)
        for _ in range(10):
            rem = rem << 1 ^ (0x537 if rem >> 9 else 0)
        fmt = (num << 10 | rem) ^ 0x5412
        for i in range(15):
            b = fmt >> i & 1
            r, c = (i, 8) if i < 6 else (i + 1, 8) if i < 8 else (n - 15 + i, 8)
            t[r][c] = b
            r, c = (8, n - 1 - i) if i < 8 else (8, 7) if i == 8 else (8, 14 - i)
            t[r][c] = b
        t[n - 8][8] = 1
        t = [[int(x) for x in row] for row in t]
        cost = 0
        for lines in (t, list(zip(*t))):
            for row in lines:
                s = ''.join(map(str, row))
                run = 1
                for a, b in zip(s, s[1:] + 'x'):
                    if a == b:
                        run += 1
                    else:
                        cost += run - 2 if run >= 5 else 0
                        run = 1
                cost += 40 * (s.count('10111010000') + s.count('00001011101'))
        cost += 3 * sum(t[r][c] == t[r + 1][c] == t[r][c + 1] == t[r + 1][c + 1] for r in range(n - 1) for c in range(n - 1))
        cost += 10 * int(abs(sum(map(sum, t)) * 20 / n / n - 10))
        if best is None or cost < best[0]:
            best = (cost, t)
    return best[1]


def svg(text, title=''):
    t = matrix(text)
    n = len(t)
    d = ''.join(f'M{c + 2} {r + 2}h1v1h-1z' for r in range(n) for c in range(n) if t[r][c])
    return (f'<svg class="qr" viewBox="0 0 {n + 4} {n + 4}" role="img" aria-label="{title or text}" shape-rendering="crispEdges">'
            f'<rect width="{n + 4}" height="{n + 4}" fill="#fff"/><path d="{d}" fill="#0a0c11"/></svg>')
