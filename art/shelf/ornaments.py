"""Things to stand on the bookcase's lower board (2026-12-13): a pot plant, a photo frame and an hourglass, each alone on a clear ground, seen from about
as high as the bookcase's eye sees the lower board, in the lamp's warm light from up on the left.
draw.c stands them where the blueprint puts them (desk_draw_shelf_ornaments), and puts the photo in
the frame.

    blender -b --factory-startup -P art/shelf/ornaments.py -- OUTDIR [--samples N] [--device OPTIX]

writes into OUTDIR: orn-plant.png, orn-frame.png, orn-hourglass.png and orn-meta.json (for each, its
size, where its foot's middle is, how wide it is in room units at its foot, and for the frame where
the photo's corners are). Room units are the desk's (3.85 cm); made in metres (R()).
"""

import json
import math
import os
import sys

import bmesh
import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector

ARGV = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(ARGV[0]) if ARGV and not ARGV[0].startswith('--') else os.path.abspath('.')


def arg(name, default):
    return ARGV[ARGV.index(name) + 1] if name in ARGV else default


SAMPLES = int(arg('--samples', '128'))
DEVICE = arg('--device', 'CPU').upper()
UNIT = 0.0385
ELEV = math.radians(float(arg('--elev', '40')))   # how far down onto it the eye looks (as the bookcase's eye at the lower board)
SCENE = bpy.context.scene
COLL = SCENE.collection


def R(x, y, z):
    """room (x right, y up, z towards the eye) to Blender's metres"""
    return Vector((x * UNIT, -z * UNIT, y * UNIT))


def clear():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for me in list(bpy.data.meshes):
        bpy.data.meshes.remove(me)
    for li in list(bpy.data.lights):
        bpy.data.lights.remove(li)
    for ca in list(bpy.data.cameras):
        bpy.data.cameras.remove(ca)


def mat(name, base, rough=0.5, metal=0.0, coat=0.0, trans=0.0, ior=1.45, sss=0.0):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*base, 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    b.inputs['Coat Weight'].default_value = coat
    b.inputs['Transmission Weight'].default_value = trans
    b.inputs['IOR'].default_value = ior
    if sss:
        b.inputs['Subsurface Weight'].default_value = sss
    return m


def wood(name, dark, light, scale=1.0):
    m = mat(name, light, rough=0.45, coat=0.3)
    t = m.node_tree
    n = t.nodes
    tc = n.new('ShaderNodeTexCoord')
    wv = n.new('ShaderNodeTexWave')
    wv.inputs['Scale'].default_value = 3.0 * scale
    wv.inputs['Distortion'].default_value = 6.0
    t.links.new(tc.outputs['Object'], wv.inputs['Vector'])
    ramp = n.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].color = (*dark, 1)
    ramp.color_ramp.elements[1].color = (*light, 1)
    t.links.new(wv.outputs['Fac'], ramp.inputs['Fac'])
    t.links.new(ramp.outputs['Color'], n['Principled BSDF'].inputs['Base Color'])
    return m


def obj(name, bm, material, smooth=False, bevel=0.0):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    COLL.objects.link(o)
    me.materials.append(material)
    if smooth:
        me.shade_smooth()
    if bevel > 0:
        bv = o.modifiers.new('bevel', 'BEVEL')
        bv.width = bevel * UNIT
        bv.segments = 3
        bv.limit_method = 'ANGLE'
    return o


def cone(name, centre, r0, r1, h, material, seg=48, smooth=True):
    """upright, its foot at centre (room units)"""
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=seg, radius1=r0 * UNIT, radius2=r1 * UNIT,
                          depth=h * UNIT)
    for v in bm.verts:
        v.co += R(*centre) + Vector((0, 0, h * UNIT / 2))
    return obj(name, bm, material, smooth=smooth)


def box(name, lo, hi, material, bevel=0.0):
    a, b = R(*lo), R(*hi)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    c = (a + b) / 2
    sz = Vector((abs(b.x - a.x), abs(b.y - a.y), abs(b.z - a.z)))
    for v in bm.verts:
        v.co = Vector((v.co.x * sz.x, v.co.y * sz.y, v.co.z * sz.z)) + c
    return obj(name, bm, material, bevel=bevel)


def sphere(name, centre, r, material, sx=1.0, sy=1.0, sz=1.0, seg=32):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=seg // 2, radius=r * UNIT)
    for v in bm.verts:
        v.co = Vector((v.co.x * sx, v.co.y * sz, v.co.z * sy)) + R(*centre)
    return obj(name, bm, material, smooth=True)


# ---------------------------------------------------------------- the three

