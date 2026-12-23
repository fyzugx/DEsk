"""The things of Shell Settings' contents, made in Blender (2026-12-20).

 Each of the contents'
tiles shows what it is for as a thing on the desk's table, made and lit as art/icons/icons.py makes
the icon theme's (its studio, its lamps, its materials, and its things where one says it already: the
drive, the desk, the globe, the alarm clock, the two little people, the carton): a router, a pair of
headphones, a screen, a magnifying glass over a page, a padlock before a sleeping screen, a
loudspeaker, a keyboard and its mouse, a printer, a fan of colour chips, three keys of three
scripts, a palette and its brush, an identity card, a tray of what the default programs open, a ring
of keys, a strongbox, an oscilloscope, a pie of what fills a disk, a processor, a stopwatch. Nothing on
any of them is a make's. What is printed on them is art/icons/contents_pages.py's (and pages.py's).

    python3 art/icons/pages.py PAGES && python3 art/icons/contents_pages.py PAGES
    blender -b --factory-startup -P art/icons/contents.py -- OUTDIR --pages PAGES [--quick]
        [--samples N] [--size PX] [--only NAME+NAME] [--device OPTIX]

Each is OUTDIR/NAME.png (the contents' key: wifi, bluetooth, displays...), SIZE pixels square, RGBA;
meson installs them, made small, as share/desk/contents/NAME.png (settings.c contents_icon).
"""

import math
import os
import sys

import bmesh
import bpy
from mathutils import Euler, Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import icons as I  # noqa: E402  (the studio, the materials and the theme's things)

srgb, principled, box, cylinder, decal, ring = I.srgb, I.principled, I.box, I.cylinder, I.decal, I.ring


def mat(name, col, **kw):
    return principled(name, srgb(col), **kw)


def glass(name='glass', tint=(1.0, 1.0, 1.0), rough=0.0):
    if name in I.MATS:
        return I.MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*tint, 1.0)
    b.inputs['Roughness'].default_value = rough
    b.inputs['IOR'].default_value = 1.5
    b.inputs['Transmission Weight'].default_value = 1.0
    I.MATS[name] = m
    return m


def steel(name='ctsteel', rough=0.24):
    return I.brushed(principled(name, srgb('#b9bcc2'), metallic=1.0, rough=rough, aniso=0.5))


def put(objs, loc=(0.0, 0.0, 0.0), rot=(0.0, 0.0, 0.0), scale=1.0):
    """objs (made about the origin) turned by rot degrees (x, y, z), scaled and set at loc."""
    bpy.context.view_layer.update()
    M = Matrix.Translation(loc) @ Euler([math.radians(a) for a in rot], 'XYZ').to_matrix().to_4x4() \
        @ Matrix.Scale(scale, 4)
    for o in objs:
        if o.parent is None:
            o.matrix_world = M @ o.matrix_world
    return objs


def bounds(lo, hi):
    """A box not rendered, for frame() to see what is made of curves (it looks at meshes only)."""
    o = box('bounds', lo, hi, None)
    o.hide_render = True
    return o


def sphere(name, r, m, at=(0.0, 0.0, 0.0), scale=(1.0, 1.0, 1.0), half=False, u=48, v=24):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=u, v_segments=v, radius=r)
    if half:
        bmesh.ops.delete(bm, geom=[vv for vv in bm.verts if vv.co.z < -1e-4], context='VERTS')
    o = I.mesh_obj(name, bm, m, smooth=True)
    o.location = at
    o.scale = scale
    return o


def tube(name, pts, r, m, closed=False):
    """A tube of radius r along pts (x, y, z)."""
    cu = bpy.data.curves.new(name, 'CURVE')
    cu.dimensions = '3D'
    cu.bevel_depth = r
    cu.bevel_resolution = 4
    sp = cu.splines.new('POLY')
    sp.points.add(len(pts) - 1)
    for i, p in enumerate(pts):
        sp.points[i].co = (*p, 1.0)
    sp.use_cyclic_u = closed
    o = bpy.data.objects.new(name, cu)
    o.data.materials.append(m)
    return I.link(o)


def arc(cx, cz, r, a0, a1, n=40, y=0.0):
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / (n - 1))), y,
             cz + r * math.sin(math.radians(a0 + (a1 - a0) * i / (n - 1)))) for i in range(n)]


def flat_print(name, x0, y0, x1, y1, z, m):
    """A sheet lying on the table, x0..x1 by y0..y1 at height z, m printed by its uv."""
    bm = bmesh.new()
    vs = [bm.verts.new(p) for p in ((x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z))]
    f = bm.faces.new(vs)
    lay = bm.loops.layers.uv.new('print')
    for lp, uvv in zip(f.loops, ((0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0))):
        lp[lay].uv = uvv
    return I.mesh_obj(name, bm, m)


# ---- network ---------------------------------------------------------------------------------

