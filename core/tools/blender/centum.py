"""Centum-M's module panels and moving parts in Blender (Cycles), from build/skin/layout.json and the printed layers (tools/make_skin.py).

The look follows the 100M in the photos (our own geometry; no photos, no logos): mid-grey anodised aluminium with a fine grain, white
legends printed on it, black slots cut for the sliders and switches, nickel-plated nuts round the mini-jacks, small LEDs in black
bezels, Phillips screws top and bottom; the light grey slider caps, the black knurled knob with a red pointer (N-127), the black
slide-switch lever, the red push buttons. Parts are rendered over a shadow catcher in the panel's finish.
   docker run --rm -u $(id -u) -e SCALE=1 -v $PWD:/w analogspice-blender blender -b -P tools/blender/centum.py -- /w/build/skin/render all 48
"""
import json, math, os, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lib
from lib import *          # noqa: F401,F403
from lib import _inp

PACK = os.environ.get("PACK", "/w")             # the pack's folder inside the container
J = json.load(open(PACK + "/build/skin/layout.json"))
PXMM = J["px_mm"]
W, H = 640, 1144          # set per card in render_panel
SKIN = PACK + "/build/skin"

# Lighting: every module can sit in any slot, so no panel may carry a gradient of its own. lib's area lights and softbox (placed for
# one wide page) are replaced by a sun from the upper left (the same direction and strength at every point: consistent shadows across
# the rack) and an even world fill.
for o in list(bpy.data.objects):
    if o.type == "LIGHT" or o.name.startswith("softbox"):
        bpy.data.objects.remove(o, do_unlink=True)
_sun = bpy.data.lights.new("sun", "SUN"); _sun.energy = 1.6; _sun.angle = math.radians(28)   # gentle, broad: soft short shadows
_so = bpy.data.objects.new("sun", _sun); _so.rotation_euler = (math.radians(20), math.radians(-14), math.radians(0)); sc.collection.objects.link(_so)
world.node_tree.nodes["Background"].inputs[1].default_value = 0.0
_ramp = [n for n in world.node_tree.nodes if n.type == "VALTORGB"][0]
for _e in _ramp.color_ramp.elements:
    _e.color = (0.42, 0.42, 0.43, 1)   # most of the light is even (a lit room, not the sun)
world.node_tree.nodes["Background"].inputs[1].default_value = 1.0

BLACK = (0.0090, 0.0115, 0.0200)  # the bottom row: the 191J's near-black plate
STUDIO = J.get("theme") == "studio"
if STUDIO:
    BLACK = (0.0125, 0.0120, 0.0130)   # near-black anodising (about 30 / 29 / 30 sRGB)
GREY = (0.088, 0.092, 0.104)      # linear: the photos' anodised grey (about 86 / 88 / 94 sRGB)
CHARCOAL = (0.0230, 0.0220, 0.0240)   # the studio cards' black anodising (about 41 / 40 / 42 sRGB)


def anodised(name="anodised"):
    return mat(name, GREY, 0.50, metal=0.25, spec=0.45, noise_bump=0.16, noise_col=0.06)


