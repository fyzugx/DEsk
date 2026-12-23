"""DEsk's icons, made in Blender (2026-12-17).

. The icon theme was drawn as SVG
(themes/make-icons.py): gradients for the shape and its light, filters for the grain. These are the
same things -- a manila folder of card with sheets in it, a page with a corner turned down and
typing on it, a wire wastebasket, a drive in its aluminium case and the rest -- made as things and
lit: modelled here in centimetres, each set on a table in a little studio, lit as the desk's lamp
lights the desk (from above, in front and to the left), with soft boxes round it for what shines to
have something to show, its shadow caught on the table and nothing else of the table kept, and
rendered with Cycles. themes/make-icons.py --from DIR makes the theme from what this writes.

Since 12/18 what is in a folder stands in front of it, leaning on it (a video
cassette, a single, photographs, papers in a clip, a parcel, a set square, two little people, a
globe, an alarm clock); the full wastebasket is full to its bottom; what is written and printed on
the papers and labels is real writing, made by art/icons/pages.py and laid on them with their
bend; and the papers curl both ways, as paper stands.

    python3 art/icons/pages.py PAGES
    blender -b --factory-startup -P art/icons/icons.py -- OUTDIR --pages PAGES [--quick]
        [--samples N] [--size PX] [--only NAME+NAME] [--device OPTIX]

Each icon is written as OUTDIR/NAME.png, SIZE pixels square (512 if not given), RGBA. --quick
renders with few samples and no denoising, to look at. Nothing on any of them is a make's.
"""

import math
import os
import sys

import bmesh
import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector, Matrix

ARGV = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT = os.path.abspath(ARGV[0] if ARGV and not ARGV[0].startswith('--') else '.')
QUICK = '--quick' in ARGV
SAMPLES = int(ARGV[ARGV.index('--samples') + 1]) if '--samples' in ARGV else (16 if QUICK else 160)
SIZE = int(ARGV[ARGV.index('--size') + 1]) if '--size' in ARGV else 512
ONLY = set(ARGV[ARGV.index('--only') + 1].split('+')) if '--only' in ARGV else None
DEVICE = ARGV[ARGV.index('--device') + 1] if '--device' in ARGV else 'CPU'
# what is printed and written on the papers and labels (art/icons/pages.py makes them first)
PAGES = os.path.abspath(ARGV[ARGV.index('--pages') + 1]) if '--pages' in ARGV else os.path.join(OUT, 'pages')

SCENE = bpy.context.scene
COLL = SCENE.collection


def srgb(h):
    """#rrggbb as linear light."""
    h = h.lstrip('#')
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    return tuple(v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in c)


# ---- materials -------------------------------------------------------------------------------

MATS = {}


def principled(name, base, metallic=0.0, rough=0.5, spec=0.5, coat=0.0, coat_rough=0.05,
               aniso=0.0, alpha=1.0, emission=None, strength=1.0, thin_film=0.0):
    if name in MATS:
        return MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*base, 1.0)
    b.inputs['Metallic'].default_value = metallic
    b.inputs['Roughness'].default_value = rough
    b.inputs['Specular IOR Level'].default_value = spec
    b.inputs['Coat Weight'].default_value = coat
    b.inputs['Coat Roughness'].default_value = coat_rough
    b.inputs['Anisotropic'].default_value = aniso
    b.inputs['Alpha'].default_value = alpha
    if emission:
        b.inputs['Emission Color'].default_value = (*emission, 1.0)
        b.inputs['Emission Strength'].default_value = strength
    if thin_film > 0.0 and 'Thin Film Thickness' in b.inputs:
        b.inputs['Thin Film Thickness'].default_value = thin_film
        b.inputs['Thin Film IOR'].default_value = 1.45
    MATS[name] = m
    return m


def nodes(m):
    nt = m.node_tree
    return nt, nt.nodes, nt.links, nt.nodes['Principled BSDF']


def fibres(m, scale=60.0, strength=0.12, stretch=(1.0, 1.0, 1.0), tint=None, tint_k=0.0):
    """Paper's or card's fibres: a fine noise in its bump, and (tint) its colour a little uneven."""
    nt, n, ln, b = nodes(m)
    tc = n.new('ShaderNodeTexCoord')
    mp = n.new('ShaderNodeMapping')
    mp.inputs['Scale'].default_value = stretch
    ln.new(tc.outputs['Object'], mp.inputs['Vector'])
    nz = n.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = scale
    nz.inputs['Detail'].default_value = 8.0
    nz.inputs['Roughness'].default_value = 0.65
    ln.new(mp.outputs['Vector'], nz.inputs['Vector'])
    bump = n.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = strength
    bump.inputs['Distance'].default_value = 0.02
    ln.new(nz.outputs['Fac'], bump.inputs['Height'])
    ln.new(bump.outputs['Normal'], b.inputs['Normal'])
    if tint:
        big = n.new('ShaderNodeTexNoise')
        big.inputs['Scale'].default_value = scale * 0.08
        big.inputs['Detail'].default_value = 3.0
        ln.new(tc.outputs['Object'], big.inputs['Vector'])
        mix = n.new('ShaderNodeMix')
        mix.data_type = 'RGBA'
        mix.inputs['A'].default_value = b.inputs['Base Color'].default_value[:]
        mix.inputs['B'].default_value = (*tint, 1.0)
        ramp = n.new('ShaderNodeMath')
        ramp.operation = 'MULTIPLY'
        ramp.inputs[1].default_value = tint_k
        ln.new(big.outputs['Fac'], ramp.inputs[0])
        ln.new(ramp.outputs[0], mix.inputs['Factor'])
        ln.new(mix.outputs['Result'], b.inputs['Base Color'])
    return m


def brushed(m, scale=400.0, strength=0.05):
    """Metal brushed along x: a noise stretched across the strokes."""
    return fibres(m, scale=scale, strength=strength, stretch=(0.02, 1.0, 1.0))


IMAGES = {}


def image(name):
    if name not in IMAGES:
        IMAGES[name] = bpy.data.images.load(os.path.join(PAGES, name + '.png'), check_existing=True)
    return IMAGES[name]


def print_node(m, name):
    """What is printed on m (pages.py's picture name, mapped by the face's uv), laid over its own
    colour by the print's alpha."""
    nt, n, ln, b = nodes(m)
    tex = n.new('ShaderNodeTexImage')
    tex.image = image(name)
    tex.interpolation = 'Cubic'
    tex.extension = 'CLIP'
    uvn = n.new('ShaderNodeUVMap')
    uvn.uv_map = 'print'
    ln.new(uvn.outputs['UV'], tex.inputs['Vector'])
    under = b.inputs['Base Color'].links[0].from_socket if b.inputs['Base Color'].is_linked else None
    mix = n.new('ShaderNodeMix')
    mix.data_type = 'RGBA'
    if under is not None:
        ln.new(under, mix.inputs['A'])
    else:
        mix.inputs['A'].default_value = b.inputs['Base Color'].default_value[:]
    ln.new(tex.outputs['Color'], mix.inputs['B'])
    ln.new(tex.outputs['Alpha'], mix.inputs['Factor'])
    ln.new(mix.outputs['Result'], b.inputs['Base Color'])
    return tex


def printed(name, picture, base='#f1ece0'):
    """Paper with something printed or written on it."""
    m = principled('printed-' + name, srgb(base), rough=0.85, spec=0.3)
    fibres(m, scale=120.0, strength=0.05, tint=srgb('#e6dfcf'), tint_k=0.6)
    print_node(m, picture)
    return m


def decal(name, x0, z0, x1, z1, y, picture, emit=0.0, rough=0.55, glossy=0.0, top=False):
    """A label (or a print on a face): a quad from (x0, z0) to (x1, z1) at depth y facing the eye
    (top: from (x0, y0) to (x1, y1) at height y, facing up), its picture's colour and its alpha."""
    bm = bmesh.new()
    if top:
        vs = [bm.verts.new(p) for p in ((x0, z0, y), (x1, z0, y), (x1, z1, y), (x0, z1, y))]
    else:
        vs = [bm.verts.new(p) for p in ((x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1))]
    f = bm.faces.new(vs)
    lay = bm.loops.layers.uv.new('print')
    for lp, uvv in zip(f.loops, ((0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0))):
        lp[lay].uv = uvv
    key = 'decal-%s-%g-%g-%g' % (picture, emit, rough, glossy)
    if key not in MATS:
        m = bpy.data.materials.new(key)
        m.use_nodes = True
        nt, n, ln, b = nodes(m)
        tex = n.new('ShaderNodeTexImage')
        tex.image = image(picture)
        tex.interpolation = 'Cubic'
        tex.extension = 'CLIP'
        uvn = n.new('ShaderNodeUVMap')
        uvn.uv_map = 'print'
        ln.new(uvn.outputs['UV'], tex.inputs['Vector'])
        ln.new(tex.outputs['Color'], b.inputs['Base Color'])
        ln.new(tex.outputs['Alpha'], b.inputs['Alpha'])
        b.inputs['Roughness'].default_value = rough
        b.inputs['Coat Weight'].default_value = glossy
        if emit > 0.0:
            ln.new(tex.outputs['Color'], b.inputs['Emission Color'])
            b.inputs['Emission Strength'].default_value = emit
        MATS[key] = m
    return mesh_obj(name, bm, MATS[key])


def manila():
    m = principled('manila', srgb('#d6a660'), rough=0.74, spec=0.35)
    return fibres(m, scale=70.0, strength=0.22, tint=srgb('#b98445'), tint_k=1.1)


