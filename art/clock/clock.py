"""The clock's case on the desk (ROOM_GADGETS[DESK_GADGET_CLOCK], draw.c),
made in Blender: the room's tracer leaves it out of the desk's sheet, and
this picture of it, rendered once, is what is on the desk instead.

The case is the tracer's to the hundredth: a block of Bakelite 10.32 by 1.86
by 0.95 room units, its edges rounded 0.14, a well cut into its top for the
display and the keys, and a slab of smoked glass in the well. It stands in
the room the pictures of the desk's things share (art/case.py): lit by its
lamp, seen through its camera, put through its tone curve, with the shadow
it throws on the desk and what of the room it keeps off the desk round its
foot.

What the tracer cannot afford and Blender can: the Bakelite marbled right
through, its arrises rubbed back to brown where hands have been, a little
dust in the well's corners, the lamp itself in the glass, the light the
desk throws back up into the case's front, the lip of the well rounded.

It stands in the middle of the desk's far edge, so a wider desk moves only
the lamp, out and up about the middle of the near edge, as far as the far
edge has gone back: the same light, from the same way. It is rendered for
the twelve shapes of screen and one desk, and laid by its top, its front
and the desk at its foot (clock_case_pieces in draw.c).

    blender -b --factory-startup -P art/clock/clock.py -- art/clock
        [--quick] [--samples N] [--only A[,A...]] [--ppu N] [--dump DIR]
        [--finish teak|aluminium|ivory]

gives clock-case.bin and clock-case.h. Made with Blender 4.5.

--finish (2026-12-16) makes it of something
else than the Bakelite it was made of -- oiled teak, brushed aluminium, old ivory plastic -- as
clock[_PLACE]_FINISH-case.bin and .h (draw.c CLOCK_CASES; shell.conf clock_case). The tracer has
each of them too, more plainly (draw.c CK_MAT), for the views and the moves between them.
"""

import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import case  # noqa: E402

# the clock: ROOM_GADGETS[DESK_GADGET_CLOCK], room_gadgets
CX, CZ_IN, CHX, CHZ, CH, INSET = 0.50, 0.68, 5.16, 0.93, 0.95, 0.20
EDGE_R = 0.14
# how far round it the desk is rendered for its shadow -- to the left,
# away from the lamp, to the right, and in front of its foot
SPILL = (2.0, 1.0, 1.2)


def cz(room):
    """gadget_z: as far back as leaves its top's far edge in view."""
    return room.hidden_z(CH) + CZ_IN


def cx(room):
    """Where it stands across: in the middle as made, or --at another place
    along the back (case.PLACES)."""
    return CX + case.shift('clock', room)


def bakelite():
    """MID_GADGET_BODY, as the tracer would have it with time to spare:
    nearly black, marbled with brown right through, a dull shell; its
    arrises rubbed back to brown, and dust settled where it is out of the
    duster's way."""
    m = case.principled('bakelite', (0.05, 0.04, 0.035))
    nt = m.node_tree
    g = case.Graph(nt)
    b = nt.nodes['Principled BSDF']
    geo = g.geometry()
    pos = geo.outputs['Position']
    # the marbling: room_fbm(x 9, z 9 + y 4), with the swirl of a moulding
    t = g.smooth(g.noise(pos, 5.0, detail=6.0, rough=0.58, distort=0.9), 0.30, 0.70,
                 interp='LINEAR')
    base = g.mix(g.math('MULTIPLY', t, 0.8), (0.036, 0.030, 0.028), (0.082, 0.062, 0.050))
    # its arrises, and not worn evenly: where a hand goes, the back hardly
    # at all
    edge = g.arris(geo)
    hands = g.smooth(g.noise(pos, 1.3, detail=3.0), 0.38, 0.66)
    rub = g.math('MULTIPLY', edge, g.math('ADD', g.math('MULTIPLY', hands, 0.8), 0.2))
    base = g.mix(g.math('MULTIPLY', rub, 0.55), base, (0.15, 0.095, 0.060))
    settle = g.settle(geo, 1.0)
    base = g.mix(g.math('MULTIPLY', settle, 0.16), base, case.DUST)
    g.link(base, b.inputs['Base Color'])
    # the rubbed arrises smoother, the burr gone; the dust rougher
    rough = g.math('ADD', g.math('ADD', 0.26, g.math('MULTIPLY', t, 0.10)),
                   g.math('SUBTRACT', g.math('MULTIPLY', settle, 0.22),
                          g.math('MULTIPLY', rub, 0.12)))
    g.link(rough, b.inputs['Roughness'])
    # what is left of the shine it came out of the mould with
    b.inputs['Coat Weight'].default_value = 0.34
    b.inputs['Coat Roughness'].default_value = 0.185
    # the skin of a moulding: not quite flat, and fine pits in it
    fine = g.math('ADD', g.noise(pos, 140.0, detail=2.0),
                  g.math('MULTIPLY', g.noise(pos, 7.0, detail=1.0), 0.6))
    n = g.bump(fine, 0.18, 0.004)
    g.link(n, b.inputs['Normal'])
    g.link(n, b.inputs['Coat Normal'])
    return m


