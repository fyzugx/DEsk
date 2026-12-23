#!/usr/bin/env python3
"""contents_pages.py OUTDIR -- what is printed and lit on the things of Shell Settings' contents
(2026-12-20; art/icons/contents.py lays them on): a screen's picture of hills under an evening
sky, a stopwatch's dial, the green trace of an oscilloscope behind a grid, the face of an identity
card (a photograph and the writing beside it), a page of large and small letters, and the legends of
three keys (a Latin letter, a kana, a hanzi: what an input method is for). Drawn with cairo and
Pango, in fonts of the machine: nothing in them is a make's. Each is OUTDIR/ct-NAME.png, RGBA, the
ground left clear where the thing's own colour is to show.

    python3 art/icons/contents_pages.py OUTDIR
"""

import math
import os
import random
import sys

import cairo
import gi

gi.require_version("Pango", "1.0")
gi.require_version("PangoCairo", "1.0")
from gi.repository import Pango, PangoCairo  # noqa: E402

INK = (0.13, 0.12, 0.11)


def surface(w, h):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
    return s, cairo.Context(s)


def layout(cr, desc, s):
    lay = PangoCairo.create_layout(cr)
    lay.set_font_description(Pango.FontDescription.from_string(desc))
    lay.set_text(s, -1)
    return lay


def centred(cr, desc, s, cx, cy, col=INK, alpha=1.0):
    lay = layout(cr, desc, s)
    ink, _ = lay.get_pixel_extents()
    cr.save()
    cr.set_source_rgba(*col, alpha)
    cr.move_to(cx - ink.x - ink.width / 2.0, cy - ink.y - ink.height / 2.0)
    PangoCairo.show_layout(cr, lay)
    cr.restore()


def screen(out):
    """Hills under an evening sky, the sun low over them: a screen's picture (lit)."""
    W, H = 1600, 1000
    s, cr = surface(W, H)
    g = cairo.LinearGradient(0, 0, 0, H)
    g.add_color_stop_rgb(0.0, 0.16, 0.30, 0.56)
    g.add_color_stop_rgb(0.55, 0.62, 0.62, 0.74)
    g.add_color_stop_rgb(0.80, 0.98, 0.76, 0.52)
    cr.set_source(g)
    cr.paint()
    sun = cairo.RadialGradient(1080, 640, 10, 1080, 640, 260)
    sun.add_color_stop_rgba(0.0, 1.0, 0.95, 0.80, 1.0)
    sun.add_color_stop_rgba(0.18, 1.0, 0.88, 0.62, 0.9)
    sun.add_color_stop_rgba(1.0, 1.0, 0.80, 0.55, 0.0)
    cr.set_source(sun)
    cr.paint()
    rnd = random.Random(7)
    for k, (base, amp, col) in enumerate(((700, 70, (0.36, 0.42, 0.56)), (780, 60, (0.24, 0.33, 0.36)),
                                          (860, 50, (0.15, 0.25, 0.20)))):
        cr.move_to(0, H)
        ph = rnd.uniform(0, 6)
        for x in range(0, W + 20, 20):
            y = base - amp * (0.6 * math.sin(x / 260.0 + ph) + 0.4 * math.sin(x / 97.0 + 2 * ph))
            cr.line_to(x, y)
        cr.line_to(W, H)
        cr.close_path()
        cr.set_source_rgb(*col)
        cr.fill()
    s.write_to_png(os.path.join(out, "ct-screen.png"))


def stopwatch(out):
    """A stopwatch's dial: sixty seconds round it, the fives numbered, a small dial for minutes."""
    s, cr = surface(1024, 1024)
    c = 512
    cr.arc(c, c, 506, 0, 2 * math.pi)
    cr.set_source_rgb(0.97, 0.96, 0.93)
    cr.fill()
    for k in range(300):
        a = 2 * math.pi * k / 300
        big, mid = k % 25 == 0, k % 5 == 0
        r0 = 410 if big else (440 if mid else 458)
        cr.move_to(c + r0 * math.sin(a), c - r0 * math.cos(a))
        cr.line_to(c + 484 * math.sin(a), c - 484 * math.cos(a))
        cr.set_line_width(9 if big else (4 if mid else 1.6))
        cr.set_source_rgb(*INK)
        cr.stroke()
    for n in range(5, 61, 5):
        a = 2 * math.pi * n / 60
        centred(cr, "Nimbus Sans Bold 62px", str(n), c + 352 * math.sin(a), c - 352 * math.cos(a))
    # the minutes' dial, and the red that marks a run
    cr.new_sub_path()
    cr.arc(c, c + 190, 92, 0, 2 * math.pi)
    cr.set_line_width(3)
    cr.set_source_rgb(*INK)
    cr.stroke()
    for k in range(30):
        a = 2 * math.pi * k / 30
        r0 = 70 if k % 5 == 0 else 80
        cr.move_to(c + r0 * math.sin(a), c + 190 - r0 * math.cos(a))
        cr.line_to(c + 90 * math.sin(a), c + 190 - 90 * math.cos(a))
        cr.set_line_width(3 if k % 5 == 0 else 1.5)
        cr.stroke()
    cr.new_sub_path()
    cr.arc(c, c, 470, -math.pi / 2, -math.pi / 2 + 2 * math.pi * 12 / 60)
    cr.set_line_width(10)
    cr.set_source_rgba(0.78, 0.16, 0.12, 0.85)
    cr.stroke()
    s.write_to_png(os.path.join(out, "ct-stopwatch.png"))