def router():
    """A router of white plastic: its lights along a dark band in front, two aerials up from its back."""
    body = mat('rtwhite', '#e9e7e2', rough=0.32, coat=0.35)
    objs = [box('body', (-8.0, -5.0, 0.4), (8.0, 5.0, 3.4), body, bevel=0.9, segs=6)]
    foot = mat('rtfoot', '#2a2a2a', rough=0.8)
    for x in (-6.4, 6.4):
        for y in (-3.6, 3.6):
            objs.append(cylinder('foot', 0.6, 0.4, foot, at=(x, y, 0.2), verts=16))
    band = mat('rtband', '#1b1c1f', rough=0.12, coat=0.9)
    objs.append(box('band', (-6.6, -5.08, 1.3), (6.6, -4.9, 2.4), band, bevel=0.2))
    for i, col in enumerate(('#55ff86', '#55ff86', '#5cbcff', '#55ff86', '#ffb84d')):
        led = mat('led' + col, col, rough=0.2, emission=srgb(col), strength=8.0)
        objs.append(cylinder('led', 0.2, 0.1, led, at=(-4.0 + 2.0 * i, -5.12, 1.85), axis='Y', verts=16))
    ant = mat('rtaerial', '#1f2023', rough=0.45, coat=0.2)
    for x, lean in ((-6.0, -9.0), (6.0, 9.0)):
        a = cylinder('aerial', 0.55, 11.0, ant, at=(0.0, 0.0, 5.6), r2=0.42, verts=24, bevel=0.2)
        h = cylinder('hinge', 0.8, 1.6, ant, verts=24, bevel=0.2)
        h.rotation_euler = (0.0, math.radians(90.0), 0.0)
        put([a], (x, 4.0, 3.3), (-12.0, lean, 0.0))
        put([h], (x, 4.0, 3.3))
        objs += [a, h]
    return objs, (0.0, 0.0, 6.0)


def headphones():
    """Headphones standing on their cups: a band of steel padded with leather over the top, the cups
    of black with a ring of copper, their cushions toward each other."""
    leather = I.fibres(mat('hpleather', '#22201e', rough=0.5, coat=0.15), scale=40.0, strength=0.08)
    st = steel('hpsteel')
    cup_m = mat('hpcup', '#1a1a1c', rough=0.3, coat=0.5)
    copper = mat('hpcopper', '#b87333', metallic=1.0, rough=0.25)
    cushion = I.fibres(mat('hpcushion', '#2b2826', rough=0.75), scale=60.0, strength=0.1)
    cz, R = 9.2, 7.4
    objs = [tube('band', arc(0.0, cz, R, 196.0, -16.0, 48), 0.32, st),
            tube('pad', arc(0.0, cz, R - 0.7, 186.0, -6.0, 48), 0.62, leather)]
    for side in (-1, 1):
        x = side * 7.4
        for y in (-0.62, 0.62):
            objs.append(box('yoke', (x - 0.18, y - 0.12, 3.4), (x + 0.18, y + 0.12, cz - 1.6), st, bevel=0.06))
        cup = cylinder('cup', 3.3, 2.2, cup_m, verts=64, bevel=0.45)
        rim = cylinder('rim', 3.35, 0.35, copper, verts=64, bevel=0.08)
        cush = cylinder('cushion', 3.0, 1.2, cushion, verts=64, bevel=0.5)
        for o, dx in ((cup, side * 0.6), (rim, side * -0.55), (cush, side * -1.2)):
            o.rotation_euler = (0.0, math.radians(90.0), 0.0)
            o.location = (x + dx, 0.0, 3.5)
            objs.append(o)
    objs.append(bounds((-8.0, -1.0, 0.0), (8.0, 1.0, cz + R + 0.7)))
    return put(objs, rot=(0.0, 0.0, -18.0)), (0.0, 0.0, 8.0)


# ---- devices ---------------------------------------------------------------------------------

def monitor(lit=True):
    """A screen of black glass in an aluminium foot, a picture of hills on it (dark: asleep)."""
    alu = I.brushed(mat('monalu', '#c8cacf', metallic=1.0, rough=0.3, aniso=0.5))
    bez = mat('monbezel', '#141517', rough=0.22, coat=0.7)
    W, H, T, z0 = 24.0, 15.0, 1.3, 6.2
    objs = [box('panel', (-W / 2, -T / 2, z0), (W / 2, T / 2, z0 + H), bez, bevel=0.45, segs=5),
            box('back', (-W / 2 + 2.0, T / 2 - 0.2, z0 + 2.0), (W / 2 - 2.0, T / 2 + 0.9, z0 + H - 2.0), alu,
                bevel=0.8, segs=4),
            box('neck', (-1.5, 0.9, 0.5), (1.5, 2.0, z0 + 4.5), alu, bevel=0.45, segs=4),
            box('foot', (-6.5, -3.6, 0.0), (6.5, 4.4, 0.55), alu, bevel=0.25, segs=4)]
    if lit:
        objs.append(decal('screen', -W / 2 + 0.6, z0 + 0.6, W / 2 - 0.6, z0 + H - 0.6, -T / 2 - 0.02,
                          'ct-screen', emit=1.4, rough=0.12, glossy=1.0))
    else:
        dark = mat('monsleep', '#07080a', rough=0.06, coat=1.0, coat_rough=0.02)
        objs.append(box('glass', (-W / 2 + 0.6, -T / 2 - 0.04, z0 + 0.6), (W / 2 - 0.6, -T / 2, z0 + H - 0.6), dark))
    objs.append(cylinder('lamp', 0.12, 0.05, mat('monlamp', '#ffffff', emission=srgb('#ffffff'), strength=3.0),
                         at=(W / 2 - 1.2, -T / 2 - 0.03, z0 + 0.3), axis='Y', verts=12))
    return objs, (0.0, 0.0, z0 + H / 2)