def teak():
    """Oiled teak, as a Danish clock of the sixties was cased in: golden
    brown, the grain running along its length -- the rings of a quarter-sawn
    board in fine lines, wandering with the figure, darker streaks of the
    mineral teak has in it -- satin from the oil; paler on its arrises where
    hands have worn the oil off, and dust in the well's corners."""
    m = case.principled('teak', (0.30, 0.15, 0.06), rough=0.40, coat=0.22, coat_rough=0.30)
    nt = m.node_tree
    g = case.Graph(nt)
    b = nt.nodes['Principled BSDF']
    geo = g.geometry()
    pos = geo.outputs['Position']
    # the rings: round the case's length (Blender's x), wandering with the figure
    wave = nt.nodes.new('ShaderNodeTexWave')
    wave.wave_type = 'RINGS'
    wave.rings_direction = 'X'
    wave.wave_profile = 'SAW'
    wave.inputs['Scale'].default_value = 9.0
    wave.inputs['Distortion'].default_value = 7.0
    wave.inputs['Detail'].default_value = 3.0
    wave.inputs['Detail Scale'].default_value = 1.6
    g.link(pos, wave.inputs['Vector'])
    ring = g.smooth(wave.outputs['Fac'], 0.55, 0.98)
    # the mineral streaks, long along the grain
    long = g.vmath('MULTIPLY', pos, (0.12, 1.0, 1.0))
    streak = g.smooth(g.noise(long, 4.5, detail=4.0, rough=0.6), 0.52, 0.78)
    light, dark = (0.40, 0.205, 0.085), (0.19, 0.085, 0.032)
    base = g.mix(g.math('MULTIPLY', ring, 0.75), light, dark)
    base = g.mix(g.math('MULTIPLY', streak, 0.55), base, (0.16, 0.075, 0.035))
    # the pores along the grain: fine dark flecks
    pore = g.smooth(g.noise(g.vmath('MULTIPLY', pos, (0.05, 1.0, 1.0)), 160.0, detail=1.0), 0.62, 0.74)
    base = g.mix(g.math('MULTIPLY', pore, 0.35), base, (0.12, 0.055, 0.025))
    # its arrises, the oil worn off: paler and drier
    edge = g.arris(geo)
    hands = g.smooth(g.noise(pos, 1.3, detail=3.0), 0.38, 0.66)
    rub = g.math('MULTIPLY', edge, g.math('ADD', g.math('MULTIPLY', hands, 0.8), 0.2))
    base = g.mix(g.math('MULTIPLY', rub, 0.45), base, (0.55, 0.36, 0.20))
    settle = g.settle(geo, 1.0)
    base = g.mix(g.math('MULTIPLY', settle, 0.14), base, case.DUST)
    g.link(base, b.inputs['Base Color'])
    rough = g.math('ADD', g.math('ADD', 0.38, g.math('MULTIPLY', ring, 0.10)),
                   g.math('ADD', g.math('MULTIPLY', rub, 0.16), g.math('MULTIPLY', settle, 0.20)))
    g.link(rough, b.inputs['Roughness'])
    # the grain open under the oil
    n = g.bump(g.math('ADD', ring, g.math('MULTIPLY', pore, 0.8)), 0.10, 0.003)
    g.link(n, b.inputs['Normal'])
    return m


