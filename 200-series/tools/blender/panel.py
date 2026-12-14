"""The 200 SERIES' panels and parts in Blender (Cycles, orthographic, straight down; 1 unit = 10 mm, sizes below in mm).
Everything is modelled here: no photograph is used as artwork. Reads job.json (tools/panel_look.py job), writes PNGs beside it.
    blender -b -P panel.py -- DIR [samples] [only ...]        (tools/blender/render.sh runs it)"""
import bpy, bmesh, json, math, os, sys

argv = sys.argv[sys.argv.index("--") + 1:]
DIR, SAMPLES, ONLY = argv[0], int(argv[1]) if len(argv) > 1 else 96, argv[2:]
JOB = json.load(open(os.path.join(DIR, "job.json")))
mm = lambda v: v / 10.0

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.engine = "CYCLES"; sc.cycles.samples = SAMPLES; sc.cycles.use_denoising = True; sc.cycles.denoiser = "OPENIMAGEDENOISE"
sc.cycles.filter_width = 1.2; sc.render.use_persistent_data = True
if os.environ.get("GPU"):
    pr = bpy.context.preferences.addons["cycles"].preferences; pr.compute_device_type = os.environ["GPU"]; pr.get_devices()
    for d in pr.devices: d.use = d.type == os.environ["GPU"]
    sc.cycles.device = "GPU"; print("GPU:", [d.name for d in pr.devices if d.use])
sc.view_settings.view_transform = "Standard"; sc.render.image_settings.file_format = "PNG"; sc.render.image_settings.color_mode = "RGBA"

# ---- light: a wide soft key from the upper left, and a studio dome the metal reflects (dark floor line, bright windows) -------------
w = bpy.data.worlds.new("studio"); sc.world = w; w.use_nodes = True; nt = w.node_tree; Lk = nt.links.new
tc = nt.nodes.new("ShaderNodeTexCoord"); sep = nt.nodes.new("ShaderNodeSeparateXYZ"); Lk(tc.outputs["Generated"], sep.inputs[0])
ramp = nt.nodes.new("ShaderNodeValToRGB"); Lk(sep.outputs[2], ramp.inputs[0]); cr = ramp.color_ramp
cr.elements[0].position = 0.0; cr.elements[0].color = (0.05, 0.05, 0.055, 1); cr.elements[1].position = 1.0; cr.elements[1].color = (0.80, 0.81, 0.83, 1)
for p, v in ((0.30, 0.10), (0.42, 0.95), (0.62, 0.85), (0.70, 0.30), (0.90, 0.66)):
    e = cr.elements.new(p); e.color = (v, v, v * 1.02, 1)
side = nt.nodes.new("ShaderNodeVectorMath"); side.operation = "DOT_PRODUCT"; side.inputs[1].default_value = (-0.62, 0.78, 0); Lk(tc.outputs["Generated"], side.inputs[0])
sr = nt.nodes.new("ShaderNodeMapRange"); sr.inputs["From Min"].default_value = -1; sr.inputs["From Max"].default_value = 1
sr.inputs["To Min"].default_value = 0.35; sr.inputs["To Max"].default_value = 1.35; Lk(side.outputs["Value"], sr.inputs["Value"])
Lk(ramp.outputs[0], nt.nodes["Background"].inputs[0]); Lk(sr.outputs[0], nt.nodes["Background"].inputs[1])

def sun(strength, az, el, angle):
    d = bpy.data.lights.new("sun", "SUN"); d.energy = strength; d.angle = math.radians(angle)
    o = bpy.data.objects.new("sun", d); o.rotation_euler = (math.radians(90 - el), 0, math.radians(az)); sc.collection.objects.link(o)
sun(2.1, 218, 52, 14)            # from the upper left
sun(0.35, 40, 40, 30)            # a little back from the lower right

cam_d = bpy.data.cameras.new("cam"); cam_d.type = "ORTHO"; cam = bpy.data.objects.new("cam", cam_d); cam.location = (0, 0, 40)
sc.collection.objects.link(cam); sc.camera = cam

# ---- materials ------------------------------------------------------------------------------------------------------------------
def srgb(*c):
    return tuple((v / 255 / 12.92) if v / 255 <= 0.04045 else ((v / 255 + 0.055) / 1.055) ** 2.4 for v in c)

