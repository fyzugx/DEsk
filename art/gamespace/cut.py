#!/usr/bin/env python3
"""cut.py: from what gamespace.py rendered, what draw's game space reads.

    python3 art/gamespace/cut.py BAKEDIR art/gamespace

Writes into the second folder, for each TV look (flat, tube, cabinet: the
board under each is made for it, 2026-12-12):
  gs-base-LOOK.png     the wall with that TV, as it was rendered (bays empty)
  gs-cases-LOOK.png    the bays with a blank case in every place, matte: only
                       the part of the picture they are in
  gs-cases-gloss-LOOK.png  their shine (the shiny render less the matte one,
                       2026-12-15), to be added over the dye
  gs-cases-sides-LOOK.png  each case's sides, from the renders with a case in
                       every other place (each from the one it is in)
  gs-stand-gloss-LOOK.png  the stand's cover's shine
  gs-turned-LOOK.png   the cases turned to show their covers (2026-12-15),
                       each with its shadow, out of the renders they stand
                       alone in, side by side (transparent round them);
                       gs-turned-gloss-LOOK.png their shine
  gs-near-LOOK.png     the console up close
and once:
  gs-case.png          the open case, its disc out (gs-case-gloss.png its shine)
  gs-disc.png          the disc on its hub, its shadow (gs-disc-gloss.png its shine)
  gs-sign-wall.png, gs-sign-games.png, gs-board.png
                       the boards words are painted on (2026-12-13), when the
                       bake has them (gamespace.py --only signs, gs-signs.json)
  gamespace-art.h      where each of those goes, and where everything that
                       changes is (src/gamespace.c): a table per look

A part is found by where its picture differs from the base, with a margin
for the light and the shadow round it. Pictures through ImageMagick (magick),
numbers out of gs-meta.json.
"""
import json
import os
import subprocess
import sys

BAKE, DEST = sys.argv[1], sys.argv[2]
meta = json.load(open(os.path.join(BAKE, 'gs-meta.json')))
W, H = meta['width'], meta['height']
LOOKS = ('flat', 'tube', 'cabinet')


def differs(base, name, margin=24, size=None):
    """The box (x, y, w, h) round where name differs from base."""
    w0, h0 = size or (W, H)
    # the difference, thresholded, trimmed: what is left is where it differs
    out = subprocess.run(['magick', os.path.join(BAKE, base), os.path.join(BAKE, name),
                          '-compose', 'difference', '-composite', '-colorspace', 'gray',
                          '-threshold', '2%', '-format', '%@', 'info:'],
                         capture_output=True, text=True, check=True).stdout.strip()
    # WxH+X+Y
    wh, x, y = out.split('+')
    w, h = (int(v) for v in wh.split('x'))
    x, y = int(x), int(y)
    x0, y0 = max(0, x - margin), max(0, y - margin)
    x1, y1 = min(w0, x + w + margin), min(h0, y + h + margin)
    return x0, y0, x1 - x0, y1 - y0


def crop(name, box, out):
    x, y, w, h = box
    subprocess.run(['magick', os.path.join(BAKE, name), '-crop', '%dx%d+%d+%d' % (w, h, x, y), '+repage',
                    '-strip', os.path.join(DEST, out)], check=True)


def copy(name, out):
    subprocess.run(['magick', os.path.join(BAKE, name), '-strip', os.path.join(DEST, out)], check=True)


def shine(shiny, matte, out):
    """The shine of a part: its shiny render less its matte one, both laid
    on black first (a little taken off all over: what the two renders'
    noise differs by)."""
    subprocess.run(['magick', '(', os.path.join(BAKE, shiny), '-background', 'black', '-alpha', 'remove', ')',
                    '(', os.path.join(BAKE, matte), '-background', 'black', '-alpha', 'remove', ')',
                    '-compose', 'minus_src', '-composite', '-evaluate', 'subtract', '0.6%',
                    '-strip', os.path.join(DEST, out)], check=True)