def worn(nt, shader, ink_img, seed, base):
    """Forty years in a studio, lightly: mottled paint, fine scratches that catch the light, dust specks, and edges rubbed towards the
    bare aluminium. seed moves the pattern, so no two panels are alike."""
    N, Lk = nt.nodes.new, nt.links.new
    uv = N("ShaderNodeTexCoord"); geo = N("ShaderNodeNewGeometry")     # positions in Blender units: 100 render px each
    def noise(scale, sx=1.0, sy=1.0, rot=0.0, detail=2.0):
        turn = N("ShaderNodeMapping"); turn.inputs["Location"].default_value = (seed * 1.37, seed * 2.11, 0)
        turn.inputs["Rotation"].default_value = (0, 0, rot)
        Lk(geo.outputs["Position"], turn.inputs["Vector"])
        st = N("ShaderNodeMapping"); st.inputs["Scale"].default_value = (sx, sy, 1); Lk(turn.outputs["Vector"], st.inputs["Vector"])
        t = N("ShaderNodeTexNoise"); t.inputs["Scale"].default_value = scale; t.inputs["Detail"].default_value = detail
        Lk(st.outputs["Vector"], t.inputs["Vector"]); return t.outputs["Fac"]
    def ramp(sock, lo, hi, top=1.0):
        r = N("ShaderNodeMapRange"); r.inputs["From Min"].default_value = lo; r.inputs["From Max"].default_value = hi
        r.inputs["To Max"].default_value = top; r.clamp = True
        Lk(sock, r.inputs["Value"]); return r.outputs["Result"]
    def op(kind, a, b):
        m = N("ShaderNodeMath"); m.operation = kind
        for i, v in enumerate((a, b)):
            if isinstance(v, float): m.inputs[i].default_value = v
            else: Lk(v, m.inputs[i])
        return m.outputs[0]
    def layer(under, colour, rough, metal, mask):
        s = N("ShaderNodeBsdfPrincipled")
        s.inputs["Base Color"].default_value = (*colour, 1); s.inputs["Roughness"].default_value = rough; s.inputs["Metallic"].default_value = metal
        x = N("ShaderNodeMixShader"); Lk(mask, x.inputs["Fac"]); Lk(under, x.inputs[1]); Lk(s.outputs[0], x.inputs[2]); return x.outputs[0]
    dark = base == BLACK
    # grime: broad darker clouds; sheen: broad lighter ones
    shader = layer(shader, (0.012, 0.010, 0.008), 0.75, 0.0, ramp(noise(0.28, detail=6.0), 0.50, 0.76, 0.22))
    shader = layer(shader, tuple(v * 1.9 for v in base), 0.40, 0.2, ramp(noise(0.45, detail=4.0), 0.54, 0.78, 0.16))
    # scratches: fine lines (noise squeezed across, drawn out along), several directions, each only in a few patches
    for n, rot in enumerate((0.45, -1.15, 1.9, 0.12)):
        line = ramp(noise(1.0, 0.55 + 0.1 * n, 17.0 + 3 * n, rot, 0.0), 0.760, 0.790)
        patch = ramp(noise(0.42, rot=n * 2.3, detail=1.0), 0.57, 0.66)
        shader = layer(shader, (0.36, 0.37, 0.38), 0.30, 0.8, op("MULTIPLY", op("MULTIPLY", line, patch), 0.26 if dark else 0.40))
    # dust specks and small chips
    shader = layer(shader, (0.42, 0.40, 0.36), 0.8, 0.0, ramp(noise(13.0, detail=1.0), 0.775, 0.815, 0.6))
    # rubbed edges
    sep = N("ShaderNodeSeparateXYZ"); Lk(uv.outputs["UV"], sep.inputs[0])
    def near(axis, size):      # 1 at either edge of that axis, 0 from 9 px in
        u = sep.outputs[axis]
        d = op("MINIMUM", u, op("SUBTRACT", 1.0, u))
        return ramp(op("MULTIPLY", d, float(size)), 9.0, 1.0)
    edge = op("MAXIMUM", near("X", W), near("Y", H))
    shader = layer(shader, (0.46, 0.47, 0.48), 0.34, 0.9, op("MULTIPLY", edge, ramp(noise(1.6, detail=7.0), 0.50, 0.68, 0.85)))
    return shader


def printed(ink_path, base=GREY, seed=0):
    """The anodised plate with the printed layer: the ink's alpha mixes in a white, slightly glossier and raised finish."""
    m = bpy.data.materials.new("printed"); m.use_nodes = True; nt = m.node_tree; Lk = nt.links.new
    out = nt.nodes["Material Output"]; paint = nt.nodes["Principled BSDF"]
    paint.inputs["Base Color"].default_value = (*base, 1); paint.inputs["Metallic"].default_value = 0.25
    _inp(paint, "Specular IOR Level", "Specular").default_value = 0.45
    tx = nt.nodes.new("ShaderNodeTexNoise"); tx.inputs["Scale"].default_value = 1600.0; tx.inputs["Detail"].default_value = 8
    bump = nt.nodes.new("ShaderNodeBump"); bump.inputs["Strength"].default_value = 0.10; bump.inputs["Distance"].default_value = 0.002
    Lk(tx.outputs["Fac"], bump.inputs["Height"]); Lk(bump.outputs["Normal"], paint.inputs["Normal"])
    mot = nt.nodes.new("ShaderNodeTexNoise"); mot.inputs["Scale"].default_value = 3.0
    mr = nt.nodes.new("ShaderNodeMapRange"); mr.inputs["To Min"].default_value = 0.42; mr.inputs["To Max"].default_value = 0.56
    Lk(mot.outputs["Fac"], mr.inputs["Value"]); Lk(mr.outputs["Result"], paint.inputs["Roughness"])
    ink = nt.nodes.new("ShaderNodeBsdfPrincipled")
    ink.inputs["Roughness"].default_value = 0.34
    _inp(ink, "Specular IOR Level", "Specular").default_value = 0.5
    if base == BLACK:      # painted, not anodised: little sheen, or the room's light greys it
        paint.inputs["Metallic"].default_value = 0.0
        _inp(paint, "Specular IOR Level", "Specular").default_value = 0.12
    img = nt.nodes.new("ShaderNodeTexImage"); img.image = bpy.data.images.load(ink_path); img.interpolation = "Cubic"
    img.image.alpha_mode = "STRAIGHT"
    uv = nt.nodes.new("ShaderNodeTexCoord"); Lk(uv.outputs["UV"], img.inputs["Vector"])
    gain = nt.nodes.new("ShaderNodeMix"); gain.data_type = "RGBA"; gain.blend_type = "MULTIPLY"; gain.inputs["Factor"].default_value = 1.0
    Lk(img.outputs["Color"], gain.inputs[6]); gain.inputs[7].default_value = (0.86, 0.86, 0.82, 1)
    Lk(gain.outputs[2], ink.inputs["Base Color"])
    mix = nt.nodes.new("ShaderNodeMixShader")
    Lk(img.outputs["Alpha"], mix.inputs["Fac"]); Lk(paint.outputs[0], mix.inputs[1]); Lk(ink.outputs[0], mix.inputs[2])
    if base == CHARCOAL:     # a new instrument: satin, unmarked
        paint.inputs["Metallic"].default_value = 0.15
        _inp(paint, "Specular IOR Level", "Specular").default_value = 0.25
        Lk(mix.outputs[0], out.inputs["Surface"])
    else:
        Lk(worn(nt, mix.outputs[0], img, seed, base), out.inputs["Surface"])
    return m