def mat(name, base, rough, metal=0.0, spec=0.5, coat=0.0, aniso=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*base, 1); b.inputs["Roughness"].default_value = rough; b.inputs["Metallic"].default_value = metal
    b.inputs["Specular IOR Level"].default_value = spec; b.inputs["Coat Weight"].default_value = coat; b.inputs["Coat Roughness"].default_value = 0.08
    if aniso:          # turned metal: the streaks run round the part's axis, which gives the bright rays of a spun cap
        t = m.node_tree.nodes.new("ShaderNodeTangent"); t.direction_type = "RADIAL"; t.axis = "Z"
        b.inputs["Anisotropic"].default_value = aniso; m.node_tree.links.new(t.outputs[0], b.inputs["Tangent"])
    return m

NICKEL = mat("nickel", srgb(226, 219, 208), 0.20, 1.0, aniso=0.6)
STEEL = mat("steel", srgb(205, 203, 200), 0.24, 1.0)
DULL = mat("dull", srgb(150, 146, 140), 0.38, 1.0)
BRASS = mat("brass", srgb(196, 160, 92), 0.30, 1.0)
HOLE = mat("hole", (0.0015, 0.0015, 0.0015), 1.0, spec=0.0)
WHITE = mat("white", srgb(245, 245, 242), 0.5)
BLACK = mat("black", srgb(26, 26, 28), 0.30, spec=0.5, coat=0.3)
LENS = mat("lens", srgb(150, 8, 16), 0.12, coat=1.0)
MARK = mat("mark", srgb(44, 20, 26), 0.6)
COLOUR = {"orange": srgb(236, 78, 16), "red": srgb(206, 12, 8), "navy": srgb(2, 38, 138), "blue": srgb(4, 108, 208), "yellow": srgb(250, 226, 10)}
PLASTIC = {k: mat("pl_" + k, v, 0.24, spec=0.4, coat=0.22) for k, v in COLOUR.items()}

def spun():
    """A machined cap: radial rays from the anisotropy, fine turning rings in the roughness."""
    m = mat("spun", srgb(236, 237, 239), 0.30, 1.0, aniso=0.85); nt = m.node_tree; b = nt.nodes["Principled BSDF"]
    tc = nt.nodes.new("ShaderNodeTexCoord"); ln = nt.nodes.new("ShaderNodeVectorMath"); ln.operation = "LENGTH"
    nz = nt.nodes.new("ShaderNodeTexNoise"); nz.noise_dimensions = "1D"; nz.inputs["Scale"].default_value = 60
    bp = nt.nodes.new("ShaderNodeBump"); bp.inputs["Strength"].default_value = 0.08; bp.inputs["Distance"].default_value = 0.01
    L = nt.links.new; L(tc.outputs["Object"], ln.inputs[0]); L(ln.outputs["Value"], nz.inputs["W"]); L(nz.outputs["Fac"], bp.inputs["Height"]); L(bp.outputs[0], b.inputs["Normal"])
    return m
SPUN = spun()

