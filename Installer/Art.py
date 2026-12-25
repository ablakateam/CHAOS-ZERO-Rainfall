"""Backgrounds of Setup, cut from frames of the game.

  python Release/Installer/Art.py welcome.jpg page.jpg one.jpg two.jpg three.jpg four.jpg done.jpg [--focus x,x,x,x,x,x,x]

Text of the first and the last page stands in the right two thirds, that of the pages between them
everywhere. The pictures leave these places dark. focus: centre of each cut, 0 to 1 across the frame.
"""
import argparse
from pathlib import Path
from PIL import Image, ImageEnhance, ImageFilter, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
OUT = Path(__file__).parent / 'Art'
W, H = 1272, 922
INK = (8, 12, 16)
names = ['Welcome', 'Page', 'Install1', 'Install2', 'Install3', 'Install4', 'Done']


def cut(path, x):
    im = Image.open(path).convert('RGB')
    w = round(im.height * W / H)
    left = min(max(0, round(im.width * x - w / 2)), im.width - w)
    return im.crop((left, 0, left + w, im.height)).resize((W, H), Image.LANCZOS)


def shade(im, curve):
    """curve(x, y) in 0..1: how much of the picture stays."""
    small = Image.new('L', (160, 116))
    small.putdata([round(255 * max(0, min(1, curve(i % 160 / 159, i // 160 / 115)))) for i in range(160 * 116)])
    mask = small.resize((W, H), Image.BICUBIC).filter(ImageFilter.GaussianBlur(6))
    return Image.composite(im, Image.new('RGB', (W, H), INK), mask)


def ramp(a, b, t):
    t = max(0, min(1, (t - a) / (b - a)))
    return t * t * (3 - 2 * t)


def mark(im, width, at, both=True):
    logo = Image.open(ROOT / 'Installer/Wordmark.png').convert('RGBA')
    logo = logo.resize((width, round(width * logo.height / logo.width)), Image.LANCZOS)
    glow = Image.new('RGBA', im.size, (0, 0, 0, 0))
    glow.paste((0, 0, 0, 210), at, logo.getchannel('A'))
    im = im.convert('RGBA')
    im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(14)))
    im.alpha_composite(logo, at)
    return im.convert('RGB')


def main():
    p = argparse.ArgumentParser()
    p.add_argument('frames', nargs=7)
    p.add_argument('--focus', default='.5,.5,.5,.5,.5,.5,.5')
    a = p.parse_args()
    OUT.mkdir(exist_ok=True)
    for name, frame, x in zip(names, a.frames, map(float, a.focus.split(','))):
        im = ImageEnhance.Color(cut(frame, x)).enhance(1.06)
        if name in ('Welcome', 'Done'):
            im = shade(im, lambda u, v: 1 - .90 * ramp(.27, .47, u) + .10 * ramp(.8, 1, u))
            ImageDraw.Draw(im).rectangle((0, 0, 7, H), fill=(255, 102, 48))
        elif name == 'Page':
            im = shade(im.filter(ImageFilter.GaussianBlur(3)), lambda u, v: .15 + .10 * ramp(.6, 1, u) * ramp(.75, 1, v))
        else:
            # The bar and one line of text stand in the upper third, the city falls below them.
            im = shade(im, lambda u, v: (.14 + .86 * ramp(.40, .54, v)) * (1 - .8 * ramp(.86, .95, v)))
        if name == 'Welcome':
            im = mark(im, 690, (458, 66))
        im.save(OUT / f'{name}.png', optimize=True)
    print(OUT)


main()
