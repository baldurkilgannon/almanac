#!/usr/bin/env python3
"""Draws src/ui/pixels.png, the sheet of small pictures: 64 by 64 pixels each, eight to a
row, in the order of NAMES in src/ui/Pixels.js.   tools/pixels.py [sheet.png]
Needs Pillow and numpy. Shapes are given on a 32 by 32 grid and drawn twice as fine.
Each is lit by a low warm sun from the upper left, in muted tones, with the grain of
what it is: fur and feathers in strokes, wood and stone in specks, clouds in billows."""
import os, sys
import numpy as np
from PIL import Image

N, FINE = 64, 2
Y, X = (np.mgrid[0:N, 0:N] + 0.5) / FINE
# Dark to light; shadows lean to violet and lights to yellow.
RAMPS = {k: [tuple(int(h[i:i + 2], 16) for i in (0, 2, 4)) for h in v.split()] for k, v in dict(
    gold='3d2a2a 6b4630 99693a c2924e ddb873 f2dca4', orange='3a2228 653428 8f4d30 b56c3e d2935c ecc18c', red='2e1c2a 54262e 7b3a38 9f5647 bf7c62 dcab8a',
    pink='46303e 6b4a55 94686c b58a86 cfaea2 e6d0c0', violet='1f1d38 332f52 4d466e 6c638c 9089a8 bcb4c4', blue='172438 263c54 3a5a74 577f95 84a7b2 bdd0cc',
    teal='182c34 27474c 3d6562 5d877b 8aab96 bccdb2', green='1a2a28 2c4034 455a3c 64784a 8d9a62 c0c08c', brown='2a2026 46332e 654a3a 87664c ab8a68 d2b790',
    dark='1f1a22 33292c 4b3b38 665248 877060 b09a80', tan='43363a 6b5650 927a68 b59c80 d0bb9a eadcbc', cream='4c4c58 73737a 9c9a98 c2bcb0 ddd6c4 f3ecd8',
    steel='22283a 374252 53616e 78878e a2adac d0d3c8', coal='11131c 1b1f2a 292f3b 3c444f 586068 868a88', night='0d1426 14203a 1f3050 33496a 566c86 8a9ba6').items()}
LIGHT = np.array([-0.52, -0.66, 0.54])
SMOOTH = {'gold', 'violet', 'blue', 'night', 'pink', 'coal'}
GREY = np.array([.3, .59, .11])


# Every colour a little greyer than its ramp, and any shade between two tones.
def shade(ramp, tone):
    ramp, tone = np.array(RAMPS[ramp], float), np.clip(tone, 0, 5)
    low = np.floor(tone).astype(int)
    c = ramp[low] + (ramp[np.minimum(low + 1, 5)] - ramp[low]) * (tone - low)[..., None]
    return np.clip(c * .86 + (c @ GREY)[..., None] * .14, 0, 255).astype(np.uint8)


# Noise from -1 to 1, drawn out `long` pixels along an angle.
def grain(seed, long=1, turn=0.0, soft=0):
    n = np.random.default_rng(seed).normal(size=(N, N))
    for _ in range(soft):
        n = (np.roll(n, 1, 0) + np.roll(n, -1, 0) + np.roll(n, 1, 1) + np.roll(n, -1, 1) + n) / 5
    if long > 1:
        dx, dy = np.cos(np.radians(turn)), np.sin(np.radians(turn))
        n = sum(np.roll(n, (round(k * dy), round(k * dx)), (0, 1)) for k in range(long)) / long
    return np.clip(n / (n.std() * 2), -1, 1)


def E(cx, cy, rx, ry=None, turn=0):
    a, dx, dy = np.radians(turn), X - cx, Y - cy
    return ((dx * np.cos(a) + dy * np.sin(a)) / rx) ** 2 + ((dy * np.cos(a) - dx * np.sin(a)) / (ry or rx)) ** 2 <= 1


def P(*p):
    p, inside = list(zip(p[::2], p[1::2])), np.zeros((N, N), bool)
    for (x1, y1), (x2, y2) in zip(p, p[1:] + p[:1]):
        if y1 != y2:
            inside ^= ((y1 > Y) != (y2 > Y)) & (X < (x2 - x1) * (Y - y1) / (y2 - y1) + x1)
    return inside


def R(x, y, w, h):
    return (X > x) & (X < x + w) & (Y > y) & (Y < y + h)


def L(wide, *p):
    p, near = list(zip(p[::2], p[1::2])), np.full((N, N), 99.0)
    for (x1, y1), (x2, y2) in zip(p, p[1:]):
        t = np.clip(((X - x1) * (x2 - x1) + (Y - y1) * (y2 - y1)) / max(1e-9, (x2 - x1) ** 2 + (y2 - y1) ** 2), 0, 1)
        near = np.minimum(near, np.hypot(X - x1 - t * (x2 - x1), Y - y1 - t * (y2 - y1)))
    return near <= wide / 2


def rim(m):
    p = np.pad(m, 1)
    return m & ~(p[:-2, 1:-1] & p[2:, 1:-1] & p[1:-1, :-2] & p[1:-1, 2:])


def flip(m):
    return m[:, ::-1]