def face(ink):
    """The plate: pale aluminium, brushed from top to bottom, and the printing on it."""
    m = mat("face", (0.6, 0.6, 0.6), 0.42, 0.55); nt = m.node_tree; L = nt.links.new; b = nt.nodes["Principled BSDF"]
    tc = nt.nodes.new("ShaderNodeTexCoord")
    def streaks(sx, sy, detail):
        mp = nt.nodes.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value = (sx, sy, 1); L(tc.outputs["Object"], mp.inputs[0])
        n = nt.nodes.new("ShaderNodeTexNoise"); n.inputs["Scale"].default_value = 1; n.inputs["Detail"].default_value = detail; L(mp.outputs[0], n.inputs["Vector"]); return n.outputs["Fac"]
    fine, broad, cloud = streaks(95, 2.2, 5), streaks(22, 0.5, 3), streaks(0.35, 0.22, 2)
    def add(a, b_, ka, kb):
        n = nt.nodes.new("ShaderNodeMath"); n.operation = "MULTIPLY_ADD"; n.inputs[1].default_value = ka; L(a, n.inputs[0])
        if b_ is None: n.inputs[2].default_value = kb
        else: L(b_, n.inputs[2])
        return n.outputs[0]
    s = add(fine, add(broad, add(cloud, None, 0.22, 0.0), 0.28, 0), 0.50, 0)
    mr = nt.nodes.new("ShaderNodeMapRange"); mr.inputs["From Min"].default_value = 0.34; mr.inputs["From Max"].default_value = 0.66; L(s, mr.inputs["Value"])
    mix = nt.nodes.new("ShaderNodeMix"); mix.data_type = "RGBA"; L(mr.outputs[0], mix.inputs["Factor"])
    mix.inputs[6].default_value = (*srgb(196, 199, 203), 1); mix.inputs[7].default_value = (*srgb(228, 230, 232), 1); L(mix.outputs[2], b.inputs["Base Color"])
    bp = nt.nodes.new("ShaderNodeBump"); bp.inputs["Strength"].default_value = 0.10; bp.inputs["Distance"].default_value = 0.01; L(fine, bp.inputs["Height"]); L(bp.outputs[0], b.inputs["Normal"])
    if ink:
        im = nt.nodes.new("ShaderNodeTexImage"); im.image = bpy.data.images.load(ink); im.interpolation = "Cubic"; im.extension = "CLIP"
        L(tc.outputs["UV"], im.inputs[0])
        pr = nt.nodes.new("ShaderNodeBsdfPrincipled"); pr.inputs["Roughness"].default_value = 0.5; pr.inputs["Specular IOR Level"].default_value = 0.25; L(im.outputs["Color"], pr.inputs["Base Color"])
        sh = nt.nodes.new("ShaderNodeMixShader"); L(im.outputs["Alpha"], sh.inputs[0]); L(b.outputs[0], sh.inputs[1]); L(pr.outputs[0], sh.inputs[2])
        L(sh.outputs[0], nt.nodes["Material Output"].inputs[0])
    return m

# ---- shapes ---------------------------------------------------------------------------------------------------------------------
def obj(name, bm, m, parent=None, bev=0.0, flat=False):
    me = bpy.data.meshes.new(name); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me); sc.collection.objects.link(o); o.data.materials.append(m); o.parent = parent
    if bev:
        b = o.modifiers.new("bevel", "BEVEL"); b.width = mm(bev); b.segments = 3; b.limit_method = "ANGLE"; b.angle_limit = math.radians(28)
    if not flat:
        for p in me.polygons: p.use_smooth = True
        me.set_sharp_from_angle(angle=math.radians(18 if m is SPUN else 34))
    return o

def lathe(prof, m, parent=None, seg=96, bev=0.0, flutes=None, at=(0, 0, 0)):
    """A turned part from its profile [(radius, height)] in mm; flutes = (count, depth, first row, last row): knurled between those rows."""
    bm = bmesh.new(); rows = []
    for k, (r, z) in enumerate(prof):
        if r <= 1e-6: rows.append([bm.verts.new((0, 0, mm(z)))]); continue
        row = []
        for i in range(seg):
            a = 2 * math.pi * i / seg; rr = r
            if flutes and flutes[2] <= k <= flutes[3]: rr = r - flutes[1] * (0.5 + 0.5 * math.cos(a * flutes[0]))
            row.append(bm.verts.new((mm(rr) * math.cos(a), mm(rr) * math.sin(a), mm(z))))
        rows.append(row)
    for a, b in zip(rows, rows[1:]):
        for i in range(seg):
            j = (i + 1) % seg
            f = [a[i % len(a)], a[j % len(a)], b[j % len(b)], b[i % len(b)]]
            f = [v for n, v in enumerate(f) if v not in f[:n]]
            if len(f) > 2: bm.faces.new(f)
    o = obj("lathe", bm, m, parent, bev); o.location = tuple(mm(v) for v in at); return o

def hexnut(af, h, hole, m, parent=None, turn=0.0):
    """A chamfered hexagonal nut, `af` across its flats, round the bush."""
    R = af / 2 / math.cos(math.pi / 6); bm = bmesh.new(); bot, mid, top, inn = [], [], [], []
    n = 96
    for i in range(n):
        a = 2 * math.pi * i / n; t = (a + math.pi / 6) % (math.pi / 3) - math.pi / 6; r = af / 2 / math.cos(t)
        c = (af / 2) * 0.90; hm = h - (r - c) * 0.62
        for row, rr, z in ((bot, r, 0), (mid, r, hm), (top, c, h), (inn, hole, h)): row.append(bm.verts.new((mm(rr) * math.cos(a), mm(rr) * math.sin(a), mm(z))))
    for a, b in ((bot, mid), (mid, top), (top, inn)):
        for i in range(n): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    o = obj("nut", bm, m, parent, 0.0); o.rotation_euler = (0, 0, math.radians(turn)); return o

