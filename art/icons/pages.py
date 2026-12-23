#!/usr/bin/env python3
"""pages.py OUTDIR -- what is written and printed on the icons' papers and labels (2026-12-18).

. art/icons/icons.py lays these pictures on
its papers, labels and faces, bent with them: a note typed on a typewriter (the letters not quite in
line, some struck harder than others), a program on fan-fold paper, a page from the web printed, a
letter written with a pen, a ledger, a page with a stamp on it, the labels of a tape, a parcel, a
floppy disk, a drive, a memory card, a punched card, the chalk on a slate, the green text of a set,
the face of an alarm clock, the marks of a set square. Drawn with cairo and Pango, in fonts of the
machine (Nimbus Mono PS, DejaVu Sans Mono, C059, Nimbus Sans, Z003): nothing in them is a make's.

Each is OUTDIR/NAME.png, RGBA: what is on the paper, the paper itself left clear (icons.py lays it
over the paper's own colour). Run it on Linux (it needs pycairo and PangoCairo) before icons.py.

    python3 art/icons/pages.py OUTDIR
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

PAGE = (1024, 1325)          # a sheet, 17 by 22 (icons.py's page)
INK = (0.13, 0.12, 0.11)
BLUE_INK = (0.10, 0.17, 0.42)


def surface(w, h):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
    return s, cairo.Context(s)


def font(cr, desc):
    lay = PangoCairo.create_layout(cr)
    lay.set_font_description(Pango.FontDescription.from_string(desc))
    return lay


def text(cr, desc, x, y, s, col=INK, alpha=1.0, width=None, align=None, spacing=0):
    lay = font(cr, desc)
    if width:
        lay.set_width(int(width * Pango.SCALE))
        lay.set_wrap(Pango.WrapMode.WORD)
    if align:
        lay.set_alignment(align)
    if spacing:
        lay.set_spacing(int(spacing * Pango.SCALE))
    lay.set_text(s, -1)
    cr.save()
    cr.set_source_rgba(*col, alpha)
    cr.move_to(x, y)
    PangoCairo.show_layout(cr, lay)
    cr.restore()
    ink, log = lay.get_pixel_extents()
    return log.height


def typed(cr, lines, x0, y0, size, lead, seed, col=INK, desc="Nimbus Mono PS"):
    """A typewriter's: each letter where its key struck, a little above or below the line, some
    harder than others, the ribbon fading along a line."""
    rnd = random.Random(seed)
    lay = font(cr, "%s %dpx" % (desc, size))
    lay.set_text("M", -1)
    adv = lay.get_pixel_extents()[1].width
    y = y0
    for line in lines:
        drift = rnd.uniform(-0.6, 0.6)
        for i, ch in enumerate(line):
            if ch == " ":
                continue
            lay.set_text(ch, -1)
            a = rnd.uniform(0.74, 1.0) * (0.98 - 0.08 * i / max(1, len(line)))
            cr.set_source_rgba(*col, a)
            cr.move_to(x0 + i * adv + rnd.uniform(-0.5, 0.5), y + drift + rnd.uniform(-1.0, 1.0))
            PangoCairo.show_layout(cr, lay)
            if rnd.random() < 0.08:
                # (struck twice, a hair apart)
                cr.set_source_rgba(*col, a * 0.35)
                cr.move_to(x0 + i * adv + 1.2, y + drift)
                PangoCairo.show_layout(cr, lay)
        y += lead


def note(out):
    s, cr = surface(*PAGE)
    typed(cr, ["Thursday, 17 December", "", "Notes for the desk:", "",
               "- oil the drawer runners", "- a new ribbon for the", "  typewriter",
               "- write to the bookbinder", "  about green cloth for", "  the binders",
               "- the lamp on a timer", "", "Quiet in the evening.", "Everything is where it",
               "should be."], 84, 130, 56, 74, 3, desc="Nimbus Mono PS Bold")
    s.write_to_png(os.path.join(out, "page-note.png"))


def script(out):
    """Fan-fold paper: its green bands, its holes, a program printed on it."""
    s, cr = surface(*PAGE)
    w, h = PAGE
    for i in range(8):
        y = 150 + i * 150
        cr.rectangle(90, y, w - 180, 75)
        cr.set_source_rgba(0.55, 0.78, 0.55, 0.42)
        cr.fill()
    for side in (45, w - 45):
        for i in range(17):
            cr.arc(side, 60 + i * 78, 14, 0, 2 * math.pi)
            cr.set_source_rgba(0.16, 0.15, 0.13, 0.9)
            cr.fill()
    lines = ["#!/bin/sh", "# tidy the desk", "", "for f in ~/Desktop/*; do", "  case \"$f\" in",
             "    *.txt) mv \"$f\" ~/Documents ;;", "    *.png) mv \"$f\" ~/Pictures ;;",
             "    *.ogg) mv \"$f\" ~/Music ;;", "  esac", "done", "", "echo \"all tidy\"",
             "date >> ~/tidy.log"]
    typed(cr, lines, 112, 140, 38, 70, 11, col=(0.10, 0.14, 0.10), desc="DejaVu Sans Mono")
    s.write_to_png(os.path.join(out, "page-script.png"))


def web(out):
    """A page from the web, printed: its title, a picture, words, a link."""
    s, cr = surface(*PAGE)
    w, h = PAGE
    text(cr, "Nimbus Sans Bold 64px", 90, 90, "The Desk Gazette", (0.12, 0.12, 0.14))
    cr.rectangle(90, 180, w - 180, 3)
    cr.set_source_rgba(0.2, 0.2, 0.22, 0.8)
    cr.fill()
    # the picture: sky, hills, the sun
    x0, y0, pw, ph = 90, 215, w - 180, 420
    g = cairo.LinearGradient(0, y0, 0, y0 + ph)
    g.add_color_stop_rgba(0, 0.50, 0.74, 0.92, 1)
    g.add_color_stop_rgba(1, 0.86, 0.92, 0.96, 1)
    cr.rectangle(x0, y0, pw, ph)
    cr.set_source(g)
    cr.fill()
    cr.arc(x0 + pw * 0.75, y0 + ph * 0.28, 48, 0, 2 * math.pi)
    cr.set_source_rgba(1.0, 0.93, 0.62, 1)
    cr.fill()
    for (a, b, c, col) in ((0.0, 0.55, 0.62, (0.40, 0.62, 0.32)), (0.30, 1.0, 0.45, (0.30, 0.52, 0.26))):
        cr.move_to(x0 + pw * a, y0 + ph)
        cr.curve_to(x0 + pw * (a + 0.1), y0 + ph * c, x0 + pw * (b - 0.2), y0 + ph * (c - 0.1),
                    x0 + pw * b, y0 + ph * 0.8)
        cr.line_to(x0 + pw * b, y0 + ph)
        cr.close_path()
        cr.set_source_rgba(*col, 1)
        cr.fill()
    body = ("A desk of walnut, a lamp over it, the bookcase behind: everything a day of work "
            "needs, and nothing it does not. Letters come to the post box; programs are binders "
            "on the shelf. In the evening the lamp goes down, and the room is quiet.")
    text(cr, "C059 34px", 90, 670, body, INK, width=w - 180, spacing=8)
    text(cr, "C059 34px", 90, 1060, "Read more about the desk", (0.12, 0.30, 0.70))
    cr.rectangle(90, 1103, 405, 3)
    cr.set_source_rgba(0.12, 0.30, 0.70, 1)
    cr.fill()
    text(cr, "Nimbus Sans 26px", 90, 1210, "page 1 of 2", (0.35, 0.35, 0.37))
    s.write_to_png(os.path.join(out, "page-web.png"))


def letter(out):
    """A letter written with a pen: a little uphill, the ink heavier where the pen was dipped."""
    s, cr = surface(*PAGE)
    lines = ["17 December", "", "Dear friend,", "",
             "The desk arrived this morning,", "and it is lovely. The walnut",
             "is darker than I thought, and", "the drawer runs like silk.", "",
             "Come and see it soon.", "", "                  With love,", "                  A."]
    rnd = random.Random(21)
    y = 120
    for i, ln in enumerate(lines):
        if ln:
            cr.save()
            cr.translate(96 + (520 if i == 0 else 0), y)
            cr.rotate(-0.012 + rnd.uniform(-0.004, 0.004))
            text(cr, "Z003 60px", 0, 0, ln, BLUE_INK, alpha=rnd.uniform(0.78, 0.97))
            cr.restore()
        y += 74
    s.write_to_png(os.path.join(out, "page-letter.png"))


def ledger(out):
    """A ledger: its head row in green, ruled, items and their figures, a total."""
    s, cr = surface(*PAGE)
    w, h = PAGE
    cols = [80, 420, 560, 760, w - 80]
    rows = [150 + i * 74 for i in range(15)]
    cr.rectangle(cols[0], rows[0], cols[-1] - cols[0], rows[1] - rows[0])
    cr.set_source_rgba(0.56, 0.76, 0.54, 0.75)
    cr.fill()
    cr.set_line_width(2.0)
    cr.set_source_rgba(0.45, 0.52, 0.45, 0.8)
    for x in cols:
        cr.move_to(x, rows[0])
        cr.line_to(x, rows[-1])
    for y in rows:
        cr.move_to(cols[0], y)
        cr.line_to(cols[-1], y)
    cr.stroke()
    for c, t in zip(cols, ("Item", "Qty", "Price", "Total")):
        text(cr, "Nimbus Sans Bold 32px", c + 14, rows[0] + 18, t, (0.12, 0.20, 0.12))
    items = [("Paper, ream", 4, 6.20), ("Ink, blue", 2, 3.50), ("Binders", 6, 4.75), ("Lamp bulb", 1, 2.10),
             ("Pencils", 12, 0.40), ("Stamps", 20, 0.85), ("Envelopes", 50, 0.06), ("Ribbon", 2, 5.80),
             ("String", 1, 1.20), ("Glue", 2, 1.95), ("Clips", 100, 0.02), ("Ledger", 1, 7.40)]
    total = 0.0
    for r, (name, q, p) in enumerate(items):
        y = rows[r + 1] + 18
        text(cr, "Nimbus Sans 30px", cols[0] + 14, y, name, INK)
        text(cr, "DejaVu Sans Mono 30px", cols[1] + 14, y, "%3d" % q, INK)
        text(cr, "DejaVu Sans Mono 30px", cols[2] + 14, y, "%6.2f" % p, INK)
        text(cr, "DejaVu Sans Mono 30px", cols[3] + 14, y, "%8.2f" % (q * p), INK)
        total += q * p
    y = rows[-1] + 26
    text(cr, "Nimbus Sans Bold 32px", cols[2] + 14, y, "Total", INK)
    text(cr, "DejaVu Sans Mono Bold 32px", cols[3] + 14, y, "%8.2f" % total, INK)
    s.write_to_png(os.path.join(out, "page-ledger.png"))


def stamp(cr, cx, cy, words, angle, col=(0.74, 0.14, 0.12), seed=5):
    """A rubber stamp, pressed a little unevenly: its frame, its words."""
    rnd = random.Random(seed)
    cr.save()
    cr.translate(cx, cy)
    cr.rotate(angle)
    cr.push_group()
    cr.set_line_width(9)
    cr.rectangle(-300, -95, 600, 190)
    cr.set_source_rgba(*col, 1)
    cr.stroke()
    lay = font(cr, "Nimbus Sans Bold 76px")
    lay.set_text(words[0], -1)
    tw = lay.get_pixel_extents()[1].width
    cr.move_to(-tw / 2, -78)
    PangoCairo.show_layout(cr, lay)
    lay = font(cr, "Nimbus Mono PS Bold 44px")
    lay.set_text(words[1], -1)
    tw = lay.get_pixel_extents()[1].width
    cr.move_to(-tw / 2, 12)
    PangoCairo.show_layout(cr, lay)
    pat = cr.pop_group()
    # (the ink taken unevenly: a mottle over it)
    mask = cairo.ImageSurface(cairo.FORMAT_A8, 640, 240)
    mc = cairo.Context(mask)
    for _ in range(2600):
        mc.arc(rnd.uniform(0, 640), rnd.uniform(0, 240), rnd.uniform(1, 6), 0, 2 * math.pi)
        mc.set_source_rgba(0, 0, 0, rnd.uniform(0.3, 1.0))
        mc.fill()
    cr.set_source(pat)
    cr.mask_surface(mask, -320, -120)
    cr.restore()


def pdf(out):
    s, cr = surface(*PAGE)
    w, h = PAGE
    text(cr, "C059 Bold 46px", 90, 100, "Agreement", INK)
    body = ("This paper sets down what was agreed on the seventeenth of December: that the desk "
            "stays where it is, by the window; that the lamp is put out at night; and that the "
            "drawer is for things in use, not for keeping. Each of us has a copy, signed.")
    text(cr, "C059 32px", 90, 200, body, INK, width=w - 180, spacing=10)
    text(cr, "C059 32px", 90, 760, body, INK, width=w - 180, spacing=10)
    stamp(cr, w * 0.56, 640, ("RECEIVED", "17 DEC 2026"), -0.16)
    s.write_to_png(os.path.join(out, "page-pdf.png"))


def unknown(out):
    s, cr = surface(*PAGE)
    w, h = PAGE
    lay = font(cr, "C059 Bold 560px")
    lay.set_text("?", -1)
    e = lay.get_pixel_extents()[1]
    cr.move_to((w - e.width) / 2, (h - e.height) / 2 - 60)
    cr.set_source_rgba(0.55, 0.53, 0.48, 0.85)
    PangoCairo.show_layout(cr, lay)
    s.write_to_png(os.path.join(out, "page-unknown.png"))


def board(out):
    """The presentation's board: a title, a chart of three bars, its axes and their figures."""
    s, cr = surface(1400, 1000)
    text(cr, "Nimbus Sans Bold 70px", 90, 60, "Sales by season", (0.13, 0.13, 0.15))
    cr.set_line_width(5)
    cr.set_source_rgba(0.2, 0.2, 0.22, 1)
    cr.move_to(160, 230)
    cr.line_to(160, 860)
    cr.line_to(1280, 860)
    cr.stroke()
    for i, (hgt, col, lab) in enumerate(((360, (0.85, 0.40, 0.17), "Spring"), (540, (0.17, 0.48, 0.50), "Summer"),
                                         (440, (0.88, 0.69, 0.18), "Autumn"))):
        x = 260 + i * 330
        cr.rectangle(x, 860 - hgt, 210, hgt)
        cr.set_source_rgba(*col, 1)
        cr.fill()
        text(cr, "Nimbus Sans 44px", x + 20, 880, lab, (0.2, 0.2, 0.22))
    for k in range(4):
        y = 860 - k * 180
        text(cr, "Nimbus Sans 34px", 60, y - 22, str(k * 50), (0.3, 0.3, 0.32))
    s.write_to_png(os.path.join(out, "board.png"))