def magnifier():
    """A magnifying glass held over a page of letters, its lens of glass in a brass ring, its handle
    of turned walnut."""
    page = I.printed('letters', 'ct-letters', base='#f3eee2')
    objs = [box('card', (-10.0, -7.0, 0.0), (10.0, 7.0, 0.06), I.paper()),
            flat_print('print', -10.0, -7.0, 10.0, 7.0, 0.065, page)]
    R = 5.2
    lens = sphere('lens', R, glass(), scale=(1.0, 1.0, 0.13))
    rim = ring('rim', R, 0.0, 0.38, I.brass_mat(), n=96)
    handle = cylinder('handle', 0.75, 8.5, I.walnut(), at=(0.0, 0.0, 0.0), r2=0.95, axis='Y', verts=32, bevel=0.3)
    ferrule = cylinder('ferrule', 0.72, 1.6, I.brass_mat(), axis='Y', verts=32, bevel=0.1)
    put([handle], (0.0, -R - 5.3, 0.0))
    put([ferrule], (0.0, -R - 0.7, 0.0))
    glass_objs = [lens, rim, handle, ferrule]
    put(glass_objs, (-2.6, 0.6, 3.2), (9.0, 0.0, 34.0))
    objs += glass_objs
    return objs, (0.0, 0.0, 1.5)


def padlock():
    """A padlock of brass, its shackle of steel, before a screen asleep."""
    br = I.brass_mat()
    objs = [box('lock', (-3.2, -1.25, 0.0), (3.2, 1.25, 5.6), br, bevel=0.9, segs=6),
            tube('shackle', [(-2.1, 0.0, 5.0), (-2.1, 0.0, 7.2)] + arc(0.0, 7.2, 2.1, 180.0, 0.0, 24)
                 + [(2.1, 0.0, 7.2), (2.1, 0.0, 6.0)], 0.48, steel('lksteel', 0.18)),
            cylinder('keyhole', 0.42, 0.2, mat('lkhole', '#1a1612', rough=0.6), at=(0.0, -1.3, 3.1), axis='Y',
                     verts=24),
            box('slot', (-0.16, -1.36, 1.9), (0.16, -1.2, 3.1), mat('lkhole', '#1a1612', rough=0.6)),
            bounds((-3.2, -1.3, 0.0), (3.2, 1.3, 9.8))]
    put(objs, (4.2, -5.0, 0.0), (0.0, 0.0, -14.0))
    scr, _ = monitor(lit=False)
    put(scr, (-1.5, 4.0, 0.0), (0.0, 0.0, 8.0), 0.62)
    return objs + scr, (0.0, 0.0, 5.0)


def frustum(name, r_front, r_back, y_front, y_back, z, m, n=64):
    """An open cone round the y axis at height z, from r_front at y_front to r_back at y_back."""
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=False, cap_tris=False, segments=n, radius1=r_back,
                          radius2=r_front, depth=y_back - y_front)
    bmesh.ops.rotate(bm, verts=bm.verts, cent=(0, 0, 0), matrix=Matrix.Rotation(math.pi / 2, 3, 'X'))
    bmesh.ops.translate(bm, verts=bm.verts, vec=(0.0, (y_front + y_back) / 2.0, z))
    return I.mesh_obj(name, bm, m, smooth=True)


def speaker():
    """A loudspeaker in a walnut cabinet: its cone and dust cap, its dome above, brass round both."""
    wal = I.walnut()
    baffle = mat('spkbaffle', '#19191b', rough=0.55)
    cone = I.fibres(mat('spkcone', '#2d2c2b', rough=0.8), scale=50.0, strength=0.1)
    br = I.brass_mat()
    W, D, H = 10.0, 9.0, 16.5
    y = -D / 2
    objs = [box('cabinet', (-W / 2, -D / 2, 0.5), (W / 2, D / 2, H), wal, bevel=0.35, segs=4),
            box('baffle', (-W / 2 + 0.45, y - 0.06, 0.95), (W / 2 - 0.45, y + 0.2, H - 0.45), baffle, bevel=0.15),
            frustum('cone', 3.1, 1.1, y - 0.5, y - 0.07, 5.6, cone),
            sphere('cap', 1.15, mat('spkcap', '#3a3836', rough=0.35, coat=0.4), at=(0.0, y - 0.1, 5.6),
                   scale=(1.0, 0.5, 1.0)),
            cylinder('tweeter', 0.9, 0.5, mat('spkdome', '#cfc9bd', rough=0.3, coat=0.5), at=(0.0, y - 0.05, 12.4),
                     axis='Y', verts=48, bevel=0.35)]
    for r, z, t in ((3.35, 5.6, 0.32), (3.75, 5.6, 0.14), (1.35, 12.4, 0.16)):
        rg = ring('trim', r, 0.0, t, br, n=96)
        rg.rotation_euler = (math.radians(90.0), 0.0, 0.0)
        rg.location = (0.0, y - 0.1, z)
        objs.append(rg)
    for x in (-W / 2 + 1.2, W / 2 - 1.2):
        for yy in (-D / 2 + 1.2, D / 2 - 1.2):
            objs.append(cylinder('foot', 0.6, 0.5, br, at=(x, yy, 0.25), r2=0.35, verts=24))
    return put(objs, rot=(0.0, 0.0, -16.0)), (0.0, 0.0, 8.0)


