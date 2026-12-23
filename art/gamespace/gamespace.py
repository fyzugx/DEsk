"""The game space: the wall to the right of the desk, as it is seen when the
eye at the bookcase turns to it (2026-12-11: a TV in the middle, a
low bookcase under it with the games standing in it like packages, a
console beside the TV; a clock on the wall). Rendered once, for draw.c to
lay over the screen and to put what changes on: the cases' spines, the
hands of the clock, the console's light, what the TV shows.

    blender -b --factory-startup -P art/gamespace/gamespace.py -- OUTDIR
        [--samples N] [--width W] [--only base,cases,turned,near,case,meta,signs] [--looks flat,tube,cabinet]
        [--device OPTIX]

writes into OUTDIR, for each TV look (flat, tube, cabinet: --looks):
  gs-base-LOOK.png the wall, the board for that TV with its bays empty,
                     the TV, the console, the clock without hands, the stand
                     with a blank cover (matte), what lives there (the remote,
                     the pad, the leads to the socket)
  gs-stand-matte-LOOK.png, gs-stand-shine-LOOK.png
                     the stand's cover alone, matte and shiny: its shine is
                     the one less the other (2026-12-15)
  gs-cases-LOOK.png the bays with a blank case in every place (matte),
                     only the box of the bays
  gs-cases-shine-LOOK.png the same shiny
  gs-cases-even-LOOK.png, gs-cases-odd-LOOK.png
                     a case in every other place: each case's sides
  gs-turned-J-LOOK.png, gs-turned-shine-J-LOOK.png
                     a blank case turned to show its cover where draw.c
                     turns the first (J 0) or the next (J 1) of a row, in
                     every row, alone: the room only catching its shadow
                     (transparent), matte and shiny; the bays' box
  gs-near-LOOK.png the console up close (the eye gone up to it)
and once:
  gs-case.png a case open, face on, alone (transparent), its disc
                     out: a blank card on the left, the hub on the right;
                     the plastic matte (gs-case-shine.png shiny)
  gs-disc.png the disc on its hub alone, the case only catching its
                     shadow, its label blank and matte (gs-disc-shine.png
                     shiny); cut to its box
  gs-meta.json the cameras, and where everything that changes is in the
                     pictures (pixels from the top left)
and with --only signs (2026-12-13), the boards draw.c paints words on:
  gs-sign-wall.png the board back to ALL APPS hung on the wall left of the
                     TV, as the wall's eye sees it: only it (cut to its box)
  gs-sign-games.png the same board pointing the other way, face on, for the
                     bookcase's way to the game space
  gs-board.png the board leant in a bay to put a game in, face on,
                     evenly lit (draw.c lights it where it stands)
  gs-signs.json where their nails, painted panels and boxes are

What is dyed by draw.c with MULTIPLY (the cases, the stand's cover, the open
case's plastic, the disc's label) is rendered matte, and its shine on its own
(the shiny render less the matte one: cut.py), to be added back over the dye
-- a dark case keeps the white glint of its plastic (2026-12-15; the room
made more real at the same time: the wall's paint, the walnut worn and
dusty, the TV's glass with the room in it, the clock's numbers, the leads).

art/gamespace/cut.py then cuts the TVs and the bays out of their pictures
for draw.c (gamespace.h and the PNGs it names).

The wall is the right wall, where the lock screen's room has it
(lk_room_build: 60 units out). The eye stands square in front of it, level,
about as high as a seat (2026-12-12): draw.c cuts what a screen shows off the middle of the
picture (a shifted lens, so what stands up stays upright), and walks the
eye there from the bookcase's as it turns. Room units (3.85 cm; the desk
top at y = 0, the floor at -19, x right, z towards the eye); made in metres
in Blender (R()). Made with Blender 4.5. --device OPTIX (or CUDA, HIP...)
renders on that GPU instead of the processor, the same scene and samples.
"""

import json
import math
import os
import random
import sys

import bmesh
import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Euler, Vector

ARGV = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(ARGV[0]) if ARGV and not ARGV[0].startswith('--') else os.path.abspath('.')


def arg(name, default):
    return ARGV[ARGV.index(name) + 1] if name in ARGV else default


SAMPLES = int(arg('--samples', '96'))
WIDTH = int(arg('--width', '2560'))
# (lists by commas, or by + where commas would be taken apart: cmd.exe on the host)
ONLY = arg('--only', 'base,cases,turned,near,case,meta').replace('+', ',').split(',')
DEVICE = arg('--device', 'CPU').upper()
SHINE = True                   # (shine(): the dyed materials shiny or not, for the render at hand)

UNIT = 0.0385                  # metres to a room unit
CZ = 20.0                      # the middle of what is on the wall, along it
EYE_Y = 6.0                    # about as high as the eye of someone sat down
EYE = (49.1 - 64.0, EYE_Y, CZ)  # square to the wall, 64 from the bookcase's front
LOOK_AT = (60.0, EYE_Y, CZ)    # level: straight at the wall
FOV_X = 1.25                   # the picture: its width and height at a unit away
FOV_Y = 0.86                   # (more below the eye than above it)
FOV_X_VIEW = 0.95              # what a 16:10 screen shows of it (draw.c)
WALL_X = 60.0
FLOOR = -19.0
BACK_Z = -26.83
FRONT_Z = 58.2


def R(x, y, z):
    """A point in the room (x right, y up, z towards the eye) in Blender's
    metres (x right, y away, z up)."""
    return Vector((x * UNIT, -z * UNIT, y * UNIT))


SCENE = bpy.context.scene
COLL = SCENE.collection


def clear():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for me in list(bpy.data.meshes):
        bpy.data.meshes.remove(me)
    for li in list(bpy.data.lights):
        bpy.data.lights.remove(li)
    for ca in list(bpy.data.cameras):
        bpy.data.cameras.remove(ca)
    for cu in list(bpy.data.curves):
        bpy.data.curves.remove(cu)


# ---------------------------------------------------------------- materials


class G:
    def __init__(self, mat):
        mat.use_nodes = True
        self.t = mat.node_tree
        self.n = self.t.nodes
        self.bsdf = self.n['Principled BSDF']

    def node(self, kind, **inputs):
        nd = self.n.new(kind)
        for k, v in inputs.items():
            nd.inputs[k].default_value = v
        return nd

    def link(self, a, b):
        self.t.links.new(a, b)

    def math(self, op, a, b=0.0):
        nd = self.n.new('ShaderNodeMath')
        nd.operation = op
        for i, x in enumerate((a, b)):
            if isinstance(x, (int, float)):
                nd.inputs[i].default_value = x
            else:
                self.link(x, nd.inputs[i])
        return nd.outputs[0]

    def put(self, sock, x):
        """A socket given a number, a colour or another node's output."""
        if isinstance(x, (int, float)):
            sock.default_value = x
        elif isinstance(x, tuple):
            sock.default_value = (*x, 1.0) if len(x) == 3 else x
        else:
            self.link(x, sock)

    def mix(self, fac, a, b, blend='MIX'):
        """Two colours mixed (the mix node's colour sockets are its 6th and 7th)."""
        nd = self.n.new('ShaderNodeMix')
        nd.data_type = 'RGBA'
        nd.blend_type = blend
        nd.clamp_result = True
        self.put(nd.inputs[0], fac)
        self.put(nd.inputs[6], a)
        self.put(nd.inputs[7], b)
        return nd.outputs[2]

    def step(self, x, a, b, lo=0.0, hi=1.0):
        """x taken smoothly from a..b to lo..hi (held at the ends)."""
        nd = self.n.new('ShaderNodeMapRange')
        nd.interpolation_type = 'SMOOTHSTEP'
        nd.clamp = True
        self.put(nd.inputs['Value'], x)
        nd.inputs['From Min'].default_value = a
        nd.inputs['From Max'].default_value = b
        nd.inputs['To Min'].default_value = lo
        nd.inputs['To Max'].default_value = hi
        return nd.outputs['Result']

    def noise(self, vec, scale, detail=4.0, rough=0.5, distort=0.0):
        nd = self.n.new('ShaderNodeTexNoise')
        if vec is not None:
            self.link(vec, nd.inputs['Vector'])
        nd.inputs['Scale'].default_value = scale
        nd.inputs['Detail'].default_value = detail
        nd.inputs['Roughness'].default_value = rough
        nd.inputs['Distortion'].default_value = distort
        return nd.outputs['Fac']

    def coords(self, kind='Object', scale=(1.0, 1.0, 1.0), rot=(0.0, 0.0, 0.0)):
        tc = self.n.new('ShaderNodeTexCoord')
        mp = self.n.new('ShaderNodeMapping')
        self.link(tc.outputs[kind], mp.inputs['Vector'])
        mp.inputs['Scale'].default_value = scale
        mp.inputs['Rotation'].default_value = rot
        return mp.outputs['Vector']

    def world_xyz(self):
        """The shading point's world position and normal, split."""
        geo = self.n.new('ShaderNodeNewGeometry')
        p = self.n.new('ShaderNodeSeparateXYZ')
        nn = self.n.new('ShaderNodeSeparateXYZ')
        self.link(geo.outputs['Position'], p.inputs[0])
        self.link(geo.outputs['Normal'], nn.inputs[0])
        return p.outputs, nn.outputs

    def bump(self, height, strength, distance, normal=None):
        nd = self.n.new('ShaderNodeBump')
        nd.inputs['Strength'].default_value = strength
        nd.inputs['Distance'].default_value = distance
        self.link(height, nd.inputs['Height'])
        if normal is not None:
            self.link(normal, nd.inputs['Normal'])
        return nd.outputs['Normal']


MATS = {}

# What is made shiny can be rendered without its shine (--gloss off): the
# pictures draw.c dyes with MULTIPLY are made matte, and their shine is
# rendered on its own to be added back over the dye (2026-12-15), so that a
# dark case keeps the white glint of its plastic.
GLOSSY = {}   # material name -> (coat weight, specular level) when shiny


def shine(on):
    """The dyed materials with their shine (on) or without it."""
    for name, (coat, spec) in GLOSSY.items():
        m = MATS.get(name)
        if not m:
            continue
        b = m.node_tree.nodes['Principled BSDF']
        b.inputs['Coat Weight'].default_value = coat if on else 0.0
        b.inputs['Specular IOR Level'].default_value = spec if on else 0.0


