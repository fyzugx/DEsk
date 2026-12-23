"""The blueprint's paper (2026-12-13 and 2026-12-14): each sheet of the set -- one for each page -- as the desk's lamp lights
it, seen from straight above, in two pictures --

  bp-albedo-N.png its colour alone: the Prussian blue, uneven as a print's is where the coating ran thin or
                   thick (each sheet its own), with the paper's fibres in it, a little darker at the edges, and
                   along its folds the blue worn off -- pale, broken lines, most where two folds cross
  bp-light-N.png the light on it alone (the paper made white): the lamp up on the left falling across it,
                   the cockle a sheet takes from the damp of being printed, and the folds it was put away with:
                   folded like a map -- in four down its length, back and forth, then in half across -- and
                   opened out again, so that it does not lie flat: each panel a little tilted to the lamp or
                   from it, each fold a sharp ridge or furrow, the fold across turning over at each fold down

desk-blueprint lays the colour, draws on it, and lays the light over both, so the lines are in the same
light the paper is (blueprint.c paper_face, paper_lit).

    blender -b --factory-startup -P art/blueprint/paper.py -- OUTDIR [--samples N] [--device OPTIX]
        [--width W] [--sheets 0,1,2,3]

The sheet is 1348 by 810 of the blueprint's measure (blueprint.c VW less its margins, VH less SHEET_M),
made at a millimetre to that. Where each sheet's folds are is FOLDS below (blueprint.c's FOLD_DOWN
and FOLD_ACROSS have the same, for when these pictures are not there, and for the backs rolled up). The
folds' shape is worked out here (numpy) as two pictures given to the materials: how high the paper is
(for the light) and where its blue is worn (for the colour).
"""

import math
import os
import sys

import bpy
import numpy as np

ARGV = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(ARGV[0]) if ARGV and not ARGV[0].startswith('--') else os.path.abspath('.')


def arg(name, default):
    return ARGV[ARGV.index(name) + 1] if name in ARGV else default


SAMPLES = int(arg('--samples', '96'))
DEVICE = arg('--device', 'CPU').upper()
WIDTH = int(arg('--width', '2048'))
SHEETS = [int(v) for v in arg('--sheets', '0,1,2,3').split(',')]
W, H = 1.348, 0.810            # metres: the sheet
SCENE = bpy.context.scene

# Each sheet's folds, as parts of its width and height from its top left. Down its length: where (at its
# middle), how far that fold leans over the sheet's height, and which way it went (1 a ridge, -1 a furrow);
# across: where, how far it rises over the width, and which way it went in each panel between the folds
# down (it turns over at each of them: the sheet was folded back and forth, then in half). And a corner
# that was folded over once, some time (two points on its edges), or none.
FOLDS = [
    {'down': [(0.252, 0.003, 1), (0.497, -0.002, -1), (0.748, 0.004, 1)],
     'across': (0.508, -0.004, (-1, 1, -1, 1)), 'corner': None},
    {'down': [(0.246, -0.003, -1), (0.503, 0.003, 1), (0.756, -0.002, -1)],
     'across': (0.493, 0.003, (1, -1, 1, -1)), 'corner': ((0.925, 0.0), (1.0, 0.115))},
    {'down': [(0.255, 0.002, 1), (0.501, 0.004, -1), (0.744, -0.003, 1)],
     'across': (0.512, -0.002, (-1, 1, -1, 1)), 'corner': ((0.0, 0.835), (0.118, 1.0))},
    # (2026-12-16) the clock's page
    {'down': [(0.249, -0.001, -1), (0.498, 0.003, 1), (0.752, -0.004, -1)],
     'across': (0.497, 0.004, (1, -1, 1, -1)), 'corner': ((0.0, 0.105), (0.082, 0.0))},
]
PANEL_TILT = 0.0060   # m: how high a panel's side stands at a fold down (the panels between tilt from it)
ACROSS_TILT = 0.0045  # m: and at the fold across
CREASE = 0.0009       # m: the fold itself, a sharp ridge or furrow, this high
CREASE_W = 0.0012     # m: over about this far either side
WORN_W = 0.0007       # m: how far either side of a fold its blue is worn (more and less along it)
FIELD = 4096          # the folds' pictures, across