def paper():
    m = principled('paper', srgb('#f1ece0'), rough=0.85, spec=0.3)
    return fibres(m, scale=120.0, strength=0.05, tint=srgb('#e6dfcf'), tint_k=0.6)


def ink(name='ink', col='#2b2925', rough=0.55):
    return principled(name, srgb(col), rough=rough, spec=0.4)


# ---- making things ---------------------------------------------------------------------------

def link(o):
    COLL.objects.link(o)
    return o


def mesh_obj(name, bm, mat=None, smooth=False):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    if smooth:
        for p in me.polygons:
            p.use_smooth = True
    o = bpy.data.objects.new(name, me)
    if mat:
        o.data.materials.append(mat)
    return link(o)


def outline_slab(name, pts, thick, mat, bevel=0.0, segs=2, cuts=0, zcuts=0, uv=False):
    """A flat thing cut to an outline (x, z points, counter-clockwise, in the xz plane facing -y,
    the eye's side), thick in y; its edges rounded over by bevel; cut into cuts strips across it
    and zcuts up it, to be bent (curl); uv: its face mapped, its outline's box to 0..1, for what is
    printed on it."""
    bm = bmesh.new()
    vs = [bm.verts.new((x, 0.0, z)) for x, z in pts]
    bm.faces.new(vs)
    x0, x1 = min(x for x, z in pts), max(x for x, z in pts)
    z0, z1 = min(z for x, z in pts), max(z for x, z in pts)
    for n, axis in ((cuts, 0), (zcuts, 2)):
        for i in range(1, n):
            co = [0.0, 0.0, 0.0]
            no = [0.0, 0.0, 0.0]
            co[axis] = (x0 + (x1 - x0) * i / n) if axis == 0 else (z0 + (z1 - z0) * i / n)
            no[axis] = 1.0
            geom = list(bm.verts) + list(bm.edges) + list(bm.faces)
            bmesh.ops.bisect_plane(bm, geom=geom, plane_co=co, plane_no=no)
    r = bmesh.ops.extrude_face_region(bm, geom=list(bm.faces))
    moved = [e for e in r['geom'] if isinstance(e, bmesh.types.BMVert)]
    bmesh.ops.translate(bm, verts=moved, vec=(0.0, thick, 0.0))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if uv:
        lay = bm.loops.layers.uv.new('print')
        for f in bm.faces:
            for lp in f.loops:
                lp[lay].uv = ((lp.vert.co.x - x0) / (x1 - x0), (lp.vert.co.z - z0) / (z1 - z0))
    o = mesh_obj(name, bm, mat)
    if bevel > 0.0:
        mod = o.modifiers.new('round', 'BEVEL')
        mod.width = bevel
        mod.segments = segs
        mod.limit_method = 'ANGLE'
    return o


def rounded_rect(x0, z0, x1, z1, r, n=6):
    """The outline of a rectangle with rounded corners, counter-clockwise from the eye (-y)."""
    pts = []
    for cx, cz, a0 in ((x1 - r, z0 + r, -90.0), (x1 - r, z1 - r, 0.0), (x0 + r, z1 - r, 90.0),
                       (x0 + r, z0 + r, 180.0)):
        for i in range(n + 1):
            a = math.radians(a0 + 90.0 * i / n)
            pts.append((cx + r * math.cos(a), cz + r * math.sin(a)))
    return pts


def ring(name, r, z, thick, mat, n=72):
    """A ring of wire, r round at height z, thick through."""
    cu = bpy.data.curves.new(name, 'CURVE')
    cu.dimensions = '3D'
    cu.bevel_depth = thick
    cu.bevel_resolution = 3
    sp = cu.splines.new('POLY')
    sp.points.add(n - 1)
    for i in range(n):
        a = 2.0 * math.pi * i / n
        sp.points[i].co = (r * math.cos(a), r * math.sin(a), z, 1.0)
    sp.use_cyclic_u = True
    o = bpy.data.objects.new(name, cu)
    o.data.materials.append(mat)
    return link(o)


def box(name, lo, hi, mat, bevel=0.0, segs=3):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector((lo[i] + (v.co[i] + 0.5) * (hi[i] - lo[i]) for i in range(3)))
    o = mesh_obj(name, bm, mat)
    if bevel > 0.0:
        mod = o.modifiers.new('round', 'BEVEL')
        mod.width = bevel
        mod.segments = segs
    return o


def cylinder(name, r, h, mat, at=(0.0, 0.0, 0.0), verts=48, r2=None, bevel=0.0, axis='Z'):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=verts, radius1=r,
                          radius2=r if r2 is None else r2, depth=h)
    if axis == 'Y':
        bmesh.ops.rotate(bm, verts=bm.verts, cent=(0, 0, 0), matrix=Matrix.Rotation(math.pi / 2, 3, 'X'))
    bmesh.ops.translate(bm, verts=bm.verts, vec=at)
    o = mesh_obj(name, bm, mat, smooth=True)
    if bevel > 0.0:
        mod = o.modifiers.new('round', 'BEVEL')
        mod.width = bevel
        mod.segments = 3
        mod.limit_method = 'ANGLE'
    return o


def clear():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for me in list(bpy.data.meshes):
        if me.users == 0:
            bpy.data.meshes.remove(me)
    for c in list(bpy.data.curves):
        if c.users == 0:
            bpy.data.curves.remove(c)


def world():
    w = bpy.data.worlds.new('studio')
    SCENE.world = w
    w.use_nodes = True
    nt = w.node_tree
    n, ln = nt.nodes, nt.links
    bg = n['Background']
    tc = n.new('ShaderNodeTexCoord')
    sep = n.new('ShaderNodeSeparateXYZ')
    ln.new(tc.outputs['Generated'], sep.inputs['Vector'])
    ramp = n.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.40
    ramp.color_ramp.elements[0].color = (0.035, 0.032, 0.03, 1.0)
    ramp.color_ramp.elements[1].position = 0.75
    ramp.color_ramp.elements[1].color = (0.32, 0.31, 0.30, 1.0)
    ln.new(sep.outputs['Z'], ramp.inputs['Fac'])
    ln.new(ramp.outputs['Color'], bg.inputs['Color'])
    bg.inputs['Strength'].default_value = 0.25
    # (the room round the studio shows in what shines, and lights nothing: the table's shadow is the
    # lamps' alone, not the dark the thing makes of the room behind it)
    try:
        w.cycles_visibility.diffuse = False
    except AttributeError:
        pass


def area(name, loc, look_at, size, energy, col=(1.0, 0.97, 0.92), shadow=True):
    d = bpy.data.lights.new(name, 'AREA')
    if not shadow:
        # (a light from behind, for the edges: its shadow would fall toward the eye)
        try:
            d.cycles.cast_shadow = False
        except AttributeError:
            d.use_shadow = False
    d.shape = 'DISK'
    d.size = size
    d.energy = energy
    d.color = col
    o = bpy.data.objects.new(name, d)
    o.location = loc
    v = Vector(look_at) - Vector(loc)
    o.rotation_euler = v.to_track_quat('-Z', 'Y').to_euler()
    return link(o)


def studio(centre, reach):
    """The lamps round a thing at centre about reach centimetres big; and the table it stands on,
    of which only the shadow is kept."""
    c = Vector(centre)
    k = reach / 20.0
    area('key', c + Vector((-34.0, -44.0, 52.0)) * k, c, 34.0 * k, 160000.0 * k * k)
    area('fill', c + Vector((44.0, -34.0, 34.0)) * k, c, 50.0 * k, 30000.0 * k * k, (0.92, 0.95, 1.0))
    area('rim', c + Vector((10.0, 40.0, 48.0)) * k, c, 30.0 * k, 40000.0 * k * k, shadow=False)
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=reach * 4.0)
    t = mesh_obj('table', bm, principled('table', (0.5, 0.5, 0.5), rough=0.9))
    t.is_shadow_catcher = True


def frame(eye_dir, objs, fill=0.90, low=0.05, lens=105.0):
    """A camera looking along eye_dir at objs, as close as leaves them fill of the picture, and
    raised by low of it (the shadow falls below)."""
    data = bpy.data.cameras.new('eye')
    data.lens = lens
    data.sensor_fit = 'HORIZONTAL'
    data.sensor_width = 36.0
    data.clip_start = 1.0
    data.clip_end = 2000.0
    cam = link(bpy.data.objects.new('eye', data))
    SCENE.camera = cam
    pts = []
    bpy.context.view_layer.update()
    for o in objs:
        if o.type != 'MESH':
            continue
        dg = bpy.context.evaluated_depsgraph_get()
        ev = o.evaluated_get(dg)
        me = ev.to_mesh()
        pts += [ev.matrix_world @ v.co for v in me.vertices]
        ev.to_mesh_clear()
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    centre = (lo + hi) * 0.5
    d = Vector(eye_dir).normalized()
    dist = (hi - lo).length * 4.0
    for _ in range(6):
        cam.location = centre - d * dist
        cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
        bpy.context.view_layer.update()
        uv = [world_to_camera_view(SCENE, cam, p) for p in pts]
        u0, u1 = min(p.x for p in uv), max(p.x for p in uv)
        v0, v1 = min(p.y for p in uv), max(p.y for p in uv)
        span = max(u1 - u0, v1 - v0)
        dist *= span / fill
        # (and its middle to the picture's, a little high)
        right = cam.matrix_world.to_3x3() @ Vector((1.0, 0.0, 0.0))
        up = cam.matrix_world.to_3x3() @ Vector((0.0, 1.0, 0.0))
        wpx = 2.0 * dist * math.tan(math.atan(18.0 / lens))
        centre = centre + right * ((u0 + u1) * 0.5 - 0.5) * wpx + up * ((v0 + v1) * 0.5 - 0.5 - low) * wpx
    return cam, (lo, hi)