def empty(x=0, y=0):
    o = bpy.data.objects.new("root", None); o.location = (mm(x), mm(y), 0); sc.collection.objects.link(o); return o

def nickel_jack(x, y):
    """A small phone jack: washer, hexagonal nut, the threaded bush proud of it, and the contact deep in the hole."""
    r = empty(x, y); ang = (x * 37 + y * 13) % 60
    lathe([(0, 0.15), (3.2, 0.15), (3.2, 0.45), (2.0, 0.45)], DULL, r, bev=0.08)
    nut = hexnut(6.6, 1.75, 2.1, NICKEL, r, ang); nut.location.z = mm(0.45)
    lathe([(2.25, 1.9), (2.25, 2.95), (2.08, 3.15), (1.55, 3.15), (1.38, 2.95), (1.38, 0.1)], NICKEL, r)
    lathe([(0, 0.35), (1.4, 0.35)], HOLE, r)
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bmesh.ops.scale(bm, verts=bm.verts, vec=(mm(0.5), mm(1.7), mm(0.5)))
    s = obj("spring", bm, BRASS, r, 0.1); s.location = (mm(0.62), mm(-0.1), mm(1.2)); s.rotation_euler = (0, math.radians(20), math.radians(-18))
    return r

def banana_jack(x, y, m=None):
    """A banana jack: the black bush, a brass sleeve and its hole."""
    r = empty(x, y)
    lathe([(0, 0), (3.95, 0), (3.95, 1.6), (3.6, 2.6), (3.0, 3.0), (2.25, 3.0), (2.05, 2.7), (2.05, 1.5)], m or BLACK, r, bev=0.12)
    lathe([(2.06, 2.0), (1.95, 2.25), (1.45, 2.25), (1.4, 0.5)], BRASS, r); lathe([(0, 0.55), (1.42, 0.55)], DULL, r); return r

def screw(x, y, d=3.6):
    r = empty(x, y); R = d / 2
    o = lathe([(0, 0.9), (R * 0.45, 0.85), (R * 0.8, 0.62), (R, 0.2), (R, 0.0)], STEEL, r)
    for k in range(2):
        bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bmesh.ops.scale(bm, verts=bm.verts, vec=(mm(d * 0.56), mm(0.42), mm(0.5)))
        s = obj("slot", bm, HOLE, r, flat=True); s.location.z = mm(0.68); s.rotation_euler = (0, 0, math.radians((x * 31 + y * 17) % 90 + 90 * k))
    return r

def hole(x, y, d=3.0):
    r = empty(x, y); lathe([(0, 0.04), (d / 2, 0.04)], HOLE, r); lathe([(d / 2, 0.03), (d / 2 + 0.12, 0.06), (d / 2 + 0.22, 0.02)], STEEL, r); return r

def lens(x, y):
    r = empty(x, y); lathe([(1.35, 0), (1.35, 0.6), (1.1, 1.15), (0.6, 1.5), (0, 1.62)], LENS, r, 48); return r

def slot(x, y0, y1, width=2.1):
    """A fader's slot: rounded at both ends, dark, its milled edge catching the light."""
    for wd, z, m in ((width + 0.26, 0.015, STEEL), (width, 0.03, HOLE)):
        bm = bmesh.new(); R = wd / 2; g = (wd - width) / 2
        top, bot = y0 - g, y1 + g
        v = [(x + R * math.cos(math.pi * i / 32), -(top + R) + R * math.sin(math.pi * i / 32)) for i in range(33)]
        v += [(x - R * math.cos(math.pi * i / 32), -(bot - R) - R * math.sin(math.pi * i / 32)) for i in range(33)]
        bm.faces.new([bm.verts.new((mm(a), mm(b), mm(z))) for a, b in v]); obj("slot", bm, m, flat=True)