M_HOLE = mat("hole", (0.002, 0.002, 0.002), 0.9, spec=0.1)
M_WALL = mat("wall", (0.010, 0.010, 0.011), 0.6, spec=0.3)
M_CAPG = mat("capgrey", (0.52, 0.52, 0.49), 0.40, spec=0.45, noise_bump=0.10)
M_KNOB = mat("knob", (0.010, 0.010, 0.011), 0.36, spec=0.5, noise_bump=0.08)
M_KNOBTOP = mat("knobtop", (0.014, 0.014, 0.016), 0.55, spec=0.4, noise_bump=0.25)
M_RED = mat("pointer", (0.70, 0.03, 0.02), 0.35, spec=0.5)
M_LEVER = mat("lever", (0.012, 0.012, 0.013), 0.45, spec=0.4)
M_BEZ = mat("bezel", (0.012, 0.012, 0.012), 0.35, spec=0.5)
M_BLACKSCREW = mat("blackscrew", (0.018, 0.018, 0.020), 0.30, metal=0.85, spec=0.5)
PAINT = anodised()


def plane_uv(name, w_px, h_px, m):
    bm = bmesh.new(); bm.loops.layers.uv.new("UVMap")
    bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=0.5, calc_uvs=True)
    o = mesh_obj(name, bm, m); o.scale = (w_px / 100.0, h_px / 100.0, 1); return o


def clear():
    for o in list(bpy.data.objects):
        if o.type in ("MESH", "CURVE", "FONT"):
            bpy.data.objects.remove(o, do_unlink=True)


def recess(cx, cy, w, h, depth=0.05):
    rbox("floor", w, h, 0.002, cx, cy, -depth, M_HOLE)
    t = 1.2
    for nm, ww, hh, x, y in (("wn", w + 2 * t, t, cx, cy - h / 2 - t / 2), ("ws", w + 2 * t, t, cx, cy + h / 2 + t / 2),
                             ("ww", t, h, cx - w / 2 - t / 2, cy), ("we", t, h, cx + w / 2 + t / 2, cy)):
        rbox(nm, ww, hh, depth, x, y, -depth, M_WALL)


def rbox(name, w_px, h_px, d, cx_px, cy_px, z0, m, bev=None):
    o = box(name, w_px / 100.0, h_px / 100.0, d, (X(cx_px), Y(cy_px), z0 + d / 2), m)
    if bev: bevel(o, bev, 3)
    return o


def mini_jack(x, y, big):
    """The 100M's mini-jack: a flat nickel nut (knurled rim), a short threaded bushing, the dark hole."""
    r = (4.2 if big else 3.4) * PXMM      # the nut: about 7 mm across (8.4 for the large ones), from the photos
    nut = jack(x, y, r)
    return nut


def led(x, y, colour):
    c = tuple((v / 255.0) ** 2.2 * 0.35 for v in colour)
    bz = cylinder("ledbz", 1.9 * PXMM / 100.0, 0.02, 0, M_BEZ, 48); bz.location = (X(x), Y(y), 0); smooth(bz); bevel(bz, 0.006, 2)
    lens = mat("lens%d%d%d" % colour, c, 0.12, spec=0.8, coat=0.8)
    bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=32, v_segments=12, radius=1.35 * PXMM / 100.0)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < 0], context="VERTS")
    o = mesh_obj("lens", bm, lens); o.location = (X(x), Y(y), 0.02); o.scale = (1, 1, 0.75); smooth(o)