def plant():
    """a terracotta pot, its soil, and a pothos's heart-shaped leaves falling over its rim"""
    pot = mat('terracotta', (0.42, 0.18, 0.09), rough=0.75)
    rim = mat('terracotta-rim', (0.46, 0.20, 0.10), rough=0.7)
    soil = mat('soil', (0.05, 0.035, 0.025), rough=0.95)
    leaf = mat('leaf', (0.06, 0.20, 0.05), rough=0.42, coat=0.25, sss=0.05)
    leaf2 = mat('leaf2', (0.10, 0.27, 0.07), rough=0.40, coat=0.25, sss=0.05)
    cone('pot', (0, 0, 0), 1.05, 1.45, 2.3, pot)
    cone('pot-rim', (0, 2.1, 0), 1.55, 1.55, 0.45, rim)
    cone('soil', (0, 2.25, 0), 1.38, 1.38, 0.12, soil)
    import random
    rnd = random.Random(7)
    for i in range(26):
        a = i / 26.0 * 2 * math.pi + rnd.uniform(-0.2, 0.2)
        out = rnd.uniform(0.3, 2.4)
        up = rnd.uniform(2.6, 5.2) - max(0.0, out - 1.6) * 1.2
        c = (math.cos(a) * out, up, math.sin(a) * out * 0.8)
        s = rnd.uniform(0.55, 0.85)
        o = sphere('leaf%d' % i, c, s, leaf if i % 3 else leaf2, sx=1.0, sy=0.22, sz=1.35, seg=16)
        o.rotation_euler = (rnd.uniform(-0.6, 0.6), rnd.uniform(-0.5, 0.5), a + math.pi / 2)
    return {'w': 4.6, 'h': 5.8}


def frame():
    """a photo frame of walnut standing on its strut, a print in it (a placeholder: draw.c puts the
    photo there), turned a little to the room"""
    wal = wood('frame-walnut', (0.06, 0.03, 0.015), (0.16, 0.09, 0.045), scale=2.0)
    mount = mat('mount', (0.78, 0.75, 0.68), rough=0.8)
    pic = mat('print', (0.55, 0.55, 0.55), rough=0.35, coat=0.6)
    W, H, T, B = 3.6, 4.6, 0.30, 0.42
    lean = math.radians(12)
    parts = []
    # the frame's four sides, the mount, the print: in its own frame then tipped back
    pivot = bpy.data.objects.new('frame-pivot', None)
    COLL.objects.link(pivot)
    pivot.location = R(0, 0, 0)
    pivot.rotation_euler = (lean, 0, math.radians(-8))
    for lo, hi in (((-W / 2, 0, -T / 2), (W / 2, B, T / 2)), ((-W / 2, H - B, -T / 2), (W / 2, H, T / 2)),
                   ((-W / 2, 0, -T / 2), (-W / 2 + B, H, T / 2)), ((W / 2 - B, 0, -T / 2), (W / 2, H, T / 2))):
        o = box('frame-side', lo, hi, wal, bevel=0.05)
        o.parent = pivot
        parts.append(o)
    o = box('mount', (-W / 2 + B, B, -0.02), (W / 2 - B, H - B, 0.02), mount)
    o.parent = pivot
    m = 0.32
    corners = [(-W / 2 + B + m, H - B - m, 0.035), (W / 2 - B - m, H - B - m, 0.035),
               (W / 2 - B - m, B + m, 0.035), (-W / 2 + B + m, B + m, 0.035)]
    o = box('print', (-W / 2 + B + m, B + m, 0.02), (W / 2 - B - m, H - B - m, 0.03), pic)
    o.parent = pivot
    # its strut behind
    o = box('strut', (-0.25, 0.2, -1.6), (0.25, H * 0.6, -T / 2), wal)
    o.parent = pivot
    o.rotation_euler = (-0.5, 0, 0)
    return {'w': 4.0, 'h': 4.8, 'photo': corners, 'pivot': pivot}


def hourglass():
    """an hourglass in a turned walnut frame, the sand run down"""
    wal = wood('glass-walnut', (0.07, 0.035, 0.016), (0.20, 0.11, 0.05), scale=2.5)
    glass = mat('glass', (1.0, 1.0, 1.0), rough=0.02, trans=1.0, ior=1.5)
    sand = mat('sand', (0.62, 0.45, 0.25), rough=0.9)
    cone('hg-foot', (0, 0, 0), 1.25, 1.25, 0.32, wal)
    cone('hg-head', (0, 4.6, 0), 1.25, 1.25, 0.32, wal)
    for i in range(3):
        a = i * 2 * math.pi / 3 + 0.4
        cone('hg-post%d' % i, (math.cos(a) * 1.0, 0.3, math.sin(a) * 1.0), 0.12, 0.12, 4.3, wal, seg=16)
    sphere('hg-low', (0, 1.35, 0), 0.92, glass, sy=1.15, seg=48)
    sphere('hg-high', (0, 3.6, 0), 0.92, glass, sy=1.15, seg=48)
    cone('hg-neck', (0, 2.35, 0), 0.18, 0.18, 0.3, glass, seg=24)
    # the sand: a heap in the lower bulb
    cone('hg-sand', (0, 0.45, 0), 0.82, 0.05, 1.0, sand, seg=48)
    return {'w': 2.6, 'h': 4.95}