def render_settings():
    r = SCENE.render
    r.engine = 'CYCLES'
    r.resolution_x = r.resolution_y = SIZE
    r.resolution_percentage = 100
    r.film_transparent = True
    r.image_settings.file_format = 'PNG'
    r.image_settings.color_mode = 'RGBA'
    r.image_settings.color_depth = '8'
    c = SCENE.cycles
    c.device = 'GPU' if DEVICE != 'CPU' else 'CPU'
    if DEVICE != 'CPU':
        p = bpy.context.preferences.addons['cycles'].preferences
        p.compute_device_type = DEVICE
        p.get_devices()
        for dv in p.devices:
            dv.use = dv.type == DEVICE
    c.samples = SAMPLES
    c.use_adaptive_sampling = False
    c.seed = 0
    c.max_bounces = 8
    c.glossy_bounces = 6
    c.transmission_bounces = 8
    c.transparent_max_bounces = 16
    c.use_denoising = not QUICK
    if c.use_denoising:
        c.denoiser = 'OPTIX' if DEVICE == 'OPTIX' else 'OPENIMAGEDENOISE'
    SCENE.view_settings.view_transform = 'AgX'
    for look in ('AgX - Punchy', 'Punchy'):
        try:
            SCENE.view_settings.look = look
            break
        except TypeError:
            pass


# ---- the things ------------------------------------------------------------------------------

def folder(thing=None, open_=False):
    """A manila folder standing on the table, its back with the tab, sheets in it, its front
    leaning out from them a little (open_: a lot); and in front of it, leaning on it, what is in it
    (12/18)."""
    card = manila()
    W, H, T = 24.0, 18.0, 0.07
    # the tab, over the left third of the back's top
    tab = [(1.0, H), (1.6, H + 1.9), (2.2, H + 2.4), (8.6, H + 2.4), (9.2, H + 1.9), (9.8, H)]
    pts = []
    # (the back's outline: up its right side, along its top over the tab, down its left)
    pts += [(W / 2.0 - 0.5 + 0.5 * math.cos(math.radians(a)), 0.5 + 0.5 * math.sin(math.radians(a)))
            for a in range(-90, 1, 15)]
    pts += [(W / 2.0, H)]
    pts += [(x - W / 2.0, z) for x, z in reversed(tab)]
    pts += [(-W / 2.0, H)]
    pts += [(-W / 2.0 + 0.5 + 0.5 * math.cos(math.radians(a)), 0.5 + 0.5 * math.sin(math.radians(a)))
            for a in range(180, 271, 15)]
    b = outline_slab('back', pts, T, card, bevel=0.03)
    b.location = (0.0, 0.9, 0.0)
    b.rotation_euler = (math.radians(-4.0), 0.0, 0.0)
    objs = [b]
    # the sheets in it, standing a little above the front, not quite square, a little curled
    pap = paper()
    for i, (dx, dz, rot) in enumerate(((-0.4, 15.6, 0.6), (0.6, 16.4, -0.9), (-0.1, 15.1, 0.2))):
        sh = outline_slab('sheet%d' % i, rounded_rect(-10.8, 0.0, 10.8, dz, 0.08), 0.02, pap, cuts=12)
        curl(sh, -5.0 - 2.0 * i, 0.0)
        sh.location = (dx, 0.55 - i * 0.12, 0.25)
        sh.rotation_euler = (math.radians(-3.0), math.radians(rot), 0.0)
        objs.append(sh)
    # the front: lower than the back, its top edge a little bowed, leaning out
    fh = H - 2.2
    fpts = [(W / 2.0 - 0.5 + 0.5 * math.cos(math.radians(a)), 0.5 + 0.5 * math.sin(math.radians(a)))
            for a in range(-90, 1, 15)]
    fpts += [(W / 2.0, fh)]
    fpts += [(W / 2.0 - W * i / 16.0, fh - 0.35 * math.sin(math.pi * i / 16.0)) for i in range(1, 16)]
    fpts += [(-W / 2.0, fh)]
    fpts += [(-W / 2.0 + 0.5 + 0.5 * math.cos(math.radians(a)), 0.5 + 0.5 * math.sin(math.radians(a)))
             for a in range(180, 271, 15)]
    f = outline_slab('front', fpts, T, card, bevel=0.03)
    f.location = (0.0, -0.05, 0.0)
    f.rotation_euler = (math.radians(22.0 if open_ else 9.0), 0.0, 0.0)
    objs.append(f)
    if thing:
        objs += before_folder(thing())
    return objs, (0.0, 0.4, 7.0)


# ---- what stands in front of a folder: what is in it --------------------------------------------

FOLDER_TILT = 9.0


def place(objs, x, lean=0.0, turn=0.0, scale=1.0):
    """Things made standing at the origin (their back at y 0), set on the table at x in front of a
    folder: turned, leant back lean degrees, scale as big."""
    bpy.context.view_layer.update()
    M = Matrix.Translation((x, 0.0, 0.0)) @ Matrix.Rotation(math.radians(turn), 4, 'Z') \
        @ Matrix.Rotation(math.radians(-lean), 4, 'X') @ Matrix.Scale(scale, 4)
    for o in objs:
        if o.parent is None:
            o.matrix_world = M @ o.matrix_world
    return objs


def before_folder(objs, margin=0.25):
    """Brought up to the folder's front, as near as leaves the gap of margin anywhere: leaning on
    it, or standing just before it."""
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    k = math.tan(math.radians(FOLDER_TILT))
    dy = None
    for o in objs:
        if o.type not in ('MESH', 'CURVE', 'FONT'):
            continue
        ev = o.evaluated_get(dg)
        me = ev.to_mesh()
        for v in me.vertices:
            pw = ev.matrix_world @ v.co
            room = (-0.05 - pw.z * k - margin) - pw.y
            dy = room if dy is None else min(dy, room)
        ev.to_mesh_clear()
    for o in objs:
        if o.parent is None and dy is not None:
            o.location.y += dy
    return objs


def vhs():
    """A video cassette: its reels through its windows, the tape wound on them, its label written."""
    black = principled('vhs', srgb('#18181b'), rough=0.40, spec=0.5)
    W, H, T = 13.0, 7.2, 1.8
    objs = [box('cassette', (-W / 2, 0.0, 0.0), (W / 2, T, H), black, bevel=0.18, segs=3)]
    win = principled('vhswin', srgb('#3a342e'), rough=0.06, coat=1.0, coat_rough=0.02)
    tape = principled('tapebrown', srgb('#3b2618'), rough=0.3)
    hub = principled('hub', srgb('#ecebe6'), rough=0.45)
    for x, wound in ((-3.1, 1.45), (3.1, 1.0)):
        objs.append(cylinder('window', 1.75, 0.05, win, at=(x, -0.02, 4.9), axis='Y', verts=48))
        bm = bmesh.new()
        band(bm, x, 4.9, 0.72, wound, -0.06)
        objs.append(mesh_obj('wound', bm, tape))
        objs.append(cylinder('hub', 0.70, 0.08, hub, at=(x, -0.07, 4.9), axis='Y', verts=24))
    objs.append(decal('label', -5.7, 0.55, 5.7, 2.75, -0.015, 'label-tape', rough=0.7))
    return place(objs, 4.0, lean=14.0, turn=-8.0)


def single():
    """A single: its record pulled half out of its paper sleeve, its label through the sleeve's
    hole."""
    sleeve_m = fibres(principled('sleeve7', srgb('#efebe2'), rough=0.7), scale=90.0, strength=0.05)
    S, R, n = 12.4, 2.3, 64
    bm = bmesh.new()
    inner, outer = [], []
    for i in range(n):
        a = 2.0 * math.pi * i / n
        c, sn = math.cos(a), math.sin(a)
        t = (S / 2.0) / max(abs(c), abs(sn))
        inner.append(bm.verts.new((R * c, 0.0, S / 2.0 + R * sn)))
        outer.append(bm.verts.new((t * c, 0.0, S / 2.0 + t * sn)))
    for i in range(n):
        bm.faces.new((inner[i], inner[(i + 1) % n], outer[(i + 1) % n], outer[i]))
    objs = [mesh_obj('sleeve', bm, sleeve_m)]
    vinyl = principled('vinyl', srgb('#0b0b0c'), rough=0.18, aniso=0.9, coat=0.3)
    objs.append(cylinder('record', 5.9, 0.12, vinyl, at=(3.4, 0.25, S / 2.0), axis='Y', verts=128))
    objs.append(cylinder('label', 1.9, 0.14, principled('label', srgb('#c8362c'), rough=0.5),
                         at=(3.4, 0.24, S / 2.0), axis='Y', verts=64))
    objs.append(cylinder('spindle', 0.32, 0.16, principled('holeblack', srgb('#050505'), rough=0.9),
                         at=(3.4, 0.235, S / 2.0), axis='Y', verts=16))
    return place(objs, 1.8, lean=12.0, turn=-6.0, scale=0.92)