def panel(p):
    base = BLACK if p["type"] == "strip" else CHARCOAL if p.get("look") == "studio" else GREY
    plate = plane_uv("plate", W, H, printed(os.path.join(SKIN, p["ink"]), base, zlib.crc32(p["type"].encode()) % 97 / 10.0))
    sol = plate.modifiers.new("solid", "SOLIDIFY"); sol.thickness = 0.03; sol.offset = -1
    cutters = []
    def cutter(cx, cy, w, h):
        c = bpy.data.objects.new("cut", bpy.data.meshes.new("cut")); bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1.0); bm.to_mesh(c.data); bm.free()
        c.scale = (w / 100.0, h / 100.0, 0.2); c.location = (X(cx), Y(cy), 0); sc.collection.objects.link(c); c.hide_render = True
        cutters.append(c)
    for x, y0, y1, w in p["slots"]:
        cutter(x, (y0 + y1) / 2, w, y1 - y0); recess(x, (y0 + y1) / 2, w, y1 - y0, 0.06)
    for x, y, w, h in p["switches"]:
        cutter(x, y, w, h); recess(x, y, w, h, 0.05)
    for x, y, d in p["wells"]:
        ring = cylinder("well", d / 200.0, 0.012, 0, M_BEZ, 64); ring.location = (X(x), Y(y), 0); smooth(ring); bevel(ring, 0.004, 2)
    for c in cutters:
        b = plate.modifiers.new("cut", "BOOLEAN"); b.operation = "DIFFERENCE"; b.object = c; b.solver = "FAST"
    for x, y, big in p["jacks"]:
        mini_jack(x, y, big)
    for x, y, *col in p["leds"]:
        led(x, y, tuple(col))
    for x, y in p["screws"]:
        if p.get("look") == "studio":
            seat = cylinder("seat", p["screw_r"] * 1.2 / 100.0, 0.008, 0, M_BEZ, 48); seat.location = (X(x), Y(y), 0); smooth(seat); bevel(seat, 0.003, 2)
            head = screw(x, y, p["screw_r"], kind="phillips"); head.location.z = 0.008
            head.data.materials.clear(); head.data.materials.append(M_BLACKSCREW)
        else:
            screw(x, y, 1.95 * PXMM, kind="phillips")
    if p["type"] == "strip" and STUDIO:      # a section of the case: an aluminium rail along the top, a crimson inlay under it, metal ends
        alu = mat("rail", (0.19, 0.196, 0.205), 0.40, metal=0.85, spec=0.5, noise_bump=0.12, noise_col=0.05)
        crimson = mat("inlay", (0.50, 0.006, 0.060), 0.34, metal=0.55, spec=0.5)
        end = mat("end", (0.030, 0.030, 0.033), 0.36, metal=0.8, spec=0.5, noise_bump=0.12, noise_col=0.05)
        rbox("toprail", W + 40, 9, 0.085, W / 2, 4.5, 0.0, alu, 0.014)
        rbox("inlay", W + 40, 3, 0.016, W / 2, 11.0, 0.0, crimson, 0.004)
        rbox("foot", W + 40, 5, 0.05, W / 2, H - 2.5, 0.0, end, 0.012)
        for cx in (14, W - 14):
            rbox("cheek", 28, H + 6, 0.13, cx, H / 2, 0.0, end, 0.035)
            rbox("slot", 4, H - 40, 0.006, cx + (9 if cx < W / 2 else -9), H / 2 + 6, 0.128, alu, 0.002)
            ring = cylinder("seat", 11 / 100.0, 0.012, 0, alu, 48); ring.location = (X(cx), Y(H / 2 + 4), 0.128); smooth(ring); bevel(ring, 0.004, 2)
            hole = cylinder("hex", 5 / 100.0, 0.004, 0, M_HOLE, 6); hole.location = (X(cx), Y(H / 2 + 4), 0.141)
    elif p["type"] == "strip":       # the bottom row's wooden end cheeks (after the 191J's case ends)
        wood = mat("wood", (0.105, 0.040, 0.017), 0.42, spec=0.45, coat=0.3, noise_bump=0.12, noise_col=0.45)
        for cx in (14, W - 14):
            rbox("cheek", 28, H + 6, 0.12, cx, H / 2, 0.0, wood, 0.03)
    # the panel's edge: a slightly darker chamfer all round
    for nm, ww, hh, cx, cy in (("en", W, 3, W / 2, 1.5), ("es", W, 3, W / 2, H - 1.5), ("ew", 3, H, 1.5, H / 2), ("ee", 3, H, W - 1.5, H / 2)):
        rbox(nm, ww, hh, 0.004, cx, cy, 0.0, mat("edge", tuple(v * 0.7 for v in base), 0.5))


RAIL = 9.6     # mm: the case's rails, top and bottom


def wire(name, pts, r_mm, m):
    """A cable through pts (card px, z in Blender units), level where it leaves each point."""
    cu = bpy.data.curves.new(name, "CURVE"); cu.dimensions = "3D"; cu.bevel_depth = r_mm * PXMM / 100.0; cu.bevel_resolution = 6; cu.resolution_u = 48
    sp = cu.splines.new("BEZIER"); sp.bezier_points.add(len(pts) - 1)
    for i, (x, y, z) in enumerate(pts):
        b = sp.bezier_points[i]; b.co = (X(x), Y(y), z)
        d = (pts[min(i + 1, len(pts) - 1)][0] - pts[max(i - 1, 0)][0]) / 100.0 / 6 or 0.5
        b.handle_left = (X(x) - d, Y(y), z); b.handle_right = (X(x) + d, Y(y), z)
    o = bpy.data.objects.new(name, cu); sc.collection.objects.link(o); cu.materials.append(m); return o


