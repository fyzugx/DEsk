#!/usr/bin/env python3
"""contact-sheet.py OUT.png [SIZE...] -- every icon of themes/icons/DEsk at
each size (64 48 32 22 16 by default), as GTK finds and draws them (its icon
theme, looked up by name and size: the 16x16 drawings up to 31 px, the
pictures made in Blender from 32), on the desk's paper, for looking at
them all at once."""

import os
import sys

import cairo
import gi

gi.require_version("GdkPixbuf", "2.0")
gi.require_version("Gdk", "3.0")
gi.require_version("Gtk", "3.0")
from gi.repository import Gdk, GdkPixbuf, Gtk  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
THEME = os.path.join(HERE, "icons", "DEsk")


def main():
    out = sys.argv[1]
    sizes = [int(a) for a in sys.argv[2:]] or [64, 48, 32, 22, 16]
    names = []
    for ctx in ("places", "devices", "mimetypes"):
        d = os.path.join(THEME, "16x16", ctx)
        names += [(ctx, f[:-4]) for f in sorted(os.listdir(d)) if f.endswith(".svg")]
    theme = Gtk.IconTheme.new()
    theme.set_search_path([os.path.dirname(THEME)])
    theme.set_custom_theme(os.path.basename(THEME))
    cols = 8
    cell = sum(sizes) + 12 * len(sizes) + 8
    rows = (len(names) + cols - 1) // cols
    cw, ch = 210, max(sizes) + 30
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, cols * cw, rows * ch + 10)
    cr = cairo.Context(surf)
    cr.set_source_rgb(0.95, 0.92, 0.85)
    cr.paint()
    for i, (ctx, name) in enumerate(names):
        x0, y0 = (i % cols) * cw + 6, (i // cols) * ch + 6
        x = x0
        for s in sizes:
            info = theme.lookup_icon(name, s, Gtk.IconLookupFlags.FORCE_SIZE)
            if info:
                pb = info.load_icon()
                Gdk.cairo_set_source_pixbuf(cr, pb, x, y0 + max(sizes) - s)
                cr.paint()
            x += s + 6
        cr.set_source_rgb(0.25, 0.18, 0.1)
        cr.select_font_face("DejaVu Sans")
        cr.set_font_size(9)
        cr.move_to(x0, y0 + max(sizes) + 14)
        cr.show_text(name)
    del cell
    surf.write_to_png(out)
    print(out)


if __name__ == "__main__":
    main()