class Picture:
    def __init__(self):
        self.a = np.zeros((N, N, 4), np.uint8)
        self.count, self.turn, self.rough = 0, 24, None

    # How this one's surfaces are: strokes at an angle, of a strength.
    def coat(self, turn, rough=.55):
        self.turn, self.rough = turn, rough

    def ink(self, m, ramp, tone):
        self.count += 1
        t = tone + (0 if ramp in SMOOTH else .22 * grain(self.count + 900, 2, self.turn))
        self.a[m] = np.dstack([shade(ramp, t * np.ones((N, N))), np.full((N, N), 255, np.uint8)])[m]

    # A rounded part; `edge` is the tone of its outline (None for none), `lift` lightens it.
    def put(self, m, ramp, edge=0, lift=0.0, round_=1.0):
        if not m.any():
            return
        out = (np.argwhere(~np.pad(m, 1)) - 0.5) / FINE
        d = np.sqrt(((X[..., None] - out[:, 1]) ** 2 + (Y[..., None] - out[:, 0]) ** 2).min(-1)) * m
        t = np.clip(d / max(d.max(), 1), 0, 1)
        high = np.sqrt(1 - (1 - t) ** 2) * d.max() * round_
        for _ in range(7):
            p = np.pad(high, 1, mode='edge')
            high = (p[:-2, 1:-1] + p[2:, 1:-1] + p[1:-1, :-2] + p[1:-1, 2:] + 2 * high) / 6
        self.count += 1
        gy, gx = np.gradient(high, 1 / FINE)
        lit = (-gx * LIGHT[0] - gy * LIGHT[1] + LIGHT[2]) / np.sqrt(gx ** 2 + gy ** 2 + 1)
        # Strokes for a coat, billows for a cloud, next to nothing on what is polished.
        if ramp in SMOOTH and self.rough is None: g = .1 * grain(self.count, 1, 0, 2)
        elif self.rough is None: g = .38 * grain(self.count, 1, 0, 1)
        else: g = self.rough * (grain(self.count, 5, self.turn) + .5 * grain(self.count + 50, 2, self.turn - 20))
        tone = 1.9 + 2.75 * lit + lift + g * np.clip(d, 0, 1.5) / 1.5
        # Light bounced from the ground lifts the far edge a touch; what lies under is dark.
        ys = np.where(m.any(1))[0]; tall = max(1, ys[-1] - ys[0])
        tone -= .55 * np.clip((np.arange(N)[:, None] - ys[0]) / tall, 0, 1) ** 2
        if edge is not None:
            q = np.pad(m, 1)
            tone = np.where(m & ~(q[2:, 1:-1] & q[1:-1, 2:]), np.minimum(tone, 1.1), tone)
            tone = np.where(m & ~q[:-2, 1:-1] & q[2:, 1:-1] & (tone >= 2.6), tone + .8, tone)
            # A soft shadow on whatever it lies over.
            s = np.pad(m, 3)
            fall = (s[2:-4, 2:-4] | s[1:-5, 1:-5]) & ~m & (self.a[..., 3] > 0)
            self.a[fall, :3] = (self.a[fall, :3] * .72).astype(np.uint8)
        # Half tones only, so it stays a drawing in pixels.
        tone = np.round(np.clip(tone, .4, 5) * 2.5) / 2.5
        self.a[m] = np.dstack([shade(ramp, tone), np.full((N, N), 255, np.uint8)])[m]

    def dots(self, ramp, tone, *p):
        for x, y in zip(p[::2], p[1::2]):
            x, y = int(x * FINE), int(y * FINE)
            self.a[y:y + FINE, x:x + FINE] = (*shade(ramp, np.array(float(tone))), 255)
            if tone < 5: self.a[y + FINE - 1, x + FINE - 1, 3] = 255

    # Dark and wet, with the sky in it.
    def eye(self, x, y, big=1):
        self.ink(E(x + .5, y + .5, 1.02, .8), 'coal', 0)
        self.a[int(y * FINE), int(x * FINE)] = (*shade('steel', np.array(3.6)), 255)

    def star(self, x, y, ramp='gold', big=1):
        self.dots(ramp, 5, x, y)
        for k in range(1, big + 1):
            self.dots(ramp, 4 if k == 1 else 3, x - k, y, x + k, y, x, y - k, x, y + k)


ALL = {}


# The way each coat lies; anything else is wood, stone, leaf or cloud.
COATS = dict(owl=(80, .5), hawk=(70, .5), squirrel=(60, .55), deer=(20, .4), rabbit=(35, .5), bat=(75, .4), otter=(40, .5), raccoon=(35, .6), paw=(80, .3),
             hedgehog=(-40, .6), frog=(0, .15), lizard=(80, .15), snake=(20, .2))


def picture(f):
    p = Picture()
    if f.__name__ in COATS: p.coat(*COATS[f.__name__])
    f(p)
    ALL[f.__name__.rstrip('_')] = p.a
    return f


# A little window on a landscape: sky from `top` to `low`, each a (ramp, tone).
FRAME = R(1, 1, 30, 30) & ~(R(1, 1, 1, 1) | R(30, 1, 1, 1) | R(1, 30, 1, 1) | R(30, 30, 1, 1))


def scene(p, *bands):
    size = 21 / len(bands)
    for i, (ramp, tone) in enumerate(bands):
        p.ink(FRAME & (Y > 1 + i * size), ramp, tone)
        if i: p.ink(FRAME & (np.floor(Y) == int(1 + i * size)) & ((X + Y) % 2 < 1), *bands[i - 1])


def pines(p, ramp, tone, base, *trees):
    for x, high in trees:
        for k in range(int(high)):
            p.ink(FRAME & (np.abs(X - x - .5) < .6 + (k % 3 + k * .42) * .62) & (np.floor(Y) == int(base - high + k)), ramp, tone)


@picture
def almanac(p):
    scene(p, ('blue', 2), ('blue', 3), ('pink', 3), ('orange', 4), ('gold', 4), ('gold', 5))
    p.ink(E(17, 17, 5), 'gold', 5); p.ink(E(17, 17, 3.6), 'cream', 5)
    p.ink(L(1, 4, 8, 13, 8) | L(1, 18, 6, 27, 6), 'pink', 4); p.ink(L(1, 7, 11, 12, 11), 'orange', 5)
    p.ink(FRAME & (Y > 20 - 3 * np.sin(X / 5)) & (Y < 22), 'violet', 2); p.ink(FRAME & (Y > 21), 'blue', 2); p.ink(FRAME & (Y > 26), 'blue', 1)
    for y, w in ((22, 5), (23, 3), (24, 4), (25, 2), (27, 3), (29, 2)): p.ink(R(17 - w, y, 2 * w, 1), 'gold', 5 if y < 25 else 4)
    p.ink(R(4, 24, 5, 1) | R(24, 26, 4, 1), 'blue', 3)
    pines(p, 'night', 1, 23, (3, 14), (7, 9), (28, 12)); p.ink(FRAME & (Y > 22) & (Y < 24) & ((X < 10) | (X > 24)), 'night', 1)


@picture
def garden(p):
    p.put(L(2.2, 16, 21, 16, 13, 15, 9), 'green', 1)
    p.put(P(16, 15, 12, 15, 6, 13, 2, 7, 2, 4, 8, 3, 13, 6, 16, 11), 'green')
    p.put(P(16, 13, 17, 8, 21, 3, 27, 1, 30, 2, 30, 6, 26, 11, 20, 13), 'green', 0, .5)
    p.ink(L(.9, 5, 6, 10, 9, 15, 13), 'green', 1); p.ink(L(.9, 27, 4, 21, 8, 17, 12), 'green', 2)
    p.put(P(8, 22, 24, 22, 22, 31, 10, 31), 'orange'); p.put(R(6, 18, 20, 5), 'orange', 0, .4)
    p.ink(R(8, 18, 16, 2) & ~R(15, 18, 2, 1), 'dark', 1); p.dots('dark', 3, 10, 18, 13, 19, 19, 18, 22, 19)
    p.ink(R(9, 23, 14, 1), 'orange', 0)