def noise1(n, seed, scale):
    """a smooth wander, -1..1, at n points along 0..1: value noise, three octaves"""
    rng = np.random.default_rng(seed)
    t = np.linspace(0.0, 1.0, n)
    out = np.zeros(n)
    amp, tot = 1.0, 0.0
    for o in range(3):
        k = int(scale * (2 ** o)) + 2
        pts = rng.uniform(-1.0, 1.0, k)
        out += amp * np.interp(t * (k - 1), np.arange(k), pts)
        tot += amp
        amp *= 0.5
    return out / tot


def fold_fields(sheet):
    """the paper's height (m) and where its blue is worn (0..1) for one sheet, FIELD across, bottom row first
    (as Blender's pictures go)"""
    f = FOLDS[sheet]
    nx = FIELD
    ny = int(round(FIELD * H / W))
    x = (np.arange(nx) + 0.5) / nx * W                 # m from the left
    y = (1.0 - (np.arange(ny) + 0.5) / ny) * H         # m from the top (row 0 the bottom)
    X, Y = np.meshgrid(x, y)
    height = np.zeros((ny, nx))
    wear = np.zeros((ny, nx))
    down = []
    for i, (at, lean, way) in enumerate(f['down']):
        wander = noise1(ny, 100 * sheet + i, 9) * 0.0006
        cx = at * W + lean * W * (y / H - 0.5) + wander       # where it runs, row by row
        down.append((cx, way))
        d = X - cx[:, None]
        # the panels either side of it, tilted from it; the fold itself
        height += way * PANEL_TILT * np.clip(1.0 - np.abs(d) / (0.25 * W), 0.0, None)
        height += way * CREASE * np.exp(-np.abs(d) / CREASE_W)
        # the blue worn off along it, broken: more where it stood up than where it went in
        brk = noise1(ny, 300 + 100 * sheet + i, 40)
        along = np.clip(0.55 + 0.75 * brk, 0.12, 1.0)
        wide = WORN_W * (1.0 + 0.6 * noise1(ny, 350 + 100 * sheet + i, 25))
        wear = np.maximum(wear, (0.75 if way > 0 else 0.45) * along[:, None] * np.exp(-np.abs(d) / wide[:, None]))
    at, rise, ways = f['across']
    wander = noise1(nx, 200 + 100 * sheet, 12) * 0.0006
    cy = at * H + rise * H * (x / W - 0.5) + wander            # where it runs, column by column
    d = Y - cy[None, :]
    # which way it went: turning over at each fold down, through a little twist where they cross
    sign = np.full((ny, nx), float(ways[0]))
    for k, (cx, _) in enumerate(down):
        s0, s1 = ways[k], ways[k + 1]
        step = 0.5 * (1.0 + np.tanh((X - cx[:, None]) / 0.004))
        sign = sign + (s1 - s0) * step
    height += sign * ACROSS_TILT * np.clip(1.0 - np.abs(d) / (0.5 * H), 0.0, None)
    height += sign * CREASE * np.exp(-np.abs(d) / CREASE_W)
    brk = noise1(nx, 400 + 100 * sheet, 50)
    along = np.clip(0.55 + 0.75 * brk, 0.12, 1.0)
    wide = WORN_W * (1.0 + 0.6 * noise1(nx, 450 + 100 * sheet, 30))
    wear = np.maximum(wear, (0.45 + 0.3 * (sign > 0)) * along[None, :] * np.exp(-np.abs(d) / wide[None, :]))
    # where they cross, worn most: rubbed along both folds a little way out from it, through at the middle
    for cx, _ in down:
        px = np.interp(at * H, y[::-1], cx[::-1])
        py = np.interp(px, x, cy)
        ra = ((X - px) / 0.016) ** 2 + ((Y - py) / 0.0011) ** 2
        rb = ((X - px) / 0.0011) ** 2 + ((Y - py) / 0.013) ** 2
        rc = ((X - px) / 0.0026) ** 2 + ((Y - py) / 0.0022) ** 2
        wear = np.maximum(wear, np.maximum(0.8 * np.exp(-np.minimum(ra, rb)), 0.9 * np.exp(-rc)))
    # a corner folded over once: a soft crease across it, the corner a little lifted
    if f['corner']:
        (ax, ay), (bx, by) = f['corner']
        ax, ay, bx, by = ax * W, ay * H, bx * W, by * H
        nxn, nyn = by - ay, -(bx - ax)
        ln = math.hypot(nxn, nyn)
        dd = ((X - ax) * nxn + (Y - ay) * nyn) / ln
        # (which side is the corner's: the side away from the sheet's middle)
        mid = ((0.5 * W - ax) * nxn + (0.5 * H - ay) * nyn) / ln
        out = -np.sign(mid) * dd
        height += 0.0012 * np.clip(out, 0.0, None) / 0.05 * np.exp(-np.clip(out, 0.0, None) / 0.05)
        height += 0.0008 * np.exp(-np.abs(dd) / 0.0012)
        brk = noise1(nx, 500 + 100 * sheet, 30)
        wear = np.maximum(wear, 0.6 * np.clip(brk + 0.45, 0.0, 1.0)[None, :] * np.exp(-np.abs(dd) / 0.0007))
    return height.astype(np.float32), np.clip(wear, 0.0, 1.0).astype(np.float32)