def side_of(look, s):
    """Which side of the case in place s the eye sees ('l' towards -z, 'r'
    towards +z), or None: the side its own eye looks along."""
    b = meta['looks'][look]['board']
    z = b['bays'][s['bay']][0] + 0.2 + s['i'] * meta['case_size']['pitch']
    w, ez = meta['case_size']['w'], meta['eye'][2]
    return 'r' if z + w < ez - 0.05 else 'l' if z > ez + 0.05 else None


def sides(look):
    """Each case's sides, from the render it is in with its neighbours out:
    the odd places', with the even places' laid over them where the even
    cases' sides are."""
    bx, by, bw, bh = meta['looks'][look]['cases_box']
    args = ['magick', '-size', '%dx%d' % (bw, bh), 'xc:black', '-fill', 'white']
    for k, sl in enumerate(meta['looks'][look]['slots']):
        sd = side_of(look, sl)
        if sd and k % 2 == 0:
            args += ['-draw', 'polygon ' + ' '.join('%.2f,%.2f' % (p[0] - bx, p[1] - by) for p in sl['side_' + sd])]
    mask = os.path.join(DEST, '.sides-mask.png')
    subprocess.run(args + [mask], check=True)
    subprocess.run(['magick', os.path.join(BAKE, 'gs-cases-odd-%s.png' % look),
                    os.path.join(BAKE, 'gs-cases-even-%s.png' % look), mask, '-compose', 'over', '-composite',
                    '-strip', os.path.join(DEST, 'gs-cases-sides-%s.png' % look)], check=True)
    os.remove(mask)


TURN_MAX = 2


def magick_out(*args):
    return subprocess.run(['magick'] + list(args), capture_output=True, text=True, check=True).stdout.strip()