def void(p):
    """An empty position: the open case, its two rails, the black inside and the supply wiring running along it. Everything that
    crosses a side edge does so level and at the same height on both sides, so empty positions join up."""
    v = {"blank": 0, "blank1": 1, "blank2": 2}[p["type"]]
    slack = (1.0, 0.55, 1.45)[v]
    back = mat("caseback", (0.0035, 0.0035, 0.004), 0.85, spec=0.15, noise_bump=0.3)
    rbox("back", W + 80, H + 40, 0.02, W / 2, H / 2, -1.5, back)
    rail = mat("rail", (0.19, 0.196, 0.205), 0.42, metal=0.85, spec=0.5, noise_bump=0.12, noise_col=0.05)
    dark = mat("railgroove", (0.045, 0.046, 0.05), 0.5, metal=0.7)
    h = RAIL * PXMM
    for cy, s in ((h / 2, 1), (H - h / 2, -1)):
        rbox("rail", W + 80, h, 0.16, W / 2, cy, -0.20, rail, 0.014)
        rbox("lip", W + 80, 0.14 * h, 0.03, W / 2, cy + s * 0.40 * h, -0.05, rail, 0.006)
        rbox("groove", W + 80, 0.07 * h, 0.004, W / 2, cy + s * 0.22 * h, -0.039, dark)
        for k in range(4):                       # tapped holes for the module screws, evenly spaced across the edges
            x = W * (k + 0.5) / 4
            ring = cylinder("tap", 1.9 * PXMM / 100.0, 0.012, 0, rail, 48); ring.location = (X(x), Y(cy - s * 0.06 * h), -0.04); smooth(ring); bevel(ring, 0.004, 2)
            hole = cylinder("taphole", 1.15 * PXMM / 100.0, 0.004, 0, M_HOLE, 48); hole.location = (X(x), Y(cy - s * 0.06 * h), -0.027)
    def ins(n, c):
        return mat(n, c, 0.34, spec=0.5, coat=0.25)
    cols = [ins("w_red", (0.30, 0.012, 0.008)), ins("w_yel", (0.42, 0.27, 0.015)), ins("w_blu", (0.012, 0.035, 0.20)),
            ins("w_blk", (0.010, 0.010, 0.011)), ins("w_wht", (0.34, 0.34, 0.31))]
    for i, m in enumerate(cols):                 # the DC supply loom: a loose bundle sagging between two ties
        y = H * 0.60 + i * 2.1 * PXMM
        sag = (9 + 3.5 * ((i * 3 + v * 2) % 5)) * slack * PXMM
        wire("dc%d" % i, [(-60, y, -0.85), (0, y, -0.85), (W * (0.5, 0.40, 0.62)[v] + (i - 2) * 26, y + sag, -0.95 - 0.04 * (i % 3)), (W, y, -0.85), (W + 60, y, -0.85)], 0.85, m)
    lead = mat("w_mains", (0.014, 0.014, 0.015), 0.42, spec=0.45, noise_bump=0.15)
    y = H * 0.25
    wire("mains", [(-60, y, -1.05), (0, y, -1.05), (W * (0.34, 0.45, 0.28)[v], y + (17, -6, 10)[v] * PXMM, -1.15), (W * (0.70, 0.74, 0.62)[v], y + (-7, 9, 4)[v] * PXMM, -1.0), (W, y, -1.05), (W + 60, y, -1.05)], 2.6, lead)
    y = H * 0.82
    wire("earth", [(-60, y, -1.2), (0, y, -1.2), (W * (0.55, 0.30, 0.68)[v], y - (11, 5, 8)[v] * PXMM, -1.1), (W, y, -1.2), (W + 60, y, -1.2)], 1.2, ins("w_grn", (0.02, 0.16, 0.035)))
    tie = mat("tie", (0.42, 0.42, 0.39), 0.45, spec=0.4)
    for x in (14, W - 14):                       # cable ties near the edges
        rbox("tie", 2.6 * PXMM, 11.5 * PXMM, 0.16, x, H * 0.60 + 4.2 * PXMM, -0.87, tie, 0.02)
    if v != 1:                                   # not every bay has a spare lead
        plug = mat("molex", (0.55, 0.54, 0.47), 0.5, spec=0.35)
        px, py = W * (0.5, 0.5, 0.33)[v], H * (0.43, 0.43, 0.47)[v]                   # a spare module power lead with its white connector
        for i, m in enumerate((cols[0], cols[3], cols[2])):
            dx = (i - 1) * 2.3 * PXMM
            wire("tail%d" % i, [(px + dx - 130, H * 0.73, -1.25), (px + dx - 34, H * 0.57, -0.75), (px + dx, py + 5 * PXMM, -0.62)], 0.65, m)
        rbox("molex", 9.5 * PXMM, 8 * PXMM, 0.26, px, py, -0.76, plug, 0.025)
        for i in range(3):
            rbox("pin", 1.4 * PXMM, 1.4 * PXMM, 0.006, px + (i - 1) * 2.5 * PXMM, py - 1.8 * PXMM, -0.497, M_HOLE)
    # the printed layer ("ADD A MODULE") on the top rail
    plate = plane_uv("label", W, H, decal(os.path.join(SKIN, p["ink"]))); plate.location.z = -0.015
    plate.visible_shadow = False