# ---------------------------------------------------------------- light, eye, render

def scene_for(kind):
    clear()
    made = {'plant': plant, 'frame': frame, 'hourglass': hourglass}[kind]()
    w, h = made['w'], made['h']
    # the lamp, warm, up on the left and in front; a cool fill from the right; the bookcase's dim
    for name, at, size, power, colour in (('key', (-18.0, 22.0, 20.0), 10.0, 42.0, (1.0, 0.84, 0.62)),
                                          ('fill', (20.0, 6.0, 16.0), 16.0, 9.0, (0.72, 0.78, 0.95))):
        li = bpy.data.lights.new(name, 'AREA')
        li.energy = power
        li.color = colour
        li.size = size * UNIT
        o = bpy.data.objects.new(name, li)
        COLL.objects.link(o)
        o.location = R(*at)
        o.rotation_euler = (R(0, h * 0.5, 0) - R(*at)).to_track_quat('-Z', 'Y').to_euler()
    world = bpy.data.worlds.new('bookcase')
    SCENE.world = world
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs['Color'].default_value = (0.04, 0.03, 0.022, 1)
    # the eye, from in front and above, looking down at ELEV; orthographic, framing it with room round
    cd = bpy.data.cameras.new('eye')
    cd.type = 'ORTHO'
    span = max(w, h) * 1.35
    cd.ortho_scale = span * UNIT
    eye = bpy.data.objects.new('eye', cd)
    COLL.objects.link(eye)
    d = 60.0
    mid = (0.0, h * 0.5, 0.0)
    eye.location = R(mid[0], mid[1] + d * math.sin(ELEV), mid[2] + d * math.cos(ELEV))
    eye.rotation_euler = (R(*mid) - eye.location / UNIT * UNIT).to_track_quat('-Z', 'Y').to_euler()
    eye.rotation_euler = (R(*mid) - eye.location).to_track_quat('-Z', 'Y').to_euler()
    SCENE.camera = eye
    r = SCENE.render
    r.engine = 'CYCLES'
    px = 640
    r.resolution_x = r.resolution_y = px
    r.film_transparent = True
    r.image_settings.color_mode = 'RGBA'
    cy = SCENE.cycles
    cy.samples = SAMPLES
    cy.use_denoising = True
    if DEVICE != 'CPU':
        pr = bpy.context.preferences.addons['cycles'].preferences
        pr.compute_device_type = DEVICE
        pr.get_devices()
        for dv in pr.devices:
            dv.use = dv.type == DEVICE
        cy.device = 'GPU'
        print('ornaments.py: rendering on', ', '.join(dv.name for dv in pr.devices if dv.use))
    SCENE.view_settings.view_transform = 'AgX'
    SCENE.view_settings.look = 'AgX - Medium High Contrast'
    bpy.context.view_layer.update()

    def at(p):
        v = world_to_camera_view(SCENE, eye, p if isinstance(p, Vector) else R(*p))
        return [round(v.x * px, 2), round((1.0 - v.y) * px, 2)]
    meta = {'size': [px, px], 'foot': at((0, 0, 0)), 'foot_l': at((-w / 2, 0, 0)), 'foot_r': at((w / 2, 0, 0)),
            'w': w, 'h': h, 'elev_deg': math.degrees(ELEV)}
    if kind == 'frame':
        pv = made['pivot']
        bpy.context.view_layer.update()
        meta['photo'] = [at(pv.matrix_world @ R(*c)) for c in made['photo']]
    r.filepath = os.path.join(OUT, 'orn-%s.png' % kind)
    bpy.ops.render.render(write_still=True)
    print('ornaments.py: wrote orn-%s.png' % kind)
    return meta


def main():
    os.makedirs(OUT, exist_ok=True)
    meta = {k: scene_for(k) for k in ('plant', 'frame', 'hourglass')}
    with open(os.path.join(OUT, 'orn-meta.json'), 'w') as f:
        json.dump(meta, f, indent=1)
    print('ornaments.py: wrote orn-meta.json')


main()
