#!/usr/bin/env python3
"""Draws the store art for games whose repository has none we may use (Python 3 and Pillow).

Icons (48x48) and, for ports we could not play, illustrations (400x480). Every picture is our own drawing made here from
plain shapes: no logo, character or file of the original games. Writes database/source/images. usage: make_store_art.py [ID ...]
"""
import math, random, sys
from pathlib import Path
from PIL import Image, ImageColor, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent
OUT = ROOT.parent / 'database/source/images'
INK, WHITE = '#17141c', '#fffdf4'


class Art:
    """Shapes in units of the picture; at() moves and scales the ones that follow."""
    def __init__(self, w, h, px, over):
        self.size, self.k, self.w, self.h = (round(w * px), round(h * px)), px * over, w, h
        self.im = Image.new('RGB', (round(w * self.k), round(h * self.k)))
        self.d = ImageDraw.Draw(self.im)
        self.at()

    def at(self, x=0, y=0, s=1): self.x, self.y, self.s = x, y, s
    def xy(self, p): return [((self.x + a * self.s) * self.k, (self.y + b * self.s) * self.k) for a, b in zip(p[::2], p[1::2])]
    def box(self, p):
        (a, b), (c, e) = self.xy(p)
        return [min(a, c), min(b, e), max(a, c), max(b, e)]
    def poly(self, c, *p): self.d.polygon(self.xy(p), fill=c)
    def oval(self, c, *p): self.d.ellipse(self.box(p), fill=c)
    def dot(self, c, x, y, r): self.oval(c, x - r, y - r, x + r, y + r)
    def rect(self, c, *p, r=0): self.d.rounded_rectangle(self.box(p), r * self.s * self.k, fill=c)
    def pie(self, c, a, b, *p): self.d.pieslice(self.box(p), a, b, fill=c)
    def arc(self, c, w, a, b, *p): self.d.arc(self.box(p), a, b, fill=c, width=round(w * self.s * self.k))

    def line(self, c, w, *p):
        q, r = self.xy(p), w * self.s * self.k / 2
        self.d.line(q, fill=c, width=max(1, round(r * 2)), joint='curve')
        for x, y in q: self.d.ellipse((x - r, y - r, x + r, y + r), fill=c)

    def grad(self, top, bottom, y0=0, y1=None):
        a, b = ImageColor.getrgb(top), ImageColor.getrgb(bottom)
        lo, hi = round(y0 * self.k), round((self.h if y1 is None else y1) * self.k)
        self.d.rectangle((0, lo, self.im.width, self.im.height), fill=b)
        for y in range(lo, hi):
            t = round((y - lo) / (hi - lo) * 24) / 24           # few steps: flat look, small file
            self.d.line((0, y, self.im.width, y), fill=tuple(round(m + (n - m) * t) for m, n in zip(a, b)))

    def stars(self, n, y1, c=WHITE, seed=1, r=.35):
        rnd = random.Random(seed)
        for _ in range(n): self.dot(c, rnd.uniform(2, self.w - 2), rnd.uniform(2, y1), rnd.choice((r * .6, r, r * 1.6)))

    def hills(self, c, y, amp, seed):
        rnd, p = random.Random(seed), []
        one, two, three = (rnd.uniform(0, 6) for _ in range(3))
        for x in range(-2, self.w + 3):
            p += [x, y - amp * (math.sin(x / 13 + one) + .6 * math.sin(x / 6 + two) + .8 * math.sin(x / 29 + three)) / 2]
        self.poly(c, *p, self.w + 2, self.h, -2, self.h)

    def floor(self, c, line, y):
        self.rect(c, 0, y, self.w, self.h)
        for i in range(-9, 10): self.line(line, .35, self.w / 2 + i * 4, y, self.w / 2 + i * 26, self.h)
        gap, at = 1.2, y
        while at < self.h:
            self.line(line, .35, 0, at, self.w, at)
            at += gap; gap *= 1.42

    def bricks(self, c, shade, y1, w=14, h=7):
        for r, y in enumerate(range(0, y1 + 1, h)):
            for i in range(-1, self.w // w + 2):
                x = i * w + (w / 2 if r % 2 else 0)
                if y + .4 < min(y1, y + h) - .4: self.rect(c if (i * 7 + r * 3) % 5 else shade, x + .4, y + .4, x + w - .4, min(y1, y + h) - .4, r=.3)

    def done(self, path, colors):
        im = self.im.resize(self.size, Image.Resampling.LANCZOS)
        im.quantize(colors, dither=Image.Dither.NONE).save(path, optimize=True)


# ---- pictures, 48x48 units ----
def tiles3d(a):
    def cube(x, y, s, top, left, right):
        a.poly(top, x, y - s, x + s * .9, y - s * .5, x, y, x - s * .9, y - s * .5)
        a.poly(left, x - s * .9, y - s * .5, x, y, x, y + s, x - s * .9, y + s * .5)
        a.poly(right, x + s * .9, y - s * .5, x, y, x, y + s, x + s * .9, y + s * .5)
    cube(24, 16, 11, '#fff098', '#ffb41e', '#d77414')
    cube(14, 33, 11, '#ffc9a0', '#f46a06', '#ac4a0a')
    cube(34, 33, 11, '#f7a3a0', '#d8433b', '#9c2622')


def knight(a):
    body, shade = '#fff0d0', '#d9b98a'
    a.poly(body, 14, 37, 17, 27, 21, 22, 13, 25, 9, 21, 17, 12, 20, 6, 24, 11, 31, 14, 36, 24, 35, 37)
    a.poly(shade, 24, 11, 31, 14, 36, 24, 35, 37, 29, 37, 30, 25, 27, 17)
    a.dot(INK, 20, 15.5, 1.4)
    a.rect(body, 10, 36, 38, 40, r=1.5)
    a.rect(shade, 8, 39.5, 40, 43, r=1.5)


def lava_cube(a):
    a.rect('#3457c8', 0, 33, 17, 48); a.rect('#3457c8', 32, 27, 48, 48)
    a.rect('#6f8df0', 0, 33, 17, 35); a.rect('#6f8df0', 32, 27, 48, 29)
    a.rect('#f46a06', 17, 40, 32, 48)
    a.line('#ffda54', 1.6, 17, 40, 20, 39, 24, 41, 28, 39, 32, 40)
    a.poly('#e0342b', 17, 9, 30, 6, 33, 19, 20, 22)
    a.poly('#ff7a6b', 17, 9, 30, 6, 30.7, 9, 17.7, 12)
    for y, x in ((14, 4), (18, 6), (22, 9)): a.line('#8ea4ee', 1.2, x, y + 4, x + 8, y)


def egg(a):
    a.oval('#fff3dc', 11, 6, 37, 43)
    a.pie('#4f7a3a', 180, 360, 9, 4, 39, 36)
    a.rect('#3b5c2b', 6, 19, 42, 23, r=2)
    a.line(INK, 2, 16, 26, 22, 28); a.line(INK, 2, 32, 26, 26, 28)
    a.dot(INK, 19.5, 31, 1.8); a.dot(INK, 28.5, 31, 1.8)
    a.line(INK, 1.4, 21, 37, 27, 37)


def many(a):
    c = ['#2fc4a5', '#f2705b', '#ffb41e', '#5b8ff0', '#b57bea']
    for r in range(7):
        for i in range(9): a.rect(c[(i + r * 2) % 5], 3.4 + i * 4.6, 5 + r * 3, 7.4 + i * 4.6, 7.4 + r * 3, r=.4)
    for x, y in ((20, 32), (27, 29.5), (33, 34), (14, 36)): a.dot(WHITE, x, y, 1.5)
    a.rect('#9ff5e0', 15, 40, 33, 43.5, r=1.6)


def maze(a):
    w = '#eef2ff'
    a.rect(w, 5, 5, 43, 43); a.rect('#1c2540', 7, 7, 41, 41)
    for p in ((7, 14, 20, 14), (27, 7, 27, 20), (27, 20, 20, 20), (34, 13, 34, 27), (34, 27, 14, 27), (14, 27, 14, 20), (7, 34, 27, 34), (34, 34, 34, 41), (20, 34, 20, 41)):
        a.line(w, 2, *p)
    a.line('#ffb41e', 2, 10.5, 10.5, 23.5, 10.5, 23.5, 17, 10.5, 17, 10.5, 30.5, 37.5, 30.5, 37.5, 37.5)
    a.dot('#e0342b', 10.5, 10.5, 2.2); a.dot('#7bd651', 37.5, 37.5, 2.6)


def cat(a):
    f, d, pink = '#f2a24a', '#c9742a', '#ffc9b4'
    a.poly(f, 9, 24, 9, 6, 21, 14); a.poly(f, 39, 24, 39, 6, 27, 14)
    a.poly(pink, 12, 18, 12, 11, 17, 15); a.poly(pink, 36, 18, 36, 11, 31, 15)
    a.oval(f, 7, 12, 41, 42)
    a.line(d, 2, 24, 13.6, 24, 18); a.line(d, 2, 19, 14.6, 20, 18); a.line(d, 2, 29, 14.6, 28, 18)
    a.arc(INK, 1.8, 190, 350, 12, 24, 20, 32); a.arc(INK, 1.8, 190, 350, 28, 24, 36, 32)
    a.poly('#e0605b', 22, 31, 26, 31, 24, 33.5)
    a.arc(INK, 1.4, 10, 170, 19, 30, 24, 37); a.arc(INK, 1.4, 10, 170, 24, 30, 29, 37)
    for s in (-1, 1):
        a.line(INK, .7, 24 + s * 10, 33, 24 + s * 19, 31); a.line(INK, .7, 24 + s * 10, 35, 24 + s * 18, 37)


def pickr(a):
    for r in range(3):
        for i in range(3):
            a.rect('#48b6e8' if (i, r) != (2, 1) else '#a5e2fb', 6 + i * 12.4, 6 + r * 12.4, 17.2 + i * 12.4, 17.2 + r * 12.4, r=2)
    a.poly(INK, 34, 25, 34, 42, 38, 38.4, 41, 44, 44, 42.4, 41.2, 37, 46, 36.4)
    a.poly(WHITE, 35.4, 28.4, 35.4, 38.8, 38.4, 36.2, 41.6, 42, 42.2, 41.6, 39.2, 35.8, 42.6, 35.2)


def duel(a):
    for i in range(1, 4):
        a.line('#3a4d80', .8, 5 + i * 9.5, 5, 5 + i * 9.5, 43); a.line('#3a4d80', .8, 5, 5 + i * 9.5, 43, 5 + i * 9.5)
    for n, (big, square, hole) in enumerate(((1, 0, 0), (1, 1, 1), (0, 0, 1), (1, 0, 1))):
        x, r = 9.75 + n * 9.5, 4 if big else 3
        light, dark = ('#9cc4ff', '#3f74d6') if n % 2 else ('#ffd98a', '#e0962a')
        for c, y in ((dark, x + 1), (light, x)):
            a.rect(c, x - r, y - r, x + r, y + r, r=.8) if square else a.dot(c, x, y, r)
        if hole: a.dot('#1a2747', x, x, 1.5)


def pegs(a):
    for c, e in (('#8a4a1e', 0), ('#b56a30', 1)):
        a.rect(c, 16 + e, 3 + e, 32 - e, 45 - e, r=3 - e); a.rect(c, 3 + e, 16 + e, 45 - e, 32 - e, r=3 - e)
    for r in range(7):
        for i in range(7):
            if not (2 <= r <= 4 or 2 <= i <= 4): continue
            x, y = 7.2 + i * 5.6, 7.2 + r * 5.6
            a.dot('#6b3614', x, y, 2)
            if (i, r) != (3, 3): a.dot('#6c5ce0', x, y - .3, 1.9); a.dot('#c9c0ff', x - .6, y - .9, .6)


def corners(a):
    c = ['#f2705b', '#7bd651', '#ffda54', '#5b8ff0', '#b57bea']
    for r in range(5):
        for i in range(5):
            hot, x, y = i in (1, 3) and r in (1, 3), 4.4 + i * 8, 4.4 + r * 8
            a.rect('#e93c8c' if hot else c[(i * 2 + r * 3) % 5], x, y, x + 7.2, y + 7.2, r=1.4)
            if hot: a.rect(WHITE, x + 2.3, y + 2.3, x + 4.9, y + 4.9, r=.5)
    for p in ((20.6, 16, 27.4, 16), (20.6, 32, 27.4, 32), (16, 20.6, 16, 27.4), (32, 20.6, 32, 27.4)): a.line(WHITE, 1.3, *p)


def cottage(a):
    a.oval('#3f8f4d', 1, 8, 18, 28); a.rect('#7a4a24', 8, 24, 11.4, 41); a.oval('#57ab5f', 3, 9, 13, 19)
    a.rect('#b5402e', 35, 10, 39, 20)
    a.rect('#fff0d0', 16, 23, 42, 41); a.poly('#d8533e', 12, 24.5, 29, 9, 46, 24.5); a.poly('#f27d5c', 12, 24.5, 29, 9, 31, 11, 18, 24.5)
    a.rect('#7a4a24', 25, 29, 32, 41, r=1); a.dot('#ffda54', 30.2, 35.4, .8)
    a.rect('#8fd5f2', 19, 28, 23, 33); a.rect('#8fd5f2', 35, 28, 39, 33)


def bulkhead(a):
    a.rect('#39455e', 5, 4, 43, 44, r=3); a.rect('#8495b8', 8, 7, 40, 41, r=2)
    a.poly('#5d6d90', 8, 24, 20, 24, 24, 20, 28, 24, 40, 24, 40, 41, 8, 41)
    a.line('#39455e', 1.4, 8, 24, 20, 24, 24, 20, 28, 24, 40, 24)
    a.rect('#39e07f', 20, 11, 28, 15, r=1)
    a.rect('#ffb41e', 28, 29, 43, 39, r=1.4); a.rect('#8a4a06', 30, 31, 34, 35)
    a.line('#8a4a06', 1, 36.4, 32, 40.6, 32); a.line('#8a4a06', 1, 30.6, 37, 40.6, 37)


def ladybug(a):
    for y in (20, 28, 36): a.line(INK, 1.6, 7, y - 3, 14, y); a.line(INK, 1.6, 41, y - 3, 34, y)
    a.line(INK, 1.3, 20, 10, 16, 4); a.line(INK, 1.3, 28, 10, 32, 4)
    a.dot(INK, 24, 13, 7.5)
    a.oval('#df2f2b', 10, 13, 38, 44); a.pie('#f4574a', 110, 250, 10, 13, 38, 44)
    a.line(INK, 1.5, 24, 14, 24, 43)
    for x, y, r in ((17, 22, 2.8), (31, 22, 2.8), (16, 32, 2.5), (32, 32, 2.5), (21, 38.5, 1.7), (27, 38.5, 1.7)): a.dot(INK, x, y, r)
    a.dot(WHITE, 20.6, 10.4, 1.7); a.dot(WHITE, 27.4, 10.4, 1.7)


def stonewheel(a):
    a.dot('#6f675e', 24, 25, 19); a.dot('#a79c8d', 23.2, 24, 17.4); a.dot('#8b8174', 24, 25, 11); a.dot('#4d463f', 24, 25, 4)
    for x, y in ((12, 17), (34, 14), (37, 31), (15, 35)): a.dot('#857b6e', x, y, 1.7)
    for w, c in ((5.6, '#7a6a48'), (4, '#fff0d0')):
        a.line(c, w, 12, 37, 36, 13)
        for x, y in ((10, 35), (14, 39), (34, 11), (38, 15)): a.dot(c, x, y, w * .78)


def kart(a):
    body = '#e8472f'
    a.rect('#2b2933', 34, 13, 45, 16, r=1); a.rect('#4a4656', 38, 15, 41, 25)
    a.poly(body, 4, 31, 8, 25, 19, 23, 24, 27, 35, 22, 43, 24, 44, 33, 4, 33); a.poly('#ff8a5c', 8, 25, 19, 23, 21, 25, 7, 28)
    a.rect('#3f74d6', 24, 20, 33, 28, r=2); a.dot('#ffda54', 28, 15, 6); a.rect('#1a2747', 22, 13.6, 28, 17, r=1)
    a.line(INK, 1.6, 18, 18, 21, 25)
    for x in (12, 36): a.dot('#201d26', x, 34, 6.6); a.dot('#c6c9d6', x, 34, 3); a.dot('#6b6e7c', x, 34, 1.2)


def wreck(a):
    a.poly('#8f979f', 9, 15, 33, 12, 37, 22, 6, 24)
    a.poly('#233142', 11.5, 16.5, 21, 15.4, 21, 22, 9.5, 22.6); a.poly('#233142', 23, 15.2, 31.5, 14.2, 34, 21, 23, 22)
    a.poly('#b9c1c8', 2, 24, 37, 21, 45, 26, 46, 34, 2, 35); a.rect('#3f74d6', 2, 27, 46, 30); a.poly('#7b838b', 39, 22, 47, 18, 45, 27)
    for x in (18, 22, 26): a.poly('#5f666d', x, 35, x + 4, 35, x + 2, 39)
    for x in (12, 36):
        a.dot('#1c1b20', x, 35, 7); a.dot('#9aa0a8', x, 35, 3)
        for t in (.5, 2.1, 3.7, 5.2): a.line('#5a5f66', 1, x, 35, x + 6 * math.cos(t), 35 + 6 * math.sin(t))
    a.dot('#ffda54', 43.5, 27, 1.7)


def sword(a):
    a.poly('#f46a06', 9, 40, 12, 24, 17, 31, 21, 17, 26, 29, 31, 19, 35, 31, 39, 26, 39, 40, 32, 46, 16, 46)
    a.poly('#ffc33c', 15, 41, 18, 31, 22, 36, 25, 27, 30, 35, 34, 32, 33, 42, 27, 45, 20, 45)
    a.poly('#dfe7f2', 21, 10, 24, 10, 24, 40, 21, 36); a.poly('#9fb0c8', 24, 10, 27, 10, 27, 36, 24, 40)
    a.rect('#c98a2a', 14, 8.6, 34, 11.4, r=1.2); a.rect('#5a2f18', 22.2, 2.6, 25.8, 9); a.dot('#e0342b', 24, 3.2, 2.6)


def phone(a):
    a.rect('#2a2c38', 12, 2, 36, 25, r=3); a.rect('#2a2c38', 12, 24.4, 36, 46, r=3); a.rect('#5d6276', 15, 23.2, 33, 25.8, r=1)
    a.rect('#3a0f0f', 15, 5, 33, 21.6)
    a.poly('#8a2c1c', 15, 5, 21, 10, 21, 17, 15, 21.6); a.poly('#8a2c1c', 33, 5, 27, 10, 27, 17, 33, 21.6); a.poly('#5e1c14', 15, 21.6, 21, 17, 27, 17, 33, 21.6)
    a.rect('#f46a06', 21, 10, 27, 17); a.rect('#ffda54', 23, 12.4, 25, 17)
    for r in range(4):
        for i in range(3): a.rect('#aab0c4', 15.4 + i * 6, 28.6 + r * 4, 20 + i * 6, 31 + r * 4, r=.8)


def hover(a):
    a.poly('#5ff0ff', 1, 22, 12, 23, 12, 30, 3, 33); a.poly(WHITE, 5, 25, 12, 25, 12, 28.4, 6, 29.6)
    a.poly('#2d3a9c', 9, 33, 18, 22, 40, 27, 47, 31, 38, 34, 16, 36); a.poly('#5a6cf0', 10, 25, 22, 18, 40, 26, 47, 31, 18, 30)
    a.poly('#e83c8c', 8, 10, 17, 12, 22, 20, 12, 24); a.poly('#ffc4de', 8, 10, 17, 12, 17.8, 13.6, 8.6, 12.2)
    a.poly('#bff4ff', 24, 20, 33, 23.2, 36, 26, 26, 25)


def lantern(a):
    a.dot('#1d4a66', 24, 27, 18); a.dot('#2e7590', 24, 27, 13.4)
    a.arc('#c9d4de', 1.8, 180, 360, 17, 3, 31, 17); a.poly('#56677a', 15, 15, 24, 9, 33, 15); a.rect('#56677a', 14, 14, 34, 17, r=1)
    a.rect('#bff4ff', 17, 17, 31, 37); a.oval('#fffbe0', 20.5, 22, 27.5, 34); a.oval('#8fe4ff', 22.4, 27, 25.6, 33)
    a.rect('#56677a', 14, 36.6, 34, 41, r=1.4)
    for x in (17, 31): a.line('#56677a', 1.5, x, 17, x, 37)


def katana(a):
    a.dot('#e0342b', 24, 22, 15.5)
    a.poly('#eef2f8', 13, 33, 37, 5.4, 40, 4, 39.6, 8, 16, 36); a.poly('#a5b1c4', 14.5, 34.5, 39.6, 8, 16, 36)
    a.line('#c98a2a', 2.6, 10.6, 31, 18, 38.4); a.line('#2a1c26', 4, 13, 36, 5.5, 43.5)
    for i in range(4): a.dot('#d9c7a0', 12.4 - i * 2.1, 36.6 + i * 2.1, .8)


def candle(a):
    a.dot('#3d0f16', 24, 17, 16); a.dot('#6b1a1e', 24, 14, 11)
    a.poly('#ffb41e', 24, 2, 28.4, 11, 24, 17, 19.6, 11); a.poly('#fff098', 24, 7, 26, 12, 24, 16, 22, 12); a.line(INK, 1, 24, 15, 24, 20)
    a.rect('#efe3c4', 16, 20, 32, 40, r=2); a.rect('#cdbb92', 27, 21, 32, 40, r=1.6); a.rect('#b3141c', 15.4, 19, 32.6, 23, r=2)
    for x, y in ((18, 33), (22.4, 27), (30, 36)): a.line('#b3141c', 2.6, x, 21, x, y)
    a.oval('#8a7a52', 8, 37.6, 40, 45); a.oval('#b8a470', 10, 37.4, 38, 42); a.rect('#efe3c4', 16, 36, 31, 39.6, r=1)


def mailbox(a):
    blue, dark = '#3f6fb0', '#22456f'
    a.rect('#6d4526', 21.6, 27, 26.4, 46)
    a.pie(blue, 180, 360, 22, 5, 40, 23); a.rect(blue, 17, 5, 31, 16); a.rect(blue, 8, 14, 40, 31)
    a.pie(dark, 180, 360, 8, 5, 26, 23); a.rect(dark, 8, 14, 26, 31)
    a.poly('#fff3dc', 10, 18, 24, 18, 24, 28, 10, 28); a.line('#c08a5a', 1, 10.4, 18.4, 17, 23.6, 23.6, 18.4)
    a.rect('#e0342b', 33, 2, 35.4, 14); a.rect('#e0342b', 33, 2, 42, 7)


def portal(a):
    a.rect('#5c4a42', 4, 4, 44, 46, r=2); a.pie('#2a0c0a', 180, 360, 10, 8, 38, 36); a.rect('#2a0c0a', 10, 22, 38, 46)
    for x in (5.4, 39.2):
        for y in (12, 22, 32): a.rect('#7d685c', x, y, x + 3.4, y + 7, r=.8)
    a.rect('#7d685c', 19, 5, 29, 7.4, r=.8)
    a.poly('#e0341c', 10, 46, 11, 30, 16, 36, 19, 22, 24, 33, 29, 18, 32, 34, 37, 28, 38, 46)
    a.poly('#ff9a1e', 14, 46, 16, 38, 20, 41, 22, 31, 26, 40, 30, 32, 33, 46); a.poly('#ffe27a', 19, 46, 22, 40, 25, 43, 28, 39, 30, 46)


def headphones(a):
    a.arc('#22d0c4', 4.4, 180, 360, 8, 5, 40, 41)
    for x in (4.4, 34.6): a.rect('#0f8f94', x, 22, x + 9, 39, r=3.4)
    for x in (9.6, 33.6): a.rect('#8ff5e8', x, 24, x + 4.8, 37, r=2)
    a.oval('#ff5fa2', 17.4, 30, 23, 34.6); a.oval('#ff5fa2', 26, 28, 31.6, 32.6)
    a.line('#ff5fa2', 1.5, 22.4, 32, 22.4, 19, 31, 17, 31, 30); a.line('#ff5fa2', 2.4, 22.4, 20, 31, 18)


def rocket(a):
    a.poly('#ffb41e', 3, 45, 8, 31, 17, 40); a.poly('#fff098', 7, 41, 11, 33, 15, 37)
    a.poly('#8c2018', 10, 25, 17, 24, 22, 31, 12, 33); a.poly('#8c2018', 23, 38, 24, 31, 17, 26, 15, 36)
    a.poly('#c9cfd8', 12, 30, 30, 10, 38, 18, 18, 36); a.poly('#8f98a6', 34, 14, 38, 18, 18, 36, 15, 33)
    a.poly('#d8392b', 30, 10, 44, 4, 38, 18); a.poly('#ff8468', 30, 10, 44, 4, 34, 14)
    a.dot('#2d3a4a', 27, 21, 3.4); a.dot('#7fd4ff', 26.6, 20.6, 2.2)


def planet(a):
    a.dot('#c04a2a', 25, 25, 14.5); a.pie('#8a2c22', 300, 120, 10.5, 10.5, 39.5, 39.5)
    a.oval('#e0764a', 16, 14, 25, 18.6); a.oval('#a53a24', 19, 27, 28, 31); a.dot('#e0764a', 16.6, 24, 2.2)
    a.arc('#ffd98a', 2, 0, 180, 3, 17, 47, 33)
    a.poly('#dfe7f2', 5, 12, 15, 6, 12, 14); a.poly('#e0962a', 5, 12, 12, 14, 8, 17); a.line('#8fe4ff', 1.1, 17, 5, 20, 3)


def flag(a):
    a.line('#e8d7b0', 2, 22, 42, 22, 8); a.poly('#e8472f', 23, 8, 39, 14, 23, 21); a.poly('#ff8a5c', 23, 8, 39, 14, 23, 13); a.dot('#ffda54', 22, 6.4, 2.4)


def flaghill(a):
    a.oval('#fff3dc', 2, 12, 13, 18); a.oval('#fff3dc', 33, 22, 46, 28)
    a.oval('#2f8f46', -8, 31, 50, 80); a.oval('#4dbb57', -8, 33.4, 50, 82)
    flag(a)
    for x, y in ((8, 42), (34, 41), (41, 45)): a.line('#2a7d3c', 1.2, x, y, x, y - 3); a.dot('#ffe9f2', x, y - 3.4, 1.4)


def hourglass(a):
    for x, y in ((2, 16), (4, 24), (1, 32)): a.line('#7fd4ff', 1.7, x, y, x + 7, y)
    a.poly('#d3f1ff', 14, 9, 38, 9, 37, 17, 27.6, 24, 37, 31, 38, 39, 14, 39, 15, 31, 24.4, 24, 15, 17)
    a.poly('#ffc33c', 17, 15, 35, 15, 34, 18, 26, 23.6, 18, 18); a.poly('#ffc33c', 16, 38, 17, 34, 26, 29, 35, 34, 36, 38); a.line('#ffc33c', 1, 26, 23, 26, 32)
    for y in (5, 38.4): a.rect('#c96a1e', 11, y, 41, y + 4.6, r=1.6); a.rect('#f2a24a', 11, y, 41, y + 1.8, r=.9)


def loop(a):
    a.rect('#5a3bb0', -20, 38, 70, 50); a.rect('#ff7ac0', -20, 36, 70, 39)
    a.arc('#5a3bb0', 6.6, 0, 360, 8, 3, 42, 38.4); a.arc('#ff7ac0', 2.4, 0, 360, 11.6, 6.6, 38.4, 34.8)
    a.line('#ffe27a', 1.6, 16.6, 22, 21, 28.6, 28, 29.4); a.poly('#ffe27a', 27.4, 25.6, 34, 28.4, 28.4, 33)


def blossom(a):
    for ring, (n, r, c) in enumerate(((16, 20.4, '#ff5f7d'), (12, 14.6, '#ffd98a'), (8, 8.8, '#ff9ad0'))):
        for i in range(n):
            t = i * math.tau / n + ring * .25
            x, y = 24 + r * math.cos(t), 24 + r * math.sin(t)
            a.dot(c, x, y, 2.3); a.dot(WHITE, x, y, 1.2)
    a.dot(WHITE, 24, 24, 4); a.dot('#e0344c', 24, 24, 2.4)


def flask(a):
    a.rect('#dfe9ee', 19.4, 4, 28.6, 8, r=1); a.poly('#cfe8ee', 21.2, 7, 26.8, 7, 26.8, 17, 38, 35, 36, 39, 12, 39, 10, 35, 21.2, 17)
    a.poly('#54d66a', 17.4, 24, 30.6, 24, 37, 35, 35.4, 38, 12.6, 38, 11, 35); a.oval('#a8f5a6', 17.4, 22.8, 30.6, 25.2)
    for x, y, r in ((20, 33, 1.8), (27, 30, 1.3), (29.4, 35, 1.5), (24, 19, 1), (23.4, 14, .8)): a.dot('#c9ffc2', x, y, r)
    a.line(WHITE, 1.3, 19, 23, 14, 31)


def hazard_flask(a):
    for i in range(-2, 8): a.poly('#ffb41e' if i % 2 else INK, i * 8, 48, i * 8 + 7, 41, i * 8 + 15, 41, i * 8 + 8, 48)
    a.at(0, -1); flask(a)


def chest(a):
    a.pie('#7f431b', 180, 360, 5, 7, 43, 37); a.arc('#e0a93a', 2.4, 180, 360, 5, 7, 43, 37); a.rect('#6b3614', 5, 22, 43, 42, r=2); a.rect('#1c0d08', 7, 20, 41, 25)
    a.poly('#ffe27a', 9, 25, 13, 20, 19, 22.6, 24, 18.4, 29, 22.6, 35, 20, 39, 25)
    for x in (9, 34): a.rect('#e0a93a', x, 25, x + 5, 42)
    a.rect('#e0a93a', 5, 25, 43, 28); a.rect('#ffda54', 20, 24.6, 28, 34, r=1.4); a.dot(INK, 24, 28.4, 1.6); a.poly(INK, 23.2, 29, 24.8, 29, 25.2, 32.4, 22.8, 32.4)


# ---- backgrounds of the illustrations, 100x120 units ----
def meadow(a):
    a.grad('#8fdcf5', '#e4f8ea', 0, 70); a.dot('#fff6cf', 80, 18, 9)
    a.hills('#8fcf86', 60, 7, 3); a.hills('#62b565', 74, 6, 8); a.hills('#4a9c54', 98, 4, 5)
    a.oval('#6fc7e8', 8, 102, 60, 112); a.oval('#a5e2f5', 14, 103.4, 44, 107)


def station(a):
    a.grad('#0d1424', '#26324c'); a.stars(60, 44, seed=4); a.rect('#33405c', 0, 46, 100, 120)
    for x in (2, 81): a.rect('#46557a', x, 50, x + 17, 90, r=1.5)
    for x in (7, 87):
        for y in (56, 64, 72, 80): a.rect('#39e07f' if y % 16 else '#ffb41e', x, y, x + 6, y + 2)
    a.floor('#232d45', '#4c5f8c', 94)


def speedway(a):
    a.grad('#ff9a5c', '#ffe3a0', 0, 60); a.hills('#b5653f', 54, 8, 2); a.rect('#8a4a35', 0, 62, 100, 120)
    a.poly('#55505f', 42, 62, 58, 62, 118, 120, -18, 120)
    for i in range(10):
        t, u = (i / 10) ** 1.6, ((i + 1) / 10) ** 1.6
        for s in (-1, 1):
            edge = lambda v, w: (50 + s * (8 + v * 60 + w * (.6 + v * 6)), 62 + v * 58)
            a.poly('#e8472f' if i % 2 else WHITE, *edge(t, 0), *edge(t, 1), *edge(u, 1), *edge(u, 0))
        if i % 2: a.poly('#e8d7b0', 50 - .4 - t * 2, 62 + t * 58, 50 + .4 + t * 2, 62 + t * 58, 50 + .4 + u * 2, 62 + u * 58, 50 - .4 - u * 2, 62 + u * 58)


def wasteland(a):
    a.grad('#4a2030', '#e8803c', 0, 66); a.dot('#ffcf6b', 34, 46, 10)
    for x, y, w in ((4, 40, 10), (15, 50, 12), (58, 34, 11), (70, 46, 9), (80, 28, 13)): a.rect('#2c1a28', x, y, x + w, 72)
    a.hills('#5a3428', 70, 3, 4); a.rect('#7a4a34', 0, 80, 100, 120)
    for y in (100, 108): a.line('#4d2c20', 2.4, -4, y, 104, y + 4)


def crypt(a):
    a.grad('#1c1218', '#3a1c1c'); a.bricks('#3b2a2c', '#4a3433', 84); a.pie('#120a0c', 180, 360, 18, 12, 82, 76); a.rect('#120a0c', 18, 44, 82, 92)
    for x in (8, 89):
        a.rect('#5a3a24', x, 34, x + 2.6, 50); a.poly('#ffb41e', x - 2, 34, x + 1.3, 22, x + 4.6, 34); a.poly('#fff098', x, 34, x + 1.3, 27, x + 2.6, 34)
    for i, c in enumerate(('#54403e', '#473432', '#3b2a29', '#2e2020')): a.rect(c, 14 - i * 5, 88 + i * 8, 86 + i * 5, 120)


def corridor(a):
    a.poly('#3a100c', 0, 0, 30, 34, 70, 34, 100, 0); a.poly('#4a1812', 0, 120, 30, 78, 70, 78, 100, 120)
    for x, e in ((0, 30), (100, 70)):
        a.poly('#7a2a1c', x, 0, e, 34, e, 78, x, 120)
        for y in (24, 48, 72, 96): a.line('#3a100c', .8, x, y, e, 34 + y / 120 * 44)
    a.rect('#f46a06', 30, 34, 70, 78); a.rect('#ffb41e', 38, 42, 62, 78)


def spaceway(a):
    a.grad('#120a3a', '#7a2a8c', 0, 72); a.stars(80, 60, seed=9); a.dot('#ff8fc0', 78, 22, 10); a.dot('#ffc4de', 75, 19, 7)
    for x, y in ((0, 44), (10, 52), (22, 38), (66, 48), (78, 40), (90, 54)): a.rect('#22125a', x, y, x + 8, 72)
    a.floor('#1c1050', '#5ff0ff', 70)


def cavern(a):
    a.grad('#0a1a2c', '#1d4a66'); a.hills('#123048', 58, 10, 6)
    for x, w, h in ((-4, 18, 40), (14, 12, 22), (30, 14, 26), (62, 12, 20), (74, 16, 36), (90, 14, 24)): a.poly('#0a1522', x, 0, x + w, 0, x + w / 2, h)
    a.hills('#0c2030', 100, 4, 2)
    for x, y, s in ((12, 106, 5), (23, 109, 3.4), (86, 106, 6), (75, 110, 3.4)):
        a.rect('#8fb8c8', x - s / 4, y - s, x + s / 4, y + 2); a.pie('#4fd0e0', 180, 360, x - s, y - s * 2, x + s, y)
    a.stars(26, 96, '#8fe4ff', 5)


def bamboo(a):
    a.grad('#2a2440', '#e0764a', 0, 100); a.hills('#4a2c4c', 80, 9, 3)
    for x, c, off in ((4, '#2f6b45', 10), (13, '#24553a', 4), (82, '#24553a', 16), (91, '#2f6b45', 7)):
        a.rect(c, x, 0, x + 4, 120)
        for y in range(off, 120, 22): a.rect('#14291f', x - .5, y, x + 4.5, y + 1.2)
    a.hills('#1f1a2c', 106, 2, 4)


def graveyard(a):
    a.grad('#16060c', '#5a1420', 0, 90); a.dot('#d8392b', 78, 22, 12); a.dot('#f06a4a', 76, 20, 9); a.hills('#1d0a12', 80, 6, 5)
    a.line('#0e0508', 3, 8, 90, 10, 50, 4, 34); a.line('#0e0508', 2, 10, 54, 20, 38, 18, 26); a.line('#0e0508', 1.4, 15, 45, 26, 42)
    for x, y, c in ((3, 72, '#4d4652'), (84, 74, '#4d4652'), (15, 84, '#5d5664'), (72, 86, '#5d5664')): a.pie(c, 180, 360, x, y, x + 13, y + 13); a.rect(c, x, y + 6, x + 13, 110)
    a.hills('#120609', 104, 2, 7)


def suburb(a):
    a.grad('#2c3558', '#f0a070', 0, 80)
    for x, y, c, d in ((26, 66, '#56465e', '#2f2438'), (54, 68, '#56465e', '#2f2438'), (2, 58, '#6a5068', '#3c2c44'), (78, 54, '#7a5a68', '#3c2c44')):
        a.rect(c, x, y, x + 20, 92); a.poly(d, x - 3, y, x + 10, y - 11, x + 23, y)
        for i in (3, 13): a.rect('#ffd98a', x + i, y + 6, x + i + 4, y + 11)
    a.rect('#4d6a4a', 0, 88, 100, 120); a.poly('#8a8494', 4, 88, 20, 88, 40, 120, -20, 120)


def slimebase(a):
    a.grad('#1c1a18', '#33302c'); a.bricks('#4a443c', '#5a5248', 88, 16, 8)
    for x in (2, 90): a.rect('#2c2824', x, 0, x + 8, 88); a.rect('#6b6254', x + 2, 0, x + 3.4, 88)
    a.rect('#3c7a24', 0, 88, 100, 120)
    for x, y in ((6, 94), (40, 99), (76, 95), (20, 106), (62, 108), (86, 103)): a.line('#7fd651', 1, x, y, x + 10, y)


def concert(a):
    a.grad('#0c1030', '#123a5a')
    for x, d, c in ((16, 22, '#1a5a78'), (78, -8, '#4a2a6a'), (46, 6, '#1f4a80')): a.poly(c, x, 0, x + 6, 0, x + 12 + d, 92, x - 12 + d, 92)
    for i, h in enumerate((10, 18, 26, 14, 8, 12, 20, 12, 10, 16, 9, 13, 24, 30, 18, 11)): a.rect('#ff5fa2' if i % 2 else '#22d0c4', 3 + i * 6, 94 - h, 7 + i * 6, 94)
    a.rect('#070a1c', 0, 94, 100, 120)
    for x in range(2, 104, 12): a.line('#ff9ad0' if x % 24 == 2 else '#8ff5e8', 1.4, x + 5, 106, x + 8, 98); a.dot('#1c2350', x, 110, 6)


def arena(a):
    a.grad('#241a16', '#5a3a28'); a.bricks('#4d382c', '#5c4436', 82)
    for x in (4, 78):
        a.pie('#1a0f0c', 180, 360, x, 18, x + 18, 38); a.rect('#1a0f0c', x, 28, x + 18, 66); a.poly('#c0401c', x + 2, 66, x + 5, 48, x + 9, 58, x + 13, 46, x + 16, 66)
    a.floor('#33261f', '#6b4d3a', 82)
    for c, e in (('#8c2018', 0), ('#ffb41e', 7), ('#fff098', 15)): a.oval(c, 28 + e, 94 + e * .3, 72 - e, 108 - e * .3)


def orbit(a):
    a.grad('#05060f', '#1c1440'); a.stars(120, 100, seed=12); a.dot('#3a2a6a', 86, 18, 8); a.dot('#54409a', 84, 16, 6); a.hills('#2c2030', 102, 5, 3); a.hills('#1a1420', 110, 2, 9)


def islands(a):
    a.grad('#5ab8f0', '#d4f2ff', 0, 100); a.dot('#fff098', 18, 18, 8)
    for x, y, w in ((62, 12, 26), (4, 44, 20), (76, 50, 20)): a.oval(WHITE, x, y, x + w, y + w * .4); a.oval(WHITE, x + w * .25, y - w * .18, x + w * .8, y + w * .34)
    a.hills('#8fd68a', 92, 8, 2)
    for x, y, w in ((4, 74, 22), (78, 80, 18)): a.oval('#8a5a34', x, y - 4, x + w, y + 11); a.rect('#57ab5f', x, y - 4, x + w, y + 3, r=2.4)
    a.hills('#4a9c54', 104, 3, 6)


def timecity(a):
    a.grad('#103a6a', '#7fd4ff', 0, 92); a.arc('#bfeaff', .8, 0, 360, 10, 6, 90, 86)
    for i in range(12):
        c, s = math.cos(i * math.pi / 6), math.sin(i * math.pi / 6); a.line('#bfeaff', 1, 50 + 35 * c, 46 + 35 * s, 50 + 38 * c, 46 + 38 * s)
    for x, y in ((0, 70), (11, 82), (80, 78), (91, 64)): a.rect('#1c5a8c', x, y, x + 9, 104); a.pie('#1c5a8c', 180, 360, x, y - 5, x + 9, y + 5)
    a.hills('#2f8f5c', 98, 4, 4); a.hills('#1f6b48', 110, 2, 8)


def carnival(a):
    a.grad('#2a1466', '#ff8fb8', 0, 92); a.stars(40, 40, seed=3)
    for c, x, y, r in (('#ffe27a', 14, 26, 5), ('#7fd4ff', 86, 18, 6), ('#ff7ac0', 90, 48, 4), ('#a5f0c0', 8, 56, 4)): a.line('#c9a0e0', .4, x, y, x, y + r * 3); a.dot(c, x, y, r)
    a.hills('#6a3aa8', 86, 8, 5); a.rect('#4a2a8c', 0, 104, 100, 120)


def mansion(a):
    a.grad('#1a0c2a', '#7a1c3c', 0, 100); a.dot('#ffe9c4', 82, 16, 9); a.stars(40, 50, seed=6); a.rect('#4a1020', 14, 78, 86, 108)
    for x, y in ((10, 72), (44, 68), (78, 72)): a.rect('#5a1428', x, y, x + 12, 108); a.poly('#2c0a18', x - 2, y, x + 6, y - 11, x + 14, y)
    for x in (14.8, 26, 34, 48.8, 62, 70, 82.6):
        for y in (83, 94): a.rect('#ffc33c', x, y, x + 2.6, y + 5, r=1)
    a.hills('#12060e', 107, 2, 2)


def lab(a):
    a.grad('#2c3a40', '#5c7078')
    for x in (3, 27, 51, 75): a.rect('#4a5c64', x, 4, x + 22, 70, r=1.4); a.rect('#33424a', x + 3, 8, x + 19, 24, r=1)
    for x in (3, 75): a.line('#54d66a', .9, x + 5, 18, x + 8, 18, x + 10, 12, x + 12, 21, x + 14, 18, x + 17, 18)
    a.rect('#222c30', 0, 74, 100, 78)
    for i in range(-1, 10): a.poly('#ffb41e', i * 10, 84, i * 10 + 5, 78, i * 10 + 10, 78, i * 10 + 5, 84)
    a.floor('#3a484e', '#6b8088', 84)


def forest(a):
    a.grad('#16382c', '#8fcf86', 0, 90)
    for x in (36, 58): a.poly('#b9e08f', x, 0, x + 5, 0, x + 18, 96, x + 2, 96)
    a.rect('#3f5c5a', 38, 32, 62, 70)
    for x in (38, 48, 58): a.rect('#3f5c5a', x, 27, x + 4, 34)
    for x, w, c in ((2, 8, '#1f5a38'), (88, 9, '#1f5a38'), (18, 5, '#2a6e44'), (78, 5, '#2a6e44')): a.rect('#4a2e1c', x, 20, x + w, 108); a.oval(c, x - 12, -8, x + w + 12, 44)
    a.hills('#2f7a42', 100, 3, 4)


#      icon background (top, bottom), picture, then for an illustration: background, picture, where it stands (x, y, scale)
GAMES = {
    '2048-3d': ('#3a2c5c', '#221a38', tiles3d), 'chess-quest': ('#4f7a3a', '#2c4a24', knight), 'cube-adventures': ('#141a34', '#202a54', lava_cube),
    'eggstrike': ('#6cc4f2', '#b5e6a0', egg), 'many-bricks': ('#101a30', '#1c2c4c', many), 'mazethingie': ('#2c3a6a', '#1c2540', maze),
    'pet-the-cat': ('#7a5cc0', '#4a3788', cat), 'pickr': ('#f4f6fa', '#d8dfea', pickr), 'pieceduel': ('#1a2747', '#101a33', duel),
    'rubido': ('#3a2c8c', '#221a5c', pegs), 'znax': ('#dfe4ff', '#a9b6f5', corners),
    'bugdom': ('#9be06a', '#4a9c3c', ladybug), 'cro-mag-rally': ('#f2b45c', '#b5653f', stonewheel),
    'acww-port': ('#8fdcf5', '#9be08a', cottage, meadow, cottage, (20, 46, 1.3)), 'bstone': ('#1c2c4c', '#0d1424', bulkhead, station, bulkhead, (21, 40, 1.22)),
    'ctr-3d': ('#ffcf6b', '#f2803c', kart, speedway, kart, (16, 50, 1.4)), 'dethrace': ('#7a2a1c', '#2c1a28', wreck, wasteland, wreck, (14, 46, 1.5)),
    'devilutionx': ('#3a1418', '#160a0e', sword, crypt, sword, (20, 30, 1.26)), 'doomrpg': ('#8a2c1c', '#3a100c', phone, corridor, phone, (14, 24, 1.5)),
    'gdiffuser': ('#2a1466', '#120a3a', hover, spaceway, hover, (15, 46, 1.5)), 'hk3ds': ('#123048', '#0a1522', lantern, cavern, lantern, (17, 40, 1.4)),
    'jfsw': ('#f5e6c8', '#e0b98a', katana, bamboo, katana, (18, 28, 1.36)), 'nblood': ('#2c0a12', '#120609', candle, graveyard, candle, (19, 38, 1.3)),
    'postal-1': ('#f0a070', '#7a5a68', mailbox, suburb, mailbox, (22, 42, 1.3)), 'prboom-plus': ('#33302c', '#1a1816', portal, slimebase, portal, (17, 28, 1.4)),
    'project-3ds': ('#1a2a6a', '#0c1030', headphones, concert, headphones, (18, 22, 1.36)), 'quake3ds': ('#5a3a28', '#241a16', rocket, arena, rocket, (18, 24, 1.36)),
    'sm-3ds': ('#1c1440', '#05060f', planet, orbit, planet, (10, 20, 1.6)), 'smw3ds': ('#5ab8f0', '#bfeaff', flaghill, islands, flag, (15, 38, 1.6)),
    'sonic-cd': ('#103a6a', '#2c78b8', hourglass, timecity, hourglass, (21, 18, 1.14)), 'sonic-mania': ('#ffc46b', '#ff8fb8', loop, carnival, loop, (14, 46, 1.5)),
    'th06': ('#5a1438', '#1a0c2a', blossom, mansion, blossom, (24, 10, 1.08)), 'xash3ds': ('#4a5c64', '#222c30', hazard_flask, lab, flask, (19, 46, 1.3)),
    'z3r-3ds': ('#2f7a42', '#16382c', chest, forest, chest, (20, 54, 1.24)),
}


def draw(name, top, bottom, picture, back=None, subject=None, place=None):
    a = Art(48, 48, 1, 16)
    a.grad(top, bottom); picture(a); a.done(OUT / f'{name}-icon.png', 128)
    if not back: return
    a = Art(100, 120, 4, 3)
    back(a); a.at(*place); subject(a)
    a.at(); a.rect(INK, 0, 113.4, 100, 120)
    font = ImageFont.truetype(str(ROOT / 'fonts/NotoSansKR-600.ttf'), round(3.6 * a.k))
    a.d.text((50 * a.k, 116.6 * a.k), 'PEEL BREW ART, NOT A SCREENSHOT', '#c9c3d6', font, 'mm')
    a.done(OUT / f'{name}-art.png', 128)


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[1:] or GAMES: draw(name, *GAMES[name])