def picture(name, field):
    """a field as a picture for a material (not colour: as it is)"""
    ny, nx = field.shape
    im = bpy.data.images.new(name, nx, ny, alpha=False, float_buffer=True)
    im.colorspace_settings.name = 'Non-Color'
    px = np.empty((ny, nx, 4), dtype=np.float32)
    px[..., 0] = field
    px[..., 1] = field
    px[..., 2] = field
    px[..., 3] = 1.0
    im.pixels.foreach_set(px.ravel())
    im.update()
    return im


def clear():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for coll in (bpy.data.meshes, bpy.data.lights, bpy.data.cameras, bpy.data.materials, bpy.data.images):
        for d in list(coll):
            coll.remove(d)


def node(nt, kind, loc, **inputs):
    n = nt.nodes.new(kind)
    n.location = loc
    for k, v in inputs.items():
        n.inputs[k].default_value = v
    return n


def coords(nt):
    """the sheet's own coordinates, 0..1 across and up (Generated on a plane is that)"""
    tc = node(nt, 'ShaderNodeTexCoord', (-1400, 0))
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    sep.location = (-1200, 0)
    nt.links.new(tc.outputs['Generated'], sep.inputs[0])
    return tc, sep


def field_node(nt, tc, im, loc):
    t = nt.nodes.new('ShaderNodeTexImage')
    t.location = loc
    t.image = im
    t.interpolation = 'Linear'
    t.extension = 'EXTEND'
    nt.links.new(tc.outputs['Generated'], t.inputs['Vector'])
    return t


def own(sheet):
    """(where on the endless noise each sheet's own unevenness is taken from)"""
    return (3.7 * sheet, 1.9 * sheet, 0.0)