def aluminium():
    """Brushed aluminium, clear anodised, as a hi-fi's front of the seventies:
    the brushing along the case's length -- the highlights drawn out across
    it -- its arrises cut bright with a diamond, a few fine scratches, and
    the dull bloom of fingers where hands go."""
    m = case.principled('aluminium', (0.88, 0.885, 0.89), rough=0.26, metal=1.0)
    nt = m.node_tree
    g = case.Graph(nt)
    b = nt.nodes['Principled BSDF']
    geo = g.geometry()
    pos = geo.outputs['Position']
    # the brushing: fine lines along x, each its own brightness
    lines = g.vmath('MULTIPLY', pos, (0.004, 1.0, 1.0))
    brush = g.noise(lines, 420.0, detail=2.0, rough=0.5)
    base = g.mix(g.math('MULTIPLY', brush, 0.6), (0.80, 0.805, 0.81), (0.93, 0.935, 0.94))
    # drawn out across the brushing, as brushed metal holds a light
    b.inputs['Anisotropic'].default_value = 0.75
    tan = nt.nodes.new('ShaderNodeCombineXYZ')
    tan.inputs['X'].default_value = 1.0
    g.link(tan.outputs['Vector'], b.inputs['Tangent'])
    # the arrises cut bright; fingers' bloom where hands go
    edge = g.arris(geo, radius=0.03)
    hands = g.smooth(g.noise(pos, 1.6, detail=3.0), 0.45, 0.70)
    base = g.mix(g.math('MULTIPLY', edge, 0.8), base, (0.97, 0.97, 0.975))
    settle = g.settle(geo, 1.0)
    base = g.mix(g.math('MULTIPLY', settle, 0.10), base, case.DUST)
    g.link(base, b.inputs['Base Color'])
    scratch = g.smooth(g.noise(g.vmath('MULTIPLY', pos, (1.0, 0.04, 1.0)), 60.0, detail=1.0), 0.70, 0.76)
    rough = g.math('ADD', g.math('ADD', 0.22, g.math('MULTIPLY', brush, 0.10)),
                   g.math('SUBTRACT', g.math('MULTIPLY', hands, 0.14),
                          g.math('ADD', g.math('MULTIPLY', edge, 0.16), g.math('MULTIPLY', scratch, 0.06))))
    g.link(g.math('MAXIMUM', rough, 0.05), b.inputs['Roughness'])
    n = g.bump(g.math('ADD', brush, scratch), 0.06, 0.002)
    g.link(n, b.inputs['Normal'])
    return m