def scope(out):
    """An oscilloscope's screen: its grid, and a trace (what the computer is doing) bright on it."""
    s, cr = surface(1024, 1024)
    c = 512
    cr.arc(c, c, 506, 0, 2 * math.pi)
    g = cairo.RadialGradient(c, c, 40, c, c, 506)
    g.add_color_stop_rgb(0.0, 0.05, 0.16, 0.08)
    g.add_color_stop_rgb(1.0, 0.01, 0.05, 0.02)
    cr.set_source(g)
    cr.fill()
    cr.save()
    cr.arc(c, c, 500, 0, 2 * math.pi)
    cr.clip()
    cr.set_source_rgba(0.35, 0.85, 0.45, 0.30)
    cr.set_line_width(2.5)
    for k in range(-4, 5):
        cr.move_to(c + k * 100, 40)
        cr.line_to(c + k * 100, 984)
        cr.move_to(40, c + k * 100)
        cr.line_to(984, c + k * 100)
    cr.stroke()
    rnd = random.Random(3)
    pts = []
    v = 0.0
    for x in range(60, 965, 6):
        v = 0.82 * v + rnd.uniform(-1.0, 1.0) * 0.6
        y = c + 40 - 150 * math.sin((x - 60) / 120.0) * (0.6 + 0.4 * math.sin(x / 300.0)) - 40 * v
        pts.append((x, y))
    for w, a in ((26, 0.10), (12, 0.25), (5, 1.0)):
        cr.move_to(*pts[0])
        for p in pts[1:]:
            cr.line_to(*p)
        cr.set_line_width(w)
        cr.set_source_rgba(0.55, 1.0, 0.62, a)
        cr.stroke()
    cr.restore()
    s.write_to_png(os.path.join(out, "ct-scope.png"))


def card(out):
    """An identity card's face: a band of colour along its top, a photograph of somebody (head and
    shoulders), and beside it the writing -- lines of it, not words in any one language."""
    W, H = 1700, 1080
    s, cr = surface(W, H)
    cr.rectangle(0, 0, W, 170)
    cr.set_source_rgb(0.18, 0.36, 0.58)
    cr.fill()
    # the photograph
    px, py, pw, ph = 90, 260, 520, 660
    g = cairo.LinearGradient(0, py, 0, py + ph)
    g.add_color_stop_rgb(0, 0.70, 0.80, 0.88)
    g.add_color_stop_rgb(1, 0.52, 0.62, 0.72)
    cr.rectangle(px, py, pw, ph)
    cr.set_source(g)
    cr.fill()
    cr.save()
    cr.rectangle(px, py, pw, ph)
    cr.clip()
    cr.set_source_rgb(0.30, 0.24, 0.22)
    cr.arc(px + pw / 2, py + 270, 140, 0, 2 * math.pi)
    cr.fill()
    cr.set_source_rgb(0.86, 0.68, 0.56)
    cr.save()
    cr.translate(px + pw / 2, py + 300)
    cr.scale(1.0, 1.18)
    cr.arc(0, 0, 118, 0, 2 * math.pi)
    cr.restore()
    cr.fill()
    cr.set_source_rgb(0.25, 0.30, 0.42)
    cr.move_to(px + 20, py + ph)
    cr.curve_to(px + 40, py + 470, px + pw - 40, py + 470, px + pw - 20, py + ph)
    cr.close_path()
    cr.fill()
    cr.restore()
    # the writing: a name in a firm hand, and the rest typed
    rnd = random.Random(11)
    cr.set_source_rgb(0.10, 0.17, 0.42)
    cr.set_line_width(13)
    cr.set_line_cap(cairo.LINE_CAP_ROUND)
    x = 700
    cr.move_to(x, 330)
    while x < 1500:
        nx = x + rnd.uniform(30, 70)
        cr.curve_to(x + 10, 330 - rnd.uniform(30, 80), nx - 10, 330 + rnd.uniform(0, 40), nx, 330)
        x = nx
    cr.stroke()
    for i, ln in enumerate((620, 520, 700, 420)):
        y = 520 + i * 105
        cr.rectangle(700, y, ln, 26)
        cr.set_source_rgba(*INK, 0.72)
        cr.fill()
    s.write_to_png(os.path.join(out, "ct-card.png"))


def letters(out):
    """A page of letters, large and small, as a magnifying glass is held over them."""
    W, H = 1400, 1000
    s, cr = surface(W, H)
    centred(cr, "C059 Bold 360px", "Aa", 430, 330)
    rnd = random.Random(5)
    for i in range(9):
        y = 640 + i * 38
        x = 90
        while x < W - 120:
            w = rnd.uniform(40, 150)
            cr.rectangle(x, y, min(w, W - 120 - x), 14)
            x += w + 24
        cr.set_source_rgba(*INK, 0.7)
        cr.fill()
    for i in range(6):
        y = 150 + i * 70
        cr.rectangle(840, y, rnd.uniform(300, 460), 22)
    cr.set_source_rgba(*INK, 0.7)
    cr.fill()
    s.write_to_png(os.path.join(out, "ct-letters.png"))


def keys(out):
    """The legends of three keys: a Latin letter, a kana and a hanzi."""
    for name, ch, desc in (("a", "A", "Nimbus Sans Bold 300px"), ("kana", "あ", "Noto Sans CJK JP Bold 280px"),
                           ("han", "中", "Noto Sans CJK SC Bold 280px")):
        s, cr = surface(512, 512)
        centred(cr, desc, ch, 256, 256, col=(0.96, 0.95, 0.92))
        s.write_to_png(os.path.join(out, "ct-key-%s.png" % name))


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for f in (screen, stopwatch, scope, card, letters, keys):
        f(out)
    print("contents pages in", out)


if __name__ == "__main__":
    main()
