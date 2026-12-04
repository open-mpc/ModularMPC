"""Centum-M's module panels and moving parts in Blender (Cycles), from build/skin/layout.json and the printed layers (tools/make_skin.py).

The look follows the 100M in the photos (our own geometry; no photos, no logos): mid-grey anodised aluminium with a fine grain, white
legends printed on it, black slots cut for the sliders and switches, nickel-plated nuts round the mini-jacks, small LEDs in black
bezels, Phillips screws top and bottom; the light grey slider caps, the black knurled knob with a red pointer (N-127), the black
slide-switch lever, the red push buttons. Parts are rendered over a shadow catcher in the panel's finish.
   docker run --rm -u $(id -u) -e SCALE=1 -v $PWD:/w analogspice-blender blender -b -P tools/blender/centum.py -- /w/build/skin/render all 48
"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lib
from lib import *          # noqa: F401,F403
from lib import _inp

J = json.load(open("/w/build/skin/layout.json"))
PXMM = J["px_mm"]
W, H = 640, 1144          # set per card in render_panel
SKIN = "/w/build/skin"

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

GREY = (0.088, 0.092, 0.104)      # linear: the photos' anodised grey (about 86 / 88 / 94 sRGB)


def anodised(name="anodised"):
    return mat(name, GREY, 0.50, metal=0.25, spec=0.45, noise_bump=0.16, noise_col=0.06)


def printed(ink_path):
    """The anodised plate with the printed layer: the ink's alpha mixes in a white, slightly glossier and raised finish."""
    m = bpy.data.materials.new("printed"); m.use_nodes = True; nt = m.node_tree; Lk = nt.links.new
    out = nt.nodes["Material Output"]; paint = nt.nodes["Principled BSDF"]
    paint.inputs["Base Color"].default_value = (*GREY, 1); paint.inputs["Metallic"].default_value = 0.25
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
    img = nt.nodes.new("ShaderNodeTexImage"); img.image = bpy.data.images.load(ink_path); img.interpolation = "Cubic"
    img.image.alpha_mode = "STRAIGHT"
    uv = nt.nodes.new("ShaderNodeTexCoord"); Lk(uv.outputs["UV"], img.inputs["Vector"])
    gain = nt.nodes.new("ShaderNodeMix"); gain.data_type = "RGBA"; gain.blend_type = "MULTIPLY"; gain.inputs["Factor"].default_value = 1.0
    Lk(img.outputs["Color"], gain.inputs[6]); gain.inputs[7].default_value = (0.86, 0.86, 0.82, 1)
    Lk(gain.outputs[2], ink.inputs["Base Color"])
    mix = nt.nodes.new("ShaderNodeMixShader")
    Lk(img.outputs["Alpha"], mix.inputs["Fac"]); Lk(paint.outputs[0], mix.inputs[1]); Lk(ink.outputs[0], mix.inputs[2])
    Lk(mix.outputs[0], out.inputs["Surface"])
    return m


M_HOLE = mat("hole", (0.002, 0.002, 0.002), 0.9, spec=0.1)
M_WALL = mat("wall", (0.010, 0.010, 0.011), 0.6, spec=0.3)
M_CAPG = mat("capgrey", (0.52, 0.52, 0.49), 0.40, spec=0.45, noise_bump=0.10)
M_KNOB = mat("knob", (0.010, 0.010, 0.011), 0.36, spec=0.5, noise_bump=0.08)
M_KNOBTOP = mat("knobtop", (0.014, 0.014, 0.016), 0.55, spec=0.4, noise_bump=0.25)
M_RED = mat("pointer", (0.70, 0.03, 0.02), 0.35, spec=0.5)
M_LEVER = mat("lever", (0.012, 0.012, 0.013), 0.45, spec=0.4)
M_BEZ = mat("bezel", (0.012, 0.012, 0.012), 0.35, spec=0.5)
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
    plate = plane_uv("plate", W, H, printed(os.path.join(SKIN, p["ink"])))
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
        screw(x, y, 2.9 * PXMM, kind="phillips")
    # the panel's edge: a slightly darker chamfer all round
    for nm, ww, hh, cx, cy in (("en", W, 3, W / 2, 1.5), ("es", W, 3, W / 2, H - 1.5), ("ew", 3, H, 1.5, H / 2), ("ee", 3, H, W - 1.5, H / 2)):
        rbox(nm, ww, hh, 0.004, cx, cy, 0.0, mat("edge", tuple(v * 0.7 for v in GREY), 0.5))


def render_panel(p):
    global W, H
    W, H = p["w"], p["h"]
    lib.PW, lib.PH = W, H          # lib's X() / Y() map card pixels to Blender units
    clear(); sc.render.film_transparent = False
    panel(p)
    set_view(W / 2, H / 2, W, H)
    sc.render.filepath = os.path.join(OUT, "bg_%s.png" % p["type"].lower().replace("-", "")); bpy.ops.render.render(write_still=True)
    print("done panel", p["type"])


# ---- parts ----------------------------------------------------------------------------------------------------------------
KNOB_MARGIN = 1.4   # the frame is this much wider than the knob's own box, so its shadow is not cut off (make_skin.py knows)


def knob():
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
    body = mesh_obj("knob", bm, M_KNOB); smooth(body, 35); bevel(body, R * 0.03, 2)
    top = cylinder("top", R * 0.80, R * 0.05, R * 0.52, M_KNOBTOP, 128, R * 0.74, body); smooth(top); bevel(top, R * 0.03, 3)
    ptr = box("ptr", R * 0.12, R * 0.52, 0.008, (0, R * 0.42, R * 0.575), M_RED); ptr.parent = body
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


def shoot_part(name, make, size, poses=None):
    clear(); sc.render.film_transparent = True
    catcher(PAINT)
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
if what in ("all", "parts"):
    shoot_part("knob", knob, int(J["knob_px"] * KNOB_MARGIN), [("%02d" % i, (lambda a: lambda o: turn(o, a))(a)) for i, a in enumerate(J["knob_angles"])])
    shoot_part("cap", cap, max(J["cap"]) + 24)
    shoot_part("lever", lever, max(J["lever"]) + 20)
    shoot_part("button_off", lambda: button(False), J["button_px"] + 12)
    shoot_part("button_on", lambda: button(True), J["button_px"] + 12)
print("done all")