def snapshots():
    """Two instant photographs, one on another, a little apart."""
    frame_m = principled('polaroid', srgb('#f4f1ea'), rough=0.6)
    objs = []
    for i, (dx, rot, sunset) in enumerate(((-1.8, 9.0, True), (1.6, -5.0, False))):
        fr = box('snap%d' % i, (-4.0, 0.0, 0.0), (4.0, 0.06, 9.6), frame_m)
        fr.location = (dx, -0.25 * i, 0.0)
        fr.rotation_euler = (0.0, math.radians(rot), 0.0)
        objs.append(fr)
        sky, hill, sun = scene_mats(sunset)
        b1, b2, b3 = bmesh.new(), bmesh.new(), bmesh.new()
        picture(b1, b2, b3, -3.4, 2.4, 3.4, 9.0, -0.004)
        for bm, mm, nm in ((b1, sky, 'sky'), (b2, hill, 'hill'), (b3, sun, 'sun')):
            o = mesh_obj(nm + str(i), bm, mm)
            o.parent = fr
            objs.append(o)
    return place(objs, 4.0, lean=12.0, turn=-6.0)


def papers_clipped():
    """A few sheets held at their top by a binder clip, typed on, curled a little."""
    objs = []
    for i, (dx, rot) in enumerate(((-0.7, 3.0), (0.6, -2.5), (0.0, 0.0))):
        pts = [(-5.2, 0.0), (5.2, 0.0), (5.2, 13.4), (-5.2, 13.4)]
        m = printed('clipped', 'page-note') if i == 2 else paper()
        sh = outline_slab('paper%d' % i, pts, 0.02, m, cuts=12, zcuts=12, uv=(i == 2))
        curl(sh, -10.0, -4.0)
        sh.location = (dx, 0.12 * (2 - i), 0.0)
        sh.rotation_euler = (0.0, math.radians(rot), 0.0)
        objs.append(sh)
    black = principled('clipblack', srgb('#151517'), rough=0.25, coat=0.6, metallic=0.3)
    objs.append(box('clip', (-1.9, -0.4, 12.2), (1.9, 0.5, 13.9), black, bevel=0.12))
    steel = principled('wire-steel', srgb('#c9cbd0'), metallic=1.0, rough=0.2)
    for yy in (-0.42, 0.52):
        cu = bpy.data.curves.new('handle', 'CURVE')
        cu.dimensions = '3D'
        cu.bevel_depth = 0.07
        cu.bevel_resolution = 2
        sp = cu.splines.new('POLY')
        pts3 = ((-1.5, yy, 13.8), (-1.15, yy * 2.2, 16.0), (1.15, yy * 2.2, 16.0), (1.5, yy, 13.8))
        sp.points.add(len(pts3) - 1)
        for j, q in enumerate(pts3):
            sp.points[j].co = (*q, 1.0)
        h = bpy.data.objects.new('handle', cu)
        h.data.materials.append(steel)
        objs.append(link(h))
    return place(objs, 3.8, lean=10.0, turn=-6.0)


def parcel():
    """A parcel come in the post: kraft paper, tied with string both ways, its label written."""
    kraft = fibres(principled('kraft', srgb('#b98d5f'), rough=0.8), scale=40.0, strength=0.12,
                   tint=srgb('#9c7244'), tint_k=0.9)
    W, D, H = 11.0, 8.0, 7.6
    objs = [box('parcel', (-W / 2, -D, 0.0), (W / 2, 0.0, H), kraft, bevel=0.25, segs=3)]
    twine = principled('twine', srgb('#ddcda6'), rough=0.9)
    t = 0.09
    for lo, hi in (((-t, -D - 0.06, 0.0), (t, -D + 0.02, H + 0.04)),          # up its front
                   ((-t, -D, H - 0.02), (t, 0.0, H + 0.06)),                    # over its top
                   ((-W / 2 - 0.04, -D - 0.06, H * 0.5 - t), (W / 2 + 0.04, -D + 0.02, H * 0.5 + t)),
                   ((-W / 2, -D * 0.5 - t, H - 0.02), (W / 2, -D * 0.5 + t, H + 0.06))):
        objs.append(box('twine', lo, hi, twine))
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=2, radius=0.32)
    knot = mesh_obj('knot', bm, twine, smooth=True)
    knot.location = (0.0, -D * 0.5, H + 0.15)
    objs.append(knot)
    objs.append(decal('label', 0.6, 0.6, 5.0, 3.35, -D - 0.03, 'label-parcel', rough=0.8))
    return place(objs, 4.6, turn=-16.0)


def set_square():
    """A set square of green acrylic: a right triangle with its middle cut out, its scale in white."""
    acrylic = principled('acrylic', srgb('#73d6a0'), rough=0.05, spec=0.5)
    b = acrylic.node_tree.nodes['Principled BSDF']
    b.inputs['Transmission Weight'].default_value = 0.85
    b.inputs['IOR'].default_value = 1.49
    L, d, T = 14.0, 2.6, 0.32
    li = L - d * (2.0 + math.sqrt(2.0))
    bm = bmesh.new()

    def v(pp):
        return bm.verts.new((pp[0] - L / 2.0, 0.0, pp[1]))
    A, B, C = v((0.0, 0.0)), v((L, 0.0)), v((0.0, L))
    a, bb, c = v((d, d)), v((d + li, d)), v((d, d + li))
    for q in ((A, B, bb, a), (B, C, c, bb), (C, A, a, c)):
        bm.faces.new(q)
    r = bmesh.ops.extrude_face_region(bm, geom=list(bm.faces))
    bmesh.ops.translate(bm, verts=[e for e in r['geom'] if isinstance(e, bmesh.types.BMVert)], vec=(0.0, T, 0.0))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    o = mesh_obj('setsquare', bm, acrylic)
    bev = o.modifiers.new('round', 'BEVEL')
    bev.width = 0.06
    bev.segments = 2
    objs = [o, decal('marks', -L / 2.0, 0.0, L / 2.0, L, -0.012, 'marks', rough=0.4)]
    return place(objs, 3.2, lean=14.0, turn=-8.0)


def peg_people():
    """Two little people of turned wood, painted, side by side."""
    wood = fibres(principled('pegwood', srgb('#e0b98a'), rough=0.5, coat=0.3), scale=12.0, strength=0.04,
                  tint=srgb('#c79a66'), tint_k=0.8)
    objs = []
    for dx, h, col in ((-2.2, 9.4, '#2f5d8c'), (2.1, 8.0, '#b8432f')):
        paint = principled('peg' + col, srgb(col), rough=0.35, coat=0.6)
        objs.append(cylinder('body', 1.6, h * 0.62, paint, at=(dx, -1.7, h * 0.31), r2=1.25, verts=40, bevel=0.3))
        objs.append(cylinder('neck', 0.8, 0.6, wood, at=(dx, -1.7, h * 0.62 + 0.15), verts=24))
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm, u_segments=32, v_segments=16, radius=1.4)
        head = mesh_obj('head', bm, wood, smooth=True)
        head.location = (dx, -1.7, h * 0.62 + 1.55)
        objs.append(head)
    return place(objs, 4.4, turn=-8.0)


def little_globe():
    objs, _ = globe()
    return place(objs, 5.2, turn=0.0, scale=0.46)


def alarm_clock():
    """A twin-bell alarm clock: red, its face, its bells and hammer of brass, ten past ten."""
    red = principled('clockred', srgb('#b8322a'), rough=0.25, coat=0.7, coat_rough=0.08)
    br = brass_mat()
    R, cz, D = 4.4, 5.6, 2.4
    objs = [cylinder('body', R, D, red, at=(0.0, -D / 2.0, cz), axis='Y', verts=64, bevel=0.35)]
    objs.append(cylinder('bezel', R - 0.05, 0.25, br, at=(0.0, -D - 0.05, cz), axis='Y', verts=64, bevel=0.06))
    objs.append(decal('face', -R + 0.45, cz - R + 0.45, R - 0.45, cz + R - 0.45, -D - 0.19, 'clockface',
                      rough=0.4))
    hand_m = principled('handblack', srgb('#141414'), rough=0.4)
    for ang, ln, w in ((-60.0, 2.2, 0.24), (58.0, 3.1, 0.16)):
        hand = box('hand', (-w / 2.0, -0.02, 0.0), (w / 2.0, 0.02, ln), hand_m)
        hand.location = (0.0, -D - 0.24, cz)
        hand.rotation_euler = (0.0, math.radians(ang), 0.0)
        objs.append(hand)
    for x in (-2.7, 2.7):
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm, u_segments=32, v_segments=16, radius=1.7)
        bmesh.ops.delete(bm, geom=[vv for vv in bm.verts if vv.co.z < -0.01], context='VERTS')
        bell = mesh_obj('bell', bm, br, smooth=True)
        bell.location = (x, -D / 2.0, cz + R - 0.35)
        bell.rotation_euler = (0.0, math.radians(-28.0 if x < 0 else 28.0), 0.0)
        objs.append(bell)
    objs.append(cylinder('stem', 0.16, 1.6, br, at=(0.0, -D / 2.0, cz + R + 0.6)))
    for x in (-2.5, 2.5):
        objs.append(cylinder('foot', 0.45, 1.4, br, at=(x, -D / 2.0, 0.7), verts=16))
    return place(objs, 4.6, turn=-12.0)


def curl(o, across=-16.0, up=-7.0):
    """A sheet's curl, as paper stands: bowed across it, its sides toward the eye, and along its
    height, its top a little toward the eye (and what is on it with it)."""
    for ax, ang in (('Z', across), ('X', up)):
        mod = o.modifiers.new('curl' + ax, 'SIMPLE_DEFORM')
        mod.deform_method = 'BEND'
        mod.deform_axis = ax
        mod.angle = math.radians(ang)
    return o