def turned(look):
    """The cases turned to show their covers (2026-12-15): out of each render
    (the first of every row; the next of every row), what is inside each
    case's bay's mouth, where it stands alone in that render, in three: the
    case itself (the box round its faces) into gs-turned-LOOK.png; its
    shine (the shiny render less the matte, both on black) the same into
    gs-turned-gloss-LOOK.png; and its shadow -- black, only how clear --
    cut to where it is not clear (its faint end let go) and made half the
    size, being soft, into gs-turned-shadow-LOOK.png. Each laid side by
    side, the first of the rows along the top, the next under them.
    Returns each one's places in those and in the wall's picture, by
    (bay, up, j)."""
    lm = meta['looks'][look]
    bx, by, bw, bh = lm['cases_box']
    mouth = {(b['bay'], b['row']): b['quad'] for b in lm['bays']}
    tmp = os.path.join(DEST, '.turned')
    os.makedirs(tmp, exist_ok=True)
    pieces = []
    for j in range(TURN_MAX):
        src = os.path.join(BAKE, 'gs-turned-%d-%s.png' % (j, look))
        gloss = os.path.join(tmp, 'gloss-%d.png' % j)
        subprocess.run(['magick', '(', os.path.join(BAKE, 'gs-turned-shine-%d-%s.png' % (j, look)), '-background',
                        'black', '-alpha', 'remove', ')', '(', src, '-background', 'black', '-alpha', 'remove', ')',
                        '-compose', 'minus_src', '-composite', '-evaluate', 'subtract', '0.6%', gloss], check=True)
        for t in lm['turned']:
            if t['j'] != j:
                continue
            key = '%d-%d-%d' % (t['bay'], t['up'], j)
            # its bay's mouth (a little over its boards' edges), in the render's pixels
            mask = os.path.join(tmp, 'mask-%s.png' % key)
            poly = ' '.join('%.2f,%.2f' % (p[0] - bx, p[1] - by) for p in mouth[(t['bay'], t['up'])])
            subprocess.run(['magick', '-size', '%dx%d' % (bw, bh), 'xc:black', '-fill', 'white', '-stroke', 'white',
                            '-strokewidth', '6', '-draw', 'polygon ' + poly, mask], check=True)
            alone = os.path.join(tmp, 'alone-%s.png' % key)
            subprocess.run(['magick', src, '(', '+clone', '-alpha', 'extract', mask, '-compose', 'multiply',
                            '-composite', ')', '-alpha', 'off', '-compose', 'copy_opacity', '-composite', alone],
                           check=True)
            # the case: the box round its faces, a little more
            pts = t['cover'] + t['spine'] + t['top']
            cx0 = max(0, int(min(p[0] for p in pts)) - 3 - bx)
            cy0 = max(0, int(min(p[1] for p in pts)) - 3 - by)
            cx1 = min(bw, int(max(p[0] for p in pts)) + 4 - bx)
            cy1 = min(bh, int(max(p[1] for p in pts)) + 4 - by)
            cgeo = '%dx%d+%d+%d' % (cx1 - cx0, cy1 - cy0, cx0, cy0)
            case = os.path.join(tmp, 'case-%s.png' % key)
            shine_piece = os.path.join(tmp, 'shine-%s.png' % key)
            subprocess.run(['magick', alone, '-crop', cgeo, '+repage', case], check=True)
            subprocess.run(['magick', gloss, '-crop', cgeo, '+repage', shine_piece], check=True)
            # its shadow: where it is not clear (under 2% let go), at half the size
            wh, x, y = magick_out(alone, '-alpha', 'extract', '-threshold', '2%', '-format', '%@', 'info:').split('+')
            w, h = (int(v) for v in wh.split('x'))
            x, y = int(x), int(y)
            if w <= 1 or h <= 1:
                sys.exit('cut.py: the turned case %s of %s is not in its render' % (key, look))
            sw, sh = (w + 1) // 2, (h + 1) // 2
            shadow = os.path.join(tmp, 'shadow-%s.png' % key)
            subprocess.run(['magick', alone, '-crop', '%dx%d+%d+%d' % (w, h, x, y), '+repage', '-alpha', 'extract',
                            '-resize', '%dx%d!' % (sw, sh), '(', '+clone', '-fill', 'black', '-colorize', '100', ')',
                            '+swap', '-compose', 'copy_opacity', '-composite', shadow], check=True)
            pieces.append({'t': t, 'case': case, 'shine': shine_piece, 'shadow': shadow,
                           'c': (bx + cx0, by + cy0, cx1 - cx0, cy1 - cy0), 's': (bx + x, by + y, w, h, sw, sh)})

    def lay(name, size, bg, out):
        """The pieces side by side, a row for each j: where each went."""
        rows = [[p for p in pieces if p['t']['j'] == j] for j in range(TURN_MAX)]
        aw = max(sum(size(p)[0] for p in r) for r in rows)
        ah = sum(max(size(p)[1] for p in r) for r in rows)
        comp = ['magick', '-size', '%dx%d' % (aw, ah), bg]
        at = {}
        ay = 0
        for r in rows:
            ax = 0
            for p in r:
                comp += [p[name], '-geometry', '+%d+%d' % (ax, ay), '-composite']
                at[id(p)] = (ax, ay)
                ax += size(p)[0]
            ay += max(size(p)[1] for p in r)
        subprocess.run(comp + ['-strip', os.path.join(DEST, out)], check=True)
        return at
    case_at = lay('case', lambda p: p['c'][2:], 'xc:none', 'gs-turned-%s.png' % look)
    lay('shine', lambda p: p['c'][2:], 'xc:black', 'gs-turned-gloss-%s.png' % look)
    shadow_at = lay('shadow', lambda p: p['s'][4:], 'xc:none', 'gs-turned-shadow-%s.png' % look)
    place = {}
    for p in pieces:
        t = p['t']
        place[(t['bay'], t['up'], t['j'])] = (t, case_at[id(p)], p['c'], shadow_at[id(p)], p['s'])
    for f in os.listdir(tmp):
        os.remove(os.path.join(tmp, f))
    os.rmdir(tmp)
    return place