def keyboard_mouse():
    """A keyboard of graphite aluminium with its keys of black, and its white mouse beside it."""
    alu = I.brushed(mat('kbalu', '#55585e', metallic=1.0, rough=0.32, aniso=0.5))
    cap = mat('kbcap', '#26272a', rough=0.4, coat=0.3)
    mod = mat('kbmod', '#3a3b3f', rough=0.4, coat=0.3)
    objs = [box('kbbase', (-14.2, -5.6, 0.0), (14.2, 5.6, 1.0), alu, bevel=0.5, segs=4)]
    p, k = 2.05, 0.82
    for r, (y, x0, n) in enumerate(((3.9, -12.7, 13), (1.85, -12.2, 12), (-0.2, -11.7, 12), (-2.25, -11.2, 11))):
        for i in range(n):
            x = x0 + i * p
            objs.append(box('key', (x - k, y - k, 1.0), (x + k, y + k, 1.62), cap, bevel=0.22, segs=3))
        # (the long keys at the ends of the rows, where there is room for one)
        right, left = x0 + n * p - k, x0 - k - 0.23
        if 13.72 - right > 1.0:
            objs.append(box('keyw', (right, y - k, 1.0), (13.72, y + k, 1.62), mod, bevel=0.22, segs=3))
        if left + 13.72 > 1.0:
            objs.append(box('keyw', (-13.72, y - k, 1.0), (left, y + k, 1.62), mod, bevel=0.22, segs=3))
    for x0, x1, m in ((-12.7 - k, -9.2, mod), (-8.6, 6.2, cap), (6.8, 12.9 + k, mod)):
        objs.append(box('keyb', (x0, -4.3 - k, 1.0), (x1, -4.3 + k, 1.62), m, bevel=0.22, segs=3))
    mouse = sphere('mouse', 1.0, mat('mouse', '#f2f1ee', rough=0.28, coat=0.6), at=(0.0, 0.0, 0.0),
                   scale=(2.6, 4.3, 1.55), half=True)
    seam = box('seam', (-0.03, 0.2, 0.0), (0.03, 4.2, 1.52), mat('mseam', '#9a9893', rough=0.6))
    objs += put([mouse, seam], (9.5, -10.0, 0.0), (0.0, 0.0, -18.0), 1.15)
    return put(objs, rot=(0.0, 0.0, 32.0)), (2.0, 0.0, 1.0)


def printer():
    """A printer of pale grey, sheets standing in its back, a letter coming out of its front."""
    body = mat('prbody', '#e6e5e1', rough=0.4, coat=0.25)
    dark = mat('prdark', '#2b2c30', rough=0.45, coat=0.3)
    W, D, H = 22.0, 15.0, 8.5
    objs = [box('body', (-W / 2, -D / 2, 0.0), (W / 2, D / 2, H), body, bevel=0.9, segs=5),
            box('lid', (-W / 2 + 0.6, -D / 2 + 3.0, H - 0.05), (W / 2 - 0.6, D / 2 - 0.6, H + 0.35), body, bevel=0.3),
            box('slot', (-8.2, -D / 2 - 0.06, 2.6), (8.2, -D / 2 + 0.8, 3.4), dark, bevel=0.1),
            box('panel', (W / 2 - 6.0, -D / 2 + 0.6, H + 0.02), (W / 2 - 1.0, -D / 2 + 2.6, H + 0.12), dark, bevel=0.1),
            box('tray', (-7.8, -D / 2 - 5.5, 1.2), (7.8, -D / 2 + 0.2, 1.5), dark, bevel=0.1)]
    for i, col in enumerate(('#55ff86', '#ffb84d')):
        objs.append(cylinder('led', 0.18, 0.08, mat('led' + col, col, emission=srgb(col), strength=6.0),
                             at=(W / 2 - 5.2 + 1.0 * i, -D / 2 + 1.6, H + 0.15), verts=12))
    # the sheets waiting at the back, and the one coming out
    for i in range(3):
        s = box('sheet', (-7.4 + i * 0.1, 0.0, 0.0), (7.4 - i * 0.1, 0.05, 9.0), I.paper())
        put([s], (0.0, D / 2 - 2.4 + 0.12 * i, H - 0.4), (-16.0, 0.0, 0.0))
        objs.append(s)
    out = I.printed('prletter', 'page-letter')
    sh = flat_print('out', -7.3, -9.6, 7.3, 0.0, 0.0, out)
    under = box('outback', (-7.3, -9.6, -0.04), (7.3, 0.0, 0.0), I.paper())
    sh.rotation_euler = under.rotation_euler = (math.radians(8.0), 0.0, 0.0)
    sh.location = under.location = (0.0, -D / 2 + 0.1, 2.95)
    objs += [sh, under]
    return put(objs, rot=(0.0, 0.0, -14.0)), (0.0, 0.0, 5.0)


def swatches():
    """A fan of colour chips, each a strip of a hue from deep to pale, on a brass rivet."""
    hues = (('#b22b22', '#d4594c', '#e8968a', '#f5cfc8'), ('#c9711f', '#e09a4e', '#efc08b', '#f8e2c6'),
            ('#d1ad1d', '#e3c94d', '#efdd8c', '#f8efc8'), ('#2f8a45', '#5fae6c', '#98cd9f', '#d2ebd5'),
            ('#1f6fa8', '#4c96c8', '#8bbde0', '#cde3f2'), ('#5a3f93', '#8068b4', '#ad9ed3', '#dcd5ee'),
            ('#6e6b66', '#95928c', '#bdbab4', '#e3e1dc'))
    objs = []
    for i, cols in enumerate(hues):
        strip = [box('chipbase', (-1.6, -1.0, 0.0), (1.6, 15.0, 0.05), mat('chipwhite', '#f4f2ec', rough=0.6))]
        for j, c in enumerate(reversed(cols)):
            strip.append(box('chip', (-1.45, 1.4 + j * 3.3, 0.05), (1.45, 4.4 + j * 3.3, 0.055),
                             mat('chip' + c, c, rough=0.45, coat=0.2)))
        put(strip, (0.0, 0.0, 0.06 * i), (0.0, 0.0, 42.0 - 14.0 * i))
        objs += strip
    objs.append(cylinder('rivet', 0.55, 0.7, I.brass_mat(), at=(0.0, 0.0, 0.3), verts=32, bevel=0.15))
    return put(objs, (0.0, -6.0, 0.0)), (0.0, 0.0, 0.3)