def decal(ink_path):
    m = bpy.data.materials.new("decal"); m.use_nodes = True; nt = m.node_tree; Lk = nt.links.new
    out = nt.nodes["Material Output"]; ink = nt.nodes["Principled BSDF"]; ink.inputs["Roughness"].default_value = 0.6
    img = nt.nodes.new("ShaderNodeTexImage"); img.image = bpy.data.images.load(ink_path); img.image.alpha_mode = "STRAIGHT"
    uv = nt.nodes.new("ShaderNodeTexCoord"); Lk(uv.outputs["UV"], img.inputs["Vector"])
    Lk(img.outputs["Color"], ink.inputs["Base Color"])
    tr = nt.nodes.new("ShaderNodeBsdfTransparent"); mix = nt.nodes.new("ShaderNodeMixShader")
    Lk(img.outputs["Alpha"], mix.inputs["Fac"]); Lk(tr.outputs[0], mix.inputs[1]); Lk(ink.outputs[0], mix.inputs[2])
    Lk(mix.outputs[0], out.inputs["Surface"])
    return m


def render_panel(p):
    global W, H
    W, H = p["w"], p["h"]
    lib.PW, lib.PH = W, H          # lib's X() / Y() map card pixels to Blender units
    clear(); sc.render.film_transparent = False
    (void if p["type"].startswith("blank") else panel)(p)
    set_view(W / 2, H / 2, W, H)
    sc.render.filepath = os.path.join(OUT, "bg_%s.png" % p["type"].lower().replace("-", "").replace(" ", "")); bpy.ops.render.render(write_still=True)
    print("done panel", p["type"])


# ---- parts ----------------------------------------------------------------------------------------------------------------
KNOB_MARGIN = 1.4   # the frame is this much wider than the knob's own box, so its shadow is not cut off (make_skin.py knows)


def knob(m_body=None, m_top=None, m_ptr=None):
    """N-127: a black knob, the lower part a knurled flared skirt, the top a smooth slightly domed cap with a red pointer stripe."""
    R = J["knob_px"] / 200.0 * 0.92       # the skirt fills 92 % of the frame
    ribs, n = 44, 44 * 6
    bm = bmesh.new(); rings = []
    prof = [(1.00, 0.0), (1.00, 0.10), (0.90, 0.18), (0.86, 0.46), (0.80, 0.52)]   # (radius, height) up the side
    for (rf, hz) in prof:
        ring = []
        for i in range(n):
            t = 2 * math.pi * i / n
            k = 1.0 - (0.045 * (0.5 - 0.5 * math.cos(ribs * t)) ** 2 if hz < 0.47 else 0.0)
            ring.append(bm.verts.new((R * rf * k * math.sin(t), R * rf * k * math.cos(t), R * hz)))
        rings.append(ring)
    bm.faces.new(list(reversed(rings[0]))); bm.faces.new(rings[-1])
    for a, b in zip(rings, rings[1:]):
        for i in range(n):
            j = (i + 1) % n; bm.faces.new((a[i], a[j], b[j], b[i]))
    body = mesh_obj("knob", bm, m_body or M_KNOB); smooth(body, 35); bevel(body, R * 0.03, 2)
    top = cylinder("top", R * 0.80, R * 0.05, R * 0.52, m_top or M_KNOBTOP, 128, R * 0.74, body); smooth(top); bevel(top, R * 0.03, 3)
    ptr = box("ptr", R * 0.12, R * 0.52, 0.008, (0, R * 0.42, R * 0.575), m_ptr or M_RED); ptr.parent = body
    return body


def cap():
    w, h = J["cap"]
    o = box("cap", w / 100.0, h / 100.0, 0.12, (0, 0, 0.06), M_CAPG); bevel(o, 0.03, 4); smooth(o, 30)
    g = box("groove", w / 100.0 * 0.92, 0.02, 0.01, (0, 0, 0.121), M_WALL)
    return o


def lever():
    w, h = J["lever"]
    o = box("lever", w / 100.0, h / 100.0, 0.10, (0, 0, 0.05), M_LEVER); bevel(o, 0.012, 3); smooth(o, 30)
    for k in range(4):
        box("rib", w / 100.0 * 0.8, 0.008, 0.006, (0, (k - 1.5) * h / 100.0 * 0.18, 0.101), mat("ribm", (0.03, 0.03, 0.032), 0.4))
    return o


def button(lit):
    d = J["button_px"] * 0.84
    m = mat("red%d" % lit, (0.55, 0.02, 0.015) if not lit else (0.42, 0.015, 0.01), 0.30, spec=0.5, coat=0.3)
    o = cylinder("btn", d / 200.0, 0.10 if not lit else 0.075, 0, m, 96, d / 200.0 * 0.92); smooth(o); bevel(o, 0.02, 4)
    return o