os.makedirs(DEST, exist_ok=True)
boxes = {}
turns = {}
for look in LOOKS:
    if os.path.exists(os.path.join(BAKE, 'gs-turned-0-%s.png' % look)) and 'turned' in meta['looks'][look]:
        turns[look] = turned(look)
    copy('gs-base-%s.png' % look, 'gs-base-%s.png' % look)
    lm = meta['looks'][look]
    if 'cases_box' in lm:
        # (rendered only in their box: 2026-12-15)
        boxes[look] = tuple(lm['cases_box'])
        copy('gs-cases-%s.png' % look, 'gs-cases-%s.png' % look)
        shine('gs-cases-shine-%s.png' % look, 'gs-cases-%s.png' % look, 'gs-cases-gloss-%s.png' % look)
        sides(look)
        shine('gs-stand-shine-%s.png' % look, 'gs-stand-matte-%s.png' % look, 'gs-stand-gloss-%s.png' % look)
    else:
        boxes[look] = differs('gs-base-%s.png' % look, 'gs-cases-%s.png' % look, margin=8)
        crop('gs-cases-%s.png' % look, boxes[look], 'gs-cases-%s.png' % look)
    copy('gs-near-%s.png' % look, 'gs-near-%s.png' % look)
copy('gs-case.png', 'gs-case.png')
if os.path.exists(os.path.join(BAKE, 'gs-case-shine.png')):
    shine('gs-case-shine.png', 'gs-case.png', 'gs-case-gloss.png')
    copy('gs-disc.png', 'gs-disc.png')
    shine('gs-disc-shine.png', 'gs-disc.png', 'gs-disc-gloss.png')
SIGNS = os.path.join(BAKE, 'gs-signs.json')
signs = json.load(open(SIGNS)) if os.path.exists(SIGNS) else None
if signs:
    for n in ('gs-sign-wall.png', 'gs-sign-games.png', 'gs-board.png'):
        copy(n, n)


def pt(p):
    return '{ %.2f, %.2f }' % (p[0], p[1])


def quad(q):
    return '{ ' + ', '.join(pt(p) for p in q) + ' }'


def per_look(fn):
    """{ the flat's, the tube's, the cabinet's }"""
    return '{ ' + ', '.join(fn(meta['looks'][k]) for k in LOOKS) + ' }'


L = []
L.append('/* Made by art/gamespace/cut.py from what art/gamespace/gamespace.py rendered:')
L.append(' * where the pictures of the game space go and where what changes is, in')
L.append(' * the pixels of the wall\'s picture (GS_W x GS_H, from its top left), for')
L.append(' * each TV look in turn (flat, tube, cabinet: the board under each is its own). */')
L.append('#define GS_W %d' % W)
L.append('#define GS_H %d' % H)
e, a = meta['eye'], meta['look_at']
L.append('#define GS_EYE_X %.4f' % e[0])
L.append('#define GS_EYE_Y %.4f' % e[1])
L.append('#define GS_EYE_Z %.4f' % e[2])
L.append('#define GS_AT_X %.4f' % a[0])
L.append('#define GS_AT_Y %.4f' % a[1])
L.append('#define GS_AT_Z %.4f' % a[2])
L.append('#define GS_FOV_X %.4f' % meta['fov_x'])
L.append('#define GS_FOV_Y %.4f' % meta['fov_y'])
L.append('#define GS_FOV_X_VIEW %.4f' % meta['fov_x_view'])
L.append('#define GS_WALL_X %.4f' % meta['wall_x'])
cs = meta['case_size']
L.append('#define GS_SHELF_CASE_W %.4f   /* a case on the shelf, room units: its spine, height, depth */' % cs['w'])
L.append('#define GS_SHELF_CASE_H %.4f' % cs['h'])
L.append('#define GS_SHELF_CASE_D %.4f' % cs['d'])
L.append('#define GS_SHELF_PITCH %.4f   /* from one place for a case to the next */' % cs.get('pitch', 0.775))
L.append('static const int GS_BOX_CASES[3][4] = %s;' % per_look(lambda m: '{ %d, %d, %d, %d }' % boxes[
    [k for k in LOOKS if meta['looks'][k] is m][0]]))