# ---- personal --------------------------------------------------------------------------------

def keycap(picture, col):
    """A key of a keyboard, its top dished a little and its legend on it."""
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        top = v.co.z > 0
        s = 2.7 if top else 3.4
        v.co = Vector((v.co.x * s, v.co.y * s, 2.2 if top else 0.0))
    o = I.mesh_obj('keycap', bm, mat('kc' + col, col, rough=0.38, coat=0.3))
    md = o.modifiers.new('round', 'BEVEL')
    md.width = 0.3
    md.segments = 4
    legend = decal('legend', -1.25, -1.25, 1.25, 1.25, 2.21, picture, rough=0.35, top=True)
    return [o, legend]


def input_keys():
    """Keys of three scripts: a Latin letter and a hanzi behind, a kana before them."""
    objs = []
    for pic, at, turn in (('ct-key-a', (-2.1, 1.9, 0.0), 12.0), ('ct-key-han', (2.3, 2.3, 0.0), -10.0),
                          ('ct-key-kana', (0.2, -1.9, 0.0), 4.0)):
        objs += put(keycap(pic, '#2f3034'), at, (0.0, 0.0, turn))
    return objs, (0.0, 0.0, 1.0)


def palette():
    """A painter's palette of birch, its colours in dabs round it, a brush laid across it."""
    wood = I.fibres(mat('palwood', '#d2ab76', rough=0.45, coat=0.4), scale=6.0, strength=0.05,
                    stretch=(0.2, 1.0, 1.0), tint=srgb('#a87c48'), tint_k=1.0)
    pts = []
    for i in range(72):
        a = 2 * math.pi * i / 72
        r = 1.0 - 0.24 * math.exp(-((a - 3.6) ** 2) / 0.08)      # the notch for the thumb
        pts.append((8.0 * r * math.cos(a), 6.0 * r * math.sin(a)))
    slab = I.outline_slab('palette', pts, 0.45, wood, bevel=0.15)
    slab.rotation_euler = (math.radians(-90.0), 0.0, 0.0)
    slab.location = (0.0, 0.0, 0.45)
    objs = [slab]
    for (x, y), c in zip(((-4.8, 2.6), (-1.6, 3.9), (1.9, 3.9), (4.9, 2.4), (5.6, -1.0), (3.4, -3.6)),
                         ('#f4f2ec', '#e8c133', '#c93b2c', '#2f64a8', '#3d8b47', '#2a2624')):
        objs.append(sphere('dab', 0.9, mat('paint' + c, c, rough=0.18, coat=0.7), at=(x, y, 0.5),
                           scale=(1.15, 1.0, 0.42)))
    brush = [cylinder('handle', 0.3, 10.0, mat('brushred', '#9c2a22', rough=0.25, coat=0.8), at=(0.0, 5.6, 0.0),
                      r2=0.5, axis='Y', verts=24),
             cylinder('ferrule', 0.52, 1.8, steel('ferrule', 0.2), at=(0.0, -0.2, 0.0), axis='Y', verts=24),
             cylinder('hair', 0.5, 2.0, mat('bristle', '#c9a06a', rough=0.7), at=(0.0, -2.0, 0.0), r2=0.12,
                      axis='Y', verts=24),
             sphere('tip', 0.32, mat('paint#2f64a8', '#2f64a8', rough=0.18, coat=0.7), at=(0.0, -2.9, 0.0),
                    scale=(1.0, 1.4, 1.0))]
    objs += put(brush, (-0.6, -0.8, 1.3), (0.0, -6.0, -38.0))
    return objs, (0.0, 0.0, 0.5)


def id_card():
    """An identity card standing in a block of walnut: a photograph of somebody, writing beside it, a
    clip of steel at its top."""
    face = I.printed('idcard', 'ct-card', base='#f7f6f2')
    card = I.outline_slab('card', I.rounded_rect(-4.3, 0.0, 4.3, 5.4, 0.35), 0.08, face, uv=True)
    clip = box('clip', (-0.7, -0.05, 5.25), (0.7, 0.14, 5.95), steel('clip', 0.2), bevel=0.08)
    loop = ring('loop', 0.55, 0.0, 0.12, steel('clip', 0.2), n=48)
    loop.rotation_euler = (math.radians(90.0), 0.0, 0.0)
    loop.location = (0.0, 0.05, 6.35)
    put([card, clip, loop], (0.0, 0.0, 0.9), (-10.0, 0.0, 0.0))
    block = box('block', (-3.4, -0.9, 0.0), (3.4, 1.1, 1.0), I.walnut(), bevel=0.15)
    return put([card, clip, loop, block, bounds((-4.4, -1.0, 0.0), (4.4, 1.2, 7.1))], rot=(0.0, 0.0, -8.0)), \
        (0.0, 0.0, 3.5)


