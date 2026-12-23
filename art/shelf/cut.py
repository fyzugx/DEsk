#!/usr/bin/env python3
"""cut.py: the lower board's ornaments as draw.c reads them.

    python3 art/shelf/cut.py BAKEDIR art/shelf

copies orn-plant.png, orn-frame.png and orn-hourglass.png (made by art/shelf/ornaments.py) and writes
ornaments-art.h: for each, its picture's size, where the middle of its foot is and how wide the foot is
there in pixels, how wide that is in room units, and for the frame the photo's four corners.
"""
import json
import os
import subprocess
import sys

BAKE, DEST = sys.argv[1], sys.argv[2]
meta = json.load(open(os.path.join(BAKE, 'orn-meta.json')))
KINDS = ('plant', 'frame', 'hourglass')
os.makedirs(DEST, exist_ok=True)
for k in KINDS:
    subprocess.run(['magick', os.path.join(BAKE, 'orn-%s.png' % k), '-strip', os.path.join(DEST, 'orn-%s.png' % k)],
                   check=True)
L = ['/* Made by art/shelf/cut.py from what art/shelf/ornaments.py rendered: the lower board\'s ornaments',
     ' * (plant, frame, hourglass): picture size, foot middle (px), foot width (px), foot width (room units). */',
     'struct orn_art { int w, h; double foot[2], foot_px, foot_units; };',
     'static const struct orn_art ORN_ART[3] = {']
for k in KINDS:
    m = meta[k]
    L.append('\t{ %d, %d, { %.2f, %.2f }, %.2f, %.3f },   /* %s */' % (
        m['size'][0], m['size'][1], m['foot'][0], m['foot'][1], m['foot_r'][0] - m['foot_l'][0], m['w'], k))
L.append('};')
ph = meta['frame']['photo']
L.append('static const double ORN_PHOTO[4][2] = { %s };   /* the frame\'s photo: top left, right, bottom right, left */'
         % ', '.join('{ %.2f, %.2f }' % (p[0], p[1]) for p in ph))
open(os.path.join(DEST, 'ornaments-art.h'), 'w').write('\n'.join(L) + '\n')
print('cut.py: wrote', DEST)