def page(picture, extra=None, across=-16.0, up=-7.0):
    """A sheet of paper standing on the table, what is written or printed on it (pages.py's
    picture), its top right corner turned down, curled as paper is."""
    W, H, D = 17.0, 22.0, 3.6
    pts = [(-W / 2.0, 0.0), (W / 2.0, 0.0), (W / 2.0, H - D), (W / 2.0 - D, H), (-W / 2.0, H)]
    s = outline_slab('page', pts, 0.03, printed(picture, picture), cuts=24, zcuts=28, uv=True)
    curl(s, across, up)
    s.rotation_euler = (math.radians(-6.0), 0.0, 0.0)
    # the corner turned down: the back of the sheet, a triangle folded over, its shadow under it
    fold = outline_slab('fold', [(W / 2.0, H - D), (W / 2.0 - D, H - D), (W / 2.0 - D, H)], 0.03, paper(),
                        cuts=4, zcuts=4)
    fold.location = (0.0, -0.035, 0.0)
    fold.parent = s
    curl(fold, across, up)
    objs = [s, fold]
    if extra:
        for o in extra(s, W, H):
            if o.type == 'MESH':
                sub = o.modifiers.new('fine', 'SUBSURF')
                sub.subdivision_type = 'SIMPLE'
                sub.levels = sub.render_levels = 3
            curl(o, across, up)
            objs.append(o)
    return objs, (0.0, 0.0, H * 0.5)


def wastebasket(full=False):
    """A wire wastebasket: rings top and bottom and round the middle, wires up between them, a
    bottom of sheet steel; full, sheets screwed up in it and over its top."""
    wire = principled('wire', srgb('#2b2b2e'), metallic=1.0, rough=0.32)
    R0, R1, Hb = 8.2, 10.4, 22.0
    objs = []
    n = 44
    for i in range(n):
        a = 2.0 * math.pi * i / n
        p0 = Vector((R0 * math.cos(a), R0 * math.sin(a), 0.4))
        p1 = Vector((R1 * math.cos(a), R1 * math.sin(a), Hb))
        d = p1 - p0
        c = cylinder('wire%d' % i, 0.07, d.length, wire, verts=8)
        c.location = (p0 + p1) * 0.5
        c.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
        objs.append(c)
    for z, r, w in ((0.35, R0, 0.22), (Hb * 0.5, (R0 + R1) * 0.5, 0.12), (Hb, R1, 0.26)):
        objs.append(ring('ring', r, z, w, wire))
    objs.append(cylinder('bottom', R0, 0.25, wire, at=(0.0, 0.0, 0.25)))
    if full:
        # full to the bottom (12/18): sheets screwed
        # up, layer on layer from the bottom, seen through the wire, and heaped over the top --
        # white mostly, some from a yellow pad, some cream
        sheets = (paper(), fibres(principled('padyellow', srgb('#efe0a0'), rough=0.85), scale=120.0,
                                  strength=0.05), fibres(principled('cream', srgb('#e9e1cc'), rough=0.85),
                                                         scale=120.0, strength=0.05))
        import random
        rnd = random.Random(5)
        balls = []
        z = 2.2
        while z < Hb - 1.0:
            rz = R0 + (R1 - R0) * z / Hb
            for _k in range(4):
                r = rnd.uniform(2.3, 3.2)
                a = rnd.uniform(0.0, 2.0 * math.pi)
                d = rnd.uniform(0.0, max(0.0, rz - r - 0.35))
                balls.append((d * math.cos(a), d * math.sin(a), z + rnd.uniform(-0.6, 0.6), r))
            z += 2.6
        balls += [(-3.0, 1.0, 21.8, 4.0), (3.2, -0.5, 22.6, 4.3), (0.2, 3.2, 24.0, 3.7),
                  (-1.2, -3.2, 21.2, 3.5), (5.0, 3.0, 21.0, 3.2), (-5.2, -0.8, 20.6, 3.0)]
        for i, (x, y, zz, r) in enumerate(balls):
            bm = bmesh.new()
            bmesh.ops.create_icosphere(bm, subdivisions=3, radius=r)
            for v in bm.verts:
                k = 1.0 + 0.18 * math.sin(v.co.x * 2.3 + i) * math.cos(v.co.y * 2.9 - i) \
                    + 0.10 * math.sin(v.co.z * 4.1 + v.co.x * 1.7) + rnd.uniform(-0.06, 0.06)
                v.co *= k
            o = mesh_obj('ball%d' % i, bm, sheets[0] if i % 5 not in (1, 3) else sheets[1 if i % 5 == 1 else 2])
            o.location = (x, y, zz)
            o.rotation_euler = (rnd.uniform(0, 3), rnd.uniform(0, 3), rnd.uniform(0, 3))
            objs.append(o)
    return objs, (0.0, 0.0, Hb * 0.5)


def drive(system=False):
    """A drive in its case: aluminium, brushed, rounded over; a window in its lid onto the platter,
    four screws, its label (a red band across a system's)."""
    alu = brushed(principled('alu', srgb('#c9cbcf'), metallic=1.0, rough=0.26, aniso=0.6))
    W, D, Ht = 20.0, 14.0, 3.0
    objs = [box('case', (-W / 2, -D / 2, 0.0), (W / 2, D / 2, Ht), alu, bevel=0.6, segs=5)]
    # the lid pressed up over the platter, and the spindle's screw in its middle
    objs.append(cylinder('dome', 4.8, 0.3, alu, at=(-4.0, 0.5, Ht + 0.05), r2=4.5, verts=96, bevel=0.12))
    objs.append(cylinder('spindle', 0.75, 0.12, principled('steel', srgb('#9ea1a8'), metallic=1.0, rough=0.25),
                         at=(-4.0, 0.5, Ht + 0.23), verts=32))
    # the label, printed (a red band across a system's)
    objs.append(decal('label', 2.4, -4.6, 8.8, 5.6, Ht + 0.02, 'label-system' if system else 'label-drive',
                      rough=0.6, top=True))
    for x, y in ((-W / 2 + 1.3, -D / 2 + 1.3), (W / 2 - 1.3, -D / 2 + 1.3), (-W / 2 + 1.3, D / 2 - 1.3),
                 (W / 2 - 1.3, D / 2 - 1.3)):
        objs.append(cylinder('screw', 0.45, 0.12, principled('steel', srgb('#9ea1a8'), metallic=1.0,
                                                               rough=0.25), at=(x, y, Ht + 0.03), verts=24))
    return objs, (0.0, 0.0, Ht * 0.5)


# ---- marks in ink and paint: strokes, rings, discs, shapes -----------------------------------------

def stroke(bm, pts, w, y, closed=False):
    """A line of ink w wide through pts (x, z) at depth y."""
    n = len(pts)
    for i in range(n if closed else n - 1):
        yy = y - 0.0004 * (i % 2)
        (x0, z0), (x1, z1) = pts[i], pts[(i + 1) % n]
        dx, dz = x1 - x0, z1 - z0
        L = math.hypot(dx, dz) or 1.0
        nx, nz = -dz / L * w * 0.5, dx / L * w * 0.5
        ex, ez = dx / L * w * 0.5, dz / L * w * 0.5
        a, b = (x0 - ex, z0 - ez), (x1 + ex, z1 + ez)
        vs = [bm.verts.new((a[0] - nx, yy, a[1] - nz)), bm.verts.new((b[0] - nx, yy, b[1] - nz)),
              bm.verts.new((b[0] + nx, yy, b[1] + nz)), bm.verts.new((a[0] + nx, yy, a[1] + nz))]
        bm.faces.new(vs)


def band(bm, cx, cz, r0, r1, y, n=64):
    """A ring of ink between r0 and r1 round (cx, cz)."""
    inner = [bm.verts.new((cx + r0 * math.cos(2 * math.pi * i / n), y, cz + r0 * math.sin(2 * math.pi * i / n)))
             for i in range(n)]
    outer = [bm.verts.new((cx + r1 * math.cos(2 * math.pi * i / n), y, cz + r1 * math.sin(2 * math.pi * i / n)))
             for i in range(n)]
    for i in range(n):
        bm.faces.new((inner[i], inner[(i + 1) % n], outer[(i + 1) % n], outer[i]))


def circle_pts(cx, cz, r, n=40, a0=0.0, a1=360.0):
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
             cz + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def shape(bm, pts, y):
    """A filled shape of ink (a simple polygon, counter-clockwise)."""
    bm.faces.new([bm.verts.new((x, y, z)) for x, z in pts])


def disc(bm, cx, cz, r, y, n=32):
    shape(bm, circle_pts(cx, cz, r, n)[:-1], y)


def picture(bm_sky, bm_hill, bm_sun, x0, z0, x1, z1, y, sunset=False):
    """A little landscape: sky, two hills, the sun (in three meshes, their own colours)."""
    shape(bm_sky, [(x0, z0), (x1, z0), (x1, z1), (x0, z1)], y)
    w, h = x1 - x0, z1 - z0
    shape(bm_hill, [(x0, z0), (x0 + w * 0.62, z0), (x0 + w * 0.30, z0 + h * 0.55)], y - 0.002)
    shape(bm_hill, [(x0 + w * 0.30, z0), (x1, z0), (x1, z0 + h * 0.30), (x0 + w * 0.72, z0 + h * 0.48)],
          y - 0.002)
    disc(bm_sun, x0 + w * 0.74, z0 + h * 0.74, h * 0.12, y - 0.001, 20)


def scene_mats(sunset=False):
    sky = principled('sky' + ('2' if sunset else ''), srgb('#f2a65e' if sunset else '#8cc7ee'), rough=0.6)
    hill = principled('hill' + ('2' if sunset else ''), srgb('#5a4a6e' if sunset else '#5f9a43'), rough=0.7)
    sun = principled('sun' + ('2' if sunset else ''), srgb('#fff1b0'), rough=0.6, emission=srgb('#fff1b0'),
                     strength=0.4)
    return sky, hill, sun