L.append('static const double GS_TV_QUAD[3][4][2] = %s;' % per_look(lambda m: quad(m['tv'])))
L.append('static const double GS_TV_TOP[3] = %s;' % per_look(lambda m: '%.2f' % m['tv_top']))
L.append('static const double GS_SLOT_L[3][2] = %s;' % per_look(lambda m: pt(m['console']['slot_l'])))
L.append('static const double GS_SLOT_R[3][2] = %s;' % per_look(lambda m: pt(m['console']['slot_r'])))
L.append('static const double GS_LED[3][2] = %s;' % per_look(lambda m: pt(m['console']['led'])))
k = meta['clock']
L.append('static const double GS_CLOCK[3][2] = { %s, %s, %s };' % (pt(k['centre']), pt(k['twelve']), pt(k['three'])))
L.append('static const double GS_STAND[3][4][2] = %s;' % per_look(lambda m: quad(m['stand'])))
L.append('/* the board: its front, where the cases stand out to, the rows\' floor and')
L.append(' * the board over them, the bays\' ends (room units) */')
L.append('static const double GS_BOARD_FRONT[3] = %s;' % per_look(lambda m: '%.3f' % m['board']['front']))
L.append('static const double GS_CASE_FRONT[3] = %s;' % per_look(lambda m: '%.3f' % m['board']['case_front']))
b0 = meta['looks']['flat']['board']
L.append('static const double GS_ROWS[2][2] = { %s };' % ', '.join('{ %.3f, %.3f }' % tuple(r) for r in b0['rows']))
L.append('static const double GS_BAYS[3][2] = { %s };' % ', '.join('{ %.3f, %.3f }' % tuple(r) for r in b0['bays']))
sl = meta['looks']['flat']['slots']
L.append('#define GS_SLOTS %d' % len(sl))
L.append('/* each place: its bay, row and place in the row, its spine (top left, top right, bottom')
L.append(' * right, bottom left), the back of its top; the side of it the eye sees (-1 the left,')
L.append(' * 1 the right, 0 none) and that side (the front edge then the back, top first) */')
L.append('struct gs_slot { int bay, row, i; double q[4][2]; double top[2][2]; int side; double sq[4][2]; };')
L.append('static const struct gs_slot GS_SLOT[3][GS_SLOTS] = {')
for look in LOOKS:
    L.append('\t{')
    for s in meta['looks'][look]['slots']:
        sd = side_of(look, s) if 'side_l' in s else None
        sq = s['side_' + sd] if sd else [[0, 0]] * 4
        L.append('\t\t{ %d, %d, %d, %s, { %s, %s }, %d, %s },' % (
            s['bay'], s['row'], s['i'], quad(s['quad']), pt(s['top'][0]), pt(s['top'][1]),
            {'l': -1, 'r': 1, None: 0}[sd], quad(sq)))
    L.append('\t},')
L.append('};')
if all('stand_box' in meta['looks'][k] for k in LOOKS):
    L.append('/* the shine of the stand\'s cover: its box in the wall\'s picture (gs-stand-gloss-LOOK.png) */')
    L.append('#define GS_HAVE_GLOSS 1')
    L.append('static const int GS_BOX_STAND[3][4] = %s;' % per_look(lambda m: '{ %d, %d, %d, %d }' % tuple(
        m['stand_box'])))