def ivory():
    """Ivory plastic gone a little yellow, as one left in a window for thirty
    years has: warm cream, yellower on top where the sun fell, a faint mottle
    in the moulding, a soft shine; grey in the corners the duster missed and
    a little darker on its arrises where hands go."""
    m = case.principled('ivory', (0.80, 0.74, 0.60), rough=0.32, coat=0.28, coat_rough=0.18)
    nt = m.node_tree
    g = case.Graph(nt)
    b = nt.nodes['Principled BSDF']
    geo = g.geometry()
    pos = geo.outputs['Position']
    mottle = g.smooth(g.noise(pos, 3.0, detail=4.0, rough=0.55), 0.35, 0.70)
    base = g.mix(g.math('MULTIPLY', mottle, 0.5), (0.83, 0.78, 0.65), (0.78, 0.72, 0.57))
    # yellower where it faced the sun: on top
    nz = nt.nodes.new('ShaderNodeSeparateXYZ')
    g.link(geo.outputs['Normal'], nz.inputs[0])
    top = g.math('POWER', g.math('MAXIMUM', nz.outputs['Z'], 0.0), 2.0)
    base = g.mix(g.math('MULTIPLY', top, 0.45), base, (0.80, 0.70, 0.48))
    edge = g.arris(geo)
    hands = g.smooth(g.noise(pos, 1.3, detail=3.0), 0.38, 0.66)
    rub = g.math('MULTIPLY', edge, g.math('ADD', g.math('MULTIPLY', hands, 0.8), 0.2))
    base = g.mix(g.math('MULTIPLY', rub, 0.30), base, (0.62, 0.56, 0.44))
    settle = g.settle(geo, 1.0)
    base = g.mix(g.math('MULTIPLY', settle, 0.22), base, (0.50, 0.48, 0.44))
    g.link(base, b.inputs['Base Color'])
    rough = g.math('ADD', g.math('ADD', 0.30, g.math('MULTIPLY', mottle, 0.06)),
                   g.math('SUBTRACT', g.math('MULTIPLY', settle, 0.25), g.math('MULTIPLY', rub, 0.10)))
    g.link(rough, b.inputs['Roughness'])
    fine = g.math('ADD', g.noise(pos, 140.0, detail=2.0), g.math('MULTIPLY', g.noise(pos, 7.0, detail=1.0), 0.6))
    n = g.bump(fine, 0.12, 0.003)
    g.link(n, b.inputs['Normal'])
    g.link(n, b.inputs['Coat Normal'])
    return m


FINISH = case.arg('--finish', 'bakelite')
MAKERS = {'bakelite': bakelite, 'teak': teak, 'aluminium': aluminium, 'ivory': ivory}
if FINISH not in MAKERS:
    sys.exit('clock.py: --finish is %s' % ', '.join(MAKERS))
MAT = {
    'body': MAKERS[FINISH](),
    # MID_GADGET_GLASS: smoked, polished; the face is printed over it
    'glass': case.principled('glass', (0.024, 0.024, 0.027), rough=0.05, coat=1.0,
                             coat_rough=0.03, ior=1.49),
}


def build(room):
    z, x = cz(room), cx(room)
    body = case.rbox('case', (x, CH * 0.5, z), (CHX, CH * 0.5, CHZ), EDGE_R, MAT['body'])
    fx, fz = CHX - INSET, CHZ - INSET
    well = case.rbox('well', (x, CH, z), (fx, 0.10, fz), 0.05, MAT['body'], seg=6)
    case.cut(body, well)
    # the lip of the well, which the tracer leaves a knife edge
    lip = body.modifiers.new('lip', 'BEVEL')
    lip.width = 0.022
    lip.segments = 4
    lip.limit_method = 'ANGLE'
    lip.angle_limit = math.radians(40.0)
    lip.harden_normals = True
    wn = body.modifiers.new('normals', 'WEIGHTED_NORMAL')
    wn.mode = 'FACE_AREA'
    wn.keep_sharp = True
    glass = case.rbox('glass', (x, CH - 0.12, z), (fx, 0.05, fz), 0.04, MAT['glass'], seg=4)
    return [body, glass]


def reach(room):
    """The case, and the desk round it as far as its shadow could reach --
    off to the left, away from the lamp, and a little in front of its foot."""
    z = cz(room)
    x0, x1, zb, zf = cx(room) - CHX, cx(room) + CHX, z - CHZ, z + CHZ
    pts = [(x, y, zz) for x in (x0, x1) for zz in (zb, zf) for y in (0.0, CH)]
    pts += [(x, 0.0, zz) for x in (x0 - SPILL[0], x1 + SPILL[1]) for zz in (zb, zf + SPILL[2])]
    if case.AT:
        # somewhere it was not made: wherever the lamp throws it from there
        pts += case.shadow_reach(room, [p for p in pts[:8] if p[1] > 0.0])
    return pts


def centre(room):
    return (cx(room), CH * 0.5, cz(room))


case.run('clock', 'The clock\'s case', [case.RM_HX_MIN], build, reach, centre,
         made_of='' if FINISH == 'bakelite' else FINISH)