def letter_seal(s, W, H):
    """The letter's seal: red wax pressed on it, the ring of the seal in it."""
    wax = principled('wax', srgb('#a3201b'), rough=0.32, coat=0.4, coat_rough=0.2)
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=40, radius1=1.9, radius2=1.7, depth=0.35)
    for v in bm.verts:
        a = math.atan2(v.co.y, v.co.x)
        k = 1.0 + 0.06 * math.sin(a * 5.0) + 0.04 * math.sin(a * 9.0 + 1.0)
        v.co.x *= k
        v.co.y *= k
    bmesh.ops.rotate(bm, verts=bm.verts, cent=(0, 0, 0), matrix=Matrix.Rotation(math.pi / 2, 3, 'X'))
    o = mesh_obj('seal', bm, wax, smooth=True)
    bev = o.modifiers.new('soft', 'BEVEL')
    bev.width = 0.12
    bev.segments = 3
    o.location = (W / 2 - 3.4, -0.18, 3.2)
    o.parent = s
    ring_o = cylinder('sealring', 1.15, 0.06, principled('wax2', srgb('#7e1712'), rough=0.4), axis='Y',
                      at=(W / 2 - 3.4, -0.38, 3.2), verts=40)
    ring_o.parent = s
    return [o, ring_o]


# ---- places and things -------------------------------------------------------------------------

def walnut():
    m = principled('walnut', srgb('#6b3f22'), rough=0.38, coat=0.6, coat_rough=0.12)
    return fibres(m, scale=8.0, strength=0.04, stretch=(0.15, 1.0, 1.0), tint=srgb('#3f2414'), tint_k=1.2)


def brass_mat():
    return principled('brass', srgb('#d4a64a'), metallic=1.0, rough=0.22)


def house():
    """A cottage: walls of cream render, a roof of red tiles, a green door, its windows lit."""
    walls = principled('render', srgb('#efe3c8'), rough=0.85)
    roof = fibres(principled('tiles', srgb('#a8452c'), rough=0.6), scale=6.0, strength=0.3,
                  stretch=(1.0, 1.0, 4.0))
    objs = [box('walls', (-7.0, -4.5, 0.0), (7.0, 4.5, 8.0), walls, bevel=0.15)]
    # (each slope from the ridge down to its eave, over the wall a little)
    for side in (-1, 1):
        r = box('roof', (-7.8, -0.1, 0.0), (7.8, 7.4, 0.55), roof, bevel=0.1)
        r.rotation_euler = (math.atan2(-4.4, side * 4.5), 0.0, 0.0)
        r.location = (0.0, 0.0, 12.55)
        objs.append(r)
    gable = bmesh.new()
    vs = [gable.verts.new(p) for p in ((-6.99, -4.5, 8.0), (-6.99, 4.5, 8.0), (-6.99, 0.0, 12.4))]
    gable.faces.new(vs)
    vs = [gable.verts.new(p) for p in ((6.99, -4.5, 8.0), (6.99, 0.0, 12.4), (6.99, 4.5, 8.0))]
    gable.faces.new(vs)
    objs.append(mesh_obj('gables', gable, walls))
    objs.append(box('chimney', (3.4, 0.6, 9.0), (5.0, 2.2, 14.2), principled('brick', srgb('#8e4a35'), rough=0.8)))
    objs.append(box('door', (-1.2, -4.62, 0.0), (1.2, -4.45, 4.6), principled('green', srgb('#2d5a3c'), rough=0.4,
                                                                           coat=0.5)))
    lit = principled('lit', srgb('#ffd88a'), rough=0.2, emission=srgb('#ffc866'), strength=2.5)
    for x in (-4.6, 4.6):
        objs.append(box('window', (x - 1.3, -4.6, 3.6), (x + 1.3, -4.45, 6.2), lit))
        objs.append(box('sill', (x - 1.5, -4.95, 3.35), (x + 1.5, -4.4, 3.6), walls))
    return objs, (0.0, 0.0, 6.0)


def little_desk():
    """The desk: walnut, a sheet on it and a pencil beside the sheet."""
    wal = walnut()
    objs = [box('top', (-10.0, -5.5, 7.0), (10.0, 5.5, 8.2), wal, bevel=0.25)]
    for x in (-9.0, 9.0):
        objs.append(box('side', (x - 0.6, -5.0, 0.0), (x + 0.6, 5.0, 7.0), wal, bevel=0.15))
    objs.append(box('drawer', (-8.4, -5.6, 5.2), (8.4, -5.35, 7.0), wal, bevel=0.08))
    objs.append(cylinder('knob', 0.35, 0.4, brass_mat(), at=(0.0, -5.75, 6.1), axis='Y', verts=24))
    pap = paper()
    sh = box('sheet', (-5.0, -3.2, 8.2), (3.0, 3.6, 8.23), pap)
    sh.rotation_euler = (0.0, 0.0, math.radians(-8.0))
    objs.append(sh)
    pen = cylinder('pencil', 0.28, 9.0, principled('yellow', srgb('#e0b12e'), rough=0.4, coat=0.5), axis='Y',
                   at=(5.4, 0.0, 8.5), verts=6)
    pen.rotation_euler = (0.0, 0.0, math.radians(20.0))
    objs.append(pen)
    return objs, (0.0, 0.0, 5.0)


def globe():
    """A globe of the world on a walnut foot, its brass meridian, tilted as the earth is."""
    sea = principled('sea', srgb('#2f6fae'), rough=0.25, coat=0.6, coat_rough=0.05)
    nt, n, ln, b = nodes(sea)
    tc = n.new('ShaderNodeTexCoord')
    nz = n.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = 0.75
    nz.inputs['Detail'].default_value = 4.0
    ln.new(tc.outputs['Object'], nz.inputs['Vector'])
    ramp = n.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.52
    ramp.color_ramp.elements[0].color = (*srgb('#2f6fae'), 1.0)
    ramp.color_ramp.elements[1].position = 0.54
    ramp.color_ramp.elements[1].color = (*srgb('#7fa65a'), 1.0)
    ln.new(nz.outputs['Fac'], ramp.inputs['Fac'])
    ln.new(ramp.outputs['Color'], b.inputs['Base Color'])
    R = 8.0
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=64, v_segments=32, radius=R)
    ball = mesh_obj('ball', bm, sea, smooth=True)
    ball.location = (0.0, 0.0, 12.0)
    ball.rotation_euler = (0.0, math.radians(23.5), math.radians(30.0))
    objs = [ball]
    br = brass_mat()
    cu = bpy.data.curves.new('meridian', 'CURVE')
    cu.dimensions = '3D'
    cu.bevel_depth = 0.32
    cu.bevel_resolution = 3
    sp = cu.splines.new('POLY')
    pts = 40
    sp.points.add(pts - 1)
    for i in range(pts):
        a = math.radians(-100.0 + 200.0 * i / (pts - 1))
        sp.points[i].co = ((R + 0.7) * math.cos(a), 0.0, (R + 0.7) * math.sin(a), 1.0)
    mer = bpy.data.objects.new('meridian', cu)
    mer.data.materials.append(br)
    mer.location = (0.0, 0.0, 12.0)
    mer.rotation_euler = (0.0, math.radians(23.5), math.radians(90.0))
    objs.append(link(mer))
    objs.append(cylinder('stem', 0.45, 3.6, br, at=(0.0, 0.0, 2.4), verts=24))
    objs.append(cylinder('foot', 5.2, 1.2, walnut(), at=(0.0, 0.0, 0.6), r2=4.6, verts=64, bevel=0.2))
    return objs, (0.0, 0.0, 10.0)


def terminal():
    """A set in a walnut cabinet, its screen green and lit, a few lines typed on it."""
    wal = walnut()
    objs = [box('cabinet', (-9.0, -6.0, 0.0), (9.0, 6.0, 14.0), wal, bevel=0.5, segs=4)]
    bez = principled('bezel', srgb('#2a2622'), rough=0.5)
    objs.append(box('bezel', (-7.4, -6.15, 2.4), (7.4, -5.9, 12.4), bez, bevel=0.4))
    glass = principled('screen', srgb('#0c1a10'), rough=0.08, coat=1.0, coat_rough=0.02,
                       emission=srgb('#0f2a14'), strength=1.0)
    scr = box('screen', (-6.6, -6.35, 3.2), (6.6, -6.1, 11.6), glass, bevel=0.7, segs=4)
    objs.append(scr)
    # (what was typed, green and lit)
    objs.append(decal('glow', -6.0, 3.7, 6.0, 11.1, -6.40, 'screen', emit=2.6, rough=0.1))
    for i in range(5):
        objs.append(box('vent', (2.0 + i * 1.2, -6.12, 0.8), (2.6 + i * 1.2, -5.9, 1.9), bez))
    return objs, (0.0, 0.0, 7.0)


def usb_stick():
    """A stick of oak, its plug of steel, lying on the table."""
    oak = fibres(principled('oak', srgb('#b78a55'), rough=0.45, coat=0.4), scale=10.0, strength=0.05,
                 stretch=(0.12, 1.0, 1.0), tint=srgb('#8f6436'), tint_k=1.0)
    objs = [box('body', (-5.0, -1.6, 0.0), (3.0, 1.6, 1.6), oak, bevel=0.6, segs=4)]
    steel = brushed(principled('steel', srgb('#c7cad0'), metallic=1.0, rough=0.25))
    objs.append(box('plug', (3.0, -1.2, 0.35), (7.0, 1.2, 1.25), steel, bevel=0.06))
    hole = principled('hole', srgb('#1a1a1c'), rough=0.6)
    for y in (-0.5, 0.5):
        objs.append(box('slot', (5.0, y - 0.25, 1.25), (5.9, y + 0.25, 1.27), hole))
    objs.append(cylinder('lamp', 0.22, 0.1, principled('led', srgb('#ff6b3a'), emission=srgb('#ff6b3a'),
                                                          strength=2.0), at=(-3.6, 0.0, 1.62), verts=16))
    for o in objs:
        o.rotation_euler = (0.0, 0.0, math.radians(18.0))
    return objs, (0.0, 0.0, 1.0)