def bird(body='brown', wing='dark', breast='red', belly='cream', beak='dark', eye=None, cap=None):
    def draw(p):
        p.ink(L(2, 1, 28, 31, 26), 'dark', 2); p.ink(L(1, 1, 27, 31, 25), 'dark', 4)
        p.put(P(0, 27, 1, 24, 11, 16, 14, 20), wing); p.put(E(16, 17, 8.6, 5.6, -32) | E(22, 9.6, 4.3, 4), body)
        p.put(P(24, 12, 24.5, 16, 21, 21, 15, 23.5, 14, 21, 20, 16), breast, None, .3); p.ink(L(2, 14, 23, 18, 22.5), belly, 3)
        p.ink(P(25.5, 8, 30, 10, 25.5, 11), beak, 2); p.ink(P(25.5, 8, 30, 10, 25.5, 9.4), beak, 3)
        if cap: p.put(E(22, 7.2, 3.9, 1.9), cap, None)
        p.put(P(20, 12, 19, 18, 12, 21, 5, 23, 9, 18, 14, 13), wing, 0, .3); p.ink(L(.8, 17, 15, 9, 20) | L(.8, 18, 17, 11, 21), wing, 1); p.ink(L(.8, 18, 13, 11, 17.5), wing, 4)
        p.eye(23, 9)
        if eye: p.dots(eye, 5, 22, 9)
        p.ink(L(1, 16, 23, 17, 26) | L(1, 19, 22, 20, 26), 'dark', 1)
    return draw


for name, how in dict(animals=(), sparrow=('brown', 'dark', 'tan', 'cream', 'dark', None, 'orange'), crow=('coal', 'coal', 'coal', 'coal', 'steel', 'steel'), blueBird=('blue', 'blue', 'orange'),
                      redBird=('red', 'red', 'red', 'orange', 'gold'), yellowBird=('gold', 'coal', 'gold', 'cream', 'orange', None, 'coal'), whiteBird=('cream', 'steel', 'cream', 'cream', 'orange'),
                      grayBird=('steel', 'steel', 'cream', 'cream', 'coal'), greenBird=('green', 'green', 'teal', 'cream', 'coal')).items():
    q = Picture(); q.coat(-34, .45); bird(*how)(q); ALL[name] = q.a


@picture
def tarot(p):
    p.put(P(12, 3, 28, 6, 24, 31, 8, 28), 'violet', 0, -1)
    p.put(R(5, 1, 18, 28), 'cream'); p.put(R(7, 3, 14, 24), 'violet', 1)
    p.put(P(14, 6, 16, 12, 20.5, 12.5, 17, 16, 18.6, 21.5, 14, 18.5, 9.4, 21.5, 11, 16, 7.5, 12.5, 12, 12), 'gold', 1, .8)
    for x, y in ((9, 5), (18, 5), (9, 24), (18, 24)): p.star(x, y, 'pink')


@picture
def charts(p):
    p.put(E(16, 16, 15), 'gold'); p.put(E(16, 16, 12.6), 'night', 0, .3)
    for k in range(12):
        a = np.pi * k / 6
        p.ink(L(.9, 16 + 13 * np.cos(a), 16 + 13 * np.sin(a), 16 + 14 * np.cos(a), 16 + 14 * np.sin(a)), 'gold', 1)
    p.ink(rim(E(16, 16, 8.2)), 'blue', 3)
    for k in range(4):
        a = np.pi * k / 2 + .5
        p.ink(L(.8, 16, 16, 16 + 8 * np.cos(a), 16 + 8 * np.sin(a)), 'blue', 2)
    p.ink(L(.8, 9.5, 13.5, 22.5, 11), 'red', 4); p.ink(L(.8, 9.5, 13.5, 19.5, 23), 'green', 4)
    p.put(E(16, 16, 2.6), 'gold', 1, 1)
    p.put(E(9.5, 13.5, 1.8), 'pink', 2); p.put(E(22.5, 11, 1.8), 'red', 2); p.put(E(19.5, 23, 1.8), 'green', 2)
    p.star(12, 7, 'cream'); p.star(24, 19, 'cream')


@picture
def horoscope(p):
    p.put(P(8, 25, 24, 25, 28, 31, 4, 31), 'gold'); p.put(R(9, 23, 14, 3), 'orange')
    p.put(E(16, 13, 12.2), 'violet')
    p.ink(E(18, 17, 7, 4) & ~E(16, 14.5, 8, 4.5), 'pink', 3); p.ink(E(11, 18, 3.5, 1.2, 25), 'pink', 2)
    p.put(P(18, 6.5, 19.2, 10.4, 23, 11.5, 19.2, 12.8, 18, 17, 16.8, 12.8, 13, 11.5, 16.8, 10.4), 'gold', 2, 1)
    p.ink(E(9.5, 8, 2.8, 1.5, -45), 'cream', 5); p.dots('cream', 4, 7, 12, 14, 4); p.star(12, 14, 'cream')


@picture
def moon(p):
    scene(p, ('night', 0), ('night', 1), ('night', 1), ('night', 2), ('night', 3))
    p.ink(E(17, 12, 9.4), 'night', 3); p.put(E(17, 12, 7.8), 'cream', None, .6, .6)
    for x, y, a, b in ((14, 9, 2.4, 1.9), (18.5, 11, 2.2, 1.6), (15, 14.5, 2, 1.5), (20.5, 15, 1.4, 1.1)): p.ink(E(x, y, a, b), 'cream', 3)
    p.dots('cream', 2, 14, 9, 18, 11, 15, 15); p.dots('cream', 4, 4, 4, 28, 5, 5, 13, 27, 20)
    p.ink(FRAME & (Y > 24) & (Y < 27), 'night', 4); p.ink(L(1, 5, 23, 13, 23) | L(1, 18, 22, 28, 22), 'night', 4)
    pines(p, 'night', 0, 30, (4, 13), (9, 8), (14, 6), (22, 7), (27, 14)); p.ink(FRAME & (Y > 28), 'night', 0)


@picture
def sky(p):
    scene(p, ('night', 0), ('night', 1), ('night', 2), ('teal', 1), ('teal', 2))
    m = L(7, 27, 1, 9, 23) & FRAME; p.ink(m & ((X * 3 + Y * 5) % 7 < 4), 'night', 3); p.ink(L(3, 26, 2, 11, 21) & ((X * 5 + Y * 3) % 6 < 3), 'violet', 3)
    p.dots('cream', 5, 5, 5, 23, 6, 17, 13, 28, 14, 9, 11); p.dots('cream', 4, 12, 3, 20, 10, 4, 14, 26, 19, 14, 17, 19, 4); p.dots('blue', 4, 8, 7, 28, 8, 22, 17, 6, 18)
    pines(p, 'night', 0, 29, (3, 9), (28, 12), (24, 7)); p.ink(FRAME & (Y > 27 - np.sin(X / 6)), 'night', 0)
    p.ink(L(3.4, 10, 21, 17, 16) | L(1.2, 12, 20, 9, 28) | L(1.2, 13, 20, 17, 28) | L(1.2, 12.5, 20, 13, 28), 'coal', 0); p.ink(L(1, 11, 18.5, 17, 14.5), 'steel', 3)