def defaults():
    """A walnut tray of what the default programs open: a letter, a globe of the web, a terminal."""
    wal = I.walnut()
    objs = [box('tray', (-9.0, -4.0, 0.0), (9.0, 4.0, 0.5), wal, bevel=0.2)]
    for lo, hi in (((-9.0, -4.0, 0.5), (9.0, -3.5, 1.6)), ((-9.0, 3.5, 0.5), (9.0, 4.0, 1.6)),
                   ((-9.0, -3.5, 0.5), (-8.5, 3.5, 1.6)), ((8.5, -3.5, 0.5), (9.0, 3.5, 1.6))):
        objs.append(box('wall', lo, hi, wal, bevel=0.12))
    env = mat('envelope', '#efe6d2', rough=0.8)
    letter = [box('env', (-3.6, -0.1, 0.0), (3.6, 0.1, 4.8), env, bevel=0.05),
              I.outline_slab('flap', [(-3.6, 4.8), (0.0, 2.2), (3.6, 4.8)], 0.04, env),
              cylinder('seal', 0.55, 0.18, mat('wax', '#a3201b', rough=0.32, coat=0.4), at=(0.0, -0.22, 2.3),
                       axis='Y', verts=32, bevel=0.06)]
    letter[1].location = (0.0, -0.14, 0.0)
    objs += put(letter, (-5.2, 1.2, 0.5), (-12.0, 0.0, 14.0), 1.05)
    gl, _ = I.globe()
    objs += put(gl, (0.2, -0.6, 0.5), (0.0, 0.0, 0.0), 0.56)
    tm, _ = I.terminal()
    objs += put(tm, (5.4, 1.0, 0.5), (0.0, 0.0, -14.0), 0.52)
    return objs, (0.0, 0.0, 3.0)


# ---- system ----------------------------------------------------------------------------------

def key(metal, head=None):
    """A key lying on the table, its bow toward the origin: the bow a ring (or in rubber), its
    shoulder, its blade cut along one edge."""
    objs = [ring('bow', 1.25, 0.32, 0.55, metal, n=48)]
    if head:
        objs.append(cylinder('rubber', 1.9, 0.62, mat('rubber' + head, head, rough=0.55), at=(0.0, 0.0, 0.3),
                             verts=48, bevel=0.2))
    objs.append(box('shoulder', (1.4, -0.75, 0.0), (2.4, 0.75, 0.5), metal, bevel=0.08))
    objs.append(box('blade', (2.3, -0.55, 0.04), (8.2, 0.55, 0.6), metal, bevel=0.08))
    for i, d in enumerate((0.25, 0.4, 0.2, 0.45, 0.3)):
        x = 3.4 + i * 0.95
        objs.append(box('bit', (x, -0.55 - d * 1.3, 0.04), (x + 0.7, -0.55, 0.6), metal, bevel=0.04))
    objs.append(bounds((-1.7, -1.7, 0.0), (8.2, 1.7, 0.8)))
    return objs


def keyring():
    """A ring of keys: one of brass, one of steel, one with a head of red rubber."""
    br, st = I.brass_mat(), steel('keysteel', 0.18)
    Rk = 2.6
    objs = [ring('keyring', Rk, 0.6, 0.22, st, n=96)]
    for i, (metal, head, ang) in enumerate(((br, None, 215.0), (st, None, 262.0), (br, '#b8322a', 309.0))):
        k = key(metal, head)
        a = math.radians(ang)
        put(k, (Rk * math.cos(a), Rk * math.sin(a), 0.45 * i), (0.0, 0.0, ang))
        objs += k
    return put(objs, rot=(0.0, 0.0, 20.0)), (0.0, 0.0, 0.4)


def strongbox():
    """A strongbox of green enamel: its door with a brass dial and a steel handle, its hinges."""
    paint = mat('safe', '#2f4b3f', rough=0.3, coat=0.6, metallic=0.15)
    door_m = mat('safedoor', '#365646', rough=0.3, coat=0.6, metallic=0.15)
    br, st = I.brass_mat(), steel('safesteel', 0.22)
    W, D, H = 12.0, 11.0, 11.5
    y = -D / 2
    objs = [box('safe', (-W / 2, -D / 2, 0.6), (W / 2, D / 2, H), paint, bevel=0.6, segs=5),
            box('door', (-W / 2 + 0.9, y - 0.3, 1.5), (W / 2 - 0.9, y + 0.1, H - 0.9), door_m, bevel=0.25, segs=4),
            cylinder('dial', 1.7, 0.6, br, at=(-1.4, y - 0.6, 6.4), axis='Y', verts=96, bevel=0.12),
            cylinder('knob', 0.7, 0.5, br, at=(-1.4, y - 1.1, 6.4), axis='Y', verts=48, bevel=0.15),
            cylinder('hub', 0.55, 0.6, st, at=(2.9, y - 0.6, 6.4), axis='Y', verts=32, bevel=0.1),
            box('plate', (-2.4, y - 0.34, 9.0), (1.6, y - 0.28, 10.0), br, bevel=0.05)]
    arm = box('handle', (-0.25, -0.25, -2.6), (0.25, 0.25, 0.0), st, bevel=0.1)
    arm.location = (2.9, y - 0.95, 6.4)
    arm.rotation_euler = (0.0, math.radians(-35.0), 0.0)
    objs.append(arm)
    for k in range(24):
        a = 2 * math.pi * k / 24
        objs.append(box('tick', (-0.05, -0.04, 0.0), (0.05, 0.04, 0.32 if k % 6 else 0.5), mat('tickblack', '#1d1a16')))
        objs[-1].location = (-1.4 + 1.2 * math.sin(a), y - 0.92, 6.4 + 1.2 * math.cos(a))
        objs[-1].rotation_euler = (0.0, a, 0.0)
    for z in (2.6, 8.8):
        objs.append(cylinder('hinge', 0.35, 1.8, st, at=(-W / 2 + 0.6, y - 0.1, z), verts=24, bevel=0.06))
    for x in (-W / 2 + 1.2, W / 2 - 1.2):
        for yy in (-D / 2 + 1.2, D / 2 - 1.2):
            objs.append(box('foot', (x - 0.6, yy - 0.6, 0.0), (x + 0.6, yy + 0.6, 0.6), mat('safefoot', '#1a1a1a')))
    return put(objs, rot=(0.0, 0.0, -18.0)), (0.0, 0.0, 6.0)