def disc_cd():
    """A disc lying on the table, its rainbow showing."""
    face = principled('cd', srgb('#d9dde4'), metallic=1.0, rough=0.10)
    nt, n, ln, b = nodes(face)
    tc = n.new('ShaderNodeTexCoord')
    sep = n.new('ShaderNodeSeparateXYZ')
    ln.new(tc.outputs['Object'], sep.inputs['Vector'])
    at = n.new('ShaderNodeMath')
    at.operation = 'ARCTAN2'
    ln.new(sep.outputs['Y'], at.inputs[0])
    ln.new(sep.outputs['X'], at.inputs[1])
    k2 = n.new('ShaderNodeMath')
    k2.operation = 'MULTIPLY_ADD'
    k2.inputs[1].default_value = 2.0 / (2.0 * math.pi)
    k2.inputs[2].default_value = 0.5
    ln.new(at.outputs[0], k2.inputs[0])
    fr = n.new('ShaderNodeMath')
    fr.operation = 'FRACT'
    ln.new(k2.outputs[0], fr.inputs[0])
    hsv = n.new('ShaderNodeCombineColor')
    hsv.mode = 'HSV'
    ln.new(fr.outputs[0], hsv.inputs[0])
    hsv.inputs[1].default_value = 0.62
    hsv.inputs[2].default_value = 0.80
    ln.new(hsv.outputs[0], b.inputs['Base Color'])
    bm = bmesh.new()
    bmesh.ops.create_circle(bm, cap_ends=False, segments=128, radius=6.0)
    outer = list(bm.verts)
    ring_in = []
    for i in range(128):
        a = 2.0 * math.pi * i / 128
        ring_in.append(bm.verts.new((0.75 * math.cos(a), 0.75 * math.sin(a), 0.0)))
    edges_out = sorted(outer, key=lambda v: math.atan2(v.co.y, v.co.x))
    for i in range(128):
        a0, a1 = edges_out[i], edges_out[(i + 1) % 128]
        b0, b1 = ring_in[i], ring_in[(i + 1) % 128]
        bm.faces.new((b0, b1, a1, a0))
    r = bmesh.ops.extrude_face_region(bm, geom=list(bm.faces))
    bmesh.ops.translate(bm, verts=[v for v in r['geom'] if isinstance(v, bmesh.types.BMVert)],
                        vec=(0.0, 0.0, 0.12))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    o = mesh_obj('disc', bm, face, smooth=False)
    # (its middle clear plastic, a ring round the hole)
    bm = bmesh.new()
    band(bm, 0.0, 0.0, 0.75, 2.0, 0.0, 64)
    bmesh.ops.rotate(bm, verts=bm.verts, cent=(0, 0, 0), matrix=Matrix.Rotation(math.pi / 2, 3, 'X'))
    hub = mesh_obj('hub', bm, principled('clear', srgb('#cfd5dc'), rough=0.2, alpha=0.65))
    hub.location.z = 0.13
    return [o, hub], (0.0, 0.0, 0.1)


def floppy():
    """A floppy disk: dark blue, its shutter of steel, its label."""
    blue = principled('floppyblue', srgb('#23345a'), rough=0.45, coat=0.2)
    objs = [box('shell', (-4.5, -4.5, 0.0), (4.5, 4.5, 0.33), blue, bevel=0.12)]
    steel = brushed(principled('shutter', srgb('#c3c6cc'), metallic=1.0, rough=0.28))
    objs.append(box('shutter', (-2.0, 2.2, 0.33), (2.4, 4.52, 0.37), steel, bevel=0.03))
    objs.append(box('window', (0.6, 2.8, 0.37), (1.6, 4.3, 0.375), principled('dark', srgb('#3a2a20'), rough=0.6)))
    objs.append(decal('label', -3.8, -4.2, 3.8, 1.2, 0.345, 'label-floppy', rough=0.7, top=True))
    for o in objs:
        o.rotation_euler = (0.0, 0.0, math.radians(-8.0))
    return objs, (0.0, 0.0, 0.2)


def flash_card():
    """A memory card: blue, its gold contacts, its label."""
    blue = principled('cardblue', srgb('#2a5aa8'), rough=0.35, coat=0.3)
    pts = [(-3.0, -4.0), (3.0, -4.0), (3.0, 3.0), (2.0, 4.0), (-3.0, 4.0)]
    bm = bmesh.new()
    f = bm.faces.new([bm.verts.new((x, y, 0.0)) for x, y in pts])
    r = bmesh.ops.extrude_face_region(bm, geom=[f])
    bmesh.ops.translate(bm, verts=[v for v in r['geom'] if isinstance(v, bmesh.types.BMVert)], vec=(0, 0, 0.42))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    body = mesh_obj('card', bm, blue)
    m = body.modifiers.new('round', 'BEVEL')
    m.width = 0.1
    m.segments = 3
    objs = [body]
    gold = principled('gold', srgb('#e2b453'), metallic=1.0, rough=0.2)
    for i in range(7):
        x = -2.4 + i * 0.75
        objs.append(box('contact', (x, 2.2, 0.42), (x + 0.45, 3.6, 0.44), gold))
    objs.append(decal('label', -2.6, -3.6, 2.6, 1.4, 0.43, 'label-card', rough=0.6, top=True))
    for o in objs:
        o.rotation_euler = (0.0, 0.0, math.radians(12.0))
    return objs, (0.0, 0.0, 0.2)


def wood_type():
    """A block of wood type: maple end grain, the letter standing on it inked black."""
    maple = fibres(principled('maple', srgb('#d8b48a'), rough=0.5, coat=0.3), scale=14.0, strength=0.05,
                   tint=srgb('#c09060'), tint_k=0.8)
    objs = [box('block', (-5.0, -5.0, 0.0), (5.0, 5.0, 6.0), maple, bevel=0.25)]
    cu = bpy.data.curves.new('A', 'FONT')
    cu.body = 'A'
    cu.size = 10.0
    cu.align_x = 'CENTER'
    cu.align_y = 'CENTER'
    cu.extrude = 0.35
    o = bpy.data.objects.new('A', cu)
    o.data.materials.append(principled('typeink', srgb('#1d1b1a'), rough=0.35, coat=0.3))
    o.location = (0.0, 0.0, 6.35)
    o.scale = (-1.0, 1.0, 1.0)   # (type reads backwards: it prints the right way round)
    link(o)
    objs.append(o)
    for ob in objs:
        ob.rotation_euler = (0.0, 0.0, math.radians(-14.0))
    return objs, (0.0, 0.0, 3.0)


def polaroids():
    """Three instant photographs on the table, one over another."""
    objs = []
    frame_m = principled('polaroid', srgb('#f4f1ea'), rough=0.6)
    for i, (dx, dy, rot, sunset) in enumerate(((-2.4, 1.4, 14.0, True), (2.6, 1.0, -10.0, False),
                                               (0.0, -1.4, 3.0, False))):
        z = 0.06 * (i + 1)
        fr = box('frame%d' % i, (-4.4, -5.2, 0.0), (4.4, 5.2, 0.05), frame_m)
        sky, hill, sun = scene_mats(sunset)
        b1, b2, b3 = bmesh.new(), bmesh.new(), bmesh.new()
        # (the picture lies flat: drawn in x, z and turned down onto the card)
        picture(b1, b2, b3, -3.7, -1.8, 3.7, 4.5, 0.0)
        pics = []
        for bm, mm, n in ((b1, sky, 'sky'), (b2, hill, 'hill'), (b3, sun, 'sun')):
            o = mesh_obj(n + str(i), bm, mm)
            o.rotation_euler = (math.radians(90.0), 0.0, 0.0)
            pics.append(o)
        for o in [fr] + pics:
            if o is not fr:
                o.parent = fr
                o.location = (0.0, 0.0, 0.052 + 0.002 * pics.index(o))
        fr.location = (dx, dy, z)
        fr.rotation_euler = (0.0, 0.0, math.radians(rot))
        objs += [fr] + pics
    return objs, (0.0, 0.0, 0.2)


def record():
    """A record coming out of its sleeve: the sleeve's print, the black of the record, its label."""
    sleeve = principled('sleeve', srgb('#e9dcc2'), rough=0.6)
    objs = [box('sleeve', (-6.5, 0.0, 0.0), (6.5, 0.25, 13.0), sleeve, bevel=0.05)]
    bm = bmesh.new()
    band(bm, -0.5, 6.5, 4.75, 5.65, -0.002)
    band(bm, -0.5, 6.5, 3.45, 4.35, -0.002)
    o = mesh_obj('print', bm, principled('printorange', srgb('#d9662b'), rough=0.6))
    objs.append(o)
    bm = bmesh.new()
    disc(bm, -0.5, 6.5, 2.3, -0.003, 48)
    objs.append(mesh_obj('print2', bm, principled('printteal', srgb('#2b7b80'), rough=0.6)))
    vinyl = principled('vinyl', srgb('#0b0b0c'), rough=0.18, aniso=0.9, coat=0.3)
    rec = cylinder('record', 6.0, 0.15, vinyl, at=(4.2, 0.4, 6.6), axis='Y', verts=128)
    objs.append(rec)
    objs.append(cylinder('label', 2.0, 0.17, principled('label', srgb('#c8362c'), rough=0.5),
                         at=(4.2, 0.39, 6.6), axis='Y', verts=64))
    objs.append(cylinder('spindle', 0.22, 0.19, principled('holeblack', srgb('#050505'), rough=0.9),
                         at=(4.2, 0.385, 6.6), axis='Y', verts=16))
    # (the record behind the sleeve's front: the sleeve stands in front of it)
    for o in objs[3:]:
        o.location.y += 0.35
    return objs, (1.5, 0.0, 6.5)


