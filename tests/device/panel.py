#!/usr/bin/env python3
"""Turns the raw panel captures of pad.py in a folder into PNG files: NAME-0.rgb is the bottom panel, NAME-1.rgb the top one.

usage: panel.py FOLDER
The store and Peel's library draw 1024x768 for each panel. In a game Peel draws both screens into one 400x510 picture, stored
upside down, and the display scales it; that picture is kept at its own size. While Peel shows its own keyboard only one panel
is like that, and the picture is scaled the way the display does it.
"""
import pathlib, sys
from PIL import Image

PANEL, GAME = (1024, 768), (400, 510)


def picture(path):
    size = GAME if path.stat().st_size == GAME[0] * GAME[1] * 4 else PANEL
    image = Image.frombytes('RGB', size, path.read_bytes()[:size[0] * size[1] * 4], 'raw', 'BGRX')
    path.unlink()
    return image.transpose(Image.Transpose.FLIP_TOP_BOTTOM) if size == GAME else image


folder = pathlib.Path(sys.argv[1])
for name in sorted({p.stem[:-2] for p in folder.glob('*-[01].rgb')}):
    bottom, top = [picture(p) if (p := folder / f'{name}-{i}.rgb').exists() else Image.new('RGB', PANEL) for i in (0, 1)]
    if top.size == bottom.size == GAME:
        top.save(folder / f'{name}.png', optimize=True)
        continue
    both = Image.new('RGB', (PANEL[0], PANEL[1] * 2))
    if top.size == GAME:
        both.paste(top.crop((0, 30, 400, 270)).resize((1024, 614), Image.Resampling.NEAREST), (0, 77))
    else: both.paste(top, (0, 0))
    both.paste(bottom if bottom.size == PANEL else bottom.crop((40, 270, 360, 510)).resize(PANEL, Image.Resampling.NEAREST), (0, 768))
    both.save(folder / f'{name}.png', optimize=True)