def oscilloscope():
    """An oscilloscope in a walnut case: its round screen green and lit behind a ring of brass, two
    knobs below it."""
    wal, br = I.walnut(), I.brass_mat()
    W, D, H = 13.0, 9.0, 12.5
    y = -D / 2
    objs = [box('case', (-W / 2, -D / 2, 0.0), (W / 2, D / 2, H), wal, bevel=0.4, segs=4),
            box('panel', (-W / 2 + 0.6, y - 0.08, 0.6), (W / 2 - 0.6, y + 0.2, H - 0.6),
                mat('scpanel', '#1c1c1e', rough=0.45), bevel=0.2),
            decal('trace', -4.2, 2.8, 4.2, 11.2, y - 0.14, 'ct-scope', emit=2.4, rough=0.08, glossy=1.0)]
    rg = ring('bezel', 4.35, 0.0, 0.42, br, n=96)
    rg.rotation_euler = (math.radians(90.0), 0.0, 0.0)
    rg.location = (0.0, y - 0.32, 7.0)
    objs.append(rg)
    for x in (-4.4, 4.4):
        objs.append(cylinder('knob', 0.75, 0.8, br, at=(x, y - 0.4, 1.7), axis='Y', verts=48, bevel=0.15))
    objs.append(cylinder('lamp', 0.22, 0.1, mat('led#ffb84d', '#ffb84d', emission=srgb('#ffb84d'), strength=6.0),
                         at=(0.0, y - 0.12, 1.7), axis='Y', verts=16))
    return put(objs, rot=(0.0, 0.0, -14.0)), (0.0, 0.0, 6.0)


def wedge(name, r, h, a0, a1, m, n=40):
    bm = bmesh.new()
    c0, c1 = bm.verts.new((0.0, 0.0, 0.0)), bm.verts.new((0.0, 0.0, h))
    lo, hi = [], []
    for i in range(n + 1):
        a = math.radians(a0 + (a1 - a0) * i / n)
        lo.append(bm.verts.new((r * math.cos(a), r * math.sin(a), 0.0)))
        hi.append(bm.verts.new((r * math.cos(a), r * math.sin(a), h)))
    for i in range(n):
        bm.faces.new((c1, hi[i], hi[i + 1]))
        bm.faces.new((c0, lo[i + 1], lo[i]))
        bm.faces.new((lo[i], lo[i + 1], hi[i + 1], hi[i]))
    bm.faces.new((c0, lo[0], hi[0], c1))
    bm.faces.new((c0, c1, hi[n], lo[n]))
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    o = I.mesh_obj(name, bm, m)
    md = o.modifiers.new('round', 'BEVEL')
    md.width = 0.12
    md.segments = 3
    md.limit_method = 'ANGLE'
    return o


def pie():
    """What fills a disk, as a pie of glossy plastic, one slice of it drawn out."""
    a = 90.0
    objs = []
    for i, (share, col) in enumerate(((0.44, '#1f5fae'), (0.23, '#3c9a3a'), (0.19, '#ef9a1a'), (0.14, '#cf4532'))):
        a1 = a - share * 360.0
        w = wedge('slice', 7.0, 1.5, a1, a, mat('pie' + col, col, rough=0.2, coat=0.7))
        if i == 2:
            mid = math.radians((a + a1) / 2.0)
            w.location = (1.1 * math.cos(mid), 1.1 * math.sin(mid), 0.0)
        objs.append(w)
        a = a1
    return objs, (0.0, 0.0, 0.75)


def processor():
    """A processor: its board of green with the gold of its parts, its lid of brushed aluminium."""
    pcb = mat('pcb', '#1f5a32', rough=0.35, coat=0.7)
    gold = mat('pcbgold', '#d8b34f', metallic=1.0, rough=0.2)
    alu = I.brushed(mat('ihs', '#cfd1d5', metallic=1.0, rough=0.2, aniso=0.6))
    objs = [box('board', (-5.0, -5.0, 0.0), (5.0, 5.0, 0.38), pcb, bevel=0.06),
            box('lid', (-3.5, -3.5, 0.38), (3.5, 3.5, 0.95), alu, bevel=0.3, segs=4),
            box('lidfoot', (-3.8, -3.8, 0.38), (3.8, 3.8, 0.5), alu, bevel=0.06)]
    for k in range(14):
        t = -4.3 + k * 0.66
        for (x0, y0, x1, y1) in ((t, -4.82, t + 0.3, -4.45), (t, 4.45, t + 0.3, 4.82),
                                 (-4.82, t, -4.45, t + 0.3), (4.45, t, 4.82, t + 0.3)):
            objs.append(box('pad', (x0, y0, 0.38), (x1, y1, 0.40), gold))
    for x, y in ((-4.2, -3.0), (-4.2, -1.8), (4.2, 2.2), (4.2, 3.2), (2.0, -4.2), (-1.4, 4.2)):
        objs.append(box('cap', (x - 0.22, y - 0.12, 0.38), (x + 0.22, y + 0.12, 0.56),
                        mat('capbrown', '#8a6a42', rough=0.5)))
    tri = I.outline_slab('mark', [(-4.7, -4.7), (-3.9, -4.7), (-4.7, -3.9)], 0.02, gold)
    tri.rotation_euler = (math.radians(-90.0), 0.0, 0.0)
    tri.location = (0.0, 0.0, 0.40)
    objs.append(tri)
    return put(objs, rot=(0.0, 0.0, 38.0)), (0.0, 0.0, 0.5)