def slate():
    """A clapperboard: its slate, chalk on it; its stick striped, a little open."""
    black = principled('slate', srgb('#1d1f22'), rough=0.6)
    objs = [box('board', (-7.0, 0.0, 0.0), (7.0, 0.5, 9.5), black, bevel=0.15)]
    # (what is chalked on it: the picture, the scene, the take, the lines between)
    objs.append(decal('chalk', -6.6, 0.3, 6.6, 9.2, -0.012, 'chalk', rough=0.9))
    stripes = principled('stripes', srgb('#f2f2ee'), rough=0.45)
    stick_dark = principled('stick', srgb('#141517'), rough=0.45)
    for k, (z, rot) in enumerate(((9.5, 0.0), (9.5 + 1.6, 16.0))):
        st = box('stick%d' % k, (-7.0, -0.05, 0.0), (7.0, 0.55, 1.5), stick_dark, bevel=0.08)
        st.location = (0.0, 0.0, z)
        st.rotation_euler = (0.0, math.radians(-rot), 0.0)
        bm = bmesh.new()
        for i in range(7):
            x = -6.6 + i * 2.0
            shape(bm, [(x, 0.0), (x + 1.0, 0.0), (x + 1.6, 1.5), (x + 0.6, 1.5)], -0.06)
        o = mesh_obj('stripes%d' % k, bm, stripes)
        o.parent = st
        objs += [st, o]
    objs[-2].location = (-7.0, 0.0, 9.5 + 0.1)
    objs[-2].matrix_world = Matrix.Translation((-7.0, 0.0, 11.0)) @ Matrix.Rotation(math.radians(-16.0), 4, 'Y') \
        @ Matrix.Translation((7.0, 0.0, 0.0))
    return objs, (0.0, 0.0, 6.0)


def carton():
    """A carton of corrugated card, taped shut."""
    card = fibres(principled('corrugated', srgb('#c39a63'), rough=0.85), scale=30.0, strength=0.06,
                  tint=srgb('#a87d47'), tint_k=0.8)
    objs = [box('carton', (-6.5, -5.0, 0.0), (6.5, 5.0, 9.0), card, bevel=0.12)]
    tape = principled('tape', srgb('#b98a4c'), rough=0.25, coat=0.6, coat_rough=0.1)
    objs.append(box('tapetop', (-1.6, -5.02, 8.99), (1.6, 5.02, 9.04), tape))
    objs.append(box('tapefront', (-1.6, -5.04, 6.0), (1.6, -4.99, 9.03), tape))
    objs.append(box('seam', (-6.5, -0.02, 9.0), (6.5, 0.02, 9.02), principled('seamdark', srgb('#7a5a32'), rough=0.9)))
    for o in objs:
        o.rotation_euler = (0.0, 0.0, math.radians(-24.0))
    return objs, (0.0, 0.0, 4.5)


def punched_cards():
    """Cards punched for a program: three, the one on top its holes in rows."""
    card = principled('punchcard', srgb('#e9d39a'), rough=0.7)
    objs = []
    for i, (dx, dy, rot) in enumerate(((-1.4, 2.6, 22.0), (1.2, 1.4, -9.0), (0.0, -1.0, 6.0))):
        pts = [(-9.0, -4.0), (9.0, -4.0), (9.0, 4.0), (-8.0, 4.0), (-9.0, 3.0)]
        bm = bmesh.new()
        f = bm.faces.new([bm.verts.new((x, y, 0.0)) for x, y in pts])
        r = bmesh.ops.extrude_face_region(bm, geom=[f])
        bmesh.ops.translate(bm, verts=[v for v in r['geom'] if isinstance(v, bmesh.types.BMVert)],
                            vec=(0, 0, 0.04))
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        c = mesh_obj('card%d' % i, bm, card)
        c.location = (dx, dy, 0.05 * i)
        c.rotation_euler = (0.0, 0.0, math.radians(rot))
        objs.append(c)
        # (its columns of figures printed on it, and where they were punched)
        pr = decal('print%d' % i, -9.0, -4.0, 9.0, 4.0, 0.042, 'punchcard', rough=0.7, top=True)
        pr.parent = c
        objs.append(pr)
    return objs, (0.0, 0.0, 0.1)


def presentation():
    """A board on a little easel: a chart on it, three bars and a line."""
    board = principled('board', srgb('#f6f3ec'), rough=0.6)
    s = box('board', (-7.0, 0.0, 3.0), (7.0, 0.3, 13.0), board, bevel=0.1)
    s.rotation_euler = (math.radians(-12.0), 0.0, 0.0)
    # (the chart printed on it, its title, its figures)
    chart = decal('chart', -6.8, 3.2, 6.8, 12.8, -0.012, 'board', rough=0.6)
    chart.parent = s
    objs = [s, chart]
    wal = walnut()
    for x in (-5.0, 5.0):
        leg = box('leg', (x - 0.35, -0.35, 0.0), (x + 0.35, 0.35, 14.0), wal, bevel=0.08)
        leg.location = (0.0, 1.6, 0.0)
        leg.rotation_euler = (math.radians(-12.0), 0.0, 0.0)
        objs.append(leg)
    objs.append(box('ledge', (-6.5, -1.2, 2.6), (6.5, 0.4, 3.1), wal, bevel=0.06))
    return objs, (0.0, 0.0, 7.0)


# ---- the list: each icon, how it is made and how it is looked at --------------------------------
# (the eye's direction: from the front and a little above for things standing, more from above
# for what lies on the table)

FRONT = (0.0, 1.0, -0.17)
ABOVE = (0.0, 0.82, -0.58)

ICONS = {
    'folder': (lambda: folder(), FRONT),
    'folder-open': (lambda: folder(open_=True), FRONT),
    'folder-documents': (lambda: folder(papers_clipped), FRONT),
    'folder-download': (lambda: folder(parcel), FRONT),
    'folder-music': (lambda: folder(single), FRONT),
    'folder-pictures': (lambda: folder(snapshots), FRONT),
    'folder-videos': (lambda: folder(vhs), FRONT),
    'folder-templates': (lambda: folder(set_square), FRONT),
    'folder-publicshare': (lambda: folder(peg_people), FRONT),
    'folder-remote': (lambda: folder(little_globe), FRONT),
    'folder-recent': (lambda: folder(alarm_clock), FRONT),
    'text-x-generic': (lambda: page('page-note'), FRONT),
    'text-x-script': (lambda: page('page-script'), FRONT),
    'text-html': (lambda: page('page-web'), FRONT),
    'x-office-document': (lambda: page('page-letter', letter_seal), FRONT),
    'x-office-spreadsheet': (lambda: page('page-ledger'), FRONT),
    'application-pdf': (lambda: page('page-pdf'), FRONT),
    'unknown': (lambda: page('page-unknown'), FRONT),
    'x-office-presentation': (lambda: presentation(), (0.0, 1.0, -0.22)),
    'font-x-generic': (lambda: wood_type(), (0.0, 0.75, -0.66)),
    'image-x-generic': (lambda: polaroids(), (0.0, 0.62, -0.78)),
    'audio-x-generic': (lambda: record(), FRONT),
    'video-x-generic': (lambda: slate(), FRONT),
    'package-x-generic': (lambda: carton(), (0.25, 0.9, -0.42)),
    'application-x-executable': (lambda: punched_cards(), (0.0, 0.42, -0.91)),
    'user-home': (lambda: house(), (0.42, 0.9, -0.30)),
    'user-desktop': (lambda: little_desk(), (0.30, 0.9, -0.42)),
    'user-trash': (lambda: wastebasket(False), (0.0, 1.0, -0.30)),
    'user-trash-full': (lambda: wastebasket(True), (0.0, 1.0, -0.30)),
    'network-workgroup': (lambda: globe(), (0.0, 1.0, -0.20)),
    'computer': (lambda: terminal(), (0.2, 1.0, -0.22)),
    'drive-harddisk': (lambda: drive(False), ABOVE),
    'drive-harddisk-system': (lambda: drive(True), ABOVE),
    'drive-removable-media': (lambda: usb_stick(), (0.0, 0.7, -0.72)),
    'media-optical': (lambda: disc_cd(), (0.0, 0.62, -0.78)),
    'media-floppy': (lambda: floppy(), (0.0, 0.62, -0.78)),
    'media-flash': (lambda: flash_card(), (0.0, 0.62, -0.78)),
}


def main():
    os.makedirs(OUT, exist_ok=True)
    render_settings()
    for name, (make, eye) in ICONS.items():
        if ONLY and name not in ONLY:
            continue
        clear()
        world()
        objs, centre = make()
        cam, (lo, hi) = frame(eye, objs)
        studio(((lo + hi) * 0.5)[:], max(hi - lo))
        SCENE.render.filepath = os.path.join(OUT, name + '.png')
        bpy.ops.render.render(write_still=True)
        print('ICON', name, SCENE.render.filepath)


# (run by Blender; contents.py takes the things and the studio from here)
if __name__ == '__main__':
    main()