def albedo_material(sheet, wear_im):
    m = bpy.data.materials.new('albedo')
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = node(nt, 'ShaderNodeOutputMaterial', (900, 0))
    tc, sep = coords(nt)
    mp = nt.nodes.new('ShaderNodeMapping')
    mp.location = (-1200, 300)
    mp.inputs['Scale'].default_value = (W / H, 1.0, 1.0)   # (square noise on the oblong sheet)
    mp.inputs['Location'].default_value = own(sheet)
    nt.links.new(tc.outputs['Generated'], mp.inputs['Vector'])
    # the coating: thicker and thinner in broad patches
    patch = node(nt, 'ShaderNodeTexNoise', (-900, 300), Scale=2.2, Detail=8.0, Roughness=0.62)
    nt.links.new(mp.outputs['Vector'], patch.inputs['Vector'])
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.location = (-650, 300)
    ramp.color_ramp.elements[0].position = 0.30
    ramp.color_ramp.elements[0].color = (0.0075, 0.037, 0.185, 1)
    ramp.color_ramp.elements[1].position = 0.72
    ramp.color_ramp.elements[1].color = (0.0180, 0.094, 0.335, 1)
    nt.links.new(patch.outputs['Fac'], ramp.inputs['Fac'])
    # where the brush ran: faint streaks across
    wave = node(nt, 'ShaderNodeTexWave', (-900, 0), Scale=1.4, Distortion=5.0, Detail=3.0)
    wave.wave_type = 'BANDS'
    wave.bands_direction = 'Y'
    nt.links.new(mp.outputs['Vector'], wave.inputs['Vector'])
    streak = node(nt, 'ShaderNodeMix', (-400, 150))
    streak.data_type = 'RGBA'
    streak.blend_type = 'MULTIPLY'
    streak.inputs['Factor'].default_value = 0.10
    nt.links.new(ramp.outputs['Color'], streak.inputs['A'])
    nt.links.new(wave.outputs['Color'], streak.inputs['B'])
    # the paper's fibres, along its length
    fmap = nt.nodes.new('ShaderNodeMapping')
    fmap.location = (-1200, -300)
    fmap.inputs['Scale'].default_value = (90.0, 900.0, 1.0)
    fmap.inputs['Location'].default_value = own(sheet)
    nt.links.new(tc.outputs['Generated'], fmap.inputs['Vector'])
    fib = node(nt, 'ShaderNodeTexNoise', (-900, -300), Scale=1.0, Detail=2.0, Roughness=0.5)
    nt.links.new(fmap.outputs['Vector'], fib.inputs['Vector'])
    fr = nt.nodes.new('ShaderNodeMapRange')
    fr.location = (-650, -300)
    fr.inputs['From Min'].default_value = 0.3
    fr.inputs['From Max'].default_value = 0.7
    fr.inputs['To Min'].default_value = 0.90
    fr.inputs['To Max'].default_value = 1.10
    nt.links.new(fib.outputs['Fac'], fr.inputs['Value'])
    fcol = nt.nodes.new('ShaderNodeCombineColor')
    fcol.location = (-400, -300)
    for k in range(3):
        nt.links.new(fr.outputs['Result'], fcol.inputs[k])
    fibers = node(nt, 'ShaderNodeMix', (-150, 100))
    fibers.data_type = 'RGBA'
    fibers.blend_type = 'MULTIPLY'
    fibers.inputs['Factor'].default_value = 1.0
    nt.links.new(streak.outputs['Result'], fibers.inputs['A'])
    nt.links.new(fcol.outputs['Color'], fibers.inputs['B'])
    # a little darker towards the edges, as a print's coating goes
    edge = nt.nodes.new('ShaderNodeTexGradient')
    edge.gradient_type = 'SPHERICAL'
    edge.location = (-900, -600)
    emap = nt.nodes.new('ShaderNodeMapping')
    emap.location = (-1150, -600)
    emap.inputs['Location'].default_value = (-0.5, -0.5, 0.0)
    emap.inputs['Scale'].default_value = (1.35, 1.35, 1.0)
    nt.links.new(tc.outputs['Generated'], emap.inputs['Vector'])
    nt.links.new(emap.outputs['Vector'], edge.inputs['Vector'])
    vr = nt.nodes.new('ShaderNodeMapRange')
    vr.location = (-650, -600)
    vr.inputs['From Min'].default_value = 0.0
    vr.inputs['From Max'].default_value = 0.6
    vr.inputs['To Min'].default_value = 0.82
    vr.inputs['To Max'].default_value = 1.0
    nt.links.new(edge.outputs['Fac'], vr.inputs['Value'])
    dark = node(nt, 'ShaderNodeMix', (100, 100))
    dark.data_type = 'RGBA'
    dark.blend_type = 'MULTIPLY'
    dark.inputs['Factor'].default_value = 1.0
    nt.links.new(fibers.outputs['Result'], dark.inputs['A'])
    comb = nt.nodes.new('ShaderNodeCombineColor')
    comb.location = (-400, -600)
    for k in range(3):
        nt.links.new(vr.outputs['Result'], comb.inputs[k])
    nt.links.new(comb.outputs['Color'], dark.inputs['B'])
    # along the folds the blue worn off: the paper under it, a greyed pale blue, as much as it is worn
    wt = field_node(nt, tc, wear_im, (100, -400))
    wf = nt.nodes.new('ShaderNodeMath')
    wf.operation = 'MULTIPLY'
    wf.location = (350, -300)
    nt.links.new(wt.outputs['Color'], wf.inputs[0])
    wf.inputs[1].default_value = 0.62
    worn = node(nt, 'ShaderNodeMix', (550, 100))
    worn.data_type = 'RGBA'
    worn.blend_type = 'MIX'
    nt.links.new(wf.outputs[0], worn.inputs['Factor'])
    nt.links.new(dark.outputs['Result'], worn.inputs['A'])
    worn.inputs['B'].default_value = (0.20, 0.27, 0.40, 1)
    # (lit by nothing: the colour as it is)
    em = node(nt, 'ShaderNodeEmission', (750, 100), Strength=1.0)
    nt.links.new(worn.outputs['Result'], em.inputs['Color'])
    nt.links.new(em.outputs['Emission'], out.inputs['Surface'])
    return m