def label_tape(out):
    s, cr = surface(900, 300)
    cr.rectangle(0, 0, 900, 300)
    cr.set_source_rgba(0.95, 0.94, 0.90, 1)
    cr.fill()
    cr.set_line_width(3)
    cr.set_source_rgba(0.75, 0.30, 0.25, 0.8)
    cr.move_to(30, 70)
    cr.line_to(870, 70)
    cr.stroke()
    text(cr, "Z003 110px", 70, 90, "Summer by the sea", (0.12, 0.12, 0.30))
    s.write_to_png(os.path.join(out, "label-tape.png"))


def label_parcel(out):
    s, cr = surface(600, 400)
    cr.rectangle(0, 0, 600, 400)
    cr.set_source_rgba(0.96, 0.94, 0.88, 1)
    cr.fill()
    for i, ln in enumerate(("To:", "The Desk", "1 Walnut Row", "By the Window")):
        text(cr, "Z003 64px", 40, 30 + i * 86, ln, (0.10, 0.10, 0.22))
    s.write_to_png(os.path.join(out, "label-parcel.png"))


def label_floppy(out):
    s, cr = surface(760, 540)
    cr.rectangle(0, 0, 760, 540)
    cr.set_source_rgba(0.97, 0.96, 0.93, 1)
    cr.fill()
    cr.set_line_width(2)
    cr.set_source_rgba(0.55, 0.62, 0.78, 0.8)
    for i in range(6):
        cr.move_to(30, 150 + i * 66)
        cr.line_to(730, 150 + i * 66)
    cr.stroke()
    cr.rectangle(0, 0, 760, 90)
    cr.set_source_rgba(0.80, 0.22, 0.20, 0.85)
    cr.fill()
    text(cr, "Z003 78px", 50, 140, "Letters, 1996", (0.10, 0.10, 0.30))
    text(cr, "Z003 64px", 60, 270, "and the recipes", (0.10, 0.10, 0.30))
    s.write_to_png(os.path.join(out, "label-floppy.png"))