def shoot_part(name, make, size, poses=None, paint=None):
    clear(); sc.render.film_transparent = True
    catcher(paint or PAINT)
    o = make()
    cam_d.ortho_scale = size / 100.0; cam.location = (0, 0, 20); sc.render.resolution_x = sc.render.resolution_y = int(size)
    for suffix, pose in (poses or [("", lambda o: None)]):
        pose(o)
        sc.render.filepath = os.path.join(OUT, name + (("_" + suffix) if suffix else "") + ".png"); bpy.ops.render.render(write_still=True)
    print("done part", name)


what = MODE
if what in ("all", "panels"):
    only = argv[3:] if len(argv) > 3 else None
    for p in J["panels"]:
        if only and p["type"] not in only: continue
        render_panel(p)
# ---- the studio cards' moving parts ------------------------------------------------------------------------------------------
def studio_parts():
    dark = mat("stpaint", CHARCOAL, 0.5, metal=0.15, spec=0.25)
    skirt = mat("stskirt", (0.030, 0.030, 0.034), 0.32, metal=0.5, spec=0.5, noise_bump=0.06)
    top = mat("sttop", (0.075, 0.073, 0.080), 0.38, metal=0.6, spec=0.5, noise_bump=0.15)
    white = mat("stptr", (0.80, 0.80, 0.80), 0.35, spec=0.5)
    alu = mat("stalu", (0.55, 0.56, 0.58), 0.30, metal=0.9, spec=0.5, noise_bump=0.08)
    grey = mat("stgrey", (0.32, 0.32, 0.33), 0.36, metal=0.2, spec=0.5)
    shoot_part("st_knob", lambda: knob(skirt, top, white), int(J["knob_px"] * KNOB_MARGIN),
               [("%02d" % i, (lambda a: lambda o: turn(o, a))(a)) for i, a in enumerate(J["knob_angles"])], dark)
    def cap_():
        w, h = J["cap"]
        o = box("cap", w / 100.0, h / 100.0, 0.14, (0, 0, 0.07), alu); bevel(o, 0.05, 4); smooth(o, 30)
        for k in (-1, 1):
            box("rib", w / 100.0 * 0.86, 0.016, 0.012, (0, k * h / 100.0 * 0.27, 0.141), M_WALL)
        return o
    shoot_part("st_cap", cap_, max(J["cap"]) + 24, paint=dark)
    def lever_():
        w, h = J["lever"]
        o = box("lever", w / 100.0, h / 100.0, 0.13, (0, 0, 0.065), grey); bevel(o, 0.035, 4); smooth(o, 30)
        for k in range(3):
            box("rib", w / 100.0 * 0.7, 0.012, 0.008, (0, (k - 1) * h / 100.0 * 0.2, 0.131), M_WALL)
        return o
    shoot_part("st_lever", lever_, max(J["lever"]) + 12, paint=dark)
    def btn(down):
        d = J["button_px"] * 0.76
        o = cylinder("btn", d / 200.0, 0.075 if down else 0.12, 0, grey, 96, d / 200.0 * 0.9); smooth(o); bevel(o, 0.025, 4)
        return o
    shoot_part("st_btn_up", lambda: btn(False), J["button_px"], paint=dark)
    shoot_part("st_btn_down", lambda: btn(True), J["button_px"], paint=dark)


# ---- patch plugs: one render per jack film strip frame (make_skin.py: BOX 96 px, the plug 6.6 mm across) ---------------------------
PLUG_COL = [(214, 40, 40), (240, 200, 30), (40, 110, 220), (40, 170, 70)]
PLUG_BOX = 96