def light_material(sheet, height_im):
    m = bpy.data.materials.new('light')
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = node(nt, 'ShaderNodeOutputMaterial', (700, 0))
    bsdf = node(nt, 'ShaderNodeBsdfPrincipled', (400, 0), Roughness=0.92)
    bsdf.inputs['Base Color'].default_value = (0.8, 0.8, 0.8, 1)
    nt.links.new(bsdf.outputs['BSDF'], out.inputs['Surface'])
    tc, sep = coords(nt)
    mp = nt.nodes.new('ShaderNodeMapping')
    mp.location = (-1200, 300)
    mp.inputs['Scale'].default_value = (W / H, 1.0, 1.0)
    mp.inputs['Location'].default_value = own(sheet)
    nt.links.new(tc.outputs['Generated'], mp.inputs['Vector'])
    # the cockle: broad, soft waves the damp left
    cock = node(nt, 'ShaderNodeTexNoise', (-900, 300), Scale=3.0, Detail=3.0, Roughness=0.45)
    nt.links.new(mp.outputs['Vector'], cock.inputs['Vector'])
    # the fibres' grain
    fmap = nt.nodes.new('ShaderNodeMapping')
    fmap.location = (-1200, -300)
    fmap.inputs['Scale'].default_value = (90.0, 900.0, 1.0)
    fmap.inputs['Location'].default_value = own(sheet)
    nt.links.new(tc.outputs['Generated'], fmap.inputs['Vector'])
    fib = node(nt, 'ShaderNodeTexNoise', (-900, -300), Scale=1.0, Detail=2.0)
    nt.links.new(fmap.outputs['Vector'], fib.inputs['Vector'])
    # the folds: how high the paper stands, in metres (fold_fields)
    ht = field_node(nt, tc, height_im, (-900, -700))
    # all of it as the height the light reads
    b1 = node(nt, 'ShaderNodeBump', (-100, 300), Strength=1.0, Distance=0.012)
    nt.links.new(cock.outputs['Fac'], b1.inputs['Height'])
    b2 = node(nt, 'ShaderNodeBump', (50, 0), Strength=0.08, Distance=0.0005)
    nt.links.new(fib.outputs['Fac'], b2.inputs['Height'])
    nt.links.new(b1.outputs['Normal'], b2.inputs['Normal'])
    b3 = node(nt, 'ShaderNodeBump', (200, -300), Strength=1.0, Distance=float(arg('--fold', '1.0')))
    nt.links.new(ht.outputs['Color'], b3.inputs['Height'])
    nt.links.new(b2.outputs['Normal'], b3.inputs['Normal'])
    nt.links.new(b3.outputs['Normal'], bsdf.inputs['Normal'])
    return m