def label_drive(out):
    s, cr = surface(640, 1020)
    cr.rectangle(0, 0, 640, 1020)
    cr.set_source_rgba(0.95, 0.95, 0.93, 1)
    cr.fill()
    text(cr, "Nimbus Sans Bold 64px", 50, 50, "DISK 2", (0.15, 0.15, 0.17))
    for i, ln in enumerate(("2 TB", "7200 rpm", "SATA 6 Gb/s", "12 V  0.45 A", "5 V  0.60 A")):
        text(cr, "Nimbus Sans 42px", 50, 190 + i * 70, ln, (0.25, 0.25, 0.27))
    # a code of bars
    rnd = random.Random(4)
    x = 50
    while x < 590:
        wbar = rnd.choice((3, 5, 8))
        cr.rectangle(x, 620, wbar, 170)
        cr.set_source_rgba(0.1, 0.1, 0.12, 1)
        cr.fill()
        x += wbar + rnd.choice((3, 5, 7))
    text(cr, "DejaVu Sans Mono 34px", 50, 800, "S/N 0012 4471 9", (0.25, 0.25, 0.27))
    s.write_to_png(os.path.join(out, "label-drive.png"))


def label_system(out):
    """The system drive's: the same, a red band across it."""
    s, cr = surface(640, 1020)
    cr.set_source_surface(cairo.ImageSurface.create_from_png(os.path.join(out, "label-drive.png")))
    cr.paint()
    cr.rectangle(0, 900, 640, 120)
    cr.set_source_rgba(0.72, 0.15, 0.12, 1)
    cr.fill()
    text(cr, "Nimbus Sans Bold 52px", 50, 925, "SYSTEM", (1, 1, 1))
    s.write_to_png(os.path.join(out, "label-system.png"))