def plug(colour, angle, tail=True, stacked=False):
    """A mini plug seen head on: nickel collar, moulded body in the cable's colour, and (tail) the lead bending away towards angle
    (screen radians, 0 = right, down positive) and sagging. stacked: a second, grey body under it, offset."""
    S = 2 / 100.0                      # skin px -> Blender units (renders are 2x)
    dia = 6.6 * (J["px_mm"] / 2)       # skin px
    c = tuple((v / 255.0) ** 2.2 * 0.85 for v in colour)
    body = mat("plug%d%d%d" % colour, c, 0.30, spec=0.5, coat=0.35)
    boot = mat("boot%d%d%d" % colour, tuple(v * 0.55 for v in c), 0.45, spec=0.4)
    nickel = mat("nickel", (0.55, 0.56, 0.57), 0.28, metal=1.0)
    def disc(name, r, h, z, m, x=0.0, y=0.0, taper=1.0, bev=0.0):
        o = cylinder(name, r * S, h * S, 0, m, 64, r * S * taper); o.location = (x * S, -y * S, z * S); smooth(o)
        if bev: bevel(o, bev * S, 3)
        return o
    ox = oy = 0.0
    if stacked:
        under = mat("under", (0.045, 0.045, 0.05), 0.35, spec=0.5, coat=0.3)
        disc("under", dia * 0.52, 6, 0, under, dia * 0.13, dia * 0.13, 0.9, 1.5)
        ox = oy = -dia * 0.05
    lift = 5 if stacked else 0
    disc("collar", dia * 0.50, 2.5, lift, nickel, ox, oy, 1.0, 0.6)
    disc("body", dia * 0.43, 9, lift + 2.5, body, ox, oy, 0.86, 1.8)
    disc("cap", dia * 0.20, 1.2, lift + 11.5, boot, ox, oy, 0.9, 0.5)
    if tail:
        ux, uy = math.cos(angle), math.sin(angle)
        reach = PLUG_BOX / 2 - 15      # short, and nearly straight: it points where the cable goes
        droop = 2.0 * (1 - max(0.0, -uy) * 0.55)
        pts = [(ux * dia * 0.20, uy * dia * 0.20, lift + 8.5), (ux * reach * 0.50, uy * reach * 0.50 + droop * 0.12, lift + 9.0),
               (ux * reach * 0.78, uy * reach * 0.78 + droop * 0.55, lift + 5.0), (ux * reach * 0.94, min(uy * reach * 0.94 + droop * 1.3, PLUG_BOX / 2 - 3), 1.5)]
        def curve(name, p, r, m):
            cu = bpy.data.curves.new(name, "CURVE"); cu.dimensions = "3D"; cu.bevel_depth = r * S; cu.bevel_resolution = 8; cu.resolution_u = 32
            cu.use_fill_caps = True
            sp = cu.splines.new("BEZIER"); sp.bezier_points.add(len(p) - 1)
            for i, (x, y, z) in enumerate(p):
                b = sp.bezier_points[i]; b.co = (x * S, -y * S, z * S); b.handle_left_type = b.handle_right_type = "AUTO"
            o = bpy.data.objects.new(name, cu); sc.collection.objects.link(o); cu.materials.append(m); return o
        curve("lead", pts, dia * 0.135, body)
        curve("relief", [(ux * dia * 0.25, uy * dia * 0.25, lift + 8.5), (ux * dia * 0.72, uy * dia * 0.72, lift + 8.3)], dia * 0.18, boot)


def shoot_plugs():
    for c, col in enumerate(PLUG_COL):
        jobs = [("plug%d_%02d" % (c, k), 2 * math.pi * k / 32, True, False) for k in range(32)]
        jobs += [("plug%d_plain" % c, 0.0, False, False), ("plug%d_stack" % c, math.pi / 2, True, True), ("plug%d_stackp" % c, 0.0, False, True)]
        for name, a, tl, st in jobs:
            clear(); sc.render.film_transparent = True
            catcher(PAINT)
            plug(col, a, tl, st)
            size = PLUG_BOX * 2
            cam_d.ortho_scale = size / 100.0; cam.location = (0, 0, 20); sc.render.resolution_x = sc.render.resolution_y = size
            sc.render.filepath = os.path.join(OUT, name + ".png"); bpy.ops.render.render(write_still=True)
        print("done plugs", c)


def ui_cap(kind, w, h, down):
    """A push cap in a black bezel: cream plastic (the 191J's POWER button), or for the picker's tiles a raised grey plate."""
    z = 0.065 if down else 0.15
    if kind == "tile":
        face = mat("tileface%d" % down, tuple(v * (1.55 if down else 1.15) for v in GREY), 0.45, metal=0.3, spec=0.45, noise_bump=0.16, noise_col=0.08)
    else:
        face = mat("cream%d" % down, (0.50, 0.47, 0.37) if down else (0.66, 0.63, 0.52), 0.36, spec=0.5, noise_bump=0.08, noise_col=0.05)
    rbox("bezel", w - 6, h - 6, 0.03, 0 + w / 2, h / 2, 0.0, M_BEZ, 0.012)
    o = rbox("cap", w - 16, h - 16, z, w / 2, h / 2 + (1.5 if down else 0), 0.02, face, 0.045 if down else 0.06)
    smooth(o, 30)


def shoot_ui():
    global W, H
    for s in J["ui"]:
        for down in (False, True):
            W, H = s["w"], s["h"]
            lib.PW, lib.PH = W, H
            clear(); sc.render.film_transparent = True
            catcher(PAINT)
            ui_cap(s["name"], W, H, down)
            set_view(W / 2, H / 2, W, H)
            sc.render.filepath = os.path.join(OUT, "ui_%s_%s.png" % (s["name"], "down" if down else "up")); bpy.ops.render.render(write_still=True)
        print("done ui", s["name"])


if what in ("all", "ui"):
    shoot_ui()
if what in ("all", "plugs"):
    shoot_plugs()
if what in ("all", "stparts"):
    studio_parts()
if what in ("all", "parts"):
    shoot_part("knob", knob, int(J["knob_px"] * KNOB_MARGIN), [("%02d" % i, (lambda a: lambda o: turn(o, a))(a)) for i, a in enumerate(J["knob_angles"])])
    shoot_part("cap", cap, max(J["cap"]) + 24)
    shoot_part("lever", lever, max(J["lever"]) + 20)
    shoot_part("button_off", lambda: button(False), J["button_px"] + 12)
    shoot_part("button_on", lambda: button(True), J["button_px"] + 12)
print("done all")
