"""Draw Peel Brew's native-resolution sprites. Run with Python 3 and Pillow."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageColor

ROOT = Path(__file__).resolve().parent
OUT = ROOT / "out"
OUT.mkdir(exist_ok=True)
PALETTE = [ImageColor.getrgb(line) + (255,) for line in
           (ROOT / "palette.txt").read_text().splitlines() if line.strip()]
(ink, bean, pine, roast, rust, leaf, red, violet, toast, flame, orange,
 lime, amber, lilac, sprout, gold, mauve, biscuit, lemon, milk, cream, white) = PALETTE
clear = (0, 0, 0, 0)
bg = (18, 18, 21, 255)
categories = ["cat-" + name for name in
              "arcade board card idle platformer puzzle shooter strategy".split()]
states = ["thumb-48", "empty-64", "offline-64", "done-64"]
frames = [f"brew-{i}" for i in range(6)]
scene = "shot-200x120"
sizes = {name: (24, 24) for name in categories}
sizes.update({name: (64, 64) for name in states + frames})
sizes["thumb-48"] = (48, 48)
sizes[scene] = (200, 120)


def start(name, color=clear):
    global canvas, pen, current
    current = name
    canvas = Image.new("RGBA", sizes[name], color)
    pen = ImageDraw.Draw(canvas)


def save():
    canvas.save(OUT / (current + ".png"))


def box(c, x, y, u, v):
    pen.rectangle((x, y, u, v), fill=c)


def dot(c, *xy):
    pen.point(xy, fill=c)


def line(c, *xy):
    pen.line(xy, fill=c)


def poly(c, *xy):
    pen.polygon(xy, fill=c)


def oval(c, x, y, u, v):
    pen.ellipse((x, y, u, v), fill=c)


def bevel(c, x, y, u, v, cut=1):
    # Straight stair-stepped corners.
    box(c, x, y+cut, u, v-cut)
    for i in range(cut):
        line(c, x+cut-i, y+i, u-cut+i, y+i)
        line(c, x+cut-i, v-i, u-cut+i, v-i)


def rows(c, y, *spans):
    for j, (x, u) in enumerate(spans, y):
        line(c, x, j, u, j)


def glint(x, y, c=gold, s=2):
    line(c, x-s+1, y, x+s-1, y)
    line(c, x, y-s, x, y+s)
    if s > 2:
        bevel(lemon, x-1, y-1, x+1, y+1)
    dot(white, x, y)


def arcade():
    start(categories[0])
    bevel(ink, 1, 12, 22, 22, 2)
    bevel(red, 2, 14, 21, 21)
    box(flame, 3, 17, 15, 20)
    box(orange, 3, 17, 6, 20)
    box(amber, 4, 18, 5, 19)
    poly(biscuit, 2, 16, 5, 11, 18, 11, 21, 16, 20, 17, 3, 17)
    poly(cream, 2, 16, 5, 11, 17, 11, 19, 16)
    line(white, 3, 15, 5, 12, 8, 12)
    box(roast, 15, 13, 19, 14)
    box(red, 15, 12, 18, 13)
    line(orange, 15, 12, 18, 12)
    dot(gold, 16, 12)
    bevel(ink, 6, 12, 13, 15)
    box(violet, 8, 13, 11, 14)
    poly(ink, 5, 6, 9, 5, 12, 13, 8, 13)
    line(lilac, 8, 7, 10, 13)
    line(white, 7, 7, 9, 13)
    oval(ink, 1, 1, 12, 10)
    bevel(red, 2, 1, 11, 9, 3)
    bevel(orange, 2, 1, 10, 8, 2)
    bevel(amber, 3, 1, 9, 6, 2)
    rows(cream, 2, (5, 7), (4, 5), (3, 4), (3, 3))
    dot(gold, 9, 6, 8, 7)
    glint(17, 5)
    save()


def pawn(x, y, dark, mid, bright, shine):
    bevel(ink, x-4, y+6, x+4, y+10)
    box(ink, x-2, y+2, x+2, y+7)
    bevel(ink, x-3, y-1, x+3, y+5, 2)
    bevel(dark, x-3, y+6, x+3, y+9)
    box(mid, x-1, y+4, x+1, y+7)
    box(mid, x-2, y+7, x+2, y+8)
    line(bright, x-2, y+7, x-1, y+6, x-1, y+5)
    bevel(dark, x-2, y, x+2, y+4)
    bevel(bright, x-2, y, x+1, y+3)
    line(shine, x-1, y+1, x, y+1)


def board():
    start(categories[1])
    bevel(roast, 1, 16, 22, 22)
    box(toast, 2, 19, 21, 20)
    for i in range(4):
        y = 8 + i*3
        x = 4-i
        for j in range(4):
            a, b = x+(24-2*x)*j//4, x+(24-2*x)*(j+1)//4
            box(cream if (i+j)%2 == 0 else rust, a, y, b-1, y+2)
    line(biscuit, 2, 20, 21, 20)
    pawn(16, 2, red, orange, amber, white)
    pawn(7, 4, pine, leaf, lime, lemon)
    save()


def cards():
    start(categories[2])
    poly(flame, 1, 6, 2, 5, 12, 2, 16, 16, 6, 20, 5, 20)
    line(lemon, 5, 19, 1, 6, 11, 3)
    line(amber, 5, 16, 3, 7, 10, 5)
    poly(cream, 4, 10, 5, 7, 8, 9, 6, 12)
    poly(ink, 6, 18, 9, 1, 22, 3, 22, 10, 20, 22, 7, 20)
    poly(lilac, 7, 19, 10, 2, 22, 4, 22, 9, 20, 21, 19, 22)
    poly(milk, 7, 18, 10, 2, 22, 4, 19, 21)
    poly(white, 8, 16, 10, 2, 22, 4, 20, 16, 16, 19, 8, 18)
    rows(red, 8, (12, 13), (11, 17), (10, 18), (10, 18),
         (11, 17), (12, 16), (13, 15), (14, 14))
    box(red, 16, 8, 17, 8)
    rows(flame, 8, (12, 13), (11, 14), (10, 17), (11, 16), (12, 14))
    dot(gold, 12, 9, 11, 10)
    box(red, 11, 4, 12, 5)
    box(red, 16, 17, 17, 18)
    save()


def idle():
    start(categories[3])
    bevel(ink, 7, 3, 12, 16)
    bevel(ink, 3, 11, 8, 16)
    bevel(ink, 10, 8, 16, 15)
    bevel(ink, 15, 10, 20, 19)
    box(ink, 8, 13, 18, 22)
    poly(lilac, 4, 12, 7, 12, 9, 14, 18, 11, 19, 12, 19, 17,
         17, 20, 17, 22, 9, 22, 9, 20, 4, 15)
    bevel(milk, 8, 4, 11, 16)
    box(white, 9, 4, 10, 14)
    box(cream, 8, 5, 9, 14)
    bevel(cream, 13, 9, 15, 16)
    bevel(biscuit, 17, 11, 19, 15)
    box(cream, 17, 11, 18, 14)
    poly(cream, 4, 13, 5, 12, 6, 12, 9, 15, 10, 13, 18, 14,
         18, 16, 16, 19, 10, 19, 4, 14)
    line(white, 5, 12, 9, 16)
    line(biscuit, 12, 13, 12, 15)
    line(biscuit, 16, 14, 16, 15)
    line(white, 13, 10, 13, 12)
    dot(white, 17, 12)
    line(biscuit, 9, 17, 11, 19, 15, 19)
    box(orange, 9, 20, 17, 22)
    box(gold, 10, 20, 15, 21)
    dot(white, 11, 21)
    line(amber, 4, 1, 6, 3)
    line(orange, 2, 6, 5, 6)
    line(gold, 13, 3, 15, 1)
    line(orange, 14, 6, 17, 6)
    save()


def platformer():
    start(categories[4])
    for x, y in [(1, 17), (9, 13), (17, 9)]:
        u = min(22, x+6)
        box(rust, x, y+1, u, 21)
        box(toast, x, y+2, u-1, 20)
        box(orange, x, y+2, u-2, y+4)
        line(gold, x, y, u, y)
        line(amber, x, y+1, u, y+1)
        dot(lemon, x+1, y+2)
        for j in range(y+6, 21, 4):
            line(roast, x, j, u, j)
            dot(rust, x+2, j-1, x+4, j+1)
    poly(lilac, 3, 4, 9, 2, 12, 8, 5, 11)
    poly(cream, 3, 4, 9, 2, 11, 7, 5, 9)
    line(white, 4, 5, 8, 3)
    box(biscuit, 6, 6, 7, 7)
    line(amber, 2, 13, 3, 11)
    dot(flame, 1, 10, 5, 13)
    glint(16, 4)
    save()


def puzzle():
    start(categories[5])
    bevel(red, 2, 7, 16, 22)
    bevel(orange, 2, 7, 16, 20)
    bevel(red, 17, 11, 22, 17, 2)
    bevel(orange, 17, 10, 22, 15, 2)
    box(orange, 16, 12, 18, 14)
    box(clear, 17, 10, 17, 11)
    box(clear, 17, 15, 17, 17)
    bevel(amber, 6, 1, 12, 6, 2)
    box(amber, 8, 5, 10, 8)
    box(amber, 3, 7, 14, 11)
    box(amber, 4, 9, 10, 15)
    bevel(clear, 3, 10, 7, 15, 2)
    box(clear, 2, 12, 4, 13)
    bevel(clear, 8, 16, 13, 21, 2)
    box(clear, 9, 20, 12, 22)
    rows(cream, 2, (8, 10), (7, 8), (7, 7))
    line(lemon, 2, 10, 2, 8, 3, 7, 7, 7)
    line(gold, 11, 7, 15, 7, 16, 8)
    line(gold, 19, 10, 20, 10, 21, 11)
    line(gold, 4, 16, 6, 16, 8, 14)
    line(toast, 8, 17, 10, 15, 11, 15, 13, 17)
    line(gold, 3, 20, 6, 20)
    save()


def shooter():
    start(categories[6])
    rows(flame, 17, (9, 14), (9, 14), (10, 13), (10, 13), (11, 12), (11, 12))
    box(lemon, 11, 18, 12, 20)
    for x, sign in [(2, 1), (21, -1)]:
        poly(red, x, 18, x, 13, x+sign*7, 7, x+sign*7, 16)
        poly(orange, x, 16, x, 13, x+sign*6, 8, x+sign*6, 13)
        line(gold, x, 13, x+sign*5, 9)
    box(violet, 8, 15, 15, 17)
    poly(lilac, 7, 14, 8, 7, 11, 1, 12, 1, 15, 7, 16, 14, 14, 16, 9, 16)
    poly(cream, 7, 13, 8, 7, 11, 1, 12, 1, 14, 7, 14, 14, 9, 14)
    box(white, 10, 5, 11, 13)
    bevel(bean, 9, 6, 14, 12, 2)
    bevel(violet, 10, 7, 13, 11)
    line(lilac, 10, 10, 12, 8)
    dot(white, 11, 8, 10, 9)
    line(amber, 9, 15, 14, 15)
    glint(4, 5)
    dot(cream, 19, 7, 18, 3, 6, 20)
    save()


def strategy():
    start(categories[7])
    poly(roast, 1, 21, 4, 17, 8, 15, 14, 15, 22, 21)
    rows(leaf, 15, (7, 14), (5, 16), (4, 18), (3, 19), (2, 7))
    rows(lime, 15, (7, 13), (5, 14), (4, 10), (3, 6))
    line(sprout, 5, 16, 8, 15, 11, 15)
    dot(toast, 8, 19, 7, 20, 15, 19, 16, 19)
    box(ink, 7, 3, 10, 16)
    box(biscuit, 8, 2, 9, 15)
    line(white, 8, 2, 8, 14)
    bevel(gold, 7, 1, 10, 4)
    dot(white, 8, 2)
    poly(red, 10, 4, 14, 3, 18, 5, 22, 4, 20, 8, 22, 12, 17, 13, 14, 11, 10, 12)
    poly(orange, 10, 4, 14, 3, 17, 5, 21, 5, 19, 8, 21, 11, 17, 11,
         14, 9, 10, 10)
    box(amber, 11, 4, 14, 9)
    line(lemon, 10, 4, 12, 3, 14, 3, 16, 4)
    line(gold, 17, 5, 20, 5, 22, 4)
    save()


def steam(x, y, c=cream):
    for i, (a, b) in enumerate([(4, 6), (6, 8), (7, 9), (7, 9), (6, 9),
                                (4, 8), (2, 6), (1, 4), (0, 3), (0, 3),
                                (0, 3), (1, 4), (2, 5), (4, 6), (6, 7)]):
        line(c, x+a, y+i, x+b, y+i)
    line(white, x+1, y+8, x+1, y+10)


def citrus_leaf(x, y):
    poly(pine, x, y, x-6, y, x-10, y-4, x-11, y-9, x-5, y-8, x-1, y-5)
    poly(leaf, x-1, y-1, x-6, y-2, x-10, y-6, x-11, y-9, x-5, y-8, x-2, y-5)
    poly(lime, x-2, y-3, x-10, y-8, x-6, y-8, x-3, y-6)
    line(sprout, x-10, y-8, x-5, y-5)


def thumbnail():
    start(states[0])
    # The loop and its open centre sit behind the porcelain.
    oval(ink, 27, 13, 46, 32)
    oval(mauve, 28, 14, 46, 31)
    oval(cream, 28, 14, 45, 29)
    oval(lilac, 31, 17, 43, 28)
    oval(clear, 31, 18, 41, 27)
    line(white, 36, 15, 41, 15, 44, 18)
    oval(ink, 2, 10, 36, 42)
    box(ink, 2, 16, 36, 25)
    bevel(lilac, 11, 34, 28, 42, 2)
    bevel(milk, 12, 34, 25, 41, 2)
    oval(lilac, 3, 11, 35, 39)
    box(lilac, 3, 16, 35, 25)
    oval(mauve, 3, 10, 33, 38)
    box(mauve, 3, 16, 33, 25)
    oval(milk, 3, 10, 30, 36)
    box(milk, 3, 16, 30, 25)
    oval(cream, 4, 14, 25, 33)
    rows(white, 23, (5, 8), (5, 8), (6, 8), (6, 9), (7, 10), (8, 10), (9, 11))
    line(white, 14, 32, 16, 32)
    oval(white, 2, 9, 36, 23)
    oval(biscuit, 4, 10, 34, 21)
    oval(bean, 4, 11, 34, 21)
    oval(rust, 6, 12, 32, 21)
    oval(toast, 8, 12, 30, 20)
    oval(roast, 9, 12, 29, 19)
    rows(cream, 13, (14, 17), (13, 24), (13, 24), (15, 22), (17, 20), (18, 19))
    line(cream, 20, 13, 23, 13)
    line(gold, 9, 15, 11, 14)
    dot(cream, 27, 17, 26, 18)
    rows(cream, 1, (18, 20), (20, 22), (20, 22), (19, 21), (17, 20),
         (16, 18), (16, 18), (17, 19), (19, 20))
    glint(32, 6, amber, 3)
    # A curling ribbon of peel, showing the pith inside the turn.
    citrus_leaf(32, 36)
    poly(ink, 16, 42, 22, 40, 28, 40, 25, 37, 28, 33, 37, 30, 43, 32,
         45, 37, 42, 42, 36, 45, 24, 46, 18, 45)
    oval(red, 26, 31, 44, 42)
    oval(orange, 27, 31, 43, 40)
    oval(lemon, 28, 32, 42, 39)
    oval(rust, 30, 34, 40, 39)
    oval(bean, 31, 35, 39, 39)
    poly(flame, 17, 42, 26, 41, 38, 38, 43, 35, 43, 40, 38, 43,
         30, 45, 22, 45)
    poly(orange, 17, 42, 26, 41, 38, 38, 43, 35, 41, 39, 34, 42, 22, 44)
    line(gold, 18, 42, 29, 41, 37, 39, 42, 36)
    line(cream, 25, 42, 30, 41)
    dot(white, 30, 33, 31, 33, 32, 32)
    dot(red, 36, 42, 39, 41, 33, 43)
    save()


def shelf():
    start(states[1])
    # Panelled back in deep shadow, behind the two vacant shelves.
    box(ink, 5, 10, 58, 55)
    for y in [12, 33]:
        box(bean, 10, y+3, 53, y+16)
        for x in [19, 28, 37, 46]:
            line(ink, x, y+2, x, y+16)
        box(roast, 11, y+15, 52, y+16)
        box(rust, 9, y+17, 54, y+18)
        line(toast, 13, y+16, 50, y+16)
    for x in (5, 51):
        bevel(ink, x-1, 8, x+7, 59, 2)
        box(red, x, 10, x+6, 57)
        box(toast, x, 13, x+4, 56)
        line(amber, x, 14, x, 51)
        box(rust, x+1, 14, x+5, 16)
        box(rust, x+1, 34, x+5, 36)
        line(orange, x+2, 18, x+2, 25)
        line(rust, x+3, 42, x+3, 48)
        dot(gold, x+2, 40, x+2, 27)
    for x, y, u in [(2, 6, 61), (4, 29, 59), (2, 50, 61)]:
        bevel(ink, x-1, y-1, u+1, y+6, 2)
        bevel(roast, x, y, u, y+5)
        box(toast, x, y+1, u, y+3)
        box(orange, x+1, y+1, u-2, y+2)
        line(gold, x+1, y, u-1, y)
        line(lemon, x+3, y, x+13, y)
        line(amber, 16, y+2, 26, y+2)
        line(rust, 35, y+3, 45, y+3)
        for p in (7, 55):
            box(bean, p, y+2, p+1, y+3)
            dot(biscuit, p, y+2)
    # A little cobweb in the top right corner.
    line(lilac, 39, 13, 42, 17, 46, 19, 47, 22, 50, 24)
    line(lilac, 44, 13, 46, 16, 48, 17, 50, 19)
    line(mauve, 50, 13, 42, 20)
    line(violet, 50, 15, 41, 16)
    line(violet, 49, 14, 48, 23)
    for x, y in [(15, 21), (26, 18), (31, 25), (20, 44), (43, 40), (35, 45)]:
        dot(toast, x, y)
    glint(21, 23, biscuit)
    glint(38, 42, biscuit)
    save()


def saucer(x, y, width, warm=True):
    u = x+width-1
    oval(ink, x, y, u, y+13)
    oval(red if warm else violet, x+1, y, u-1, y+12)
    oval(orange if warm else mauve, x, y, u, y+10)
    oval(gold if warm else cream, x+2, y, u-2, y+9)
    oval(rust if warm else lilac, x+6, y+1, u-6, y+8)
    line(cream, x+5, y+7, x+9, y+8, x+13, y+8)
    line(white, x+12, y+9, x+17, y+9)


def porcelain(x, y, sad=False):
    # 41-pixel wide bowl with a raised foot and a right-hand loop.
    handle_opening = (x+36, y+9, x+47, y+19)
    behind = canvas.crop(handle_opening)
    oval(ink, x+32, y+3, x+52, y+24)
    oval(lilac, x+33, y+4, x+51, y+23)
    oval(cream, x+34, y+4, x+51, y+20)
    oval(violet, x+35, y+7, x+48, y+19)
    mask = Image.new("L", behind.size)
    ImageDraw.Draw(mask).ellipse((0, 0, 10, 9), fill=255)
    canvas.paste(behind, handle_opening, mask)
    line(white, x+41, y+5, x+46, y+5, x+49, y+8)
    bevel(ink, x+9, y+27, x+32, y+35, 2)
    bevel(lilac, x+10, y+27, x+31, y+34, 2)
    box(milk, x+12, y+31, x+24, y+33)
    for color, dx, right, bottom in [(ink, 0, 41, 32), (lilac, 1, 40, 31),
                                     (mauve, 1, 37, 30), (milk, 1, 34, 29),
                                     (cream, 2, 30, 27)]:
        oval(color, x+dx, y+1, x+right, y+bottom)
        box(color, x+dx, y+7, x+right, y+16)
    for j in range(5):
        line(white, x+3+j//3, y+14+j, x+5+j//3, y+14+j)
    line(white, x+5, y+20, x+7, y+22)
    oval(white, x, y, x+41, y+13)
    oval(biscuit, x+2, y+1, x+39, y+11)
    if sad:
        oval(violet, x+3, y+2, x+38, y+11)
        oval(lilac, x+6, y+4, x+36, y+11)
        oval(mauve, x+11, y+7, x+32, y+11)
        for p in [x+11, x+26]:
            bevel(ink, p, y+17, p+3, y+21)
            dot(white, p+1, y+18)
            line(orange, p-1, y+23, p+2, y+23)
        rows(bean, y+22, (x+19, x+21), (x+18, x+22))
        dot(bean, x+17, y+24, x+18, y+24, x+22, y+24, x+23, y+24)
    else:
        oval(roast, x+2, y+2, x+39, y+11)
        oval(toast, x+4, y+3, x+37, y+11)
        oval(bean, x+6, y+3, x+34, y+10)
        oval(roast, x+9, y+4, x+31, y+9)
        line(biscuit, x+5, y+7, x+9, y+5, x+13, y+5)
        line(amber, x+25, y+9, x+30, y+8)
        dot(cream, x+11, y+8, x+12, y+8, x+15, y+6, x+33, y+6)


def offline():
    start(states[2])
    saucer(1, 49, 58, False)
    porcelain(9, 21, True)
    # Interrupted radio waves.
    poly(gold, 11, 9, 15, 5, 22, 2, 33, 2, 40, 5, 44, 9, 41, 12,
         37, 9, 32, 7, 23, 7, 18, 9, 14, 12)
    poly(amber, 17, 14, 21, 11, 25, 10, 30, 10, 34, 11, 38, 14,
         35, 17, 31, 15, 24, 15, 20, 17)
    bevel(gold, 26, 17, 29, 20)
    poly(ink, 35, 1, 43, 1, 21, 23, 13, 23)
    poly(red, 37, 1, 39, 1, 41, 3, 21, 23, 19, 23, 17, 21)
    poly(orange, 37, 1, 39, 1, 40, 2, 20, 22, 17, 21)
    line(lemon, 37, 1, 17, 21)
    save()


def done():
    start(states[3])
    saucer(1, 45, 56)
    porcelain(8, 18)
    steam(23, 1)
    steam(34, 5, milk)
    glint(9, 11, amber, 3)
    glint(49, 11, amber)
    oval(ink, 30, 29, 62, 61)
    oval(pine, 32, 31, 61, 60)
    oval(lime, 32, 30, 61, 57)
    oval(leaf, 34, 33, 59, 56)
    line(sprout, 36, 36, 40, 33, 44, 32, 48, 32)
    for c, k in [(pine, 2), (white, 0)]:
        poly(c, 36, 44+k, 39, 41+k, 44, 46+k, 54, 36+k, 57, 39+k, 44, 52+k)
    glint(59, 17, gold, 3)
    save()


def brew(level):
    global canvas, pen
    start(frames[level])
    saucer(1, 46, 56)
    oval(ink, 36, 17, 62, 42)
    oval(lilac, 37, 18, 61, 41)
    oval(milk, 38, 18, 61, 38)
    oval(white, 39, 18, 59, 36)
    oval(violet, 40, 21, 58, 36)
    oval(clear, 40, 23, 56, 35)
    box(mauve, 59, 30, 60, 33)
    # The mug is drawn on its own and set on the middle of the saucer.
    under = canvas
    canvas = Image.new("RGBA", sizes[current], clear)
    pen = ImageDraw.Draw(canvas)
    # Crystal mug, with a heavy curved foot visible below the liquid.
    for c, x, u, v in [(ink, 4, 49, 54), (lilac, 5, 48, 53),
                       (mauve, 5, 46, 52), (cream, 5, 43, 51)]:
        box(c, x, 18, u, 43)
        oval(c, x, 34, u, v)
    box(white, 5, 19, 7, 42)
    line(white, 8, 46, 11, 49, 15, 50)
    box(violet, 8, 18, 45, 42)
    oval(violet, 8, 36, 45, 49)
    box(lilac, 9, 19, 42, 42)
    oval(lilac, 9, 37, 42, 48)
    oval(mauve, 9, 37, 44, 47)
    oval(violet, 12, 38, 41, 45)
    oval(lilac, 15, 39, 39, 45)
    line(cream, 15, 44, 19, 45, 27, 45)
    oval(white, 4, 12, 49, 25)
    oval(mauve, 6, 14, 47, 23)
    oval(violet, 8, 15, 45, 23)
    oval(lilac, 11, 17, 42, 23)
    if level:
        y = (0, 40, 36, 31, 27, 20)[level]
        for c, x, u, v in [(bean, 8, 45, 49), (roast, 9, 41, 48),
                           (rust, 10, 35, 47), (toast, 11, 19, 45)]:
            box(c, x, y, u, 42)
            oval(c, x, 37, u, v)
        box(red, 15, y+2, 18, 42)
        # At the penultimate step the rear of the surface is hidden by the rim.
        occluded = 3 if level == 4 else 0
        oval(toast, 8, y-5+occluded, 45, y+5)
        oval(amber, 9, y-5+occluded, 42, y+4)
        oval(roast, 11, y-4+occluded, 42, y+3)
        oval(bean, 15, y-3+occluded, 39, y+2)
        reflection = y if level == 4 else y-2
        line(lemon, 12, y, 16, reflection, 21, reflection)
        line(orange, 29, y+2, 35, y+1)
        dot(milk, 19, y+1, 20, y+1, 23, y-1, 38, y-1)
        if level == 4:
            line(white, 18, 25, 35, 25)
        if level == 5:
            # The front lip passes over the coffee surface.
            rows(cream, 24, (13, 40), (18, 35))
            rows(white, 24, (14, 35), (18, 30))
            line(cream, 7, 21, 13, 24)
            line(cream, 46, 21, 40, 24)
    box(milk, 9, 26, 10, 37)
    box(white, 9, 26, 11, 31)
    box(cream, 13, 28, 14, 32)
    box(white, 9, 40, 10, 41)
    line(milk, 44, 25, 44, 33)
    line(cream, 43, 25, 43, 28)
    line(white, 19, 50, 28, 50)
    if level == 5:
        rows(cream, 1, (26, 28), (28, 30), (28, 31), (27, 30), (25, 29),
             (23, 27), (22, 25), (22, 25), (23, 26), (25, 28), (27, 28))
        glint(39, 8, gold, 3)
        glint(13, 9)
    elif level:
        y = [0, 2, 5, 7, 4][level]
        poly(bean, 27, y, 32, y+8, 30, y+11, 24, y+11, 22, y+8)
        poly(toast, 27, y, 30, y+7, 28, y+10, 24, y+10, 23, y+7)
        line(amber, 26, y+3, 24, y+7, 25, y+9)
        dot(white, 25, y+6, 25, y+7)
        if level >= 3:
            line(orange, 17, 10, 19, 12)
            line(orange, 35, 12, 37, 10)
    under.alpha_composite(canvas.crop((0, 0, 62, 64)), (2, 0))
    canvas = under
    save()


def window():
    # A low sun beyond two ridges, framed by an arched oak window.
    for c, left, top, right in [(ink, -9, -5, 81), (rust, -8, -4, 78),
                                (bean, -7, -2, 76), (amber, -3, 2, 72)]:
        oval(c, left, top, right, top+74)
        box(c, left, top+37, right, 66)
    # Shape the clouds one ledge at a time.
    for x, y, w in [(17, 18, 24), (45, 28, 26), (0, 33, 24), (33, 38, 20)]:
        line(gold, x, y, x+w, y)
        box(gold, x+3, y-2, x+w-3, y-1)
        box(gold, x+7, y-4, x+w-9, y-2)
        line(lemon, x+9, y-4, x+w-10, y-4)
        line(gold, x+5, y+2, x+12, y+2)
    oval(lemon, 15, 19, 32, 36)
    oval(cream, 17, 21, 30, 34)
    line(lemon, 15, 36, 33, 36)
    line(lemon, 20, 38, 28, 38)
    poly(orange, 0, 41, 9, 38, 22, 43, 36, 41, 54, 34, 62, 35, 72, 31, 72, 61, 0, 61)
    poly(toast, 0, 43, 9, 43, 19, 48, 34, 45, 50, 47, 68, 39, 72, 39, 72, 63, 0, 63)
    poly(rust, 0, 47, 11, 50, 39, 54, 50, 50, 72, 47, 72, 63, 0, 63)
    for x, y in [(39, 24), (45, 21)]:
        line(rust, x-2, y-1, x, y+1, x+2, y-1)
    for x, y in [(3, 43), (10, 45), (60, 46), (65, 40), (70, 43)]:
        poly(roast, x, y, x+2, y+5, x+1, y+5, x+4, y+10, x-4, y+10,
             x-1, y+5, x-2, y+5)
    box(roast, 0, 59, 72, 64)
    for x in [12, 53]:
        box(bean, x, 7, x+3, 62)
        line(toast, x+4, 9, x+4, 61)
    box(bean, 0, 30, 72, 32)
    line(toast, 0, 33, 72, 33)
    box(ink, 0, 62, 82, 70)
    box(rust, 0, 62, 82, 65)
    box(toast, 0, 61, 82, 62)
    line(amber, 0, 61, 75, 61)
    # Cascading vine silhouetted against the window.
    for x, length in [(1, 53), (10, 37), (18, 23), (26, 11)]:
        line(pine, x, 0, x, length)
        for k in range(3, length, 6):
            d = 1 if (k//6)%2 == 0 else -1
            poly(pine, x, k, x+5*d, k, x+6*d, k+2, x+5*d, k+7,
                 x+d, k+5, x, k+3)
            poly(leaf, x+d, k+1, x+5*d, k+1, x+5*d, k+5)
            line(lime, x+3*d, k+1, x+5*d, k+3)


def cafe_wall():
    for x in range(83, 200, 15):
        box(bean, x, 0, x+12, 73)
        line(roast, x, 0, x, 73)
        line(ink, x+13, 0, x+13, 73)
    window()
    # One brass pendant and a soft yellow bulb.
    box(ink, 94, 0, 96, 17)
    line(toast, 94, 0, 94, 15)
    bevel(ink, 90, 12, 100, 20, 2)
    box(toast, 92, 13, 98, 17)
    line(amber, 93, 13, 93, 16)
    oval(ink, 82, 16, 108, 35)
    # Clip the bottom of the shade at the brass lip.
    box(bean, 83, 29, 107, 35)
    line(roast, 83, 29, 83, 35)
    oval(orange, 89, 23, 101, 35)
    oval(lemon, 90, 23, 100, 34)
    oval(white, 92, 25, 98, 33)
    poly(rust, 82, 26, 88, 19, 92, 17, 99, 17, 104, 20, 108, 26)
    poly(toast, 83, 26, 90, 18, 97, 18, 101, 26)
    line(amber, 87, 24, 91, 19, 94, 18)
    bevel(ink, 78, 25, 112, 30)
    box(orange, 79, 26, 111, 28)
    line(gold, 80, 28, 110, 28)
    line(lemon, 84, 27, 92, 27)
    # Shelf, stacked espresso cups and two glass jars.
    box(ink, 114, 30, 199, 38)
    box(rust, 115, 30, 199, 34)
    box(toast, 115, 30, 199, 31)
    line(amber, 116, 30, 199, 30)
    line(roast, 126, 33, 151, 33)
    for x in [120, 188]:
        poly(ink, x, 36, x+10, 36, x+1, 46, x, 46)
        line(rust, x, 38, x+7, 38, x, 44)
    for y in [19, 13, 7]:
        bevel(ink, 133, y+1, 140, y+8, 2)
        bevel(mauve, 133, y+2, 139, y+7)
        box(bean, 134, y+3, 137, y+5)
        bevel(ink, 119, y, 135, y+10, 3)
        bevel(lilac, 120, y+1, 134, y+9, 3)
        bevel(biscuit, 120, y+1, 131, y+8, 2)
        box(milk, 120, y+1, 134, y+2)
        box(cream, 121, y+3, 122, y+5)
    for x, y in [(145, 5), (165, 11)]:
        bevel(ink, x, y+2, x+16, 29, 3)
        bevel(violet, x+1, y+3, x+15, 28, 2)
        box(roast, x+2, y+5, x+13, 26)
        box(bean, x+2, y+8, x+13, 26)
        for j in range(y+8, 26, 4):
            for i in [x+4, x+9]:
                line(rust, i, j+1, i+2, j)
                dot(toast, i+3, j+1)
        box(mauve, x+2, y+5, x+3, y+9)
        dot(milk, x+2, y+11)
        bevel(ink, x, y, x+16, y+4)
        box(toast, x+1, y+1, x+15, y+2)
        line(amber, x+2, y+1, x+9, y+1)
    citrus_leaf(197, 18)
    citrus_leaf(199, 12)
    bevel(ink, 186, 18, 203, 29, 2)
    box(rust, 188, 20, 199, 27)
    box(toast, 187, 19, 199, 21)
    line(amber, 189, 19, 199, 19)
    for x, y in [(86, 38), (103, 39), (81, 45), (109, 34), (8, 56)]:
        dot(amber, x, y)


def counter():
    box(ink, 0, 71, 199, 119)
    box(rust, 0, 73, 199, 108)
    box(toast, 0, 74, 199, 78)
    box(toast, 0, 80, 122, 87)
    box(toast, 0, 89, 93, 95)
    box(toast, 0, 97, 130, 106)
    for y in [79, 88, 96, 107]:
        line(roast, 0, y, 199, y)
    for x, y, w in [(0, 76, 26), (47, 75, 33), (87, 77, 17), (1, 82, 12),
                    (14, 85, 18), (91, 84, 12), (187, 85, 24), (0, 90, 11),
                    (6, 94, 17), (27, 93, 29), (186, 92, 12), (0, 100, 18),
                    (12, 103, 22), (34, 98, 32), (57, 104, 32), (87, 102, 25),
                    (105, 105, 15), (135, 101, 23), (152, 104, 35), (189, 99, 20)]:
        c = orange if x < 105 else toast
        line(c, x, y, x+w, y)
        line(c, x+w//3, y+1, x+w//2, y+1)
        line(rust if x < 105 else roast, x+4, y-2, x+w-2, y-2)
    box(roast, 0, 108, 199, 116)
    box(rust, 0, 108, 199, 110)
    line(amber, 0, 108, 121, 108)
    line(toast, 122, 108, 199, 108)
    line(toast, 17, 111, 43, 111)
    line(bean, 0, 115, 199, 115)
    for x in [6, 128, 193]:
        bevel(bean, x, 111, x+3, 114)
        line(toast, x+1, 111, x+2, 111)


def handheld():
    oval(roast, 99, 89, 198, 100)
    oval(bean, 105, 91, 194, 98)
    bevel(ink, 115, 45, 130, 51, 2)
    bevel(ink, 166, 45, 181, 51, 2)
    box(toast, 117, 46, 128, 48)
    box(toast, 168, 46, 179, 48)
    bevel(ink, 103, 47, 193, 97, 7)
    bevel(red, 105, 49, 191, 95, 6)
    bevel(orange, 105, 49, 191, 92, 6)
    bevel(amber, 106, 49, 189, 90, 5)
    bevel(gold, 106, 49, 188, 87, 5)
    line(cream, 106, 64, 106, 55, 112, 49, 183, 49, 188, 54)
    line(lemon, 109, 52, 113, 50, 141, 50)
    line(flame, 112, 92, 184, 92)
    # Recessed, intentionally blank display.
    bevel(lemon, 118, 53, 178, 88, 4)
    bevel(rust, 118, 52, 178, 87, 4)
    bevel(bean, 119, 53, 177, 87, 4)
    bevel(violet, 120, 54, 176, 85, 3)
    bevel(ink, 120, 54, 176, 84, 3)
    line(mauve, 124, 85, 150, 85)
    # A thumb dial and two small round buttons.
    oval(toast, 106, 62, 117, 74)
    oval(ink, 106, 61, 117, 72)
    oval(violet, 108, 62, 115, 70)
    oval(mauve, 108, 62, 115, 68)
    line(milk, 109, 64, 111, 63, 113, 63)
    for x, y, c, light in [(184, 61, flame, lemon), (184, 72, leaf, sprout)]:
        oval(toast, x-4, y-3, x+4, y+5)
        oval(ink, x-4, y-4, x+4, y+4)
        oval(c, x-3, y-3, x+3, y+2)
        line(light, x-2, y-1, x-1, y-2, x+1, y-2)
    for x in [110, 113, 116, 180, 183, 186]:
        line(rust, x, 81, x, 84)
    line(lemon, 141, 89, 155, 89)


def fruit():
    oval(roast, 62, 93, 101, 102)
    oval(bean, 68, 94, 97, 101)
    oval(ink, 64, 69, 97, 100)
    oval(red, 65, 70, 96, 99)
    oval(flame, 65, 70, 94, 97)
    oval(orange, 65, 70, 91, 94)
    oval(amber, 66, 72, 85, 88)
    oval(gold, 68, 74, 79, 83)
    rows(lemon, 75, (73, 76), (71, 74), (70, 72), (69, 71), (69, 70))
    dot(white, 72, 76, 71, 77, 70, 78)
    dot(gold, 69, 85, 71, 87, 76, 85, 79, 82, 81, 82, 81, 79)
    dot(orange, 82, 86, 75, 88, 76, 88, 72, 84, 81, 84)
    dot(red, 85, 94, 87, 94, 88, 92, 91, 88, 92, 87, 89, 89, 81, 96)
    line(rust, 77, 72, 81, 71, 85, 72)
    line(bean, 81, 71, 84, 65)
    line(toast, 80, 71, 83, 65)
    poly(pine, 81, 69, 76, 71, 71, 68, 69, 65, 68, 58, 75, 60, 79, 63)
    poly(leaf, 80, 69, 73, 67, 70, 64, 69, 59, 75, 61, 78, 64)
    poly(lime, 79, 67, 74, 63, 69, 59, 75, 61, 78, 64)
    line(sprout, 69, 59, 75, 61, 77, 63)
    line(pine, 73, 63, 78, 68)
    poly(pine, 84, 68, 88, 63, 94, 62, 98, 63, 94, 68, 89, 70)
    poly(leaf, 85, 68, 89, 64, 96, 63, 92, 67)
    line(lime, 87, 66, 90, 64, 95, 63)


def cafe():
    start(scene, ink)
    cafe_wall()
    counter()
    handheld()
    oval(roast, 8, 83, 77, 95)
    saucer(8, 79, 62, False)
    porcelain(14, 51)
    steam(31, 35)
    steam(42, 39, milk)
    glint(19, 46, lemon, 3)
    fruit()
    for x, y in [(39, 97), (49, 99), (103, 98)]:
        oval(roast, x, y+2, x+10, y+6)
        oval(ink, x, y, x+8, y+5)
        oval(roast, x+1, y, x+7, y+4)
        line(rust, x+1, y+2, x+3, y+1, x+5, y+1)
        line(ink, x+2, y+4, x+4, y+2, x+6, y+2, x+7, y+1)
        dot(biscuit, x+2, y+1)
    save()


def preview():
    layout = Image.new("RGBA", (432, 252), bg)

    def place(name, x, y):
        with Image.open(OUT / (name + ".png")) as img:
            layout.alpha_composite(img, (x-img.width//2, y-img.height//2))

    for i, name in enumerate(categories):
        place(name, 27+i*54, 22)
    place(scene, 118, 108)
    for i, name in enumerate(states):
        place(name, 275+100*(i%2), 73+72*(i//2))
    for i, name in enumerate(frames):
        place(name, 36+i*72, 213)
    layout.resize((1728, 1008), Image.Resampling.NEAREST).save(OUT / "preview.png")
    return layout


def verify(layout):
    allowed = set(PALETTE)
    expected = {name + ".png" for name in sizes} | {"preview.png"}
    assert {p.name for p in OUT.glob("*.png")} == expected
    fixed_parts = None
    last_height = -1
    for name, size in sizes.items():
        with Image.open(OUT / (name + ".png")) as art:
            assert art.format == "PNG" and art.mode == "RGBA" and art.size == size, name
            colors = {color for _, color in art.getcolors(256)}
            assert colors <= allowed | {clear}, (name, colors - allowed - {clear})
            assert {c[3] for c in colors} == ({255} if name == scene else {0, 255}), name
            if name != scene:
                x, y, u, v = art.getbbox()
                assert min(x, y, size[0]-u, size[1]-v) >= 1, name
            if name in frames:
                # Compare the saucer, outer walls and handle with the first frame.
                parts = tuple(art.crop(rect).tobytes() for rect in
                              [(0, 50, 64, 64), (0, 24, 8, 50), (48, 24, 64, 50)])
                if fixed_parts is None:
                    fixed_parts = parts
                assert parts == fixed_parts, name
                height = sum(art.getpixel((26, j)) == rust for j in range(26, 47))
                assert height > last_height, name
                last_height = height
    with Image.open(OUT / "preview.png") as sheet:
        assert sheet.mode == "RGBA" and sheet.size == (1728, 1008)
        assert {color for _, color in sheet.getcolors(256)} <= allowed | {bg}
        assert sheet.tobytes() == layout.resize(sheet.size, Image.Resampling.NEAREST).tobytes()
    print(f"Verified {len(sizes)} sprites and 4x preview.")


if __name__ == "__main__":
    for draw in (arcade, board, cards, idle, platformer, puzzle, shooter, strategy,
                 thumbnail, shelf, offline, done, cafe):
        draw()
    for frame in range(6):
        brew(frame)
    verify(preview())