def label_card(out):
    s, cr = surface(520, 500)
    cr.rectangle(0, 0, 520, 500)
    cr.set_source_rgba(0.96, 0.96, 0.95, 1)
    cr.fill()
    text(cr, "Nimbus Sans Bold 120px", 40, 60, "64GB", (0.16, 0.30, 0.58))
    text(cr, "Nimbus Sans 50px", 44, 230, "photos", (0.25, 0.25, 0.28))
    s.write_to_png(os.path.join(out, "label-card.png"))


def punchcard(out):
    """A punched card: its columns of figures printed, and where the holes were punched, dark."""
    s, cr = surface(1800, 800)
    rnd = random.Random(3)
    lay = font(cr, "DejaVu Sans Mono 22px")
    for col in range(64):
        x = 60 + col * 26.5
        punched = [r for r in range(10) if rnd.random() < 0.16]
        for r in range(10):
            y = 150 + r * 62
            if r in punched:
                cr.rectangle(x - 4, y - 2, 14, 34)
                cr.set_source_rgba(0.22, 0.19, 0.15, 1)
                cr.fill()
            else:
                lay.set_text(str(r), -1)
                cr.set_source_rgba(0.45, 0.38, 0.28, 0.85)
                cr.move_to(x - 3, y)
                PangoCairo.show_layout(cr, lay)
    text(cr, "DejaVu Sans Mono 30px", 60, 40, "LET X = 0   PRINT \"HELLO\"   GOTO 10", (0.25, 0.20, 0.14))
    s.write_to_png(os.path.join(out, "punchcard.png"))