@picture
def dictionary(p):
    p.put(P(4, 4, 7, 2, 28, 2, 28, 27, 25, 30, 4, 30), 'red', 0, -.6)
    p.put(P(6, 25, 28, 25, 28, 29, 6, 29), 'cream', 1); p.ink(R(7, 27, 20, 1), 'cream', 2)
    p.put(R(4, 2, 22, 24), 'red', 0, .2, .5); p.ink(R(4, 2, 4, 24), 'red', 1); p.ink(R(7, 3, 1, 22), 'red', 0); p.ink(R(5, 3, 1, 25), 'red', 2)
    b = R(10, 5, 14, 14); p.ink(rim(b), 'gold', 4); p.ink(rim(b) & (X + Y > 28), 'gold', 3)
    p.ink(L(1.6, 14, 16, 17, 8, 20, 16), 'gold', 5); p.ink(R(15, 13, 4, 1), 'gold', 4)
    p.put(P(20, 24, 24, 24, 24, 32, 22, 30, 20, 32), 'blue', 1); p.ink(R(11, 21, 12, 1), 'gold', 3)


@picture
def look(p):
    p.put((E(15, 17, 14, 13) & ~E(24, 25, 5.5, 4.4)) & ~E(19.5, 21, 2.2), 'brown', 0, .9, .5)
    for x, y, c in ((8, 12, 'red'), (15, 8, 'gold'), (22, 11, 'green'), (6.5, 19, 'blue'), (11.5, 25, 'violet')):
        p.put(E(x, y, 3.1, 2.7), c, 1, .5)
    p.put(L(2.4, 30, 2, 20, 18), 'gold', 0); p.put(L(3, 21.5, 15.5, 19.5, 18.5), 'steel'); p.put(P(20.5, 17, 18, 22, 15, 23, 17, 17), 'red')


@picture
def owl(p):
    p.ink(L(2.4, 1, 28, 31, 27), 'dark', 2); p.ink(L(1, 1, 27, 31, 26), 'dark', 4); p.put(P(12, 24, 20, 24, 18, 32, 14, 32), 'dark')
    p.put(E(16, 18, 7.2, 9.4) | E(16, 8.4, 6.4, 5.6) | P(9.6, 2, 13, 4.4, 10, 8) | P(22.4, 2, 19, 4.4, 22, 8), 'brown'); p.put(E(16, 19, 4, 7), 'tan', None, -.4)
    for y in range(14, 26, 3): p.dots('dark', 1, 13, y, 15, y + 1, 17, y, 19, y + 1)
    w = P(8.6, 13, 11.6, 16, 12.4, 27, 9, 23); p.put(w, 'dark'); p.put(flip(w), 'dark'); p.ink(E(13, 8.4, 2.6) | E(19, 8.4, 2.6), 'tan', 3)
    for x in (12, 18): p.ink(R(x, 7, 2, 2), 'gold', 4); p.dots('coal', 0, x + (x < 15), 8)
    p.dots('coal', 1, 15, 10, 16, 10, 15, 11); p.ink(R(13, 26, 2, 2) | R(17, 26, 2, 2), 'tan', 2)


@picture
def hawk(p):
    p.put(P(2, 31, 8, 20, 13, 24, 6, 32), 'red'); p.ink(R(1, 29, 30, 2), 'dark', 2); p.ink(R(1, 30, 30, 1), 'dark', 0)
    p.put(E(16, 18, 8, 10.5, 15) | E(18, 7.5, 6, 5.8), 'dark'); p.put(P(20, 11, 24, 15, 24, 22, 19, 27, 15, 27, 16, 17), 'tan', None)
    for y in (15, 18, 21, 24): p.dots('dark', 2, 19, y, 22, y, 20, y + 1)
    p.put(E(11, 19, 4.8, 9.5, 18), 'brown'); p.ink(L(.9, 8, 24, 12, 14) | L(.9, 11, 26, 14, 17), 'brown', 1)
    p.put(P(23, 5, 28, 7, 28.5, 11.5, 26, 9.5, 23, 10), 'gold', 0); p.dots('coal', 1, 27, 10, 28, 10)
    p.eye(20, 6); p.ink(R(18, 5, 6, 1), 'dark', 0); pass
    p.ink(R(15, 27, 3, 3) | R(20, 27, 3, 3), 'gold', 3)


def waterfowl(head, back, side, neck, long_=0, bill='gold'):
    def draw(p):
        p.put(P(2, 14, 10, 17, 8, 24, 3, 21), back); p.put(E(16, 21, 13, 6.6), side); p.put(E(13, 18.5, 8.5, 4.3, 8), back)
        p.ink(L(.9, 7, 20, 13, 21, 20, 19), back, 1)
        if long_: p.put(L(5, 24, 20, 25.5, 14, 22, 8), neck)
        else: p.ink(R(18, 14, 8, 2), neck, 4)
        p.put(E(21.5, 8 - long_ * 2, 5.4 - long_, 5.6 - long_) | (E(22, 11, 4, 3.5) if not long_ else E(22, 7, 3)), head)
        if not long_: p.ink(R(19, 14, 7, 2), neck, 5)
        p.put(P(25.5, 7 - long_ * 2, 31, 10 - long_ * 2, 25.5, 12 - long_ * 2), bill, 1); p.eye(22, 6 - long_ * 2)
        p.ink(R(1, 27, 30, 3), 'blue', 2); p.dots('blue', 4, 3, 27, 4, 27, 5, 27, 12, 28, 13, 28, 20, 27, 21, 27, 22, 27, 27, 28, 28, 28, 8, 29, 9, 29)
    return draw


for name, how in dict(duck=('green', 'dark', 'steel', 'cream'), goose=('coal', 'dark', 'brown', 'coal', 1, 'coal'), swan=('cream', 'cream', 'cream', 'cream', 1, 'orange')).items():
    q = Picture(); q.coat(12, .35); waterfowl(*how)(q)
    if name == 'goose': q.ink(E(21, 8.3, 2, 1.6), 'cream', 5)
    ALL[name] = q.a


@picture
def squirrel(p):
    p.put(E(8, 12, 7, 10, 12) | E(12, 5, 6, 4.4), 'orange', 0, -.4); p.put(E(9, 14, 3.2, 7, 12), 'tan', None, .3)
    p.put(E(18, 23, 7.2, 8), 'orange', 0, -.4); p.put(E(20.5, 23, 3.8, 6), 'cream', None)
    p.put(P(20, 5, 23, 2, 25, 8), 'orange', 0, -.4); p.put(E(23.5, 11.5, 6, 5.2), 'orange', 0, -.4); p.put(E(27, 13.5, 3, 2.2), 'cream', None)
    p.eye(24, 10); p.dots('coal', 0, 29, 12, 29, 13); p.put(L(3, 19, 19, 25, 20), 'orange', 0, -.4); p.put(E(26.5, 19.5, 2.4, 2.8), 'brown'); p.ink(R(25, 16, 4, 2), 'dark', 1)
    p.put(E(17, 30, 6, 1.9), 'orange', 0, -.4)