if len(turns) == len(LOOKS):
    L.append('/* the cases turned to show their covers (2026-12-15), as draw\'s layout() turns the first (j 0)')
    L.append(' * or the next (j 1) of a row, rendered where they stand: for each look, bay, row (up: 1 the')
    L.append(' * upper) and j -- how far it is off the 45 degrees (radians) and pushed in from the front, as')
    L.append(' * it was rendered; the case in gs-turned-LOOK.png (and its shine in gs-turned-gloss-LOOK.png,')
    L.append(' * the same place) and where that goes in the wall\'s picture (ax, ay, cw, ch, cx, cy); its')
    L.append(' * shadow at half the size in gs-turned-shadow-LOOK.png (sx, sy, sw, sh) and the wall\'s pixels it')
    L.append(' * goes over (x, y, w, h); its cover, its spine (top left, top right, bottom right, bottom left,')
    L.append(' * seen from outside) and its top there */')
    L.append('#define GS_HAVE_TURNED 1')
    L.append('#define GS_TURN_MAX %d' % TURN_MAX)
    L.append('struct gs_turned { double yaw, push; int ax, ay, cw, ch, cx, cy; int sx, sy, sw, sh, x, y, w, h;')
    L.append('\tdouble cover[4][2], spine[4][2], top[4][2]; };')
    L.append('static const struct gs_turned GS_TURNED[3][3][2][GS_TURN_MAX] = {')
    for look in LOOKS:
        L.append('\t{')
        for bay in range(3):
            L.append('\t\t{')
            for up in (0, 1):
                ent = []
                for j in range(TURN_MAX):
                    t, (ax, ay), (cx, cy, cw, ch), (sx, sy), (x, y, w, h, sw, sh) = turns[look][(bay, up, j)]
                    ent.append('{ %.6f, %.4f, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d,\n\t\t\t\t%s,'
                               '\n\t\t\t\t%s,\n\t\t\t\t%s }' % (
                                   t['yaw'], t['push'], ax, ay, cw, ch, cx, cy, sx, sy, sw, sh, x, y, w, h,
                                   quad(t['cover']), quad(t['spine']), quad(t['top'])))
                L.append('\t\t\t{ %s },' % ',\n\t\t\t  '.join(ent))
            L.append('\t\t},')
        L.append('\t},')
    L.append('};')
L.append('static const double GS_BAY[3][6][4][2] = {')
for look in LOOKS:
    L.append('\t{ %s },' % ', '.join(quad(b['quad']) for b in meta['looks'][look]['bays']))
L.append('};')
# the console up close, for each look
nm0 = meta['looks']['flat']['near']
L.append('#define GS_NEAR_W %d' % nm0['width'])
L.append('#define GS_NEAR_H %d' % nm0['height'])
L.append('#define GS_NEAR_Z %.4f' % nm0['z'])
L.append('static const double GS_NEAR_ZS[3] = %s;' % per_look(lambda m: '%.6f' % m['near']['zs']))
L.append('static const double GS_NEAR_S[3][2] = %s;   /* the slot\'s middle up close */' % per_look(
    lambda m: pt(m['near']['s_near'])))
L.append('static const double GS_NEAR_SB[3][2] = %s;  /* and in the wall\'s picture */' % per_look(
    lambda m: pt(m['near']['s_base'])))
L.append('static const double GS_SLOT_ELEV[3] = %s;' % per_look(lambda m: '%.6f' % m['near']['elev']))
L.append('#define GS_DISC_R %.4f' % nm0['disc_r'])
L.append('#define GS_SLOT_LEN %.4f' % nm0['slot_len'])
L.append('static const double GS_NEAR_CLOCK[3][3][2] = %s;' % per_look(
    lambda m: '{ %s, %s, %s }' % tuple(pt(p) for p in m['near']['clock'])))