def chalk(out):
    """A slate's chalk: what is being shot, which take, a line under each."""
    s, cr = surface(1400, 950)
    rnd = random.Random(8)

    def chalky(desc, x, y, t):
        # (written whole, then worn: the chalk skips here and there on the slate's grain)
        lay = font(cr, desc)
        lay.set_text(t, -1)
        cr.push_group()
        cr.move_to(x, y)
        cr.set_source_rgba(0.93, 0.93, 0.90, 0.92)
        PangoCairo.show_layout(cr, lay)
        e = lay.get_pixel_extents()[1]
        cr.set_operator(cairo.OPERATOR_DEST_OUT)
        for _ in range(int(e.width * e.height / 60)):
            cr.rectangle(x + rnd.uniform(0, e.width), y + rnd.uniform(0, e.height), rnd.uniform(1, 3),
                         rnd.uniform(1, 2))
            cr.set_source_rgba(0, 0, 0, rnd.uniform(0.4, 0.9))
            cr.fill()
        cr.set_operator(cairo.OPERATOR_OVER)
        cr.pop_group_to_source()
        cr.paint()

    # (the lines between, ruled in chalk)
    cr.set_line_width(6)
    cr.set_source_rgba(0.90, 0.90, 0.87, 0.85)
    for y in (320, 560):
        cr.move_to(40, y)
        cr.line_to(1360, y)
    cr.move_to(700, 320)
    cr.line_to(700, 560)
    cr.stroke()
    chalky("Nimbus Sans Bold 92px", 70, 70, "THE DESK")
    chalky("Nimbus Sans 64px", 70, 360, "SCENE  12")
    chalky("Nimbus Sans 64px", 760, 360, "TAKE  3")
    chalky("Z003 84px", 70, 620, "Night, the lamp")
    s.write_to_png(os.path.join(out, "chalk.png"))