def ground(p, y=29):
    p.ink(E(16, y + .5, 15, 1.6), 'green', 1); p.ink(E(14, y, 12, .8), 'green', 2)


def legs(p, ramp, tone, *each):
    for i, (x, y, foot) in enumerate(each): p.ink(L(2.3, x, y, x + (foot - x) * .2, y + 3.4) | L(1.15, x, y, x + (foot - x) * .3 - .5, (y + 29) / 2, foot, 28.6) | L(1.5, foot, 28.8, foot + .8, 28.8), ramp, tone + i % 2)


@picture
def deer(p):
    ground(p); legs(p, 'brown', 1, (9, 18, 8), (11, 18, 10), (19, 18, 18), (21, 18, 21))
    p.ink(L(1, 23, 6, 20, 4, 19, 0) | L(1, 20, 3, 17, 2) | L(1, 24, 6, 25, 3, 23.5, 0) | L(1, 25, 3, 28, 1), 'tan', 3)
    p.put(E(14.5, 16, 8.6, 4.3, 4), 'brown'); p.put(P(18, 13, 22, 7, 26, 9, 22, 19), 'brown'); p.put(P(22, 6, 25, 5.6, 30, 9.6, 29, 11, 24, 10.6), 'brown')
    p.put(P(19, 5, 23, 6, 22, 8), 'brown', None); p.ink(L(1, 10, 19.5, 18, 19.5), 'tan', 3); p.put(P(5, 13, 7, 13, 7, 18, 5, 17), 'cream', None); p.eye(25, 7); p.dots('coal', 0, 29, 10); p.dots('cream', 3, 24, 12, 23, 13)


@picture
def rabbit(p):
    ground(p); p.put(E(5, 23, 2.4), 'cream'); p.put(E(12, 21, 8, 7), 'tan', 0, -.5); p.put(E(20, 21, 5, 6), 'tan', 0, -.5)
    p.put(E(17, 6.5, 1.7, 5.6, -22), 'tan', 0, -.6); p.put(E(20.6, 6, 1.8, 5.8, -8), 'tan', 0, -.4); p.ink(L(1, 20.4, 3, 21, 9), 'pink', 3)
    p.put(E(23.5, 14, 4.6, 3.7, 14), 'tan', 0, -.3); p.eye(24, 13); p.dots('dark', 1, 27, 14); p.put(E(11, 25, 5, 3.4), 'tan', 0, -.2); p.ink(L(2, 8, 28.5, 15, 28.5) | L(1.8, 21, 25, 22.5, 28.5), 'tan', 3); p.ink(L(1.4, 18, 24, 21, 19), 'cream', 3)


def vixen(coat, sock, tip):
    def draw(p):
        ground(p); legs(p, sock, 1, (10, 19, 8), (12, 19, 11), (19, 19, 19), (21, 18, 22))
        p.put(P(9, 15, 5, 18, 1, 24, 1, 28, 4, 27, 8, 23, 11, 19), coat); p.put(P(1, 24, 3.5, 25, 4, 27, 1, 28.5), tip, None)
        p.put(E(15, 17, 7.6, 3.9), coat); p.put(P(18, 14, 21, 9, 25, 11, 22, 20), coat); p.put(P(20, 8, 21, 3, 23.4, 6.4, 25, 3.4, 25.6, 8, 31, 12, 26, 13.6, 21, 12.6), coat)
        p.ink(P(23.5, 12, 30, 12, 26, 14, 23, 17, 21.6, 19), 'cream', 4); p.ink(L(1, 11, 20.5, 18, 20.5), 'cream', 2); p.eye(25, 9); p.dots('coal', 0, 30, 11, 21, 4)
    return draw


for name, how in (('fox', ('orange', 'coal', 'cream')), ('coyote', ('brown', 'brown', 'coal'))):
    q = Picture(); q.coat(22, .5); vixen(*how)(q); ALL[name] = q.a


@picture
def bat(p):
    p.ink(E(22, 9, 7), 'cream', 3); p.ink(E(21.4, 8.4, 6.2), 'cream', 4)
    w = P(15.4, 14, 11, 8, 6, 6, 0, 13, 0, 18, 4, 16, 6, 20, 9, 17, 12, 21, 15, 18); p.put(w, 'dark', 0, -1); p.put(flip(w), 'dark', 0, -1)
    k = L(.8, 11, 9, 6, 19) | L(.8, 11, 9, 12, 20) | L(.8, 10, 8, 1, 15); p.ink(k | flip(k), 'dark', 1); p.put(E(16, 17, 2.3, 4.6), 'dark'); p.put(E(16, 12, 2.2, 2) | P(13.6, 7.6, 16, 11, 14, 12) | P(18.4, 7.6, 16, 11, 18, 12), 'dark', 0, .2)


@picture
def frog(p):
    p.put(E(16, 28, 15, 3), 'green', 0, -.6); p.ink(R(1, 29, 30, 2), 'blue', 1)
    p.put(P(4, 24, 10, 15, 19, 9, 26, 11, 30, 15, 27, 18, 24, 22, 14, 26), 'green'); p.put(E(22, 9.6, 3, 2.5), 'green'); p.ink(E(22.6, 9.6, 1.6, 1.3), 'gold', 4); p.dots('coal', 0, 22, 9, 23, 9)
    p.ink(P(28, 17, 25, 21, 17, 25, 20, 19), 'cream', 3); p.ink(L(.8, 22, 16.4, 29.5, 15.5), 'green', 0); p.put(E(9, 22, 6, 3.6, -20), 'green', 0, .3); p.put(L(2.2, 21, 21, 22, 26, 26, 27), 'green'); p.ink(L(1.6, 4, 26.6, 14, 27), 'green', 4)
    p.dots('green', 1, 13, 15, 16, 13, 11, 18, 17, 16, 7, 21, 11, 22)


@picture
def snake(p):
    p.put(E(16, 26, 13.6, 5), 'green'); p.put(E(16, 21, 10.4, 4.4), 'green', 0, .2); p.put(L(5.4, 20, 19, 12, 16, 13, 11, 17, 7), 'green', 0, .3)
    for x, y in ((5, 26), (10, 28), (16, 28), (22, 28), (27, 26), (9, 21), (15, 22), (21, 21), (13, 15), (12, 11)): p.put(E(x + .5, y + .5, 1.7, 1.2), 'gold', None)
    p.put(E(18.5, 6.5, 6, 4.4), 'green', 0, .3); p.eye(20, 4); p.ink(L(.9, 24, 8, 28, 9) | L(.9, 28, 9, 30, 7) | L(.9, 28, 9, 30, 11), 'red', 3); p.dots('green', 0, 22, 8, 21, 9, 20, 9)


