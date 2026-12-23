#!/usr/bin/env python3
"""make.py -- DEsk's boot screen (Plymouth's script plugin; 2026-12-21/22), made again: its pictures, and
the numbers its script needs.

    python3 art/plymouth/make.py [BUILD] BUILD: the build folder (default: build), for desk-preview

  clock/ desk-clock: the desk's clock as it was made, alone in the dark room, counting the start. Its
              pictures are the clock's own (desk-preview --plymouth); the block at the head of
              desk-clock.script says where each goes on clock.png (from the layout.txt that comes with them).

Three were made (the clock, the town's street map and the room's blueprint drawn up), and the clock was kept
(12/22). Everything is drawn with an empty XDG_CONFIG_HOME in
English: as it was made, whatever this machine's shell.conf says. meson installs the folder to
share/desk/plymouth/desk-clock; the installers put it where Plymouth looks.
"""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
BUILD = sys.argv[1] if len(sys.argv) > 1 else os.path.join(TOP, "build")


def run_quiet(args, env):
    subprocess.run(args, env=env, check=True, stdout=subprocess.DEVNULL)


def env_made(tmp):
    cfg = os.path.join(tmp, "cfg")
    os.makedirs(cfg, exist_ok=True)
    return dict(os.environ, XDG_CONFIG_HOME=cfg, DESK_ART_DIR=os.path.join(TOP, "art"), LC_ALL="C.UTF-8",
                LANG="C.UTF-8")


def clear_pngs(folder):
    os.makedirs(folder, exist_ok=True)
    for f in os.listdir(folder):
        if f.endswith(".png"):
            os.remove(os.path.join(folder, f))


# ---------------------------------------------------------------------------------- the clock
def make_clock(tmp):
    out = os.path.join(tmp, "clock")
    os.makedirs(out)
    run_quiet([os.path.join(BUILD, "desk-preview"), "--plymouth", out, "--plymouth-scale", "2.50"], env_made(tmp))
    at = {}
    for line in open(os.path.join(out, "layout.txt")):
        if not line.startswith("#"):
            name, x, y = line.split()
            at[name] = (float(x), float(y))
    folder = os.path.join(HERE, "clock")
    clear_pngs(folder)
    for f in os.listdir(out):
        if f.endswith(".png"):
            shutil.copy(os.path.join(out, f), os.path.join(folder, f))
    pitch = (at["block23"][0] - at["block0"][0]) / 23.0
    block = "\n".join([
        "glow_at.x = %.2f; glow_at.y = %.2f;" % at["glow"],
        "word_at.x = %.2f; word_at.y = %.2f;" % at["word"],
        "digit_at[0].x = %.2f; digit_at[1].x = %.2f; digit_at[2].x = %.2f; digit_at[0].y = %.2f;"
        % (at["digit0"][0], at["digit1"][0], at["digit2"][0], at["digit0"][1]),
        "percent_at.x = %.2f; percent_at.y = %.2f;" % at["percent"],
        "block_at.x = %.2f; block_at.y = %.2f; block_at.pitch = %.4f;" % (at["block0"][0], at["block0"][1], pitch),
        "blocks = 24;",
    ])
    path = os.path.join(folder, "desk-clock.script")
    s = open(path, encoding="utf-8").read()
    head = "# ---- where each picture goes on clock.png, in its pixels (make.py, from layout.txt: do not edit by hand) ----\n"
    tail = "# ---- (end of what make.py writes) ----\n"
    a, b = s.index(head) + len(head), s.index(tail)
    open(path, "w", encoding="utf-8").write(s[:a] + block + "\n" + s[b:])


with tempfile.TemporaryDirectory(prefix="desk-plymouth-") as tmp:
    make_clock(tmp)
d = os.path.join(HERE, "clock")
size = sum(os.path.getsize(os.path.join(d, x)) for x in os.listdir(d))
print("art/plymouth/clock: %d files, %d KB" % (len(os.listdir(d)), size // 1024))