def screen(out):
    """The set's green screen: what was typed, the last line waiting."""
    s, cr = surface(1320, 840)
    lines = ["DESK READY.", "", "> LOAD \"LETTERS\"", "  17 LETTERS FOUND", "> LIST", "  1  TO THE BOOKBINDER",
             "  2  ABOUT THE LAMP", "> _"]
    for i, ln in enumerate(lines):
        text(cr, "DejaVu Sans Mono Bold 56px", 60, 50 + i * 94, ln, (0.55, 1.0, 0.60))
    s.write_to_png(os.path.join(out, "screen.png"))


def clockface(out):
    s, cr = surface(512, 512)
    cr.arc(256, 256, 250, 0, 2 * math.pi)
    cr.set_source_rgba(0.97, 0.96, 0.92, 1)
    cr.fill()
    for k in range(60):
        a = 2 * math.pi * k / 60
        r0 = 214 if k % 5 == 0 else 226
        cr.move_to(256 + r0 * math.sin(a), 256 - r0 * math.cos(a))
        cr.line_to(256 + 238 * math.sin(a), 256 - 238 * math.cos(a))
        cr.set_line_width(7 if k % 5 == 0 else 2.5)
        cr.set_source_rgba(0.15, 0.14, 0.13, 1)
        cr.stroke()
    for n in range(1, 13):
        a = 2 * math.pi * n / 12
        lay = font(cr, "C059 Bold 54px")
        lay.set_text(str(n), -1)
        e = lay.get_pixel_extents()[1]
        cr.move_to(256 + 172 * math.sin(a) - e.width / 2, 256 - 172 * math.cos(a) - e.height / 2)
        cr.set_source_rgba(0.15, 0.14, 0.13, 1)
        PangoCairo.show_layout(cr, lay)
    s.write_to_png(os.path.join(out, "clockface.png"))


def marks(out):
    """A set square's: its scale along both edges, in white."""
    s, cr = surface(1024, 1024)
    cr.set_source_rgba(1, 1, 1, 0.9)
    for k in range(0, 31):
        t = 60 + k * 29
        ln = 40 if k % 5 == 0 else 22
        cr.rectangle(t, 1024 - 40 - ln, 3, ln)
        cr.rectangle(40, 1024 - t, ln, 3)
        cr.fill()
        if k % 5 == 0 and k:
            text(cr, "Nimbus Sans 28px", t - 8, 1024 - 120, str(k), (1, 1, 1), 0.9)
    s.write_to_png(os.path.join(out, "marks.png"))


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    for f in (note, script, web, letter, ledger, pdf, unknown, board, label_tape, label_parcel,
              label_floppy, label_drive, label_system, label_card, punchcard, chalk, screen, clockface,
              marks):
        f(out)
    print("pages in", out)


if __name__ == "__main__":
    main()