@picture
def turtle(p):
    for x in (7, 20): p.put(R(x, 22, 6, 7), 'green')
    p.put(P(0, 24, 5, 19, 6, 24), 'green'); p.put(L(5, 24, 21, 28, 16), 'green'); p.put(E(27, 14, 4.6, 4), 'green', 0, .3); p.eye(28, 12)
    p.put(E(14.5, 20, 12, 12) & (Y < 23), 'brown'); p.put(R(2, 21, 25, 3), 'tan', 0)
    p.ink((L(1, 14.5, 8, 11, 13, 11, 20) | L(1, 11, 13, 18, 13) | L(1, 14.5, 8, 18, 13, 18, 20) | L(1, 11, 13, 4, 15) | L(1, 18, 13, 25, 15)) & E(14.5, 20, 11, 11) & (Y < 20.5), 'brown', 0)
    p.dots('brown', 5, 13, 10, 14, 10, 13, 14, 14, 14, 7, 15, 20, 14)


@picture
def lizard(p):
    p.put(L(3, 17, 20, 13, 26, 18, 30, 25, 28), 'teal'); g = L(2.4, 14, 13, 8, 11, 6, 7) | L(2.4, 15, 20, 9, 21, 7, 26); p.put(g, 'teal'); p.put(L(2.4, 19, 12, 25, 13, 27, 9) | L(2.4, 19, 20, 25, 21, 27, 25), 'teal')
    p.put(E(16.5, 15, 4.6, 8.4), 'teal'); p.put(P(12, 7, 14, 1, 19, 1, 21, 7, 16.5, 10), 'teal', 0, .3); p.ink(L(1, 16.5, 9, 16.5, 21), 'gold', 4)
    p.dots('coal', 0, 13, 4, 19, 4); p.dots('gold', 3, 14, 13, 19, 13, 14, 17, 19, 17)


@picture
def bee(p):
    p.put(E(13, 8, 4.6, 7, -25), 'blue', 2, 1.6); p.put(E(20, 8, 4.4, 6.6, 20), 'blue', 2, 1.6)
    p.put(P(1, 19, 6, 16, 6, 23), 'coal'); b = E(14, 19, 10.6, 7.6); p.put(b, 'gold', 1)
    for x in (7, 13, 19): p.put(b & (np.abs(X - x - (Y - 19) ** 2 * -.03) < 1.7), 'coal', None)
    p.ink(rim(b), 'dark', 0); p.put(E(25, 18, 5, 5.2), 'dark'); p.eye(26, 16, 3); p.ink(L(.9, 25, 13, 27, 9, 30, 9), 'coal', 1)
    for x in (11, 16, 21): p.ink(L(1, x, 26, x + 1, 29), 'coal', 1)


@picture
def butterfly(p):
    a = E(8.5, 10.5, 7.6, 7.4, 30); b = E(10, 22.5, 5.8, 6.4, -20)
    for m, c in ((b, 'violet'), (a, 'blue')): p.put(m, c); p.put(flip(m), c)
    i = E(6.5, 8.5, 2, 1.7); j = E(9, 24, 1.7); p.ink(i | flip(i), 'cream', 5); p.put(j | flip(j), 'gold', None)
    v = L(.8, 14, 15, 6, 13) | L(.8, 14, 14, 10, 5) | L(.8, 14, 17, 8, 26); p.ink((v | flip(v)) & ~(i | flip(i) | j | flip(j)), 'night', 1)
    p.put(E(16, 17, 1.9, 8.6), 'dark'); t = L(.9, 15.5, 9, 13, 4, 10, 3); p.ink(t | flip(t), 'dark', 1)


def bug(shell, spots, dark='coal'):
    def draw(p):
        g = L(1.4, 10, 14, 4, 11, 3, 7) | L(1.4, 9, 19, 2, 20) | L(1.4, 10, 24, 4, 27, 3, 30); p.ink(g | flip(g), dark, 1)
        t = L(1, 14, 5, 11, 1); p.ink(t | flip(t), dark, 1); p.put(E(16, 7.5, 5.6, 4.6), dark); p.dots('cream', 5, 13, 6, 18, 6)
        p.put(E(16, 20, 9.8, 10.4), shell); p.ink(R(15.5, 11, 1, 20), shell, 0); p.ink(R(15, 11, 2, 1), shell, 0)
        for x, y, r in spots: s = E(x, y, r); p.ink(s | flip(s), dark, 1)
    return draw


q = Picture(); bug('red', ((11.5, 15, 1.9), (10, 21.5, 2.2), (13, 27, 1.6)))(q); ALL['beetle'] = q.a


@picture
def cricket(p):
    p.put(L(2.4, 14, 22, 8, 9, 2, 25), 'green'); p.put(L(2, 20, 23, 22, 29) | L(2, 25, 22, 28, 29), 'green')
    p.put(E(14, 20, 11, 4.6, -6), 'green'); p.put(E(25, 16.5, 5, 5), 'green', 0, .3); p.put(E(12, 18, 9.6, 2.7, -4), 'teal', 1); p.put(L(2.8, 15, 22, 9, 10, 3, 27), 'green', 0, .4)
    p.eye(26, 14); p.ink(L(.9, 27, 12, 24, 5, 15, 2) | L(.9, 28, 12, 30, 5), 'green', 1)


@picture
def paw(p):
    for x, y, t in ((5, 14, -20), (11.5, 6.5, -8), (20.5, 6.5, 8), (27, 14, 20)): p.put(E(x, y, 3.7, 4.8, t), 'brown', 0, .3)
    p.put(E(16, 22, 9, 7) | E(10.5, 25, 4.5, 4) | E(21.5, 25, 4.5, 4), 'brown', 0, .3)


@picture
def hedgehog(p):
    a = np.arctan2(Y - 19, X - 18); r = np.hypot((X - 18) / 1.12, Y - 19)
    p.put((r < 11.4 + 1.8 * np.sign(np.sin(a * 15))) & (Y < 27), 'dark')
    for k in range(5):
        for x in range(9 + k % 2 * 2, 29, 4):
            y = 10 + k * 3
            if r[min(31, y) * FINE, min(31, x) * FINE] < 10: p.ink(L(.9, x, y + 2, x + 2, y), 'tan', 3); p.dots('dark', 0, min(31, x + 1), y + 2)
    p.put(E(9, 22, 7, 5.6) | P(1, 23, 8, 17, 8, 26), 'tan'); p.put(E(18, 27, 10, 2.4), 'tan'); p.put(E(12.5, 16.5, 2.6), 'brown'); p.eye(7, 20); p.put(E(2, 23, 1.7), 'coal')
    for x in (10, 22): p.ink(R(x, 28, 4, 2), 'brown', 1)


