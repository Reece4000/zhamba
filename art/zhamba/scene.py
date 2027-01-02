"""Both panels as real things: every part is modelled, lit by lamps and seen from straight above. art/zhamba/panel.py runs it:

    blender -b --factory-startup -P art/zhamba/scene.py -- FOLDER OUT.png SCALE SAMPLES [down]

FOLDER holds layout.json, panel.png and keys.png. SCALE is how many pixels there are to one of the panel's. "down" presses all
the keys. All places are in the panel's pixels, x to the right, y down, z up; the panel's face is at 0."""
import bpy, bmesh, json, math, os, sys
from mathutils import Vector

FOLDER, OUT, SCALE, SAMPLES = sys.argv[sys.argv.index('--') + 1:][:4]
DOWN = sys.argv[-1] == 'down'
L = json.load(open(os.path.join(FOLDER, 'layout.json')))
W, H = L['W1'] + L['W2'], L['H']
U = .1  # one of the panel's pixels in Blender's units

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
things = scene.collection


def at(x, y, z=0.):
    return Vector((x * U, -y * U, z * U))


def colour(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return tuple(v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4 for v in c) + (1.,)


# ---- Materials.

class Nodes:
    """A material's nodes, with less to write."""

    def __init__(self, name):
        self.material = bpy.data.materials.new(name)
        self.material.use_nodes = True
        self.tree = self.material.node_tree
        self.surface = self.tree.nodes.get('Principled BSDF')
        if not self.surface:
            self.tree.nodes.clear()
            self.surface = self.add('BsdfPrincipled')
            self.link(self.surface.outputs[0], self.add('OutputMaterial').inputs[0])
        self.position = None

    def add(self, kind):
        return self.tree.nodes.new('ShaderNode' + kind)

    def link(self, a, b):
        self.tree.links.new(a, b)

    def geometry(self):
        if not self.position:
            self.position = self.add('NewGeometry')
        return self.position.outputs

    def vector(self, operation, *inputs):
        v = self.add('VectorMath')
        v.operation = operation
        for i, q in enumerate(inputs):
            if isinstance(q, tuple):
                v.inputs[i].default_value = q
            else:
                self.link(q, v.inputs[i])
        return v.outputs[0]


def surface(name, base, rough=.5, metal=0., coat=0., shine=.5, grain=None, print_=None, ink='#FFEBD8'):
    """grain: (how fine, how strong), the unevenness of paint or plastic. print_: the picture with what is printed on it."""
    n = Nodes(name)
    b = n.surface.inputs
    b['Base Color'].default_value = colour(base)
    b['Roughness'].default_value = rough
    b['Metallic'].default_value = metal
    b['Coat Weight'].default_value = coat
    b['Coat Roughness'].default_value = .12
    b['Specular IOR Level'].default_value = shine
    if grain:
        noise, bump = n.add('TexNoise'), n.add('Bump')
        noise.inputs['Scale'].default_value = grain[0]
        noise.inputs['Detail'].default_value = 2.
        bump.inputs['Strength'].default_value = grain[1]
        bump.inputs['Distance'].default_value = .02
        n.link(n.geometry()['Position'], noise.inputs['Vector'])
        n.link(noise.outputs[0], bump.inputs['Height'])
        n.link(bump.outputs[0], b['Normal'])
    if print_:  # laid over the whole panel from above
        place = n.vector('MULTIPLY_ADD', n.geometry()['Position'], (1 / (W * U), 1 / (H * U), 0), (0, 1, 0))
        picture, mixed = n.add('TexImage'), n.add('Mix')
        picture.image = bpy.data.images.load(os.path.join(FOLDER, print_))
        picture.image.colorspace_settings.name = 'Non-Color'
        mixed.data_type = 'RGBA'
        mixed.inputs[6].default_value = colour(base)
        mixed.inputs[7].default_value = colour(ink)
        n.link(place, picture.inputs['Vector'])
        n.link(picture.outputs[0], mixed.inputs['Factor'])
        n.link(mixed.outputs[2], b['Base Color'])
    return n


def gold_leaf(middle):
    """It follows every unevenness under it, so it mirrors the dark of the room as well as the light."""
    n = surface('leaf', '#FFCB74', .22, 1.)
    lean, crown = (-.1, .11), (.045, .055)
    position = n.geometry()['Position']
    t = n.vector('MULTIPLY_ADD', position, crown + (0,), (lean[0] - middle.x * crown[0], lean[1] - middle.y * crown[1], 0))
    for size, much in ((8, .22), (.9, .2)):
        noise = n.add('TexNoise')
        noise.inputs['Scale'].default_value = 1.
        noise.inputs['Detail'].default_value = 1.5
        n.link(n.vector('MULTIPLY', position, (10 / size, 10 / size, 1)), noise.inputs['Vector'])
        t = n.vector('ADD', t, n.vector('MULTIPLY', n.vector('SUBTRACT', noise.outputs['Color'], (.5, .5, .5)), (much, much, 0)))
    n.link(n.vector('NORMALIZE', n.vector('ADD', t, n.geometry()['Normal'])), n.surface.inputs['Normal'])
    return n


PAINT = surface('paint', '#841A30', .46, coat=.08, shine=.3, grain=(38., .2), print_='panel.png')
WELL = surface('well', '#14060B', .6, shine=.25, grain=(38., .12), print_='panel.png')  # behind the outputs
PIT = surface('pit', '#12060A', .7)  # under the keys
GLASS = surface('glass', '#0B0406', .16, shine=.16)  # the displays; the plugin draws what they show
FRAME = surface('frame', '#E9B9A4', .4, coat=.1)  # around clock, run and reset
CREAM = surface('cream', '#F6E3CD', .4, coat=.15, grain=(60., .06), print_='keys.png', ink='#4A1420')
SALMON = surface('salmon', '#E58B73', .4, coat=.15, grain=(60., .06), print_='keys.png', ink='#4A1420')
NICKEL = surface('nickel', '#E9E4DE', .13, 1.)
STEEL = surface('steel', '#CFC9C4', .3, 1.)
DARK = surface('dark', '#0A0608', .45)
HOLE = surface('hole', '#020102', .9)
PLAIN = surface('ring', '#EBD3BC', .38, coat=.2)
INSTRUMENTS = ['#EA5045', '#F39235', '#F9C806', '#B4E04F', '#4FC46A', '#2FCFB4', '#4DB9EE', '#5B84F0', '#9A78F5', '#CF63D8', '#F08CB4', '#E6D3BE']
RINGS = {'out%d' % i: surface('ring%d' % i, c, .36, coat=.25) for i, c in enumerate(INSTRUMENTS)}


# ---- Shapes.

def thing(name, shape, material, where=(0, 0, 0), smooth=40):
    mesh = bpy.data.meshes.new(name)
    shape.normal_update()
    shape.to_mesh(mesh)
    shape.free()
    o = bpy.data.objects.new(name, mesh)
    o.location = where
    mesh.materials.append(material.material)
    things.objects.link(o)
    if smooth:
        for f in mesh.polygons:
            f.use_smooth = True
        mesh.set_sharp_from_angle(angle=math.radians(smooth))
    return o


def outline(x, y, w, h, r, n=6):
    """A rectangle with round corners, counter-clockwise from above."""
    points, r = [], max(r, .001)
    for cx, cy, a in ((x + w - r, y + r, 0), (x + r, y + r, 90), (x + r, y + h - r, 180), (x + w - r, y + h - r, 270)):
        for k in range(n + 1):
            t = math.radians(a + 90 * k / n)
            points.append((cx + r * math.cos(t), cy - r * math.sin(t)))
    return points


def loft(rings, bottom=True, top=True):
    """A skin over rings of (x, y, z), the same number of points in each."""
    shape = bmesh.new()
    corners = [[shape.verts.new(at(*p)) for p in ring] for ring in rings]
    n = len(corners[0])
    for a, b in zip(corners, corners[1:]):
        for i in range(n):
            shape.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    if bottom:
        shape.faces.new(corners[0][::-1])
    if top:
        shape.faces.new(corners[-1])
    return shape


def lathe(profile, n=96, knurled=(), shut=False):
    """Turned: (radius, z) from outside below to the middle above. The knurled rings have notches."""
    rings = []
    for j, (radius, z) in enumerate(profile):
        ring = []
        for i in range(n):
            a = 2 * math.pi * i / n
            s = radius - .4 * (i % 4 in (2, 3)) if j in knurled else radius
            ring.append((s * math.cos(a), -s * math.sin(a), z))
        rings.append(ring)
    return loft(rings, False, shut)


def floor(x, y, w, h, z, material):
    thing('floor', loft([[(p, q, z) for p, q in outline(x - 1, y - 1, w + 2, h + 2, .1, 1)]], False, True), material, smooth=0)


# ---- The parts.

STEP = 2  # how far down clock, run and reset are
CORNER = 1.6
OPENINGS = L['DISPLAYS'] + L['BAYS'] + L['BEDS'] + [L['GROUP'], L['GROOVE']]


def panel(x0, x1):
    x, y, w, h, edge = x0 + .4, .4, x1 - x0 - .8, H - .8, .7
    rings = [[(a, b, -6) for a, b in outline(x, y, w, h, .8)]]
    for k in range(5):  # the upper edge is rounded off
        t = math.radians(90 * k / 4)
        i = edge * (1 - math.cos(t))
        rings.append([(a, b, -edge + edge * math.sin(t)) for a, b in outline(x + i, y + i, w - 2 * i, h - 2 * i, max(.8 - i, .05))])
    o = thing('panel', loft(rings), PAINT, smooth=0)
    cuts = bmesh.new()
    for hole in OPENINGS:
        if x0 <= hole[0] < x1:
            one, mesh = loft([[(p, q, z) for p, q in outline(*hole, min(CORNER, hole[2] / 2))] for z in (-20, 5)]), bpy.data.meshes.new('cut')
            one.to_mesh(mesh)
            one.free()
            cuts.from_mesh(mesh)
    mesh = bpy.data.meshes.new('cuts')
    cuts.to_mesh(mesh)
    cuts.free()
    cutter = bpy.data.objects.new('cuts', mesh)
    cutter.hide_render = True
    things.objects.link(cutter)
    cut = o.modifiers.new('cut', 'BOOLEAN')
    cut.object = cutter
    cut.solver = 'EXACT'
    bevel = o.modifiers.new('bevel', 'BEVEL')
    bevel.width = .55 * U
    bevel.segments = 3
    bevel.limit_method = 'ANGLE'
    bevel.angle_limit = math.radians(60)
    bevel.harden_normals = False
    normals = o.modifiers.new('normals', 'WEIGHTED_NORMAL')
    normals.weight = 100
    normals.keep_sharp = True
    for f in o.data.polygons:
        f.use_smooth = True


def frame(x, y, w, h):
    wide, top = .7, -.6
    rings = [[(p, q, z) for p, q in outline(x + i, y + i, w - 2 * i, h - 2 * i, max(CORNER - i, .3))]
             for i, z in ((0, -STEP), (0, top), (wide, top), (wide, -STEP))]
    thing('frame', loft(rings, False, False), FRAME, smooth=0)


def key(x, y, w, h, material):
    """A tapered cap with a shallow dish, resting in its bed. Each ring: how far in, how high, how round."""
    z = -2.4 if DOWN else 0
    rings = ((0, -5, 1.6), (.15, -3.2, 1.7), (1.9, 3.2, 2.6), (2.25, 3.9, 2.8), (2.8, 4.25, 2.9), (3.5, 4.3, 3.0), (5.5, 4.05, 3.2), (8, 3.75, 2.6), (10.5, 3.6, 1.5))
    thing('key', loft([[(a, b, up + z) for a, b in outline(x + i, y + i, w - 2 * i, h - 2 * i, r)] for i, up, r in rings]), material, smooth=60)


def jack(x, y, kind):
    where = at(x, y, {'in': 0, 'group': -STEP}.get(kind, -2.2))
    thing('ring', lathe([(11, -.2), (11, .9), (10.8, 1.25), (10.4, 1.4), (8.2, 1.4), (8.2, .2)]), RINGS.get(kind, PLAIN), where)
    thing('nut', lathe([(8.7, 0), (8.7, 1.9), (8.25, 2.35), (8.0, 2.5), (7.3, 3.0), (6.6, 3.3), (6.35, 3.25), (6.2, 2.9), (6.2, .5)], 144, (0, 1)), NICKEL, where, 25)
    thing('sleeve', lathe([(6.0, 0), (6.0, 3.5), (5.92, 3.95), (5.7, 4.3), (5.4, 4.42), (5.1, 4.3), (4.85, 3.95), (4.7, 3.4), (4.6, 3.0)]), NICKEL, where)
    thing('hole', lathe([(4.62, 3.1), (4.5, .4)]), DARK, where)
    thing('deep', lathe([(4.7, .2), (4.7, .3)], shut=True), HOLE, where)


# A serif z with hairlines and one full stroke.
LETTER = '''M .9 0 L 15.5 0 L 15.5 .8 L 5.7 16.75 L 9.4 16.75 C 12.9 16.75 14.7 15.2 15.5 11.6 L 16.3 11.6 L 15.8 18
            L .1 18 L .1 17.2 L 9.9 1.25 L 6.4 1.25 C 3.4 1.25 2 2.6 1.3 5.8 L .5 5.8 Z'''


def curve(path, n=14):
    """The points along M, L and C commands."""
    t, points, i = path.split(), [], 0
    number = lambda k: (float(t[i + k]), float(t[i + k + 1]))
    while t[i] != 'Z':
        if t[i] in 'ML':
            points.append(number(1))
            i += 3
        else:
            p = [points[-1], number(1), number(3), number(5)]
            for k in range(1, n + 1):
                u = k / n
                weights = ((1 - u) ** 3, 3 * u * (1 - u) ** 2, 3 * u * u * (1 - u), u ** 3)
                points.append(tuple(sum(weights[j] * p[j][a] for j in range(4)) for a in (0, 1)))
            i += 7
    return points


def letter(x, y):
    points = curve(LETTER)
    xs, ys = zip(*points)
    left, top = x - (min(xs) + max(xs)) / 2, y - (min(ys) + max(ys)) / 2
    thing('z', loft([[(left + a, top + b, z) for a, b in points[::-1]] for z in (-.1, .015)]), gold_leaf(at(x, y)), smooth=0)


panel(0, L['W1'])
panel(L['W1'], W)
for r in L['BAYS']:
    floor(*r, -2.2, WELL)
for r in L['BEDS']:
    floor(*r, -6, PIT)
frame(*L['GROUP'])
floor(*L['GROUP'], -STEP, PAINT)
for r in L['DISPLAYS']:
    floor(*r, -2.4, GLASS)
for i, r in enumerate(L['KEYS']):
    key(*r, CREAM if i < 4 else SALMON)
for j in L['JACKS']:
    jack(*j)
letter(*L['Z'])


def screw(x, y):
    """A button head with a hexagonal socket."""
    n, where = 96, at(x, y)

    def ring(r, z, six):
        out = []
        for i in range(n):
            a = 2 * math.pi * i / n
            q = r / math.cos(a % (math.pi / 3) - math.pi / 6) if six else r
            out.append((q * math.cos(a + .4), -q * math.sin(a + .4), z))
        return out
    thing('screw', loft([ring(*k) for k in ((5.4, -.1, 0), (5.4, .9, 0), (5.15, 1.7, 0), (4.6, 2.3, 0), (3.6, 2.7, 0), (2.5, 2.8, 1), (2.3, 2.6, 1), (2.3, .5, 1))], False, False), STEEL, where, 35)
    thing('socket', lathe([(3, .5), (2.9, .55)], shut=True), DARK, where)


for k in L['SCREWS']:
    screw(*k)


def knob(x, y):
    """A selector that turns without an end: fluted round its edge, with a dish in its cap like the keys."""
    where = at(x, y)
    thing('washer', lathe([(16.2, -.2), (16.2, .5), (15.9, .8), (14.6, .8), (14.6, .2)]), NICKEL, where)
    rings = []
    for radius, z in ((15, .3), (15, 5.4), (14.75, 6.2), (14.2, 6.8)):
        rings.append([((radius - (.75 if i % 6 in (3, 4) else .55 if i % 6 in (2, 5) else 0) * (1 if radius > 14.5 else .6)) * math.cos(2 * math.pi * i / 192),
                       -(radius - (.75 if i % 6 in (3, 4) else .55 if i % 6 in (2, 5) else 0) * (1 if radius > 14.5 else .6)) * math.sin(2 * math.pi * i / 192), z) for i in range(192)])
    for radius, z in ((13.1, 7.0), (12.5, 7.7), (11.9, 8.0), (11.2, 8.0), (9.6, 7.7), (7, 7.35), (3.5, 7.15)):
        rings.append([(radius * math.cos(2 * math.pi * i / 192), -radius * math.sin(2 * math.pi * i / 192), z) for i in range(192)])
    thing('knob', loft(rings, False, True), CREAM, where, 50)


LENS = surface('lens', '#3A0F16', .2, coat=.5)


def lens(x, y, z):  # a small lamp, unlit: the plugin lights it
    where = at(x, y, z)
    thing('bezel', lathe([(2.55, -.1), (2.55, .35), (2.3, .5), (2.05, .4), (2.05, .05)], 48), DARK, where)
    thing('lens', lathe([(2.05, .05), (1.9, .6), (1.4, 1.0), (.7, 1.2)], 48, shut=True), LENS, where)


def groove(x, y, w, h):
    """A fine line milled into the panel: the same paint on its round bottom. It ends where the displays do, so that the panel stays one piece."""
    n, deep = 8, 1.5
    rings = []
    for k in range(n + 1):
        t = math.pi / 2 * k / n
        i = w / 2 * (1 - math.cos(t)) - .05 * (k == 0)
        rings.append([(a, b, -.2 - deep * math.sin(t)) for a, b in outline(x + i, y + i, w - 2 * i, h - 2 * i, max(w / 2 - i, .02))])
    thing('groove', loft(rings, False, True), PAINT, smooth=60)


groove(*L['GROOVE'])
for k in L['KNOBS']:
    knob(*k)
for k in L['LAMPS']:
    lens(*k)


# ---- Light: a big soft window above and to the left, a weak one at the right, and a room that metal can mirror.

def lamp(x, y, z, w, h, power, tint):
    light = bpy.data.lights.new('lamp', 'AREA')
    light.shape = 'RECTANGLE'
    light.size, light.size_y = w * U, h * U
    light.energy = power
    light.color = colour(tint)[:3]
    o = bpy.data.objects.new('lamp', light)
    o.location = at(x, y, z)
    o.rotation_euler = (at(W / 2, H / 2) - o.location).to_track_quat('-Z', 'Y').to_euler()
    things.objects.link(o)


def room():
    world = bpy.data.worlds.new('room')
    scene.world = world
    world.use_nodes = True
    nodes, links = world.node_tree.nodes, world.node_tree.links
    background = nodes.get('Background') or nodes.new('ShaderNodeBackground')
    towards, slope, half, ramp = (nodes.new('ShaderNode' + k) for k in ('TexCoord', 'VectorMath', 'Math', 'ValToRGB'))
    slope.operation = 'DOT_PRODUCT'
    slope.inputs[1].default_value = (-.42, .62, 0)
    half.operation = 'MULTIPLY_ADD'
    half.inputs[1].default_value, half.inputs[2].default_value = .66, .5
    links.new(towards.outputs['Generated'], slope.inputs[0])
    links.new(slope.outputs['Value'], half.inputs[0])
    links.new(half.outputs[0], ramp.inputs[0])
    links.new(ramp.outputs[0], background.inputs[0])
    background.inputs[1].default_value = .75
    e = ramp.color_ramp.elements
    e[0].position, e[0].color = 0., (.02, .015, .02, 1)
    e[1].position, e[1].color = 1., (1., .97, .92, 1)
    for where, v in ((.3, .04), (.42, .09), (.5, .3), (.57, .5), (.68, 1.5), (.8, 1.1)):
        e.new(where).color = (v, v * .97, v * .94, 1)


lamp(-273, -485, 630, 630, 360, 117000, '#FFF4E8')
lamp(900, 300, 380, 120, 420, 9000, '#E9EEFF')
room()

# ---- The picture.

camera = bpy.data.cameras.new('camera')
camera.type = 'ORTHO'
camera.clip_end = 1000
camera.ortho_scale = max(W, H) * U
o = bpy.data.objects.new('camera', camera)
o.location = at(W / 2, H / 2, 600)
things.objects.link(o)
scene.camera = o

scene.render.engine = 'CYCLES'
cycles = bpy.context.preferences.addons['cycles'].preferences
for kind in ('METAL', 'OPTIX', 'CUDA', 'HIP', 'ONEAPI'):  # the first graphics card there is, or else the processor
    try:
        cycles.compute_device_type = kind
    except TypeError:
        continue
    cycles.get_devices()
    if any(d.type == kind for d in cycles.devices):
        for d in cycles.devices:
            d.use = d.type == kind
        scene.cycles.device = 'GPU'
        break
scene.cycles.samples = int(SAMPLES)
scene.cycles.use_denoising = True
scene.cycles.max_bounces = 6
scene.render.resolution_x = round(W * float(SCALE))
scene.render.resolution_y = round(H * float(SCALE))
scene.render.resolution_percentage = 100
scene.view_settings.view_transform = 'Standard'
scene.render.image_settings.file_format = 'PNG'
scene.render.filepath = OUT
bpy.ops.render.render(write_still=True)