# ---- parts that move --------------------------------------------------------------------------------------------------------------
def skirted_knob(d, colour):
    """A wide glossy skirt with a white wedge, a knurled grip, and a spun aluminium cap. Points up at 0."""
    m = PLASTIC[colour]; r = empty(); R = d / 2; g = R * 0.49
    lathe([(0, 0.4), (R * 0.97, 0.4), (R, 0.8), (R, 1.25), (R * 0.975, 1.5), (R * 0.80, 2.5), (R * 0.60, 3.35), (g * 1.04, 3.7)], m, r, 128)
    lathe([(g * 1.30, 2.9), (g * 1.24, 3.9), (g * 1.04, 9.0), (g * 1.02, 9.5), (g * 0.96, 9.85), (g * 0.84, 9.85)], m, r, 432, flutes=(48, 0.34, 0, 1))
    lathe([(0, 10.1), (g * 0.82, 10.1), (g * 0.86, 9.95), (g * 0.86, 9.4)], SPUN, r, 128)
    bm = bmesh.new(); zi, zo = 3.10, 1.80                                      # the wedge lies on the skirt, wide at the grip
    bm.faces.new([bm.verts.new((mm(a), mm(b), mm(z + 0.10))) for a, b, z in ((-R * 0.11, R * 0.69, zi - 0.15), (R * 0.11, R * 0.69, zi - 0.15), (0, R * 0.95, zo))])
    obj("wedge", bm, WHITE, r, flat=True); return r

def cap_knob(d, colour):
    """A small fluted knob, nearly all spun aluminium on top, with a dark line. Points up at 0."""
    m = PLASTIC[colour]; r = empty(); R = d / 2
    lathe([(0, 0.4), (R, 0.4), (R, 5.4), (R * 0.985, 6.6), (R * 0.95, 7.0), (R * 0.87, 7.1), (R * 0.82, 7.0)], m, r, 400, flutes=(50, 0.34, 0, 2))
    lathe([(0, 7.35), (R * 0.79, 7.35), (R * 0.825, 7.2), (R * 0.825, 6.8)], SPUN, r, 128)
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bmesh.ops.scale(bm, verts=bm.verts, vec=(mm(0.55), mm(R * 0.74), mm(0.06)))
    s = obj("line", bm, MARK, r, flat=True); s.location = (0, mm(R * 0.42), mm(7.38)); return r

def round_knob(d):
    """A broad black knob: knurled side, a flat dished top and a white line at its edge. Points up at 0."""
    r = empty(); R = d / 2
    lathe([(0, 0.4), (R, 0.4), (R, 1.4), (R * 0.93, 1.9), (R * 0.88, 2.2)], BLACK, r, 128, bev=0.12)
    lathe([(R * 0.88, 2.0), (R * 0.85, 7.4), (R * 0.80, 8.2), (R * 0.70, 8.5)], BLACK, r, 432, flutes=(36, 0.42, 0, 1))
    lathe([(0, 8.0), (R * 0.56, 8.15), (R * 0.62, 8.7), (R * 0.71, 8.5)], BLACK, r, 128)
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bmesh.ops.scale(bm, verts=bm.verts, vec=(mm(0.6), mm(R * 0.30), mm(0.08)))
    s = obj("line", bm, WHITE, r, flat=True); s.location = (0, mm(R * 0.82), mm(8.55)); return r

def toggle(colour, throw):
    up = throw > 0
    """A bat toggle: washer, hexagonal nut, threaded bush, steel lever with a coloured sleeve, thrown up or down."""
    r = empty()
    lathe([(0, 0.1), (2.65, 0.1), (2.65, 0.4), (1.8, 0.4)], DULL, r, bev=0.06)
    n = hexnut(5.2, 1.5, 1.85, NICKEL, r, 12); n.location.z = mm(0.4)
    lathe([(1.95, 1.6), (1.95, 3.0), (1.8, 3.2), (1.3, 3.2), (1.2, 2.6), (1.2, 0.4)], NICKEL, r); lathe([(0, 0.5), (1.25, 0.5)], HOLE, r)
    arm = empty(); arm.parent = r; arm.location.z = mm(1.6); arm.rotation_euler = (math.radians(-25 * throw), 0, 0)
    lathe([(0.72, 0), (0.85, 2.5), (0.95, 4.0)], STEEL, arm, 48)
    lathe([(0.95, 2.6), (1.18, 2.7), (1.30, 3.8), (1.42, 5.6), (1.38, 6.4), (1.12, 7.0), (0.65, 7.35), (0, 7.45)], PLASTIC.get(colour, BLACK), arm, 64)
    return r