@picture
def otter(p):
    p.ink(R(1, 26, 30, 4), 'blue', 1); p.ink(R(2, 27, 9, 1) | R(17, 28, 11, 1), 'blue', 3); p.put(E(17, 26, 12, 3.4), 'steel', 0, -.8)
    p.put(P(12, 17, 6, 21, 0, 27, 3, 27.6, 12, 24), 'dark'); p.put(E(15, 20, 7, 4.6), 'dark'); p.put(P(16, 16, 20, 9, 26, 11, 24, 23, 18, 24), 'dark'); p.put(E(24, 8.6, 4.5, 3.4, 10), 'dark')
    p.put(P(23, 11, 28, 10.6, 25, 14, 23.6, 21, 21, 21), 'tan', None, -.5); p.dots('dark', 0, 21, 7, 25, 8); p.dots('coal', 0, 28, 8, 28, 9); p.ink(L(1.8, 21, 20, 22, 24.6) | L(1.8, 11, 22, 12, 24.6), 'dark', 2)


@picture
def raccoon(p):
    ground(p); legs(p, 'coal', 2, (9, 22, 8), (12, 22, 12), (18, 22, 18), (21, 21, 22)); t = L(4.6, 8, 19, 4, 22, 2.6, 27); p.put(t, 'steel')
    for y in (20, 23, 26): p.ink(t & (np.abs(Y - y - .5) < .7), 'coal', 1)
    p.put(E(14, 18.5, 8, 6.4), 'steel'); p.put(E(23, 15.6, 5, 4.4), 'steel'); p.put(E(20.4, 11, 1.7, 2), 'steel'); p.put(E(25, 11, 1.6, 1.9), 'steel'); p.put(P(25, 14, 31, 18.4, 25, 19.6), 'cream', None)
    p.ink(L(2.4, 20.6, 17, 26, 15.4), 'coal', 1); p.ink(L(1, 21, 14, 26, 13), 'cream', 4); p.dots('gold', 4, 24, 15); p.dots('coal', 0, 30, 17, 29, 17)


def cloud(p, dy=0, ramp='cream', lift=0.0, dx=0):
    p.put((E(9 + dx, 17 + dy, 6.6, 5.6) | E(16 + dx, 12 + dy, 8, 7.4) | E(23.5 + dx, 16 + dy, 6.6, 6) | R(8 + dx, 16 + dy, 17, 6.6)) & (Y < 22.6 + dy), ramp, 1, lift)


def sunny(p, cx, cy, r, far):
    d = np.hypot(X - cx, Y - cy)
    for y, x in np.argwhere((d < far) & (p.a[..., 3] == 0)):
        near = 1 - max(0, d[y, x] - r) / (far - r)
        p.a[y, x] = (*shade('gold', np.array(3 + 1.6 * near)), int(np.floor(near ** 1.7 * 9) / 9 * 190))
    p.put(E(cx, cy, r), 'gold', None, 1.3, .35); p.ink(E(cx - r * .12, cy - r * .12, r * .62), 'gold', 5); p.ink(E(cx - r * .15, cy - r * .15, r * .4), 'cream', 5)


@picture
def weather_sun(p): sunny(p, 16, 16, 7.6, 15.6)
@picture
def weather_partly(p): sunny(p, 20.5, 10.5, 5.8, 11); cloud(p, 6, dx=-1)
@picture
def weather_cloud(p): cloud(p, 1, 'steel', -.3, 1); cloud(p, 5, dx=-1)
@picture
def weather_fog(p):
    cloud(p, -3)
    for y, x, w in ((21, 3, 20), (25, 8, 21), (29, 4, 17)): p.put(R(x, y - .5, w, 2.6), 'steel', 3, 1)
@picture
def weather_rain(p):
    cloud(p, -3, 'steel', .2)
    for x, y in ((6, 20.5), (10, 22), (14, 20.5), (18, 22), (22, 20.5), (26, 21.5), (4, 26), (8, 27.5), (12, 26), (16, 27.5), (20, 26), (24, 27)): p.ink(L(.6, x + 1.7, y - .6, x, y + 3.6), 'blue', 3); p.ink(L(.6, x + .5, y + 2.4, x, y + 3.6), 'blue', 5)
@picture
def weather_snow(p):
    cloud(p, -3)
    for i, (x, y) in enumerate(((6, 21.5), (11, 24), (15.5, 21.8), (20, 24.5), (25, 21.6), (8, 28), (14, 28.6), (18, 30), (23.6, 28.4), (28, 26), (3.6, 25.6))): p.ink(E(x, y, .95 if i % 3 else 1.3), 'blue', 4); p.ink(E(x - .2, y - .2, .6), 'cream', 5)
@picture
def weather_storm(p):
    cloud(p, -3, 'coal', .6); b = (17.5, 18, 15, 22, 17.6, 23.4, 13.6, 27.4, 15, 28.4, 12, 31.4); p.ink(L(1.9, *b), 'gold', 3); p.ink(L(.8, *b), 'cream', 5); p.ink(L(.6, 17.6, 23.4, 21, 26, 20.4, 28.6) | L(.6, 15, 22, 11.6, 24.4), 'gold', 4)


def crescent(p, x, y, r):
    disc, lit = E(x, y, r), ~E(x + r * .5, y - r * .3, r * .98)
    p.ink(disc, 'night', 2); p.put(disc, 'night', None, .5, .4); q = Picture(); q.coat(0, .22); q.put(disc, 'cream', None, .7, .45)
    for a, b, c, d in ((-.55, -.1, .22, .3), (-.3, .45, .26, .16), (-.62, .35, .12, .1), (-.2, .75, .2, .1)): q.ink(E(x + a * r, y + b * r, c * r, d * r), 'cream', 3)
    p.a[disc & lit] = q.a[disc & lit]


@picture
def weather_night(p): crescent(p, 14, 17, 11); p.star(23, 9, 'cream', 2); p.star(27, 19, 'blue');
@picture
def weather_nightpartly(p): crescent(p, 20, 10, 8.6); p.star(28, 5, 'cream'); cloud(p, 6, dx=-1)