def build(sheet, which, fields):
    clear()
    height, wear = fields
    bpy.ops.mesh.primitive_plane_add(size=1.0, location=(0, 0, 0))
    plane = bpy.context.active_object
    plane.scale = (W, H, 1.0)
    if which == 'albedo':
        plane.data.materials.append(albedo_material(sheet, picture('wear', wear)))
    else:
        plane.data.materials.append(light_material(sheet, picture('height', height)))
    cam_data = bpy.data.cameras.new('cam')
    cam_data.type = 'ORTHO'
    cam_data.ortho_scale = W
    cam = bpy.data.objects.new('cam', cam_data)
    cam.location = (0, 0, 2.0)
    SCENE.collection.objects.link(cam)
    SCENE.camera = cam
    if which == 'light':
        # the desk's lamp: up and to the left of the sheet, warm, wide; and the room's light round it
        lamp_data = bpy.data.lights.new('lamp', 'AREA')
        lamp_data.size = 2.4
        lamp_data.energy = float(arg('--lamp', '46'))
        lamp_data.color = (1.0, 0.93, 0.82)
        lamp = bpy.data.objects.new('lamp', lamp_data)
        lamp.location = (-1.7, 1.15, 1.25)
        SCENE.collection.objects.link(lamp)
        c = lamp.constraints.new('TRACK_TO')
        c.target = plane
        c.track_axis = 'TRACK_NEGATIVE_Z'
        c.up_axis = 'UP_Y'
    world = bpy.data.worlds.get('World') or bpy.data.worlds.new('World')
    SCENE.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get('Background')
    bg.inputs['Color'].default_value = (0.44, 0.44, 0.45, 1) if which == 'light' else (0, 0, 0, 1)
    bg.inputs['Strength'].default_value = 1.0
    SCENE.render.engine = 'CYCLES'
    SCENE.cycles.samples = SAMPLES if which == 'light' else 8
    SCENE.cycles.use_denoising = which == 'light'
    if DEVICE != 'CPU':
        prefs = bpy.context.preferences.addons['cycles'].preferences
        prefs.compute_device_type = DEVICE
        prefs.get_devices()
        for d in prefs.devices:
            d.use = True
        SCENE.cycles.device = 'GPU'
    SCENE.render.resolution_x = WIDTH
    SCENE.render.resolution_y = int(round(WIDTH * H / W))
    SCENE.render.resolution_percentage = 100
    SCENE.view_settings.view_transform = 'Standard'
    SCENE.view_settings.look = 'None'
    SCENE.render.image_settings.file_format = 'PNG'
    SCENE.render.image_settings.color_mode = 'RGB' if which == 'albedo' else 'BW'
    SCENE.render.image_settings.color_depth = '8'
    SCENE.render.filepath = os.path.join(OUT, 'bp-%s-%d.png' % (which, sheet))
    bpy.ops.render.render(write_still=True)


os.makedirs(OUT, exist_ok=True)
for sh in SHEETS:
    fields = fold_fields(sh)
    build(sh, 'albedo', fields)
    build(sh, 'light', fields)
    print('paper.py: wrote sheet', sh, os.path.join(OUT, 'bp-albedo-%d.png' % sh),
          os.path.join(OUT, 'bp-light-%d.png' % sh))