def stopwatch():
    """A stopwatch of chrome: its dial under a crystal, the red hand at twelve seconds, its crown and
    loop above, its pusher."""
    chrome = mat('chrome', '#dcdee2', metallic=1.0, rough=0.07)
    R, D, cz = 5.0, 1.8, 6.0
    objs = [cylinder('case', R, D, chrome, at=(0.0, -D / 2, cz), axis='Y', verts=96, bevel=0.55),
            decal('dial', -R + 0.55, cz - R + 0.55, R - 0.55, cz + R - 0.55, -D - 0.06, 'ct-stopwatch', rough=0.35),
            sphere('crystal', R - 0.5, glass('crystal'), at=(0.0, -D - 0.08, cz), scale=(1.0, 1.0, 0.07), half=True,
                   u=64, v=32)]
    objs[-1].rotation_euler = (math.radians(90.0), 0.0, 0.0)
    rg = ring('bezel', R - 0.3, 0.0, 0.3, chrome, n=96)
    rg.rotation_euler = (math.radians(90.0), 0.0, 0.0)
    rg.location = (0.0, -D - 0.05, cz)
    objs.append(rg)
    hand = box('hand', (-0.08, -0.03, -0.9), (0.08, 0.03, R - 0.9), mat('handred', '#c0281c', rough=0.3))
    hand.location = (0.0, -D - 0.12, cz)
    hand.rotation_euler = (0.0, math.radians(72.0), 0.0)
    objs.append(hand)
    objs.append(cylinder('pin', 0.22, 0.1, chrome, at=(0.0, -D - 0.16, cz), axis='Y', verts=24))
    objs.append(cylinder('stem', 0.45, 0.9, chrome, at=(0.0, -D / 2, cz + R + 0.35), verts=32))
    objs.append(cylinder('crown', 0.75, 0.9, chrome, at=(0.0, -D / 2, cz + R + 1.1), verts=48, bevel=0.15))
    lp = ring('loop', 1.15, 0.0, 0.22, chrome, n=64)
    lp.rotation_euler = (math.radians(90.0), 0.0, 0.0)
    lp.location = (0.0, -D / 2, cz + R + 2.6)
    objs.append(lp)
    push = cylinder('pusher', 0.45, 1.0, chrome, verts=32, bevel=0.1)
    push.rotation_euler = (0.0, math.radians(40.0), 0.0)
    push.location = (R * math.sin(math.radians(40.0)) * 1.08, -D / 2, cz + R * math.cos(math.radians(40.0)) * 1.08)
    objs.append(push)
    objs.append(bounds((-R, -D - 0.2, cz - R), (R, 0.0, cz + R + 3.8)))
    return objs, (0.0, 0.0, cz)


# ---- the list: the contents' key, how it is made and how it is looked at -----------------------

FRONT, ABOVE = I.FRONT, I.ABOVE
TOP = (0.0, 0.55, -0.83)

CONTENTS = {
    'wifi': (router, (0.18, 1.0, -0.34)),
    'bluetooth': (headphones, (0.0, 1.0, -0.2)),
    'displays': (monitor, (-0.12, 1.0, -0.2)),
    'size': (magnifier, (0.0, 0.62, -0.78)),
    'screen': (padlock, (0.0, 1.0, -0.22)),
    'sound': (speaker, (0.0, 1.0, -0.2)),
    'keyboard': (keyboard_mouse, (0.0, 0.5, -0.87)),
    'printers': (printer, (0.12, 1.0, -0.42)),
    'disks': (lambda: I.drive(False), ABOVE),
    'colour': (swatches, TOP),
    'windows': (I.little_desk, (0.30, 0.9, -0.42)),
    'language': (I.globe, (0.0, 1.0, -0.20)),
    'input': (input_keys, (0.0, 0.66, -0.75)),
    'look': (palette, TOP),
    'face': (id_card, (-0.1, 1.0, -0.25)),
    'defaults': (defaults, (0.0, 1.0, -0.26)),
    'time': (lambda: (I.alarm_clock(), (0.0, 0.0, 5.5)), FRONT),
    'users': (lambda: (I.peg_people(), (0.0, 0.0, 5.0)), FRONT),
    'keys': (keyring, TOP),
    'software': (I.carton, (0.25, 0.9, -0.42)),
    'backups': (strongbox, (0.0, 1.0, -0.24)),
    'tasks': (oscilloscope, (0.0, 1.0, -0.18)),
    'usage': (pie, (0.0, 0.75, -0.66)),
    'about': (processor, (0.0, 0.62, -0.78)),
    'index': (stopwatch, FRONT),
}


def main():
    os.makedirs(I.OUT, exist_ok=True)
    I.render_settings()
    for name, (make, eye) in CONTENTS.items():
        if I.ONLY and name not in I.ONLY:
            continue
        I.clear()
        I.world()
        objs, centre = make()
        cam, (lo, hi) = I.frame(eye, objs, fill=0.84, low=0.04)
        I.studio(((lo + hi) * 0.5)[:], max(hi - lo))
        I.SCENE.render.filepath = os.path.join(I.OUT, name + '.png')
        bpy.ops.render.render(write_still=True)
        print('CONTENTS', name, I.SCENE.render.filepath)


main()