# A trout, turned a little to the light, with rings where it broke the water.
@picture
def fishing(p):
    p.ink(E(16, 26.5, 15, 3.4), 'blue', 1); p.ink(E(15, 26, 11, 2.2) & ~E(15, 26, 9.6, 1.6), 'blue', 3); p.ink(E(15, 26, 5.5, 1) & ~E(15, 26, 4.4, .6), 'blue', 4)
    p.put(P(4, 13, 0.5, 6, 1.5, 14, 1, 22, 6, 17), 'brown'); p.put(P(13, 9.5, 17, 4.5, 21, 9), 'brown', 0, .2); p.put(P(8, 11, 9, 8.5, 11, 10.5), 'orange')
    body = P(3, 13.4, 8, 10.6, 14, 8.6, 20, 8.4, 26, 10.4, 30.6, 14, 30, 15.8, 26, 18.6, 20, 20.4, 13, 19.8, 8, 17.6, 3, 16.4)
    p.coat(0, .18); p.put(body, 'teal', 0, .2, .8); p.ink(body & (Y > 16.8) & (Y < 18.4), 'pink', 3); p.ink(body & (Y >= 18.2), 'cream', 3)
    p.ink(body & (np.abs(Y - 14.6 + .05 * (X - 16)) < .9) & (X < 25), 'pink', 3)
    for x, y in ((8, 12), (10, 11), (12, 12.6), (13, 10), (15, 11.4), (17, 9.8), (18, 12.4), (20, 10.6), (22, 12), (23, 9.8), (7, 14), (11, 16.2), (15, 16), (19, 16.2)): p.ink(E(x + .3, y + .3, .55), 'coal', 1)
    p.ink(L(.7, 25, 10.8, 24, 14, 25, 18), 'dark', 1); p.ink(L(.6, 30, 15, 27.4, 16), 'coal', 1); p.eye(26.6, 12)
    p.put(P(20, 17, 16.5, 22.5, 22.5, 18.6), 'orange'); p.put(P(12, 19, 10, 22.6, 14.4, 20), 'orange')


# A stag on a ridge at first light.
@picture
def hunting(p):
    scene(p, ('blue', 3), ('steel', 3), ('pink', 4), ('orange', 4), ('gold', 4))
    p.ink(FRAME & (Y > 17 + 2.4 * np.sin(X / 3.6) - .16 * X), 'violet', 3); p.ink(FRAME & (Y > 20 + 1.5 * np.sin(X / 4 + 2)), 'violet', 1)
    p.ink(FRAME & (Y > 26 - 2.2 * np.sin(X / 9)), 'night', 0)
    pines(p, 'night', 1, 27, (3, 13), (6, 9), (28, 11)); s = 'coal'
    p.ink(E(16, 17.4, 5.2, 2.7, -3) | P(18, 17, 20, 11.6, 23, 11, 21.4, 18.6) | P(20.6, 11.6, 22.6, 9.4, 26.4, 11.2, 26, 12.4, 22.6, 12.6), s, 0)
    p.ink(L(1.1, 12.4, 18, 11.4, 21.4, 12, 25) | L(1.1, 13.8, 18.6, 13.8, 22, 14.4, 25) | L(1.1, 19, 18.6, 18.8, 22, 19, 25) | L(1.1, 20, 18, 21, 21.4, 20.6, 25), s, 0)
    p.ink(L(.8, 21.6, 10, 20, 7.6, 20.2, 4, 22, 2.4) | L(.7, 20, 7.4, 17.6, 5.6) | L(.7, 20.1, 5.2, 18.4, 3) | L(.8, 22.8, 10, 24.6, 7.8, 25.2, 4.4, 24.2, 2.4) | L(.7, 24.8, 7.2, 27.4, 5.8) | L(.7, 25.2, 5, 27, 3.2), s, 0)
    p.ink(L(.6, 13, 15, 18, 15.2) | L(.6, 19.6, 11.6, 18.4, 15), 'orange', 3)


# A field notebook lying open, with a leaf pressed in it and a pencil across.
@picture
def journal(p):
    p.coat(0, .2)
    p.put(P(1.5, 8, 15, 5.5, 16, 6.5, 17, 5.5, 30.5, 8, 30.5, 27, 17, 25.6, 16, 27, 15, 25.6, 1.5, 27), 'brown', 0, -.3)
    p.put(P(3, 7, 8, 5, 13, 5.2, 16, 7, 16, 25, 12, 23.4, 7, 23.6, 3, 25), 'cream', 1, .1, .5); p.put(P(29, 7, 24, 5, 19, 5.2, 16, 7, 16, 25, 20, 23.4, 25, 23.6, 29, 25), 'cream', 1, .3, .5)
    p.ink(R(15.6, 7, .9, 18), 'tan', 1)
    for y in (9.5, 12, 14.5, 17, 19.5): p.ink(L(.55, 18.4, y + .3, 22, y - .5, 26.6, y + .2), 'steel', 2.4)
    p.put(P(6, 20, 5.4, 15, 8, 10.5, 12.6, 8.6, 12.4, 13.6, 10, 18), 'green', 0, .3); p.ink(L(.6, 5, 21.6, 8, 16, 11.6, 10), 'green', 0)
    p.ink(L(.45, 8, 16, 7, 12.8) | L(.45, 8.4, 15.4, 11.4, 14.6) | L(.45, 9.6, 13, 9.4, 10.6), 'green', 1)
    p.put(P(17.4, 27.4, 27.6, 15.2, 30, 17.2, 19.8, 29.4), 'gold', 0, .2); p.put(P(27.6, 15.2, 28.8, 13.8, 31.2, 15.8, 30, 17.2), 'pink', 0)
    p.put(P(17.4, 27.4, 19.8, 29.4, 16, 31), 'tan', 0, .4); p.ink(P(16, 31, 16.7, 29.4, 17.6, 30.2), 'coal', 0)


# A folded map: land and sea, a river, a road and a pin where it rains.
@picture
def map(p):
    p.coat(0, .2)
    left, middle, right = P(2, 8, 11, 5, 11, 25, 2, 28), P(11, 5, 21, 8, 21, 28, 11, 25), P(21, 8, 30, 5, 30, 25, 21, 28)
    p.put(left, 'green', .4, .1); p.put(middle, 'green', -.3, .1); p.put(right, 'green', .4, .1)
    p.ink(P(21, 8, 30, 5, 30, 17, 27, 15.6, 24.6, 17.4, 21, 14.6), 'blue', 2.6); p.ink(P(2, 20, 5, 18.6, 8, 21, 11, 20.4, 11, 25, 2, 28), 'blue', 2.4)
    p.ink(L(.7, 8, 21, 12, 17.4, 17, 18, 21, 14.6), 'blue', 3)
    p.ink(L(.6, 2.4, 12, 8, 14, 11, 12.4, 17, 23, 21, 22, 29.6, 21.4), 'cream', 4)
    p.ink(L(.4, 11, 5, 11, 25) | L(.4, 21, 8, 21, 28), 'dark', 1)
    p.put(E(16, 9.4, 4.4, 4.4) | P(12.3, 11.4, 19.7, 11.4, 16, 18.6), 'red', 1.4, .2); p.ink(E(16, 9.2, 1.7, 1.7), 'cream', 5)


NAMES = sorted(ALL)
if __name__ == '__main__':
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'ui', 'pixels.png')
    sheet = np.zeros((N * -(-len(NAMES) // 8), N * 8, 4), np.uint8)
    for i, name in enumerate(NAMES):
        sheet[i // 8 * N:i // 8 * N + N, i % 8 * N:i % 8 * N + N] = ALL[name]
    Image.fromarray(sheet).save(out, optimize=True)
    print(' '.join(NAMES))