def principled(name, base, rough=0.5, metal=0.0, coat=0.0, coat_rough=0.1, spec=0.5, emit=None):
    if name in MATS:
        return MATS[name]
    m = bpy.data.materials.new(name)
    g = G(m)
    b = g.bsdf
    b.inputs['Base Color'].default_value = (*base, 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    b.inputs['Coat Weight'].default_value = coat
    b.inputs['Coat Roughness'].default_value = coat_rough
    b.inputs['Specular IOR Level'].default_value = spec
    if emit:
        b.inputs['Emission Color'].default_value = (*emit[0], 1)
        b.inputs['Emission Strength'].default_value = emit[1]
    MATS[name] = m
    return m


def wood(name, dark=(0.040, 0.019, 0.009), light=(0.115, 0.058, 0.028), axis='X', scale=1.0, coat=0.35,
         wear=0.0, dust=0.0, scratches=0.0, planks=None):
    """Walnut: bands along the grain, broken up by noise and flecked with
    its pores (axis: the grain, in Blender's axes). Each piece is a little
    its own colour and starts its grain somewhere else, and its finish is not
    quite even -- the smudges of hands in it (2026-12-15).
    wear: its edges rubbed lighter; dust: a little on what faces up;
    scratches: fine ones in the finish that catch the light; planks: boards
    laid side by side, (width, length) in metres along the grain."""
    if name in MATS:
        return MATS[name]
    m = principled(name, light, rough=0.42, coat=coat, coat_rough=0.18)
    g = G(m)
    sc = {'X': (0.6, 9.0, 9.0), 'Y': (9.0, 0.6, 9.0), 'Z': (9.0, 9.0, 0.6)}[axis]
    v = g.coords('Object', tuple(s * scale for s in sc))
    # each piece its grain from somewhere else, its colour a little its own
    oi = g.node('ShaderNodeObjectInfo')
    rnd = g.math('MULTIPLY', oi.outputs['Random'], 23.0)
    off = g.n.new('ShaderNodeCombineXYZ')
    for i in range(3):
        g.link(rnd, off.inputs[i])
    vs = g.n.new('ShaderNodeVectorMath')
    vs.operation = 'ADD'
    g.link(v, vs.inputs[0])
    g.link(off.outputs[0], vs.inputs[1])
    v = vs.outputs[0]
    nz = g.noise(v, 2.5, 6.0, 0.55)
    wv = g.node('ShaderNodeTexWave', Scale=3.0, Distortion=7.0, Detail=4.0)
    wv.wave_type = 'BANDS'
    wv.bands_direction = {'X': 'Y', 'Y': 'X', 'Z': 'Y'}[axis]
    wv.inputs['Detail Scale'].default_value = 1.3
    g.link(v, wv.inputs['Vector'])
    f = g.math('ADD', g.math('MULTIPLY', wv.outputs['Fac'], 0.75), g.math('MULTIPLY', nz, 0.35))
    ramp = g.node('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].color = (*dark, 1)
    ramp.color_ramp.elements[1].color = (*light, 1)
    g.link(f, ramp.inputs['Fac'])
    col = ramp.outputs['Color']
    # the pores: short dark flecks along the grain
    psc = {'X': (7.0, 160.0, 160.0), 'Y': (160.0, 7.0, 160.0), 'Z': (160.0, 160.0, 7.0)}[axis]
    pores = g.step(g.noise(g.coords('Object', tuple(s * scale for s in psc)), 1.0, 2.0, 0.6), 0.58, 0.75)
    col = g.mix(g.math('MULTIPLY', pores, 0.35), col, tuple(c * 0.45 for c in dark))
    shade = g.math('ADD', 0.86, g.math('MULTIPLY', oi.outputs['Random'], 0.26))
    tint = g.n.new('ShaderNodeCombineColor')
    for i in range(3):
        g.link(shade, tint.inputs[i])
    col = g.mix(1.0, col, tint.outputs[0], 'MULTIPLY')
    if planks:
        # boards side by side: a dark seam between them, each a little lighter or darker
        br = g.n.new('ShaderNodeTexBrick')
        g.link(g.coords('Object', (1.0, 1.0, 1.0), (0.0, 0.0, math.pi / 2 if axis == 'Y' else 0.0)),
               br.inputs['Vector'])
        br.offset = 0.37
        br.inputs['Color1'].default_value = (1.0, 1.0, 1.0, 1)
        br.inputs['Color2'].default_value = (0.78, 0.74, 0.70, 1)
        br.inputs['Mortar'].default_value = (0.25, 0.22, 0.20, 1)
        br.inputs['Scale'].default_value = 1.0
        br.inputs['Mortar Size'].default_value = 0.0018
        br.inputs['Mortar Smooth'].default_value = 0.4
        br.inputs['Bias'].default_value = 0.0
        br.inputs['Brick Width'].default_value = planks[1]
        br.inputs['Row Height'].default_value = planks[0]
        col = g.mix(1.0, col, br.outputs['Color'], 'MULTIPLY')
    # the finish: smudged here and there
    smudge = g.step(g.noise(g.coords('Object', (1, 1, 1)), 5.0, 3.0, 0.5), 0.45, 0.70)
    croughs = g.math('ADD', 0.12, g.math('MULTIPLY', smudge, 0.20))
    rough = g.math('ADD', 0.38, g.math('MULTIPLY', smudge, 0.10))
    coat_w = g.math('MULTIPLY', coat, 1.0)
    if scratches > 0:
        # fine scratches in the finish, two ways across
        sm = None
        for k, (sx, sy, rz) in enumerate(((60.0, 1400.0, 0.35), (55.0, 1300.0, 1.9))):
            vo = g.n.new('ShaderNodeTexVoronoi')
            vo.feature = 'DISTANCE_TO_EDGE'
            g.link(g.coords('Object', (sx, sy, sx), (0.0, 0.0, rz)), vo.inputs['Vector'])
            vo.inputs['Scale'].default_value = 1.0
            line = g.step(vo.outputs['Distance'], 0.0, 0.035, 1.0, 0.0)
            keep = g.step(g.noise(g.coords('Object', (1, 1, 1)), 9.0 + k, 2.0, 0.5), 0.55, 0.62)
            one = g.math('MULTIPLY', line, keep)
            sm = one if sm is None else g.math('MAXIMUM', sm, one)
        sm = g.math('MULTIPLY', sm, scratches)
        croughs = g.math('ADD', croughs, g.math('MULTIPLY', sm, 0.40))
        col = g.mix(g.math('MULTIPLY', sm, 0.25), col, tuple(min(1.0, c * 1.8) for c in light))
    if wear > 0:
        # the edges rubbed through to a lighter wood, not all along them
        ao = g.n.new('ShaderNodeAmbientOcclusion')
        ao.inside = True
        ao.only_local = True
        ao.samples = 8
        ao.inputs['Distance'].default_value = 0.006
        edge = g.step(ao.outputs['AO'], 0.92, 0.55)
        patch = g.step(g.noise(g.coords('Object', (1, 1, 1)), 16.0, 3.0, 0.6), 0.42, 0.62)
        wm = g.math('MULTIPLY', g.math('MULTIPLY', edge, patch), wear)
        col = g.mix(g.math('MULTIPLY', wm, 0.65), col, tuple(min(1.0, c * 1.9) for c in light))
        rough = g.math('ADD', rough, g.math('MULTIPLY', wm, 0.25))
        coat_w = g.math('MULTIPLY', coat_w, g.math('SUBTRACT', 1.0, g.math('MULTIPLY', wm, 0.8)))
    if dust > 0:
        # a little dust on what faces up, thicker in patches
        _, nrm = g.world_xyz()
        up = g.step(nrm[2], 0.6, 0.95)
        dm = g.math('MULTIPLY', g.math('MULTIPLY', up, dust),
                    g.math('ADD', 0.45, g.math('MULTIPLY', g.noise(g.coords('Object', (1, 1, 1)), 28.0, 4.0, 0.6),
                                                0.55)))
        col = g.mix(g.math('MULTIPLY', dm, 0.40), col, (0.30, 0.28, 0.25))
        rough = g.math('ADD', rough, g.math('MULTIPLY', dm, 0.45))
        croughs = g.math('ADD', croughs, g.math('MULTIPLY', dm, 0.5))
        coat_w = g.math('MULTIPLY', coat_w, g.math('SUBTRACT', 1.0, g.math('MULTIPLY', dm, 0.7)))
    g.link(col, g.bsdf.inputs['Base Color'])
    g.put(g.bsdf.inputs['Roughness'], rough)
    g.put(g.bsdf.inputs['Coat Roughness'], croughs)
    g.put(g.bsdf.inputs['Coat Weight'], coat_w)
    g.link(g.bump(f, 0.06, 0.002), g.bsdf.inputs['Normal'])
    return m


def plaster(name, base):
    """The wall's paint: rolled on, so a fine orange peel to it and a sand
    in it; not quite one colour (the patches of a wall painted by hand, and
    a little greyer down by the floor where it gets scuffed)."""
    if name in MATS:
        return MATS[name]
    m = principled(name, base, rough=0.9)
    g = G(m)
    obj = g.coords('Object', (1, 1, 1))
    big = g.noise(obj, 0.9, 2.0, 0.5)
    mid = g.noise(obj, 6.0, 4.0, 0.55)
    f = g.math('ADD', g.math('MULTIPLY', big, 0.7), g.math('MULTIPLY', mid, 0.3))
    ramp = g.node('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.36
    ramp.color_ramp.elements[1].position = 0.66
    ramp.color_ramp.elements[0].color = (*(c * 0.92 for c in base), 1)
    ramp.color_ramp.elements[1].color = (*(c * 1.07 for c in base), 1)
    g.link(f, ramp.inputs['Fac'])
    col = ramp.outputs['Color']
    pos, _ = g.world_xyz()
    floor = FLOOR * UNIT
    low = g.step(pos[2], floor + 0.40, floor + 0.03)
    grime = g.math('MULTIPLY', low, g.math('ADD', 0.5, g.math('MULTIPLY', g.noise(obj, 11.0, 3.0), 0.5)))
    col = g.mix(g.math('MULTIPLY', grime, 0.22), col, tuple(c * 0.55 for c in base))
    g.link(col, g.bsdf.inputs['Base Color'])
    g.link(g.math('ADD', 0.84, g.math('MULTIPLY', mid, 0.10)), g.bsdf.inputs['Roughness'])
    # the roller's orange peel, and the sand in the paint
    vo = g.n.new('ShaderNodeTexVoronoi')
    vo.feature = 'SMOOTH_F1'
    g.link(obj, vo.inputs['Vector'])
    vo.inputs['Scale'].default_value = 230.0
    peel = g.bump(vo.outputs['Distance'], 0.22, 0.0006)
    sand = g.bump(g.noise(obj, 1500.0, 2.0, 0.5), 0.12, 0.0003, peel)
    g.link(sand, g.bsdf.inputs['Normal'])
    return m


def boards(name):
    """The floor: dark planks along the room's z (Blender's y)."""
    if name in MATS:
        return MATS[name]
    m = wood(name, dark=(0.030, 0.019, 0.012), light=(0.085, 0.054, 0.034), axis='Y', scale=0.6, coat=0.15,
             dust=0.5, scratches=0.6, planks=(0.135, 1.30))
    return m


# ---------------------------------------------------------------- shapes


def box(name, lo, hi, mat, bevel=0.0, seg=3):
    """A box between two room corners."""
    a, b = R(*lo), R(*hi)
    c = (a + b) * 0.5
    size = Vector((abs(b.x - a.x), abs(b.y - a.y), abs(b.z - a.z)))
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector((v.co.x * size.x, v.co.y * size.y, v.co.z * size.z))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    COLL.objects.link(o)
    o.location = c
    me.materials.append(mat)
    if bevel > 0:
        bv = o.modifiers.new('bevel', 'BEVEL')
        bv.width = min(bevel * UNIT, 0.45 * min(size))
        bv.segments = seg
        bv.limit_method = 'NONE'
        bv.harden_normals = True
        me.shade_smooth()
    return o


def cyl(name, centre, axis, radius, half, mat, seg=48, bevel=0.0):
    """A cylinder in room units: centre, axis (a room direction), radius, half length."""
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=seg, radius1=radius * UNIT,
                          radius2=radius * UNIT, depth=2.0 * half * UNIT)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    COLL.objects.link(o)
    o.location = R(*centre)
    d = R(*axis) - R(0, 0, 0)
    o.rotation_euler = d.normalized().to_track_quat('Z', 'Y').to_euler()
    me.materials.append(mat)
    if bevel > 0:
        bv = o.modifiers.new('bevel', 'BEVEL')
        bv.width = bevel * UNIT
        bv.segments = 2
        bv.limit_method = 'ANGLE'
    return o


def light_area(name, at, aim, size, size_y, power, colour, spread=180):
    li = bpy.data.lights.new(name, 'AREA')
    li.energy = power
    li.color = colour
    li.shape = 'RECTANGLE'
    li.size = size * UNIT
    li.size_y = size_y * UNIT
    li.spread = math.radians(spread)
    o = bpy.data.objects.new(name, li)
    COLL.objects.link(o)
    o.location = R(*at)
    o.rotation_euler = (R(*aim) - R(*at)).to_track_quat('-Z', 'Y').to_euler()
    return o


def light_spot(name, at, aim, power, colour, radius, size_deg, blend):
    li = bpy.data.lights.new(name, 'SPOT')
    li.energy = power
    li.color = colour
    li.shadow_soft_size = radius * UNIT
    li.spot_size = math.radians(size_deg)
    li.spot_blend = blend
    o = bpy.data.objects.new(name, li)
    COLL.objects.link(o)
    o.location = R(*at)
    o.rotation_euler = (R(*aim) - R(*at)).to_track_quat('-Z', 'Y').to_euler()
    return o


# ---------------------------------------------------------------- the room

WALL = None
WALNUT_Z = WALNUT_Y = WALNUT_X = INSIDE = BLACK = SATIN = BRASS = CASE_WHITE = COVER_WHITE = None
WALNUT_TOP = WALNUT_SHELF = SKIRT_Y = SKIRT_X = GLOSS_WHITE = RUBBER = None


def screen_glass(name, base=(0.004, 0.005, 0.007)):
    """A screen's glass, off: black, its coat a mirror but for the faint
    smears and dust a screen in a room has on it."""
    if name in MATS:
        return MATS[name]
    m = principled(name, base, rough=0.05, coat=1.0, coat_rough=0.02, spec=0.6)
    g = G(m)
    obj = g.coords('Object', (1, 1, 1))
    smear = g.step(g.noise(obj, 7.0, 3.0, 0.55, 0.6), 0.45, 0.75)
    specks = g.step(g.noise(obj, 260.0, 1.0, 0.5), 0.80, 0.86)
    cr = g.math('ADD', 0.045, g.math('ADD', g.math('MULTIPLY', smear, 0.07), g.math('MULTIPLY', specks, 0.12)))
    g.link(cr, g.bsdf.inputs['Coat Roughness'])
    g.link(g.mix(g.math('MULTIPLY', specks, 0.25), base, (0.04, 0.04, 0.04)), g.bsdf.inputs['Base Color'])
    return m


def materials():
    global WALL, WALNUT_Z, WALNUT_Y, WALNUT_X, INSIDE, BLACK, SATIN, BRASS, CASE_WHITE, COVER_WHITE
    global WALNUT_TOP, WALNUT_SHELF, SKIRT_Y, SKIRT_X, GLOSS_WHITE, RUBBER
    MATS.clear()
    GLOSSY.clear()
    WALL = plaster('wall', (0.085, 0.072, 0.058))
    # (2026-12-15: lived with -- the top rubbed at its edges and scratched,
    # dust where it can settle)
    WALNUT_Z = wood('walnut-z', axis='Z', wear=0.55)        # grain up and down
    WALNUT_Y = wood('walnut-y', axis='Y', wear=0.45)        # grain along the wall
    WALNUT_X = wood('walnut-x', axis='X', wear=0.3)         # grain out from the wall
    WALNUT_TOP = wood('walnut-top', axis='Y', wear=0.8, dust=0.30, scratches=0.8)
    WALNUT_SHELF = wood('walnut-shelf', axis='Y', wear=0.35, dust=0.55)
    SKIRT_Y = wood('skirt-y', axis='Y', wear=0.5, dust=0.8)
    SKIRT_X = wood('skirt-x', axis='X', wear=0.5, dust=0.8)
    INSIDE = wood('walnut-in', dark=(0.030, 0.015, 0.008), light=(0.070, 0.036, 0.018), axis='Y', coat=0.1)
    BLACK = principled('black', (0.012, 0.012, 0.014), rough=0.35, coat=0.3)
    SATIN = principled('satin', (0.02, 0.02, 0.022), rough=0.5)
    BRASS = principled('brass', (0.80, 0.58, 0.28), rough=0.28, metal=1.0)
    GLOSS_WHITE = principled('gloss-white', (0.80, 0.81, 0.83), rough=0.16, coat=0.85, coat_rough=0.03)
    RUBBER = principled('rubber', (0.018, 0.018, 0.02), rough=0.55, coat=0.1, coat_rough=0.3)
    # what the desk prints on: plain, a little glossy, white so that a
    # colour laid over it with MULTIPLY keeps the light of the room; its
    # shine rendered apart (shine())
    CASE_WHITE = principled('case-white', (0.80, 0.80, 0.80), rough=0.35, coat=0.55, coat_rough=0.05)
    COVER_WHITE = principled('cover-white', (0.82, 0.82, 0.82), rough=0.4, coat=0.6, coat_rough=0.04)
    GLOSSY['case-white'] = (0.55, 0.5)
    GLOSSY['cover-white'] = (0.6, 0.5)
    shine(SHINE)


def room():
    box('wall', (WALL_X, FLOOR, BACK_Z), (WALL_X + 1.0, 70.0, FRONT_Z), WALL)
    box('backwall', (-80.0, FLOOR, BACK_Z - 1.0), (WALL_X + 1.0, 70.0, BACK_Z), WALL)
    box('frontwall', (-80.0, FLOOR, FRONT_Z), (WALL_X + 1.0, 70.0, FRONT_Z + 1.0), WALL)
    box('floor', (-80.0, FLOOR - 1.0, BACK_Z), (WALL_X, FLOOR, FRONT_Z), boards('floor'))
    box('skirting', (WALL_X - 0.45, FLOOR, BACK_Z), (WALL_X, FLOOR + 2.4, FRONT_Z), SKIRT_Y, bevel=0.15)
    box('skirting-b', (-80.0, FLOOR, BACK_Z), (WALL_X, FLOOR + 2.4, BACK_Z + 0.45), SKIRT_X, bevel=0.15)


# the low bookcase under the TV: its front towards the eye, three bays,
# two shelves high
BX0, BX1 = 49.1, 60.0           # its front and its back (the front set per TV: set_board)
BY0, BY1 = FLOOR, -1.17         # the floor and its top
BZ0, BZ1 = CZ - 19.5, CZ + 19.5   # its ends
T = 0.83                        # a board
BAYS = tuple((CZ - 30.0 + a, CZ - 30.0 + b) for a, b in ((11.33, 23.28), (23.90, 36.10), (36.72, 48.67)))
ROWS = ((-16.40, -9.50), (-8.90, -2.00))       # each row: its floor, the board over it
# a case: its spine, height, depth -- a game's box a third bigger than one
# in the hand (2026-12-12),
# and thick, its title down the spine 
CASE_W, CASE_H, CASE_D = 0.74, 6.42, 4.55
CASE_PITCH = 0.775
CASE_FRONT = BX0 + 0.45

# The board is as deep as the TV on it needs (2026-12-12): the flat set on the board as it was, the
# tube and the cabinet on deeper ones, their feet on it with a little to
# spare. What stands on it and in it keeps to its front.
BOARD_FRONT = {'flat': 49.1, 'tube': 43.3, 'cabinet': 46.0}
LOOKS = ('flat', 'tube', 'cabinet')

def bookcase():
    box('bc-top', (BX0 - 0.25, BY1 - T, BZ0 - 0.25), (BX1, BY1, BZ1 + 0.25), WALNUT_TOP, bevel=0.2)
    box('bc-bottom', (BX0, ROWS[0][0] - 0.8, BZ0), (BX1, ROWS[0][0], BZ1), WALNUT_SHELF, bevel=0.1)
    box('bc-plinth', (BX0 + 1.0, FLOOR, BZ0 + 1.0), (BX1, ROWS[0][0] - 0.8, BZ1 - 1.0), BLACK)
    for z0, z1 in ((BZ0, BZ0 + T), (BZ1 - T, BZ1)):
        box('bc-side', (BX0, ROWS[0][0] - 0.8, z0), (BX1, BY1 - T, z1), WALNUT_Z, bevel=0.1)
    for (a0, a1), (b0, b1) in zip(BAYS, BAYS[1:]):
        box('bc-div', (BX0 + 0.2, ROWS[0][0], a1), (BX1 - 0.4, BY1 - T, b0), WALNUT_Z, bevel=0.08)
    box('bc-shelf', (BX0 + 0.2, ROWS[0][1], BZ0 + T), (BX1 - 0.4, ROWS[1][0], BZ1 - T), WALNUT_SHELF, bevel=0.08)
    box('bc-back', (BX1 - 0.4, ROWS[0][0], BZ0 + T), (BX1, BY1 - T, BZ1 - T), INSIDE)
    # a warm strip of light under the board over each row
    for z0, z1 in BAYS:
        for y0, y1 in ROWS:
            li = bpy.data.lights.new('bay', 'AREA')
            li.energy = 0.40   # (seen square on, more would be a line of light along the cases' tops)
            li.color = (1.0, 0.80, 0.55)
            li.shape = 'RECTANGLE'
            li.size = 0.4 * UNIT                 # across the depth (Blender x)
            li.size_y = (z1 - z0 - 1.0) * UNIT   # along the bay (Blender y)
            li.spread = math.radians(140)
            o = bpy.data.objects.new('bay', li)
            COLL.objects.link(o)
            o.location = R(BX0 + 1.4, y1 - 0.25, (z0 + z1) * 0.5)
            # straight down is no turn; tipped a little to the room (-x)
            o.rotation_euler = Euler((0, -0.35, 0), 'XYZ')


def slots():
    """Every place a case can stand in the bays, in order: bay by bay, the
    upper row first, left to right."""
    out = []
    for bay, (z0, z1) in enumerate(BAYS):
        for row in (1, 0):
            y0, _ = ROWS[row]
            n = int((z1 - z0 - 0.4) / CASE_PITCH)
            for i in range(n):
                z = z0 + 0.2 + i * CASE_PITCH
                out.append((bay, row, i, z, y0))
    return out


def jitter(k):
    """How far the case in place k stands in from the line of the others
    (2026-12-15: cases put back by hand are not all pushed in alike --): most a little, some more, now and then one a
    little proud of the rest. The same every bake (from k)."""
    r = random.Random(1215 + 7919 * k)
    u = r.random()
    if u < 0.12:
        return -0.10 * r.random()
    return 0.32 * r.random() ** 2.0


def cases_in_bays(which=None):
    """A blank case in every place (which: 'even' or 'odd' for every other
    place only, so that each case's sides show in one of them)."""
    for k, (bay, row, i, z, y0) in enumerate(slots()):
        if which and (k % 2 == 0) != (which == 'even'):
            continue
        x = CASE_FRONT + jitter(k)
        box('case%d' % k, (x, y0, z), (x + CASE_D, y0 + CASE_H, z + CASE_W), CASE_WHITE, bevel=0.06, seg=3)


# Cases turned to show their covers (draw.c's layout(), 2026-12-12): a row with room to spare has its first cases -- never more than two
# (TURN_MAX: the room a turned case takes is that of five spines) -- turned TURN_A round from
# spine out, the first with its footprint's left end at the bay's start + 0.25, the next one
# TURN_STEP on, its front at the front of the cases. They were the desk's own solids, lit by
# sums; rendered here where they stand (2026-12-15), each a little off
# the 45 degrees and the front line (turn_jitter: put there by a hand), with the same numbers
# given to draw.c (cut.py: GS_TURNED). Two renders: the first of every row, then the next of
# every row; in each, the room only catches the cases' shadows (is_shadow_catcher, the film
# transparent), so that what is kept is a case and its shadow, to lay over the wall.
TURN_A = math.radians(45.0)
TURN_GAP = 0.25
TURN_MAX = 2


def turn_step():
    """From one turned case's place to the next's (draw.c: turned_width() + TURN_GAP)."""
    return CASE_D * math.sin(TURN_A) + CASE_W * math.cos(TURN_A) + TURN_GAP


def turn_jitter(bay, up, j):
    """How far the turned case at (bay, up, j) is off draw's: its yaw (radians,
    a little more or less of its cover to the room) and how far it is pushed
    in from the front. The same every bake."""
    r = random.Random(1216 + 131 * bay + 17 * up + 5 * j)
    return math.radians(r.uniform(-3.0, 3.0)), 0.18 * r.random() ** 1.5


def turned_place(bay, up, j):
    """Where draw.c's turned case (bay; up 1 the upper row; j 0 the first,
    1 the next) stands: its pose's middle (room units) and its yaw (0 its
    cover to the room, pi/2 spine out), as turned_pose() works it out -- its
    box (the case's frame made the room's: across from the spine, thick from
    the cover, tall) at that yaw, its footprint's left end and its front where
    they go."""
    dyaw, push = turn_jitter(bay, up, j)
    yaw = math.pi / 2 - TURN_A + dyaw
    s = CASE_W / 2
    lx = min(l0 * math.sin(yaw) + l1 * math.cos(yaw) for l0 in (s, s + CASE_D) for l1 in (s / 2, -s * 1.5))
    lz = min(l0 * math.cos(yaw) - l1 * math.sin(yaw) for l0 in (s, s + CASE_D) for l1 in (s / 2, -s * 1.5))
    z = BAYS[bay][0] + 0.2 + 0.05 + j * turn_step()
    return (CASE_FRONT + push - lx, ROWS[up][0] + CASE_H / 2, z - lz), yaw


def turned_point(at, yaw, l0, l1, l2):
    """A point of a turned case (its own frame: across, thick, up) in the room."""
    return (at[0] + l0 * math.sin(yaw) + l1 * math.cos(yaw), at[1] + l2,
            at[2] + l0 * math.cos(yaw) - l1 * math.sin(yaw))


def turned_cases(j):
    """A blank case turned where draw.c turns the j-th of a row, in every row."""
    made = []
    s = CASE_W / 2
    for bay in range(len(BAYS)):
        for up in (1, 0):
            at, yaw = turned_place(bay, up, j)
            pivot = bpy.data.objects.new('turned-pivot', None)
            COLL.objects.link(pivot)
            pivot.location = R(*at)
            # (about the upright: the room's x and z as turned_point turns them)
            pivot.rotation_euler = Euler((0, 0, yaw), 'XYZ')
            # in the pivot's frame: x the case's thickness, y up, z across from the spine
            o = box('turned-case', (-s * 1.5, -CASE_H / 2, s), (s / 2, CASE_H / 2, s + CASE_D), CASE_WHITE,
                    bevel=0.06, seg=3)
            # (flat: its cover is seen whole, and smoothed its normals bent across it
            # from the corners -- a crease down it and a dark corner by the light)
            o.data.shade_flat()
            o.parent = pivot
            made.append(o)
    return made


# the console, on the bookcase to the right of the TV (towards the eye's
# right, +z); its front to the room
# (5.9 across, its slot 4.4: a disc -- 4.06 across, as the case's is -- goes
# in flat; the button and the light either side of the slot)
# Standing up (2026-12-12): its narrow side to the room, the
# slot down it (a disc goes in upright), on a little stand of its own.
CON = dict(x0=50.2, x1=56.7, z0=CZ + 15.75, z1=CZ + 17.2, y0=BY1 + 0.35, h=5.9)
SLOT_IN = 0.75                  # the slot's ends in from the console's
DISC_R = 0.06 * CASE_H / 0.19   # the disc in the room (case_scene's, to scale)


def console():
    """A slim console standing on its side on a little stand, in the white
    gloss of its time (2026-12-12 -- the time's look, not any one machine's: no maker's
    shape or mark): its narrow face to the room with the slot down it and a
    strip of light in the slot that draw.c lights, a round button under it."""
    c = CON
    y0, y1 = c['y0'], c['y0'] + c['h']
    zc = (c['z0'] + c['z1']) * 0.5
    white = principled('console-white', (0.80, 0.81, 0.83), rough=0.16, coat=0.85, coat_rough=0.03)
    grey = principled('console-grey', (0.30, 0.31, 0.33), rough=0.4, coat=0.3)
    box('c-body', (c['x0'], y0, c['z0']), (c['x1'], y1, c['z1']), white, bevel=0.32, seg=6)
    # the stand: a grey foot wider than it, under it
    box('c-stand', (c['x0'] + 0.2, BY1, zc - 1.45), (c['x1'] - 0.2, y0 + 0.02, zc + 1.45), grey, bevel=0.12)
    ys0, ys1 = y0 + SLOT_IN, y1 - SLOT_IN
    box('c-slot', (c['x0'] - 0.02, ys0, zc - 0.09), (c['x0'] + 0.3, ys1, zc + 0.09),
        principled('slot', (0, 0, 0), rough=1.0))
    # the strip of light down in the slot, dark: draw.c lights it
    box('c-strip', (c['x0'] + 0.04, ys0 + 0.1, zc + 0.07), (c['x0'] + 0.08, ys1 - 0.1, zc + 0.10),
        principled('strip-off', (0.10, 0.13, 0.18), rough=0.2, coat=0.6))
    for yy, r in ((y0 + 0.38, 0.20), (y1 - 0.36, 0.12)):
        cyl('c-ring', (c['x0'] - 0.01, yy, zc), (1, 0, 0), r + 0.05, 0.03, grey)
        cyl('c-button', (c['x0'] - 0.05, yy, zc), (1, 0, 0), r, 0.05, white)
    # (2026-12-15) the vents on the side the eye sees, up towards the back,
    # and the seam where its front is fitted on
    dark = principled('vent', (0.012, 0.012, 0.014), rough=0.8)
    for i in range(9):
        yy = y1 - 0.75 - i * 0.24
        box('c-vent', (c['x1'] - 2.9, yy - 0.035, c['z0'] - 0.01), (c['x1'] - 0.8, yy + 0.035, c['z0'] + 0.02), dark)
    seam = principled('seam', (0.25, 0.26, 0.28), rough=0.5)
    box('c-seam', (c['x0'] + 0.55, y0 + 0.25, c['z0'] - 0.005), (c['x0'] + 0.58, y1 - 0.25, c['z0'] + 0.01), seam)


def console_points():
    c = CON
    zc = (c['z0'] + c['z1']) * 0.5
    ys0, ys1 = c['y0'] + SLOT_IN, c['y0'] + c['h'] - SLOT_IN
    # (slot_l the top end, slot_r the bottom: the slot is upright; 'led' its
    # bottom end, where the light is brightest)
    return {'slot_l': (c['x0'], ys1, zc), 'slot_r': (c['x0'], ys0, zc),
            'led': (c['x0'], ys0 + 0.3, zc)}


def slot_mid():
    c = CON
    return (c['x0'], c['y0'] + c['h'] * 0.5, (c['z0'] + c['z1']) * 0.5)


# ---------------------------------------------------------------- what lives here
#
# 2026-12-15: what a corner
# where games are played has in it -- the TV's remote on the board, a pad put down by the
# console, the leads off the board's end to a socket low on the wall -- and what is behind
# the eye, for the glass of the TV and the clock to show.


def lead(name, pts, radius, mat):
    """A lead through (near) room points: a smooth curve, round in section."""
    cu = bpy.data.curves.new(name, 'CURVE')
    cu.dimensions = '3D'
    cu.bevel_depth = radius * UNIT
    cu.bevel_resolution = 4
    cu.use_fill_caps = True
    sp = cu.splines.new('NURBS')
    sp.points.add(len(pts) - 1)
    for pt, q in zip(sp.points, pts):
        v = R(*q)
        pt.co = (v.x, v.y, v.z, 1.0)
    sp.order_u = min(4, len(pts))
    sp.use_endpoint_u = True
    sp.resolution_u = 16
    o = bpy.data.objects.new(name, cu)
    COLL.objects.link(o)
    cu.materials.append(mat)
    return o


SOCKET = dict(z=BZ1 + 4.6, y=FLOOR + 5.0)
TV_BACK = {'flat': (55.9, 2.2, 22.5), 'tube': (58.6, 2.0, 28.5), 'cabinet': (57.6, 1.6, 30.5)}


def socket_and_leads(look):
    """A double socket low on the wall right of the board with two plugs in
    it, and their leads: the TV's and the console's, along the back of the
    board's top, off its end, down to the floor and over to the socket."""
    ivory = principled('ivory', (0.70, 0.67, 0.60), rough=0.38, coat=0.25, coat_rough=0.2)
    z0, y0 = SOCKET['z'], SOCKET['y']
    box('socket-plate', (WALL_X - 0.20, y0 - 0.95, z0 - 1.75), (WALL_X, y0 + 0.95, z0 + 1.75), ivory, bevel=0.12, seg=3)
    plugs = []
    for k, dz in enumerate((-0.85, 0.85)):
        box('socket-face', (WALL_X - 0.24, y0 - 0.62, z0 + dz - 0.62), (WALL_X - 0.18, y0 + 0.62, z0 + dz + 0.62),
            ivory, bevel=0.06)
        # the plug: its lead out of the bottom
        box('plug', (WALL_X - 1.10, y0 - 0.52, z0 + dz - 0.40), (WALL_X - 0.24, y0 + 0.50, z0 + dz + 0.40), RUBBER,
            bevel=0.16, seg=3)
        cyl('plug-boot', (WALL_X - 0.70, y0 - 0.80, z0 + dz), (0, 1, 0), 0.16, 0.30, RUBBER, seg=16)
        plugs.append((WALL_X - 0.70, y0 - 1.05, z0 + dz))
    top = BY1 + 0.13
    tb = TV_BACK[look]
    cz = (CON['z0'] + CON['z1']) * 0.5
    # the TV's: down off its back onto the board, along the back, off the end
    lead('lead-tv', [tb, (tb[0] + 1.2, top + 0.6, tb[2] + 2.0), (59.1, top, tb[2] + 5.5), (59.2, top, 36.0),
                     (59.25, top, 39.4), (59.2, top - 0.4, 40.15), (59.15, -5.0, 40.45), (59.0, -12.5, 40.7),
                     (58.6, FLOOR + 0.3, 41.1), (58.4, FLOOR + 0.12, 42.6), (58.9, FLOOR + 0.14, plugs[0][2] - 0.3),
                     (59.05, FLOOR + 2.7, plugs[0][2] - 0.05), plugs[0]], 0.13, RUBBER)
    # the console's, white, out of its back the same way
    lead('lead-console', [(CON['x1'] - 0.2, CON['y0'] + 0.8, cz), (CON['x1'] + 0.6, top + 0.3, cz + 0.6),
                          (59.45, top, cz + 1.6), (59.5, top, 39.5), (59.45, top - 0.5, 40.25),
                          (59.35, -6.0, 40.55), (59.25, -13.0, 40.9), (59.0, FLOOR + 0.3, 41.5),
                          (59.0, FLOOR + 0.12, 43.4), (59.25, FLOOR + 0.16, plugs[1][2] - 0.2),
                          (59.2, FLOOR + 2.7, plugs[1][2] + 0.05), plugs[1]], 0.11,
         principled('lead-white', (0.72, 0.73, 0.75), rough=0.4, coat=0.2))


# (2026-12-15: a pad with every TV, not only the flat. The tube and
# the cabinet fill their boards, so it goes where the remote was, by the console -- by the
# tube put down askew between the set and the console; by the cabinet pushed in beside the
# console, half under the cabinet's raised side -- and the remote goes to the board's front
# edge in front of the stand, lying along it.)
REMOTE = {'flat': (50.6, 11.2, math.radians(8.0)), 'tube': (41.45, 4.4, math.radians(86.0)),
          'cabinet': (44.18, 3.9, math.radians(88.0))}
PAD = {'flat': (51.6, 29.4, math.radians(-17.0)), 'tube': (46.2, 32.75, math.radians(72.0)),
       'cabinet': (48.7, 33.25, math.radians(76.0))}


def on_board(name, x, z, yaw):
    """An empty on the board's top at x, z, turned yaw about the upright."""
    e = bpy.data.objects.new(name, None)
    COLL.objects.link(e)
    e.location = R(x, BY1, z)
    e.rotation_euler = Euler((0, 0, yaw), 'XYZ')
    return e


def remote(look):
    """The TV's remote, put down on the board pointing away: dark, its
    buttons in rows, a red one at the far end."""
    x, z, yaw = REMOTE[look]
    e = on_board('remote', x + 2.5, z, yaw)
    body = principled('remote', (0.035, 0.035, 0.04), rough=0.45, coat=0.25, coat_rough=0.25)
    keys = principled('remote-keys', (0.11, 0.11, 0.12), rough=0.6)
    red = principled('remote-red', (0.45, 0.05, 0.04), rough=0.4)
    parts = [box('remote-body', (-2.5, 0.0, -0.40), (2.5, 0.32, 0.40), body, bevel=0.14, seg=3)]
    for i in range(6):
        for j in (-1, 0, 1):
            parts.append(cyl('remote-key', (-1.9 + i * 0.52, 0.34, j * 0.22), (0, 1, 0), 0.075, 0.03, keys, seg=12))
    parts.append(cyl('remote-red', (1.95, 0.34, 0.0), (0, 1, 0), 0.12, 0.03, red, seg=16))
    for o in parts:
        o.parent = e


def gamepad(look):
    """A pad put down by the console: white, two grips, a cross and four
    buttons, two sticks."""
    x, z, yaw = PAD[look]
    e = on_board('pad', x, z, yaw)
    white = GLOSS_WHITE
    grey = principled('pad-grey', (0.30, 0.31, 0.33), rough=0.45, coat=0.2)
    parts = [box('pad-body', (-0.85, 0.0, -1.25), (0.70, 0.52, 1.25), white, bevel=0.22, seg=4)]
    for dz in (-1.45, 1.45):
        parts.append(cyl('pad-grip', (0.05, 0.30, dz), (0, 1, 0), 0.92, 0.30, white, seg=72, bevel=0.18))
    # the cross on the left grip, the four on the right, the sticks between
    parts.append(box('pad-cross', (-0.12, 0.58, -1.75), (0.12, 0.68, -1.15), grey, bevel=0.03))
    parts.append(box('pad-cross', (-0.30, 0.58, -1.57), (0.30, 0.68, -1.33), grey, bevel=0.03))
    for dx, dz in ((-0.30, 1.45), (0.30, 1.45), (0.0, 1.15), (0.0, 1.75)):
        parts.append(cyl('pad-key', (dx, 0.64, dz), (0, 1, 0), 0.12, 0.05, grey, seg=16))
    for dz in (-0.48, 0.48):
        parts.append(cyl('pad-stick', (0.28, 0.66, dz), (0, 1, 0), 0.24, 0.10, grey, seg=32, bevel=0.04))
    for o in parts:
        o.parent = e
        if o.name.startswith(('pad-grip', 'pad-key', 'pad-stick')):
            # (round, not cut in facets: up close, by the console, they showed)
            o.data.shade_smooth()
            o.data.set_sharp_from_angle(angle=math.radians(40.0))


def behind():
    """What is behind the eye, there only for what reflects to show it: the
    window across the room with the evening in it, the lamp over the desk.
    They light nothing and cast no shadow. (A lamp's glow lower down showed
    in the TV as a moon in the middle of it: taken out.)"""
    def ghost(o):
        o.visible_camera = False
        o.visible_diffuse = False
        o.visible_shadow = False
        o.visible_volume_scatter = False
        o.visible_transmission = False
        return o

    def glow(name, colour, strength):
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        b = m.node_tree.nodes['Principled BSDF']
        b.inputs['Base Color'].default_value = (0, 0, 0, 1)
        b.inputs['Emission Color'].default_value = (*colour, 1)
        b.inputs['Emission Strength'].default_value = strength
        return m
    sky = glow('evening', (0.26, 0.36, 0.60), float(arg('--evening', '0.45')))
    frame_m = principled('window-frame', (0.02, 0.018, 0.016), rough=0.8)
    ghost(box('window', (-76.0, 10.0, -16.0), (-75.0, 42.0, 10.0), sky))
    for a, b in (((-75.2, 25.6, -16.0), (-74.6, 26.4, 10.0)), ((-75.2, 10.0, -3.4), (-74.6, 42.0, -2.6)),
                 ((-75.2, 9.0, -17.0), (-74.6, 10.6, 11.0)), ((-75.2, 41.4, -17.0), (-74.6, 43.0, 11.0)),
                 ((-75.2, 9.0, -17.0), (-74.6, 43.0, -15.4)), ((-75.2, 9.0, 9.4), (-74.6, 43.0, 11.0))):
        ghost(box('window-bar', a, b, frame_m))
    lampm = glow('lamp-shade', (1.0, 0.70, 0.42), float(arg('--shade', '6.0')))
    ghost(cyl('shade', (-8.0, 44.0, CZ - 8.0), (0, 1, 0), 2.6, 1.1, lampm, seg=32))


# the stand on the left of the TV with one game face out
STAND = dict(z=CZ - 16.0, x=52.0, lean=0.16, yaw=math.radians(7.0))   # (at the left end: clear of the
#                                                    cabinet's side; turned a little to the eye)


def set_board(look):
    """The board for the TV look: its front, and what keeps to it."""
    global BX0, CASE_FRONT
    BX0 = BOARD_FRONT[look]
    CASE_FRONT = BX0 + 0.45
    CON['x0'] = BX0 + 1.1
    CON['x1'] = CON['x0'] + 6.5
    STAND['x'] = BX0 + 2.9


STAND_PIVOT = []


def stand():
    """The stand with the one played last on it, its cover to the room,
    leant back about its foot and turned a little towards the eye (as a
    hand would have stood it, 2026-12-15)."""
    s = STAND
    # made about the foot, on an empty there that is leant and turned
    pivot = bpy.data.objects.new('stand-pivot', None)
    COLL.objects.link(pivot)
    pivot.location = R(s['x'], BY1, s['z'])
    pivot.rotation_euler = Euler((0, 0, s['yaw']), 'XYZ')
    foot = box('stand', (-1.2, 0.0, -2.0), (0.6, 0.35, 2.0), BRASS, bevel=0.1)
    foot.parent = pivot
    lean = bpy.data.objects.new('stand-lean', None)
    COLL.objects.link(lean)
    lean.parent = pivot
    lean.location = R(0.0, 0.35, 0.0)
    lean.rotation_euler = Euler((0, s['lean'], 0), 'XYZ')
    c = principled('case-back', (0.015, 0.018, 0.028), rough=0.3, coat=0.4)
    o = box('shown', (-CASE_W / 2, 0.0, -CASE_D / 2), (CASE_W / 2, CASE_H, CASE_D / 2), c, bevel=0.05)
    o.parent = lean
    cover = box('shown-cover', (-CASE_W / 2 - 0.01, 0.12, -CASE_D / 2 + 0.12),
                (-CASE_W / 2, CASE_H - 0.12, CASE_D / 2 - 0.12), COVER_WHITE)
    cover.parent = lean
    STAND_PIVOT[:] = [lean]


def to_room(v):
    """A point in Blender's metres back in the room's units."""
    return (v.x / UNIT, v.z / UNIT, -v.y / UNIT)


def stand_quad():
    """The cover's four corners (top left, top right, bottom right, bottom
    left, as seen): its front face, through the stand's lean and turn."""
    bpy.context.view_layer.update()
    m = STAND_PIVOT[0].matrix_world
    dx = -CASE_W / 2 - 0.01
    return [to_room(m @ R(dx, dy, dz)) for (dy, dz) in
            ((CASE_H - 0.12, -CASE_D / 2 + 0.12), (CASE_H - 0.12, CASE_D / 2 - 0.12),
             (0.12, CASE_D / 2 - 0.12), (0.12, -CASE_D / 2 + 0.12))]


# the clock on the wall, up beside the TV over the console's end: its face,
# without hands (over the TV it would make the picture tall, and everything
# in it small)
CLOCK = dict(y=float(arg('--clock-y', '10.5')), z=float(arg('--clock-z', str(CZ + 26.0))),
             r=float(arg('--clock-r', '3.8')))


CLOCK_TILT = math.radians(float(arg('--clock-tilt', '1.6')))   # hung not quite straight (2026-12-15)
CLOCK_PIVOT = []


def clock_points():
    """The middle of the face, and where 12 and 3 are on its rim (the hands'
    frame, draw.c), through the clock's tilt: room points."""
    c = CLOCK
    x = WALL_X - 1.0
    ct, st = math.cos(CLOCK_TILT), math.sin(CLOCK_TILT)
    r = c['r'] * 0.86
    return ((x, c['y'], c['z']), (x, c['y'] + r * ct, c['z'] + r * st), (x, c['y'] - r * st, c['z'] + r * ct))


def wall_clock():
    """A wall clock of walnut with a paper face, its hours in numbers and its
    minutes in ticks, under a glass; hung a little off true. draw.c puts the
    hands on (clock_points)."""
    c = CLOCK
    pivot = bpy.data.objects.new('clock-pivot', None)
    COLL.objects.link(pivot)
    pivot.location = R(WALL_X, c['y'], c['z'])
    pivot.rotation_euler = Euler((CLOCK_TILT, 0, 0), 'XYZ')
    CLOCK_PIVOT[:] = [pivot]
    parts = []
    parts.append(cyl('clock-rim', (-0.45, 0, 0), (1, 0, 0), c['r'], 0.45, WALNUT_X, seg=96, bevel=0.12))
    face = principled('clock-face', (0.86, 0.82, 0.72), rough=0.6)
    g = G(face)
    obj = g.coords('Object', (1, 1, 1))
    mott = g.noise(obj, 40.0, 4.0, 0.6)
    g.link(g.mix(g.step(mott, 0.35, 0.7, 0.0, 0.10), (0.86, 0.82, 0.72), (0.74, 0.68, 0.56)),
           g.bsdf.inputs['Base Color'])
    parts.append(cyl('clock-face', (-0.92, 0, 0), (1, 0, 0), c['r'] * 0.86, 0.02, face, seg=96))
    ink = principled('clock-ink', (0.06, 0.05, 0.04), rough=0.6)
    rr0 = c['r'] * 0.86 - 0.16
    for i in range(60):
        a = i * math.pi / 30
        ln = 0.42 if i % 5 == 0 else 0.20
        wd = 0.10 if i % 5 == 0 else 0.035
        rr = rr0 - ln / 2
        o = box('tick', (-0.012, -ln / 2, -wd / 2), (0.012, ln / 2, wd / 2), ink)
        o.location = R(-0.95, math.cos(a) * rr, math.sin(a) * rr)
        o.rotation_euler = Euler((a, 0, 0), 'XYZ')
        parts.append(o)
    # the hours in numbers, upright, inside the ticks
    from mathutils import Matrix
    turn = Matrix(((0, 0, -1), (-1, 0, 0), (0, 1, 0))).to_euler()
    rn = rr0 - 0.42 - 0.50
    for i in range(1, 13):
        a = i * math.pi / 6
        cu = bpy.data.curves.new('hour%d' % i, 'FONT')
        cu.body = str(i)
        cu.align_x = 'CENTER'
        cu.align_y = 'CENTER'
        cu.size = 0.60 * UNIT
        cu.space_character = 0.92
        o = bpy.data.objects.new('hour%d' % i, cu)
        COLL.objects.link(o)
        o.location = R(-0.955, math.cos(a) * rn, math.sin(a) * rn)
        o.rotation_euler = turn
        o.data.materials.append(ink)
        parts.append(o)
    parts.append(cyl('clock-pin', (-1.05, 0, 0), (1, 0, 0), 0.18, 0.1, BRASS))
    # a glass over it
    glass = bpy.data.materials.new('clock-glass')
    glass.use_nodes = True
    b = glass.node_tree.nodes['Principled BSDF']
    b.inputs['Transmission Weight'].default_value = 1.0
    b.inputs['Roughness'].default_value = 0.02
    b.inputs['Base Color'].default_value = (1, 1, 1, 1)
    parts.append(cyl('clock-glass', (-1.25, 0, 0), (1, 0, 0), c['r'] * 0.88, 0.03, glass, seg=96))
    for o in parts:
        o.parent = pivot


# ---------------------------------------------------------------- the TVs

TVS = {}


def tv_flat():
    """A plain flat set on a foot."""
    w, h = 25.97, 14.6
    cz, cy = CZ, BY1 + 2.0 + h / 2
    x = 55.0
    box('tv-body', (x, cy - h / 2 - 0.45, cz - w / 2 - 0.45), (x + 1.2, cy + h / 2 + 0.45, cz + w / 2 + 0.45), SATIN,
        bevel=0.12)
    scr = screen_glass('screen-off')
    box('tv-screen', (x - 0.05, cy - h / 2, cz - w / 2), (x, cy + h / 2, cz + w / 2), scr)
    box('tv-rule', (x - 0.06, cy - h / 2 - 0.36, cz - 2.8), (x - 0.02, cy - h / 2 - 0.26, cz + 2.8), BRASS)
    box('tv-neck', (x + 0.4, BY1, cz - 1.2), (x + 1.0, cy - h / 2, cz + 1.2), SATIN, bevel=0.1)
    box('tv-foot', (x - 1.6, BY1, cz - 4.5), (x + 2.4, BY1 + 0.3, cz + 4.5), SATIN, bevel=0.1)
    return [(x - 0.05, cy + h / 2, cz - w / 2), (x - 0.05, cy + h / 2, cz + w / 2),
            (x - 0.05, cy - h / 2, cz + w / 2), (x - 0.05, cy - h / 2, cz - w / 2)]


def tv_tube():
    """A deep tube set: a grey case, the glass bowed, a grille under it."""
    w, h, d = 21.0, 18.0, 15.5
    cz = CZ
    y0 = BY1
    x = 44.0
    case = principled('tube-case', (0.17, 0.17, 0.175), rough=0.45, coat=0.2)
    dark = principled('tube-dark', (0.03, 0.03, 0.035), rough=0.5)
    box('tube-body', (x, y0 + 0.4, cz - w / 2), (x + d, y0 + h, cz + w / 2), case, bevel=0.9, seg=4)
    box('tube-foot', (x + 1.5, y0, cz - w / 2 + 1.5), (x + d - 2, y0 + 0.4, cz + w / 2 - 1.5), dark, bevel=0.1)
    sw, sh = 16.0, 12.0
    sy = y0 + 0.4 + h - 1.6 - sh / 2
    bezel = principled('tube-bezel', (0.05, 0.05, 0.055), rough=0.4)
    box('tube-bezel', (x - 0.25, sy - sh / 2 - 0.9, cz - sw / 2 - 0.9), (x + 0.2, sy + sh / 2 + 0.9,
        cz + sw / 2 + 0.9), bezel, bevel=0.6, seg=4)
    # the glass, bowed: a sphere's cap in front of the bezel
    glass = screen_glass('tube-glass', (0.015, 0.02, 0.018))
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=24, y_segments=24, size=1.0)
    mx = max(abs(v.co.x) for v in bm.verts) or 1.0
    my = max(abs(v.co.y) for v in bm.verts) or 1.0
    for v in bm.verts:
        u, vv = v.co.x / mx, v.co.y / my          # -1..1
        bulge = 0.55 * (1.0 - 0.5 * (u * u + vv * vv))
        # towards the room is -x; the room's z (across) is Blender's -y
        v.co = Vector((-bulge * UNIT, -u * sw / 2 * UNIT, vv * sh / 2 * UNIT))
    me = bpy.data.meshes.new('tube-glass')
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new('tube-glass', me)
    COLL.objects.link(o)
    o.location = R(x - 0.25, sy, cz)
    me.materials.append(glass)
    me.shade_smooth()
    grille = principled('tube-grille', (0.08, 0.08, 0.085), rough=0.7)
    for i in range(7):
        yy = y0 + 1.2 + i * 0.32
        box('grille', (x - 0.1, yy, cz - sw / 2), (x + 0.1, yy + 0.14, cz + sw / 2 - 4.0), grille)
    for i, dz in enumerate((sw / 2 - 2.6, sw / 2 - 1.0)):
        cyl('knob', (x - 0.3, y0 + 1.8, cz + dz), (1, 0, 0), 0.55, 0.3, dark)
    # the screen's corners on the glass's middle plane
    return [(x - 0.6, sy + sh / 2, cz - sw / 2), (x - 0.6, sy + sh / 2, cz + sw / 2),
            (x - 0.6, sy - sh / 2, cz + sw / 2), (x - 0.6, sy - sh / 2, cz - sw / 2)]


def tv_cabinet():
    """A set in a walnut cabinet on short legs: the screen on the left, a
    cloth and two brass knobs on the right."""
    w, h, d = 26.4, 16.5, 12.0     # (clear of the console beside it)
    z0, z1 = CZ - w / 2, CZ + w / 2
    y0 = BY1 + 1.2
    x = 46.5
    box('cab-body', (x, y0, z0), (x + d, y0 + h, z1), WALNUT_Y, bevel=0.6, seg=4)
    for zz in (z0 + 2.0, z1 - 2.0):
        for xx in (x + 1.5, x + d - 1.5):
            cyl('cab-leg', (xx, BY1 + 0.6, zz), (0, 1, 0), 0.45, 0.6, WALNUT_Z)
    sw, sh = 15.6, 11.7
    sz = z0 + 1.6 + sw / 2
    sy = y0 + h / 2 + 0.3
    bezel = principled('cab-bezel', (0.06, 0.05, 0.04), rough=0.35, coat=0.3)
    box('cab-bezel', (x - 0.2, sy - sh / 2 - 0.8, sz - sw / 2 - 0.8), (x + 0.3, sy + sh / 2 + 0.8, sz + sw / 2 + 0.8),
        bezel, bevel=0.5, seg=4)
    glass = screen_glass('cab-glass', (0.014, 0.018, 0.016))
    box('cab-glass', (x - 0.32, sy - sh / 2, sz - sw / 2), (x - 0.2, sy + sh / 2, sz + sw / 2), glass, bevel=0.4)
    cloth = principled('cab-cloth', (0.32, 0.25, 0.17), rough=0.95)
    cz = z1 - 1.2 - 3.1
    box('cab-cloth', (x - 0.1, y0 + 4.5, cz - 2.9), (x + 0.1, y0 + h - 1.4, cz + 2.9), cloth)
    for i in range(2):
        cyl('cab-knob', (x - 0.45, y0 + 2.2, cz - 1.5 + i * 3.0), (1, 0, 0), 0.75, 0.4, BRASS)
    return [(x - 0.32, sy + sh / 2, sz - sw / 2), (x - 0.32, sy + sh / 2, sz + sw / 2),
            (x - 0.32, sy - sh / 2, sz + sw / 2), (x - 0.32, sy - sh / 2, sz - sw / 2)]


# ---------------------------------------------------------------- the signs
#
# The boards are made here blank: draw.c paints the words on, in the desk's
# language, and hangs them (swinging on their nail when touched) or leans them where they go.
# A board of oak with an arrow's head, a panel painted cream on it for the words, hung by a
# twine from two screw eyes over a nail; the one leant in a bay is a plain board.

SIGN = dict(w=9.6, h=3.6, point=1.7, thick=0.42, margin=0.38, z=CZ - 25.0, nail_y=13.6, drop=2.3)
BOARD = dict(w=7.2, h=4.8, thick=0.36, margin=0.46)


def sign_materials():
    oak = wood('sign-oak', dark=(0.105, 0.060, 0.030), light=(0.270, 0.165, 0.088), axis='Y', scale=1.6, coat=0.18)
    if 'sign-paint' in MATS:
        paint = MATS['sign-paint']
    else:
        # brushed on by hand: a little uneven, a little worn at the edges of the strokes
        paint = principled('sign-paint', (0.80, 0.73, 0.57), rough=0.6, coat=0.08)
        g = G(paint)
        nz = g.node('ShaderNodeTexNoise', Scale=38.0, Detail=5.0, Roughness=0.6)
        ramp = g.node('ShaderNodeValToRGB')
        ramp.color_ramp.elements[0].color = (0.70, 0.62, 0.47, 1)
        ramp.color_ramp.elements[1].color = (0.84, 0.78, 0.62, 1)
        g.link(nz.outputs['Fac'], ramp.inputs['Fac'])
        g.link(ramp.outputs['Color'], g.bsdf.inputs['Base Color'])
        bump = g.node('ShaderNodeBump', Strength=0.05, Distance=0.001)
        g.link(nz.outputs['Fac'], bump.inputs['Height'])
        g.link(bump.outputs['Normal'], g.bsdf.inputs['Normal'])
    twine = principled('twine', (0.40, 0.31, 0.19), rough=0.9)
    return oak, paint, twine


def sign_outline(w, h, point, side):
    """The board's edge (u right, v up, about its middle), an arrow's head on side ('left',
    'right', or None for a plain board)."""
    hw, hh = w / 2, h / 2
    if side == 'left':
        return [(-hw, 0.0), (-hw + point, hh), (hw, hh), (hw, -hh), (-hw + point, -hh)]
    if side == 'right':
        return [(hw, 0.0), (hw - point, -hh), (-hw, -hh), (-hw, hh), (hw - point, hh)]
    return [(-hw, hh), (hw, hh), (hw, -hh), (-hw, -hh)]


def slab(name, centre, U, V, N, outline, thick, mat, bevel=0.0):
    """A flat piece cut to outline (u, v about centre along U and V, room directions), thick
    along N (its face towards +N)."""
    bm = bmesh.new()
    def at(u, v, t):
        return R(*(centre[i] + u * U[i] + v * V[i] + t * N[i] for i in range(3)))
    front = [bm.verts.new(at(u, v, thick / 2)) for (u, v) in outline]
    back = [bm.verts.new(at(u, v, -thick / 2)) for (u, v) in outline]
    bm.faces.new(front)
    bm.faces.new(list(reversed(back)))
    n = len(outline)
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new([front[j], front[i], back[i], back[j]])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    COLL.objects.link(o)
    me.materials.append(mat)
    if bevel > 0:
        bv = o.modifiers.new('bevel', 'BEVEL')
        bv.width = bevel * UNIT
        bv.segments = 3
        bv.limit_method = 'ANGLE'
        bv.harden_normals = True
        me.shade_smooth()
    return o


def rod(name, a, b, r, mat):
    """A thin round piece from room point a to b."""
    mid = tuple((a[i] + b[i]) / 2 for i in range(3))
    half = math.sqrt(sum((b[i] - a[i]) ** 2 for i in range(3))) / 2
    return cyl(name, mid, tuple(b[i] - a[i] for i in range(3)), r, half, mat, seg=12)


def centroid_u(outline):
    """Where along u the board balances (its middle of area): the nail goes over it."""
    a = cx = 0.0
    n = len(outline)
    for i in range(n):
        x0, y0 = outline[i]
        x1, y1 = outline[(i + 1) % n]
        c = x0 * y1 - x1 * y0
        a += c
        cx += (x0 + x1) * c
    return cx / (3.0 * a)


def hang_sign(nail, U, V, N, side, wall_gap=0.18):
    """The board hung by its twine from a nail at room point nail (its face along N, U to the
    right as seen, V up). The parts, the board's middle, and where its panel's corners are."""
    s = SIGN
    oak, paint, twine = sign_materials()
    ol = sign_outline(s['w'], s['h'], s['point'], side)
    uc = centroid_u(ol)
    hh = s['h'] / 2
    # the board's middle: under the nail by the twine and half the board, the balance under the nail
    drop = s['drop'] + hh
    centre = tuple(nail[i] - uc * U[i] - drop * V[i] + (wall_gap + s['thick'] / 2) * N[i] for i in range(3))
    parts = [slab('sign-board', centre, U, V, N, ol, s['thick'], oak, bevel=0.09)]
    m, p = s['margin'], s['point']
    u0, u1 = (-s['w'] / 2 + p + m, s['w'] / 2 - m) if side == 'left' else \
        (-s['w'] / 2 + m, s['w'] / 2 - p - m) if side == 'right' else (-s['w'] / 2 + m, s['w'] / 2 - m)
    v0, v1 = -hh + m, hh - m
    panel = [(u0, v1), (u1, v1), (u1, v0), (u0, v0)]
    pc = tuple(centre[i] + (s['thick'] / 2 + 0.012) * N[i] for i in range(3))
    parts.append(slab('sign-panel', pc, U, V, N, panel, 0.024, paint, bevel=0.008))
    corners = [tuple(pc[i] + u * U[i] + v * V[i] + 0.012 * N[i] for i in range(3)) for (u, v) in panel]
    # the screw eyes either side of the balance, and the twine up from them over the nail
    nail_head = tuple(nail[i] + 0.10 * N[i] for i in range(3))
    for k, du in enumerate((-3.3, 3.3)):
        u = uc + du
        eye = tuple(centre[i] + u * U[i] + (hh + 0.12) * V[i] for i in range(3))
        parts.append(cyl('sign-eye%d' % k, eye, V, 0.13, 0.12, BRASS, seg=16))
        parts.append(rod('sign-twine%d' % k, eye, nail_head, 0.045, twine))
    parts.append(cyl('sign-nail', nail_head, N, 0.17, 0.07, BRASS, seg=24))
    return parts, centre, corners


def lean_board(centre, U, V, N):
    """The plain board, face on (for gs-board.png): its parts and its panel's corners."""
    b = BOARD
    oak, paint, _ = sign_materials()
    ol = sign_outline(b['w'], b['h'], 0.0, None)
    parts = [slab('board', centre, U, V, N, ol, b['thick'], oak, bevel=0.08)]
    m = b['margin']
    hw, hh = b['w'] / 2, b['h'] / 2
    panel = [(-hw + m, hh - m), (hw - m, hh - m), (hw - m, -hh + m), (-hw + m, -hh + m)]
    pc = tuple(centre[i] + (b['thick'] / 2 + 0.012) * N[i] for i in range(3))
    parts.append(slab('board-panel', pc, U, V, N, panel, 0.024, MATS['sign-paint'], bevel=0.008))
    corners = [tuple(pc[i] + u * U[i] + v * V[i] + 0.012 * N[i] for i in range(3)) for (u, v) in panel]
    return parts, corners


def face_on(width_units, height_units, px_w):
    """An eye looking straight at the room's +x from far off, seeing width_units across:
    for the boards made face on. Returns it and the picture's size."""
    cd = bpy.data.cameras.new('face-on')
    cd.type = 'ORTHO'
    cd.sensor_fit = 'HORIZONTAL'
    cd.ortho_scale = width_units * UNIT
    cd.clip_start = 0.01
    cd.clip_end = 10.0
    o = bpy.data.objects.new('face-on', cd)
    COLL.objects.link(o)
    o.location = R(-40.0, 0.0, 0.0)
    o.rotation_euler = (R(1.0, 0.0, 0.0) - R(0.0, 0.0, 0.0)).to_track_quat('-Z', 'Y').to_euler()
    SCENE.camera = o
    px_h = int(round(px_w * height_units / width_units))
    return o, px_w, px_h


def signs(meta_out):
    """--only signs: the three boards and gs-signs.json."""
    out = {}
    # 1. the way back to ALL APPS, on the wall left of the TV: as the wall's eye sees it, in the
    # wall's light, all else held out (clear) and the picture cut to the board
    set_board('flat')
    h = int(round(WIDTH * FOV_Y / FOV_X))
    cam, _ = wall_scene(tv='flat')
    before = set(bpy.data.objects.keys())
    nail = (WALL_X - 0.12, SIGN['nail_y'], SIGN['z'])
    parts, centre, corners = hang_sign(nail, (0, 0, 1), (0, 1, 0), (-1, 0, 0), 'left')
    mine = set(o.name for o in parts)
    for o in bpy.data.objects:
        if o.type == 'MESH' and o.name not in mine:
            o.is_holdout = True
    settings(WIDTH, h, transparent=True)
    bpy.context.view_layer.update()
    xs, ys = [], []
    for o in parts:
        for c in o.bound_box:
            v = world_to_camera_view(SCENE, cam, o.matrix_world @ Vector(c))
            xs.append(v.x * WIDTH)
            ys.append((1.0 - v.y) * h)
    pad = 12
    x0, x1 = max(0, int(min(xs)) - pad), min(WIDTH, int(math.ceil(max(xs))) + pad)
    y0, y1 = max(0, int(min(ys)) - pad), min(h, int(math.ceil(max(ys))) + pad)
    r = SCENE.render
    r.use_border, r.use_crop_to_border = True, True
    r.border_min_x, r.border_max_x = x0 / WIDTH, x1 / WIDTH
    r.border_min_y, r.border_max_y = 1.0 - y1 / h, 1.0 - y0 / h
    render('gs-sign-wall.png')
    r.use_border = False
    out['wall'] = {'box': [x0, y0, x1 - x0, y1 - y0], 'nail': frame(cam, nail, WIDTH, h),
                   'centre': frame(cam, centre, WIDTH, h),
                   'panel': [frame(cam, p, WIDTH, h) for p in corners]}
    # 2. the way to the game space, face on, pointing right, in a lamp's warm light from up on
    # the left (as the bookcase's is)
    clear()
    materials()
    s = SIGN
    span_w, span_h = s['w'] + 1.6, s['h'] + s['drop'] + 1.6
    nail = (0.0, s['drop'] + s['h'] / 2 + 0.3, 0.0)
    parts, centre, corners = hang_sign(nail, (0, 0, 1), (0, 1, 0), (-1, 0, 0), 'right', wall_gap=0.0)
    # (held about the picture's middle: the board and its twine)
    mid_y = nail[1] - span_h / 2 + 0.5
    for o in parts:
        o.location = o.location - Vector((0, 0, mid_y * UNIT))
    light_area('key', (-30.0, 30.0 - mid_y, -22.0), (0.0, -mid_y, 0.0), 14.0, 14.0, 110.0, (1.0, 0.86, 0.66))
    light_area('fill', (-30.0, -6.0 - mid_y, 26.0), (0.0, -mid_y, 0.0), 20.0, 20.0, 22.0, (0.78, 0.82, 0.95))
    w = bpy.data.worlds.new('none')
    SCENE.world = w
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs['Color'].default_value = (0.03, 0.025, 0.02, 1)
    cam, pw, ph = face_on(span_w, span_h, 1100)
    settings(pw, ph, transparent=True)
    bpy.context.view_layer.update()
    nail_s = (nail[0], nail[1] - mid_y, nail[2])
    out['games'] = {'size': [pw, ph], 'nail': frame(cam, nail_s, pw, ph),
                    'panel': [frame(cam, (p[0], p[1] - mid_y, p[2]), pw, ph) for p in corners],
                    'units_per_px': span_w / pw}
    render('gs-sign-games.png')
    # 3. the board leant in a bay, face on, its light even (draw.c lights it as it stands)
    clear()
    materials()
    b = BOARD
    parts, corners = lean_board((0.0, 0.0, 0.0), (0, 0, 1), (0, 1, 0), (-1, 0, 0))
    # (lit evenly from everywhere and shown as it is, not through the film's curve: what comes
    # out is near enough the board's own colours, its bevels' shading in them)
    w = bpy.data.worlds.new('even')
    SCENE.world = w
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs['Color'].default_value = (1.0, 1.0, 1.0, 1)
    w.node_tree.nodes['Background'].inputs['Strength'].default_value = 1.0
    cam, pw, ph = face_on(b['w'] + 0.2, b['h'] + 0.2, 900)
    settings(pw, ph, transparent=True)
    SCENE.view_settings.view_transform = 'Standard'
    SCENE.view_settings.look = 'None'
    bpy.context.view_layer.update()
    out['board'] = {'size': [pw, ph], 'panel': [frame(cam, p, pw, ph) for p in corners],
                    'units': [b['w'] + 0.2, b['h'] + 0.2], 'board': [b['w'], b['h'], b['thick']]}
    render('gs-board.png')
    with open(os.path.join(OUT, 'gs-signs.json'), 'w') as f:
        json.dump(out, f, indent=1)
    print('gamespace.py: wrote gs-signs.json')


# ---------------------------------------------------------------- light, eye, render


def lights():
    # the room's own light falling on the wall from over the desk, and a
    # wash from the ceiling over the TV
    light_spot('lamp', (-8.0, 46.0, CZ - 8.0), (56.0, 0.0, CZ), 300.0, (1.0, 0.84, 0.60), 6.0, 62, 0.9)
    light_area('wash', (52.0, 46.0, CZ), (60.0, 8.0, CZ), 34.0, 5.0, 22.0, (1.0, 0.86, 0.64))
    light_area('fill', (10.0, 30.0, 52.0), (60.0, 0.0, CZ), 20.0, 20.0, 3.0, (0.70, 0.78, 0.95))
    w = bpy.data.worlds.new('room')
    SCENE.world = w
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs['Color'].default_value = (0.020, 0.016, 0.012, 1)
    w.node_tree.nodes['Background'].inputs['Strength'].default_value = 1.0


def eye():
    cd = bpy.data.cameras.new('eye')
    cd.sensor_fit = 'HORIZONTAL'
    cd.sensor_width = 36.0
    cd.lens = 36.0 / FOV_X
    cd.clip_start = 0.02
    cd.clip_end = 60.0
    o = bpy.data.objects.new('eye', cd)
    COLL.objects.link(o)
    o.location = R(*EYE)
    o.rotation_euler = (R(*LOOK_AT) - R(*EYE)).to_track_quat('-Z', 'Y').to_euler()
    SCENE.camera = o
    return o


# The eye gone up to the console (2026-12-12): along the line from the wall's eye to the
# middle of the slot, NEAR_Z times nearer, looking the same way (level, at the
# wall) with the lens shifted to put the slot in the middle -- so that the
# wall's picture made bigger about the slot is this one, for what stands as
# far out as the console's front. A little more round it than a screen shows.
NEAR_Z = float(arg('--near-z', '3.2'))
NEAR_FOV_X = 1.28
NEAR_W, NEAR_H = 2048, 1440


def near_eye():
    S = slot_mid()
    P = tuple(EYE[i] + (S[i] - EYE[i]) * (1.0 - 1.0 / NEAR_Z) for i in range(3))
    cd = bpy.data.cameras.new('near')
    cd.sensor_fit = 'HORIZONTAL'
    cd.sensor_width = 36.0
    cd.lens = 36.0 / NEAR_FOV_X
    cd.clip_start = 0.02
    cd.clip_end = 60.0
    dx = S[0] - P[0]
    # (z is to the right facing the wall; shifts are in widths of the frame)
    cd.shift_x = ((S[2] - P[2]) / dx) / NEAR_FOV_X
    cd.shift_y = ((S[1] - P[1]) / dx) / NEAR_FOV_X
    o = bpy.data.objects.new('near', cd)
    COLL.objects.link(o)
    o.location = R(*P)
    o.rotation_euler = (R(*LOOK_AT) - R(*EYE)).to_track_quat('-Z', 'Y').to_euler()
    SCENE.camera = o
    return o, P


def settings(w, h, transparent=False):
    r = SCENE.render
    r.engine = 'CYCLES'
    r.resolution_x, r.resolution_y = w, h
    r.resolution_percentage = 100
    r.film_transparent = transparent
    r.image_settings.file_format = 'PNG'
    r.image_settings.color_mode = 'RGBA' if transparent else 'RGB'
    r.image_settings.color_depth = '8'
    cy = SCENE.cycles
    cy.device = 'CPU'
    if DEVICE != 'CPU':
        cprefs = bpy.context.preferences.addons['cycles'].preferences
        cprefs.compute_device_type = DEVICE
        cprefs.get_devices()
        gpus = [dv for dv in cprefs.devices if dv.type == DEVICE]
        if not gpus:
            sys.exit('gamespace.py: there is no %s device here' % DEVICE)
        for dv in cprefs.devices:
            dv.use = dv.type == DEVICE
        cy.device = 'GPU'
        print('gamespace.py: rendering on %s' % ', '.join(dv.name for dv in gpus))
    cy.samples = SAMPLES
    cy.use_adaptive_sampling = True
    cy.adaptive_threshold = 0.015
    cy.max_bounces = 6
    cy.glossy_bounces = 3
    cy.transparent_max_bounces = 8
    cy.seed = 0
    cy.use_denoising = bool(getattr(bpy.app.build_options, 'openimagedenoise', True))
    if cy.use_denoising:
        cy.denoiser = 'OPENIMAGEDENOISE'
    SCENE.view_settings.view_transform = 'AgX'
    SCENE.view_settings.look = 'AgX - Medium High Contrast'
    SCENE.view_settings.exposure = float(arg('--exposure', '0.0'))


def render(name):
    SCENE.render.filepath = os.path.join(OUT, name)
    bpy.ops.render.render(write_still=True)
    print('gamespace.py: wrote', name)


def frame(cam, p, w, h):
    """Where a room point lands in the picture, in pixels from the top left."""
    v = world_to_camera_view(SCENE, cam, R(*p))
    return [round(v.x * w, 2), round((1.0 - v.y) * h, 2)]


def wall_scene(tv=None, cases=False):
    """The wall with the TV look tv on its board (and what lives there), a
    blank case in every place (cases True, or 'even' / 'odd': every other
    one), lit; the eye. Returns the eye and the TV's screen."""
    clear()
    materials()
    room()
    bookcase()
    console()
    stand()
    wall_clock()
    lights()
    if tv:
        socket_and_leads(tv)
        remote(tv)
        gamepad(tv)
    behind()
    if cases:
        cases_in_bays(cases if isinstance(cases, str) else None)
    quad = None
    made = set(bpy.data.objects.keys())
    if tv:
        quad = {'flat': tv_flat, 'tube': tv_tube, 'cabinet': tv_cabinet}[tv]()
        TV_SCREEN[tv] = quad
    cam = eye()
    # the TV's own pieces, for how high it stands in the picture
    global TV_PIECES
    TV_PIECES = [o for o in bpy.data.objects if o.name not in made and o.type == 'MESH']
    return cam, quad


TV_PIECES = []
TV_SCREEN = {}


def tv_top(cam, w, h):
    """The highest any of the TV's pieces reaches in the picture (pixels from
    the top), its shadow not counted."""
    bpy.context.view_layer.update()
    top = h
    for o in TV_PIECES:
        for c in o.bound_box:
            v = world_to_camera_view(SCENE, cam, o.matrix_world @ Vector(c))
            top = min(top, (1.0 - v.y) * h)
    return round(top, 2)


def rrect(cx, cz, w, h, r, n=6):
    """A rounded rectangle round cx, cz in the case's x and z: its outline,
    going round anticlockwise seen from in front."""
    pts = []
    for (x, z, a0) in ((cx + w / 2 - r, cz + h / 2 - r, 0), (cx - w / 2 + r, cz + h / 2 - r, 90),
                       (cx - w / 2 + r, cz - h / 2 + r, 180), (cx + w / 2 - r, cz - h / 2 + r, 270)):
        for i in range(n + 1):
            a = math.radians(a0 + 90.0 * i / n)
            pts.append((x + r * math.cos(a), z + r * math.sin(a)))
    return pts


def circle(cx, cz, r, n=96):
    return [(cx + r * math.cos(2 * math.pi * i / n), cz + r * math.sin(2 * math.pi * i / n)) for i in range(n)]


def case_mesh(name, faces_of, mat, parent, bevel=0.0004, smooth=True):
    """A mesh in the case's frame (metres, y away from the eye) made by
    faces_of(bm), its edges softened, under parent."""
    bm = bmesh.new()
    faces_of(bm)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    COLL.objects.link(o)
    me.materials.append(mat)
    if bevel > 0:
        bv = o.modifiers.new('bevel', 'BEVEL')
        bv.width = bevel
        bv.segments = 2
        bv.limit_method = 'ANGLE'
        bv.angle_limit = math.radians(40)
        bv.harden_normals = True
    if smooth:
        me.shade_smooth()
    o.parent = parent
    return o


def prism(name, pts, y0, y1, mat, parent, bevel=0.0004):
    """A flat piece cut to the outline pts (x, z), from y0 (its front) to y1."""
    def faces(bm):
        a = [bm.verts.new((x, y0, z)) for (x, z) in pts]
        b = [bm.verts.new((x, y1, z)) for (x, z) in pts]
        bm.faces.new(a)
        bm.faces.new(list(reversed(b)))
        n = len(pts)
        for i in range(n):
            j = (i + 1) % n
            bm.faces.new([a[i], a[j], b[j], b[i]])
    return case_mesh(name, faces, mat, parent, bevel)


def ring(name, outer, inner, y0, y1, mat, parent, bevel=0.0003):
    """The band between two outlines with as many points (a rim, a ring),
    from y0 to y1."""
    def faces(bm):
        n = len(outer)
        oa = [bm.verts.new((x, y0, z)) for (x, z) in outer]
        ob = [bm.verts.new((x, y1, z)) for (x, z) in outer]
        ia = [bm.verts.new((x, y0, z)) for (x, z) in inner]
        ib = [bm.verts.new((x, y1, z)) for (x, z) in inner]
        for i in range(n):
            j = (i + 1) % n
            bm.faces.new([oa[i], oa[j], ia[j], ia[i]])
            bm.faces.new([ob[j], ob[i], ib[i], ib[j]])
            bm.faces.new([oa[j], oa[i], ob[i], ob[j]])
            bm.faces.new([ia[i], ia[j], ib[j], ib[i]])
    return case_mesh(name, faces, mat, parent, bevel)


CASE_PARTS = {}
# The open case is held a little tipped back, its top away from the eye (as one
# open on the desk in front of you is seen): the light from up behind the eye
# shines off it (2026-12-15; it was tipped the other way, 8 degrees, and showed
# no shine). draw.c tips its case as the picture's (GS_CASE_TIP_DEG).
CASE_TIP = float(arg('--case-tip', '-8.0'))


def case_scene(with_disc=True):
    """A case open like a book, face on, a little tipped back, as a game's
    case is (2026-12-15, made again to be the real thing):
    each half a tray with a rim round it, the corners rounded; on the left
    a card held at its outer edge by two clips, lying a little bowed; on the
    right the hub -- a button in a ring of petals on a raised ring -- and a
    ridge round where the disc lies; the inside of the spine between them
    with its two hinge lines. The disc: clear at the hole and at its rim, a
    mirror band, its label blank (draw.c prints it). The plastic and the
    label are made light, for draw.c to lay colours over with MULTIPLY; their
    shine is rendered apart (shine()). Real sizes (metres): a case 190 tall,
    the disc 120 across."""
    clear()
    materials()
    # as thick as the cases on the shelf, for its height: each half is half
    # of it, the spine between them as wide as the case is thick (draw.c
    # turns a case like this one out of the shelf and opens it)
    height = 0.19
    thick = height * CASE_W / CASE_H
    t = thick / 2
    half_w = height * CASE_D / CASE_H
    plastic = principled('case', (0.60, 0.61, 0.64), rough=0.38, coat=0.35, coat_rough=0.08)
    g = G(plastic)
    obj = g.coords('Object', (1, 1, 1))
    # (moulded: a fine stipple in it)
    g.link(g.bump(g.noise(obj, 2600.0, 2.0, 0.5), 0.10, 0.00004), g.bsdf.inputs['Normal'])
    GLOSSY['case'] = (0.35, 0.5)
    paper = principled('card', (0.80, 0.79, 0.75), rough=0.8)
    g = G(paper)
    fib = g.noise(g.coords('Object', (1.0, 1.0, 1.0)), 900.0, 3.0, 0.6)
    g.link(g.bump(fib, 0.18, 0.00005), g.bsdf.inputs['Normal'])
    label = principled('label', (0.86, 0.86, 0.86), rough=0.42, coat=0.30, coat_rough=0.12)
    GLOSSY['label'] = (0.30, 0.5)
    silver = principled('silver', (0.86, 0.87, 0.89), rough=0.07, metal=1.0)
    clearp = principled('clear', (0.86, 0.89, 0.93), rough=0.03, spec=0.5)
    clearp.node_tree.nodes['Principled BSDF'].inputs['Alpha'].default_value = 0.22
    shine(SHINE)
    parent = bpy.data.objects.new('case', None)
    COLL.objects.link(parent)
    parent.rotation_euler = (math.radians(CASE_TIP), 0, 0)
    case_bits, disc_bits = [], []
    wall = 0.0016
    yf = t / 2 - wall                  # the trays' floor, its face to the eye
    for side in (-1, 1):
        cx = side * (half_w / 2 + thick / 2)
        outer = rrect(cx, 0.0, half_w, height, 0.0055)
        inner = rrect(cx, 0.0, half_w - 2 * wall, height - 2 * wall, 0.0055 - wall)
        case_bits.append(prism('floor', outer, yf, t / 2, plastic, parent))
        case_bits.append(ring('rim', outer, inner, -t / 2, yf + 0.0002, plastic, parent))
    # the spine's inside, between the halves at the back, its hinge lines
    sp = [(thick / 2 + 0.0006, height / 2 - 0.0025), (-thick / 2 - 0.0006, height / 2 - 0.0025),
          (-thick / 2 - 0.0006, -height / 2 + 0.0025), (thick / 2 + 0.0006, -height / 2 + 0.0025)]
    case_bits.append(prism('spine', sp, t / 2 - 0.0013, t / 2, plastic, parent, 0.0002))
    groove = principled('groove', (0.30, 0.31, 0.33), rough=0.6)
    for gx in (-thick / 2 + 0.0022, thick / 2 - 0.0022):
        gp = [(gx + 0.0004, height / 2 - 0.004), (gx - 0.0004, height / 2 - 0.004),
              (gx - 0.0004, -height / 2 + 0.004), (gx + 0.0004, -height / 2 + 0.004)]
        case_bits.append(prism('hinge', gp, t / 2 - 0.00135, t / 2 - 0.0011, groove, parent, 0.0))
    # the card on the left half, a little bowed off the floor in the middle
    card_c = (-(half_w / 2 + thick / 2), 0.0, 0.0)
    yc = yf - 0.0003
    cw, chh = 0.125, 0.178

    def card_faces(bm):
        nx, nz = 14, 20
        vs = []
        for j in range(nz + 1):
            row = []
            for i in range(nx + 1):
                u, v = i / nx * 2 - 1, j / nz * 2 - 1
                # (bowed a little, and its free edge -- the clips hold the other --
                # lifting off the floor, most at its lower corner)
                lift = max(0.0, (u - 0.35) / 0.65) ** 2 * (0.0030 + 0.0022 * max(0.0, -v))
                y = yc - 0.0016 * (1 - u * u) * (1 - 0.35 * v * v) - lift
                row.append(bm.verts.new((card_c[0] + u * cw / 2, y, v * chh / 2)))
            vs.append(row)
        for j in range(nz):
            for i in range(nx):
                bm.faces.new([vs[j][i], vs[j][i + 1], vs[j + 1][i + 1], vs[j + 1][i]])
    case_bits.append(case_mesh('card', card_faces, paper, parent, 0.0))
    # the two clips at its outer edge, over it
    for z in (0.072, -0.072):
        x0 = card_c[0] - cw / 2 - 0.0035
        cp = [(x0 + 0.0058, z + 0.0068), (x0, z + 0.0068), (x0, z - 0.0068), (x0 + 0.0058, z - 0.0068)]
        case_bits.append(prism('clip', cp, yc - 0.0017, yf, plastic, parent, 0.0003))
    # the hub on the right half, and the ridge round where the disc lies
    hx = half_w / 2 + thick / 2
    hub = (hx, 0.0, 0.0)
    ybase = yf - 0.0015                # the raised ring the disc rests on
    case_bits.append(prism('hub-ring', circle(hx, 0.0, 0.0135, 64), ybase, yf, plastic, parent, 0.0003))
    case_bits.append(ring('ridge', circle(hx, 0.0, 0.0624, 128), circle(hx, 0.0, 0.0612, 128), yf - 0.0010, yf,
                          plastic, parent, 0.0002))
    ytop = ybase - 0.0012 - 0.0018    # the hub stands through the disc's hole, over its face
    for k in range(8):
        a = 2 * math.pi * (k + 0.5) / 8
        ca, sa = math.cos(a), math.sin(a)
        r0, r1, hw = 0.0047, 0.0073, 0.0011
        pp = [(hx + ca * r1 - sa * hw * 0.8, ca * hw * 0.8 + sa * r1), (hx + ca * r0 - sa * hw, ca * hw + sa * r0),
              (hx + ca * r0 + sa * hw, -ca * hw + sa * r0), (hx + ca * r1 + sa * hw * 0.8, -ca * hw * 0.8 + sa * r1)]
        case_bits.append(prism('petal', list(reversed(pp)), ytop + 0.0005, ybase, plastic, parent, 0.0003))
    case_bits.append(prism('button', circle(hx, 0.0, 0.0042, 48), ytop, ybase, plastic, parent, 0.0006))
    # the disc on its ring: clear at the hole and the rim, a mirror band, the label
    if with_disc:
        y1, y0 = ybase, ybase - 0.0012
        disc_bits.append(ring('disc', circle(hx, 0.0, 0.0600, 192), circle(hx, 0.0, 0.0075, 192),
                              y0, y1, clearp, parent, 0.0002))
        disc_bits.append(ring('mirror', circle(hx, 0.0, 0.0232, 128), circle(hx, 0.0, 0.0172, 128), y0 + 0.0003,
                              y0 + 0.0004, silver, parent, 0.0))
        disc_bits.append(ring('data', circle(hx, 0.0, 0.0587, 192), circle(hx, 0.0, 0.0232, 192), y0 + 0.0004,
                              y0 + 0.0005, silver, parent, 0.0))
        disc_bits.append(ring('label', circle(hx, 0.0, 0.0585, 192), circle(hx, 0.0, 0.0232, 192), y0 - 0.00006,
                              y0 + 0.0001, label, parent, 0.0))
    # light: warm from the upper left, a fill, and a dim room for the mirror band to show
    lk = float(arg('--case-light', '0.62'))
    for name, at, power, col in (('key', (-0.5, -0.8, 0.6), 40.0, (1.0, 0.88, 0.70)),
                                 ('fill', (0.6, -0.6, 0.0), 6.0, (0.75, 0.82, 0.95)),
                                 ('top', (0.1, -0.4, 0.8), 10.0, (1.0, 0.92, 0.80))):
        li = bpy.data.lights.new(name, 'AREA')
        li.energy = power * lk
        li.color = col
        li.size = 0.5 if name != 'key' else 0.28
        ob = bpy.data.objects.new(name, li)
        COLL.objects.link(ob)
        ob.location = at
        ob.rotation_euler = (Vector((0, 0, 0)) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
    # the room's window behind the eye, up to the left, for the plastic and
    # the label to shine with (seen only in what reflects)
    room_m = bpy.data.materials.new('room-dim')
    room_m.use_nodes = True
    rnt = room_m.node_tree
    rb = rnt.nodes['Principled BSDF']
    rb.inputs['Base Color'].default_value = (0, 0, 0, 1)
    rb.inputs['Emission Color'].default_value = (0.95, 0.90, 0.82, 1)
    # (brighter at its top: a window's light, falling off)
    tc = rnt.nodes.new('ShaderNodeTexCoord')
    sep = rnt.nodes.new('ShaderNodeSeparateXYZ')
    rnt.links.new(tc.outputs['Generated'], sep.inputs[0])
    mr = rnt.nodes.new('ShaderNodeMapRange')
    mr.inputs['To Min'].default_value = 0.05
    mr.inputs['To Max'].default_value = float(arg('--case-room', '14.0'))
    rnt.links.new(sep.outputs[1], mr.inputs['Value'])
    rnt.links.new(mr.outputs['Result'], rb.inputs['Emission Strength'])
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=0.5)
    me = bpy.data.meshes.new('room-dim')
    bm.to_mesh(me)
    bm.free()
    rd = bpy.data.objects.new('room-dim', me)
    COLL.objects.link(rd)
    at = Vector((-0.30, -1.05, 0.42))
    rd.location = at
    rd.scale = (1.5, 0.9, 1.0)
    rd.rotation_euler = (Vector((0, 0, 0)) - at).to_track_quat('Z', 'Y').to_euler()
    me.materials.append(room_m)
    rd.visible_camera = False
    rd.visible_diffuse = False
    rd.visible_shadow = False
    w = bpy.data.worlds.new('room')
    SCENE.world = w
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs['Color'].default_value = (0.03, 0.025, 0.02, 1)
    cd = bpy.data.cameras.new('eye')
    cd.sensor_fit = 'HORIZONTAL'
    cd.sensor_width = 36.0
    cd.lens = 18.0 / math.tan(math.radians(18.0))
    cd.clip_start = 0.01
    cam = bpy.data.objects.new('eye', cd)
    COLL.objects.link(cam)
    cam.location = (0.0, -0.62, 0.0)
    cam.rotation_euler = (math.pi / 2, 0, 0)
    SCENE.camera = cam
    bpy.context.view_layer.update()
    CASE_PARTS['case'] = case_bits
    CASE_PARTS['disc'] = disc_bits
    geo = {'card_c': card_c, 'yc': yc, 'card': (cw, chh), 'hub': hub, 'ydisc': ybase - 0.0012, 't': t,
           'half_w': half_w, 'thick': thick, 'height': height}
    return cam, parent, geo


def look_meta(cam, w, h, quad):
    """Where everything that changes is, in a TV look's picture."""
    m = {'tv': [frame(cam, p, w, h) for p in quad], 'tv_top': tv_top(cam, w, h),
         'console': {k: frame(cam, p, w, h) for k, p in console_points().items()},
         'stand': [frame(cam, p, w, h) for p in stand_quad()]}
    sl = []
    for k, (bay, row, i, z, y0) in enumerate(slots()):
        x = CASE_FRONT + jitter(k)
        sl.append({'bay': bay, 'row': row, 'i': i,
                   'quad': [frame(cam, (x, y0 + CASE_H, z), w, h),
                            frame(cam, (x, y0 + CASE_H, z + CASE_W), w, h),
                            frame(cam, (x, y0, z + CASE_W), w, h),
                            frame(cam, (x, y0, z), w, h)],
                   'top': [frame(cam, (x + CASE_D, y0 + CASE_H, z), w, h),
                           frame(cam, (x + CASE_D, y0 + CASE_H, z + CASE_W), w, h)],
                   # its sides (2026-12-15), seen when the place beside it is empty:
                   # the front edge, the back edge, top first (left: towards -z)
                   'side_l': [frame(cam, (x, y0 + CASE_H, z), w, h), frame(cam, (x + CASE_D, y0 + CASE_H, z), w, h),
                              frame(cam, (x + CASE_D, y0, z), w, h), frame(cam, (x, y0, z), w, h)],
                   'side_r': [frame(cam, (x, y0 + CASE_H, z + CASE_W), w, h),
                              frame(cam, (x + CASE_D, y0 + CASE_H, z + CASE_W), w, h),
                              frame(cam, (x + CASE_D, y0, z + CASE_W), w, h), frame(cam, (x, y0, z + CASE_W), w, h)]})
    m['slots'] = sl
    # the turned cases (2026-12-15): where each stands and its faces in the picture -- its
    # cover, its spine (as draw.c's case_solid has their corners) and its top
    s = CASE_W / 2
    tu = []
    for bay in range(len(BAYS)):
        for up in (1, 0):
            for j in range(TURN_MAX):
                at, yaw = turned_place(bay, up, j)
                dyaw, push = turn_jitter(bay, up, j)

                def f(l0, l1, l2):
                    return frame(cam, turned_point(at, yaw, l0, l1, l2), w, h)
                H2 = CASE_H / 2
                tu.append({'bay': bay, 'up': up, 'j': j, 'yaw': round(dyaw, 6), 'push': round(push, 4),
                           'cover': [f(s, -1.5 * s, H2), f(s + CASE_D, -1.5 * s, H2), f(s + CASE_D, -1.5 * s, -H2),
                                     f(s, -1.5 * s, -H2)],
                           'spine': [f(s, 0.5 * s, H2), f(s, -1.5 * s, H2), f(s, -1.5 * s, -H2),
                                     f(s, 0.5 * s, -H2)],
                           'top': [f(s, 0.5 * s, H2), f(s + CASE_D, 0.5 * s, H2), f(s + CASE_D, -1.5 * s, H2),
                                   f(s, -1.5 * s, H2)]})
    m['turned'] = tu
    m['bays'] = []
    for bay, (z0, z1) in enumerate(BAYS):
        for row, (y0, y1) in enumerate(ROWS):
            m['bays'].append({'bay': bay, 'row': row, 'quad': [
                frame(cam, (BX0, y1, z0), w, h), frame(cam, (BX0, y1, z1), w, h),
                frame(cam, (BX0, y0, z1), w, h), frame(cam, (BX0, y0, z0), w, h)]})
    # the board, for draw's cases turned on it: its front, the rows' floors,
    # the bays' ends (room units)
    m['board'] = {'front': BX0, 'case_front': CASE_FRONT, 'rows': ROWS, 'bays': BAYS}
    return m


def border(name, box, w, h):
    """Render only box (x, y, w, h: pixels from the top left) of a w x h
    picture, cut to it, into name."""
    x0, y0, bw, bh = box
    r = SCENE.render
    r.use_border, r.use_crop_to_border = True, True
    # (a quarter pixel in: the border is taken to whole pixels)
    r.border_min_x, r.border_max_x = (x0 + 0.25) / w, (x0 + bw + 0.25) / w
    r.border_min_y, r.border_max_y = 1.0 - (y0 + bh - 0.25) / h, 1.0 - (y0 - 0.25) / h
    render(name)
    r.use_border = False


def box_round(pts, pad, w, h):
    """The whole pixels round the points, pad more, kept in the picture."""
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    x0, y0 = max(0, int(math.floor(min(xs))) - pad), max(0, int(math.floor(min(ys))) - pad)
    x1, y1 = min(w, int(math.ceil(max(xs))) + pad), min(h, int(math.ceil(max(ys))) + pad)
    return [x0, y0, x1 - x0, y1 - y0]


def main():
    os.makedirs(OUT, exist_ok=True)
    if ONLY == ['signs']:
        signs(None)
        return
    h = int(round(WIDTH * FOV_Y / FOV_X))
    looks = arg('--looks', ','.join(LOOKS)).replace('+', ',').split(',')
    meta = {'width': WIDTH, 'height': h, 'eye': EYE, 'look_at': LOOK_AT, 'fov_x': FOV_X, 'fov_y': FOV_Y,
            'fov_x_view': FOV_X_VIEW, 'unit_m': UNIT, 'wall_x': WALL_X, 'looks': {},
            'case_size': {'w': CASE_W, 'h': CASE_H, 'd': CASE_D, 'pitch': CASE_PITCH}}
    for look in looks:
        set_board(look)
        lm = {}
        # the wall with that TV on its board, the stand's cover matte (its
        # shine on its own: gs-stand-shine less gs-stand-matte)
        if 'base' in ONLY or 'meta' in ONLY:
            cam, quad = wall_scene(tv=look)
            settings(WIDTH, h)
            bpy.context.view_layer.update()
            lm = look_meta(cam, WIDTH, h, quad)
            kc, k12, k3 = clock_points()
            meta['clock'] = {'centre': frame(cam, kc, WIDTH, h), 'twelve': frame(cam, k12, WIDTH, h),
                             'three': frame(cam, k3, WIDTH, h)}
            lm['stand_box'] = box_round(lm['stand'], 24, WIDTH, h)
            lm['cases_box'] = box_round([p for sl in lm['slots'] for p in sl['quad'] + sl['top'] + sl['side_l']
                                         + sl['side_r']], 14, WIDTH, h)
            if 'base' in ONLY:
                shine(False)
                render('gs-base-%s.png' % look)
                border('gs-stand-matte-%s.png' % look, lm['stand_box'], WIDTH, h)
                shine(True)
                border('gs-stand-shine-%s.png' % look, lm['stand_box'], WIDTH, h)
        # the same with a blank case in every place: the bays only, matte and shiny
        if 'cases' in ONLY:
            if 'cases_box' not in lm:
                sys.exit('gamespace.py: --only cases needs base or meta with it (the box of the bays)')
            wall_scene(tv=look, cases=True)
            settings(WIDTH, h)
            shine(False)
            border('gs-cases-%s.png' % look, lm['cases_box'], WIDTH, h)
            shine(True)
            border('gs-cases-shine-%s.png' % look, lm['cases_box'], WIDTH, h)
            # every other place, so that each case's sides show in one of them
            for which in ('even', 'odd'):
                wall_scene(tv=look, cases=which)
                settings(WIDTH, h)
                shine(False)
                border('gs-cases-%s-%s.png' % (which, look), lm['cases_box'], WIDTH, h)
        # the turned cases, the first of every row and then the next, alone: everything
        # else only catching their shadows (what reflects the room for them -- the window,
        # the lamp's shade behind the eye -- left as it is: unseen, but in their shine)
        if 'turned' in ONLY:
            if 'cases_box' not in lm:
                sys.exit('gamespace.py: --only turned needs base or meta with it (the box of the bays)')
            for j in range(TURN_MAX):
                wall_scene(tv=look)
                made = turned_cases(j)
                for o in bpy.data.objects:
                    if o.type in ('MESH', 'CURVE', 'FONT') and o not in made and o.visible_camera:
                        o.is_shadow_catcher = True
                settings(WIDTH, h, transparent=True)
                shine(False)
                border('gs-turned-%d-%s.png' % (j, look), lm['cases_box'], WIDTH, h)
                shine(True)
                border('gs-turned-shine-%d-%s.png' % (j, look), lm['cases_box'], WIDTH, h)
        # the console up close
        if 'near' in ONLY or 'meta' in ONLY:
            base_cam, _ = wall_scene(tv=look)
            cam, P = near_eye()
            bpy.context.view_layer.update()
            S = slot_mid()
            S1 = (S[0], S[1], S[2] + 1.0)
            settings(WIDTH, h)
            sb, sb1 = frame(base_cam, S, WIDTH, h), frame(base_cam, S1, WIDTH, h)
            settings(NEAR_W, NEAR_H)
            sn, sn1 = frame(cam, S, NEAR_W, NEAR_H), frame(cam, S1, NEAR_W, NEAR_H)
            dist = math.sqrt(sum((EYE[i] - S[i]) ** 2 for i in range(3)))
            cp = console_points()
            lm['near'] = {'eye': [round(v, 4) for v in P], 'z': NEAR_Z, 'fov_x': NEAR_FOV_X,
                          'width': NEAR_W, 'height': NEAR_H, 's_near': sn, 's_base': sb,
                          # near pixels to a base pixel, for what is as far out as the slot
                          'zs': round((sn1[0] - sn[0]) / (sb1[0] - sb[0]), 6),
                          # how much of a disc's round shows lined up with the slot (upright:
                          # its plane z = constant, seen from as far to the side as the eye is)
                          'elev': round(abs(EYE[2] - S[2]) / dist, 6),
                          'disc_r': round(DISC_R, 4),
                          'slot_len': round(CON['h'] - 2 * SLOT_IN, 4),
                          # what draw puts on it up close, where it is up close
                          'clock': [frame(cam, p, NEAR_W, NEAR_H) for p in clock_points()],
                          'led': frame(cam, cp['led'], NEAR_W, NEAR_H),
                          'slot_l': frame(cam, cp['slot_l'], NEAR_W, NEAR_H),
                          'slot_r': frame(cam, cp['slot_r'], NEAR_W, NEAR_H),
                          'tv': [frame(cam, p, NEAR_W, NEAR_H) for p in TV_SCREEN[look]]}
            if 'near' in ONLY:
                shine(False)
                render('gs-near-%s.png' % look)
        meta['looks'][look] = lm
    if 'case' in ONLY or 'meta' in ONLY:
        # the case open without its disc (matte, and shiny for its shine), then
        # the disc alone over it: the case only catching its shadow
        cam, parent, geo = case_scene(with_disc=False)
        cw, ch = 1440, 900
        settings(cw, ch, transparent=True)
        bpy.context.view_layer.update()
        mw = parent.matrix_world

        def pt(p):
            v = world_to_camera_view(SCENE, cam, mw @ Vector(p))
            return [round(v.x * cw, 2), round((1.0 - v.y) * ch, 2)]
        cc, yc, (kw, kh) = geo['card_c'], geo['yc'], geo['card']
        hx, yd, t, hw, th = geo['hub'][0], geo['ydisc'], geo['t'], geo['half_w'], geo['thick']
        ring_pts = [pt((hx + 0.064 * math.cos(a), yd, 0.064 * math.sin(a))) for a in
                    (2 * math.pi * i / 64 for i in range(64))]

        def half(x0, x1):
            return [pt((x0, -t / 2, 0.095)), pt((x1, -t / 2, 0.095)), pt((x1, -t / 2, -0.095)),
                    pt((x0, -t / 2, -0.095))]
        meta['case'] = {'width': cw, 'height': ch, 'thick': round(th, 6), 'half_w': round(hw, 6), 'tall': 0.19,
                        'tip_deg': CASE_TIP, 'eye': 0.62, 'fov_deg': 36.0,
                        'card': [pt((cc[0] - kw / 2, yc, kh / 2)), pt((cc[0] + kw / 2, yc, kh / 2)),
                                 pt((cc[0] + kw / 2, yc, -kh / 2)), pt((cc[0] - kw / 2, yc, -kh / 2))],
                        'disc_centre': pt((hx, yd, 0)), 'disc_top': pt((hx, yd, 0.06)),
                        'disc_right': pt((hx + 0.06, yd, 0)),
                        'disc_box': box_round(ring_pts, 8, cw, ch),
                        # the halves' fronts (their rims): the cover's open to the left, the tray's
                        'cover': half(-(th / 2 + hw), -th / 2), 'tray': half(th / 2, th / 2 + hw)}
        if 'case' in ONLY:
            shine(False)
            render('gs-case.png')
            shine(True)
            render('gs-case-shine.png')
            cam, parent, geo = case_scene(with_disc=True)
            settings(cw, ch, transparent=True)
            for o in CASE_PARTS['case']:
                o.is_shadow_catcher = True
            bpy.context.view_layer.update()
            shine(False)
            border('gs-disc.png', meta['case']['disc_box'], cw, ch)
            shine(True)
            border('gs-disc-shine.png', meta['case']['disc_box'], cw, ch)
    if 'meta' in ONLY:
        with open(os.path.join(OUT, 'gs-meta.json'), 'w') as f:
            json.dump(meta, f, indent=1)
        print('gamespace.py: wrote gs-meta.json')


main()