L.append('static const double GS_NEAR_LED[3][2] = %s;' % per_look(lambda m: pt(m['near']['led'])))
L.append('static const double GS_NEAR_SLOT_L[3][2] = %s;' % per_look(lambda m: pt(m['near']['slot_l'])))
L.append('static const double GS_NEAR_SLOT_R[3][2] = %s;' % per_look(lambda m: pt(m['near']['slot_r'])))
L.append('static const double GS_NEAR_TV_QUAD[3][4][2] = %s;' % per_look(lambda m: quad(m['near']['tv'])))
cs = meta['case']
L.append('#define GS_CASE_W %d' % cs['width'])
L.append('#define GS_CASE_H %d' % cs['height'])
# the open case's own measures (metres) and how it was seen, for draw's
# case taken out, turned and opened
L.append('#define GS_CASE_THICK %.6f' % cs['thick'])
L.append('#define GS_CASE_HALF_W %.6f' % cs['half_w'])
L.append('#define GS_CASE_TALL %.6f' % cs['tall'])
L.append('#define GS_CASE_TIP_DEG %.3f' % cs['tip_deg'])
L.append('#define GS_CASE_EYE %.4f' % cs['eye'])
L.append('#define GS_CASE_FOV_DEG %.3f' % cs['fov_deg'])
L.append('static const double GS_CARD[4][2] = %s;' % quad(cs['card']))
L.append('static const double GS_DISC[3][2] = { %s, %s, %s };' % (pt(cs['disc_centre']), pt(cs['disc_top']),
                                                                  pt(cs['disc_right'])))
if 'disc_box' in cs:
    L.append('/* the disc alone (gs-disc.png): its box in the open case\'s picture; the halves\' fronts')
    L.append(' * (their rims) there: the cover open to the left, the tray */')
    L.append('static const int GS_DISC_BOX[4] = { %d, %d, %d, %d };' % tuple(cs['disc_box']))
    L.append('static const double GS_CASE_COVER[4][2] = %s;' % quad(cs['cover']))
    L.append('static const double GS_CASE_TRAY[4][2] = %s;' % quad(cs['tray']))
if signs:
    sw, g, b = signs['wall'], signs['games'], signs['board']
    L.append('/* the boards (2026-12-13): the way back to ALL APPS hung on the wall left of the TV')
    L.append(' * (gs-sign-wall.png: its box in the wall\'s picture, the nail it swings on, its painted')
    L.append(' * panel), the way here from the bookcase (gs-sign-games.png: its size, nail and panel')
    L.append(' * in its own pixels, and room units to a pixel) and the board leant in a bay')
    L.append(' * (gs-board.png: its size and panel, how much of the room it shows, and the board\'s')
    L.append(' * own size: across, up, thick) */')
    L.append('#define GS_HAVE_SIGNS 1')
    L.append('static const double GS_SIGN_BOX[4] = { %d, %d, %d, %d };' % tuple(sw['box']))
    L.append('static const double GS_SIGN_NAIL[2] = %s;' % pt(sw['nail']))
    L.append('static const double GS_SIGN_PANEL[4][2] = %s;' % quad(sw['panel']))
    L.append('#define GS_GSIGN_W %d' % g['size'][0])
    L.append('#define GS_GSIGN_H %d' % g['size'][1])
    L.append('#define GS_GSIGN_UNIT %.6f' % g['units_per_px'])
    L.append('static const double GS_GSIGN_NAIL[2] = %s;' % pt(g['nail']))
    L.append('static const double GS_GSIGN_PANEL[4][2] = %s;' % quad(g['panel']))
    L.append('#define GS_BOARD_PW %d' % b['size'][0])
    L.append('#define GS_BOARD_PH %d' % b['size'][1])
    L.append('static const double GS_BOARD_PANEL[4][2] = %s;' % quad(b['panel']))
    L.append('static const double GS_BOARD_UNITS[2] = { %.3f, %.3f };' % tuple(b['units']))
    L.append('static const double GS_BOARD_SIZE[3] = { %.3f, %.3f, %.3f };' % tuple(b['board']))
open(os.path.join(DEST, 'gamespace-art.h'), 'w').write('\n'.join(L) + '\n')
print('cut.py: wrote', DEST, boxes)