def bead(colour):
    """A fader's lever end: a glossy egg standing in the slot."""
    r = empty(); n = 24
    prof = [(math.sin(math.pi * i / n) * 1.0, -math.cos(math.pi * i / n)) for i in range(n + 1)]
    o = lathe([(p * 1.95, 4.6 + z * 2.6) for p, z in prof], PLASTIC[colour], r, 64); o.scale = (1, 1.48, 1)
    s = lathe([(0.8, 0), (0.8, 3.5)], BLACK, r, 32); return r

# ---- the runner --------------------------------------------------------------------------------------------------------------------
def clear():
    for o in list(bpy.data.objects):
        if o.type in ("MESH", "EMPTY"): bpy.data.objects.remove(o, do_unlink=True)

def plane(w, h, m, uv=True):
    bm = bmesh.new(); bm.loops.layers.uv.new("UVMap"); bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=0.5, calc_uvs=True)
    bmesh.ops.scale(bm, verts=bm.verts, vec=(mm(w), mm(h), 1)); return obj("plane", bm, m, flat=True)

def shoot(path, cx, cy, w, h, px):
    sc.render.resolution_x, sc.render.resolution_y = int(round(w * px)), int(round(h * px)); sc.render.resolution_percentage = 100
    cam_d.ortho_scale = mm(max(w, h)); cam.location = (mm(cx), mm(cy), 40); sc.render.filepath = path; bpy.ops.render.render(write_still=True)

PXMM = JOB["px"]
for c in JOB["cards"]:
    if ONLY and c["name"] not in ONLY: continue
    clear(); sc.render.film_transparent = False; w, h = c["w"], c["h"]
    p = plane(w, h, face(os.path.join(DIR, c["ink"]))); p.location = (mm(w / 2), -mm(h / 2), 0)
    for i in c["items"]:
        k, x, y = i["kind"], i.get("x"), -i.get("y", 0)
        if k == "jack":
            st = i.get("style", "nickel")
            if st.startswith("banana"): banana_jack(x, y, PLASTIC.get(st.partition("_")[2]))
            else: nickel_jack(x, y)
        elif k == "led": lens(x, y)
        elif k == "slider": slot(x, i["y0"], i["y1"])
    for x, y in c["screws"]: screw(x, -y)
    for x, y in c["holes"]: hole(x, -y)
    shoot(os.path.join(DIR, c["name"] + ".png"), w / 2, -h / 2, w, h, PXMM)

for q in JOB["parts"]:
    if ONLY and q["name"] not in ONLY: continue
    clear(); sc.render.film_transparent = True
    plane(200, 200, face(None)).is_shadow_catcher = True
    w, h = q["w"], q["h"]
    if q["kind"] == "knob":
        o = skirted_knob(q["d"], "blue") if q["style"].startswith("skirt") else round_knob(q["d"]) if q["style"] in ("black", "big", "small") else (cap_knob if q["style"] == "blue" else skirted_knob)(q["d"], q["style"])
        for f in range(q["frames"]):
            o.rotation_euler = (0, 0, -math.radians(-135 + 270 * f / (q["frames"] - 1))); shoot(os.path.join(DIR, "%s_%02d.png" % (q["name"], f)), 0, 0, w, h, PXMM)
    elif q["kind"] == "toggle":
        for f, throw in enumerate((-1, 1) if q["frames"] == 2 else (-1, 0, 1)):
            r = toggle(q["style"], throw); shoot(os.path.join(DIR, "%s_%02d.png" % (q["name"], f)), 0, 0, w, h, PXMM)
            for o in [r] + list(r.children_recursive): bpy.data.objects.remove(o, do_unlink=True)
    elif q["kind"] == "bead":
        bead(q["style"]); shoot(os.path.join(DIR, q["name"] + "_00.png"), 0, 0, w, h, PXMM)
print("done")
