"""Props: stylized chests, built in Blender and exported as FBX (a base and a lid that opens).

Run:  blender -b --factory-startup --python chests.py -- basic [render]
Out:  SourceArt/Meshes/Props/Chests/SM_Chest_<Kind>_Base.fbx and SM_Chest_<Kind>_Lid.fbx (+ previews/*.png with render)

Modelled in Unreal numbers: meters, front (lock) toward +X, width along Y, Z up, base pivot at the bottom center.
The lid's pivot is its hinge at the back, so the Blueprint opens it with Pitch (front rises for positive Pitch).
Colors are vertex colors (per face corner, exported LINEAR) shown by M_Blockout_VertexColor until a toon material
exists: each part has a flat color, a soft bottom-to-top gradient and lighter bevels as painted edge highlights.
The base carries a UCX_ box for simple collision; the lid has none.
"""
import math, os, random, sys
import bpy, bmesh
from mathutils import Matrix, Vector, noise

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
OUT = os.path.join(ROOT, "SourceArt", "Meshes", "Props", "Chests")


def hexc(s):
    return Vector([int(s[i:i + 2], 16) / 255 for i in (1, 3, 5)])


# One entry per chest kind. Sizes in meters (about a Skyrim chest: long and low, not a cube).
KINDS = dict(
    basic=dict(
        W=1.10, D=0.60, H=0.42, LID=0.22, planks=3, lid_planks=5, seed=3,
        wood="#c47f45", wood_lid_end="#a3653a", gap="#4a2c1a", inside="#24160d", inner="#8a5430",
        iron="#56607a", iron_lt="#8590ab", gold="#f2bd45", keyhole="#2a1f17",
    ),
)

ACC = {"base": [], "lid": []}
K = None
rng = random.Random(1)


# ------------------------------------------------------------------ part builders
def add(target, bm, col, bev=0.007, seg=2, hi=1.16):
    ACC[target].append((bm, col if callable(col) else Vector(col), bev, seg, hi))


def box(target, lo, hi_, col, **kw):
    c = [(lo[i] + hi_[i]) / 2 for i in range(3)]
    s = [hi_[i] - lo[i] for i in range(3)]
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal((s[0], s[1], s[2], 1.0)))
    add(target, bm, col, **kw)


def plank(target, lo, hi_, col, along, seed, bev=0.006):
    """Box cut into loops along its length and across, colored with soft painted grain streaks."""
    c = [(lo[i] + hi_[i]) / 2 for i in range(3)]
    s = [hi_[i] - lo[i] for i in range(3)]
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal((s[0], s[1], s[2], 1.0)))
    thin = min(range(3), key=lambda i: s[i])
    across = 3 - along - thin
    for axis, cuts in ((along, 6), (across, 3)):
        for k in range(1, cuts):
            co = Vector(lo); co[axis] = lo[axis] + s[axis] * k / cuts
            no = Vector((0, 0, 0)); no[axis] = 1.0
            geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
            bmesh.ops.bisect_plane(bm, geom=geom, plane_co=co, plane_no=no)
    base = Vector(col)

    def grain(co):
        u = (co[along] - lo[along]) / max(s[along], 1e-6)
        v = (co[across] - lo[across]) / max(s[across], 1e-6)
        g = noise.noise(Vector((u * 2.2 + seed, v * 7.0, seed * 0.37)))
        knot = max(0.0, 1.0 - math.hypot((u - (0.3 + 0.4 * ((seed * 7.13) % 1.0))) * 6.0, (v - 0.5) * 2.2))
        return base * (1.0 + 0.13 * g - 0.22 * knot * knot)
    add(target, bm, grain, bev=bev)


def ring(target, c, R, r, col, plane="xz"):
    """Torus (ring handle) around center c, lying in the given plane."""
    bm = bmesh.new()
    M, N = 20, 8
    rows = []
    for i in range(M):
        a = 2 * math.pi * i / M
        row = []
        for j in range(N):
            b = 2 * math.pi * j / N
            rr = R + r * math.cos(b)
            p = (rr * math.cos(a), r * math.sin(b), rr * math.sin(a)) if plane == "xz" else (rr * math.cos(a), rr * math.sin(a), r * math.sin(b))
            row.append(bm.verts.new((c[0] + p[0], c[1] + p[1], c[2] + p[2])))
        rows.append(row)
    for i in range(M):
        for j in range(N):
            bm.faces.new((rows[i][j], rows[(i + 1) % M][j], rows[(i + 1) % M][(j + 1) % N], rows[i][(j + 1) % N]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    add(target, bm, col, bev=0.0)


def rivet(target, p, r, col):
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=1, radius=r, matrix=Matrix.Translation(p))
    add(target, bm, col, bev=0.0)


def band(target, outer, inner, y0, y1, col, **kw):
    """Closed slab between two profile lines (lists of (x, z), same length) swept from y0 to y1."""
    bm = bmesh.new()
    m = len(outer)
    vo0 = [bm.verts.new((x, y0, z)) for x, z in outer]
    vo1 = [bm.verts.new((x, y1, z)) for x, z in outer]
    vi0 = [bm.verts.new((x, y0, z)) for x, z in inner]
    vi1 = [bm.verts.new((x, y1, z)) for x, z in inner]
    for k in range(m - 1):
        bm.faces.new((vo0[k], vo0[k + 1], vo1[k + 1], vo1[k]))       # outer surface
        bm.faces.new((vi0[k], vi1[k], vi1[k + 1], vi0[k + 1]))       # inner surface
        bm.faces.new((vo0[k], vi0[k], vi0[k + 1], vo0[k + 1]))       # end at y0
        bm.faces.new((vo1[k], vo1[k + 1], vi1[k + 1], vi1[k]))       # end at y1
    for k in (0, m - 1):
        bm.faces.new((vo0[k], vo1[k], vi1[k], vi0[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    add(target, bm, col, **kw)


def prism(target, poly, y0, y1, col, **kw):
    """Convex polygon (x, z) extruded from y0 to y1."""
    bm = bmesh.new()
    a = [bm.verts.new((x, y0, z)) for x, z in poly]
    b = [bm.verts.new((x, y1, z)) for x, z in poly]
    bm.faces.new(a)
    bm.faces.new(list(reversed(b)))
    n = len(poly)
    for k in range(n):
        bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    add(target, bm, col, **kw)


def streaks(col, seed):
    """Grain for curved lid planks: streaks along the plank (Y), varying across it."""
    base = Vector(col)
    return lambda co: base * (1.0 + 0.12 * noise.noise(Vector((co.y * 1.8 + seed, (co.x + co.z) * 9.0, seed))))


def tint(col, amount):
    return Vector([min(max(c * (1 + amount), 0), 1) for c in col])


# ------------------------------------------------------------------ lid profile (arched, flatter than a half circle)
def prof(t, off=0.0):
    a, b, z0 = K["D"] / 2 - 0.005, K["LID"], K["H"] + 0.045
    def p(tt):
        th = math.pi * min(max(tt, 0.0), 1.0)
        return Vector((a * math.cos(th), z0 + b * (max(math.sin(th), 0.0) ** 0.75)))
    e = 1e-3
    tan = p(min(t + e, 1.0)) - p(max(t - e, 0.0))
    n = Vector((tan.y, -tan.x)).normalized()
    q = p(t) + n * off
    return (q.x, q.y)


def arc(t0, t1, off, m):
    return [prof(t0 + (t1 - t0) * k / m, off) for k in range(m + 1)]


# ------------------------------------------------------------------ the chest
def build_chest():
    W, D, H = K["W"], K["D"], K["H"]
    C = {k: hexc(v) for k, v in K.items() if isinstance(v, str) and v.startswith("#")}
    hx, hy = D / 2, W / 2
    ys = W * 0.28                                         # strap positions (both sides)

    # ---------------- base
    fz = 0.09                                             # hollow inside: floor and inner walls, darker toward the floor
    def deep(col):
        return lambda co: Vector(col) * (0.32 + 0.75 * sm(fz, H, co.z))
    box("base", (-hx + 0.03, -hy + 0.03, 0.03), (hx - 0.03, hy - 0.03, fz), deep(C["inside"]), bev=0.0)
    for sx in (1, -1):
        box("base", (min(sx * (hx - 0.03), sx * (hx - 0.06)), -hy + 0.03, fz), (max(sx * (hx - 0.03), sx * (hx - 0.06)), hy - 0.03, H - 0.02), deep(C["inner"]), bev=0.004)
    for sy in (1, -1):
        box("base", (-hx + 0.06, min(sy * (hy - 0.03), sy * (hy - 0.06)), fz), (hx - 0.06, max(sy * (hy - 0.03), sy * (hy - 0.06)), H - 0.02), deep(C["inner"]), bev=0.004)
    z0, z1 = 0.075, H - 0.055
    n = K["planks"]; g = 0.008; ph = (z1 - z0 - g * (n - 1)) / n
    for i in range(n):
        za, zb = z0 + i * (ph + g), z0 + i * (ph + g) + ph
        for sx in (1, -1):                                # front and back planks
            plank("base", (min(sx * hx, sx * (hx - 0.035)), -hy + 0.04, za), (max(sx * hx, sx * (hx - 0.035)), hy - 0.04, zb),
                  tint(C["wood"], rng.uniform(-0.09, 0.06)), 1, rng.uniform(0, 50))
        for sy in (1, -1):                                # side planks
            plank("base", (-hx + 0.04, min(sy * hy, sy * (hy - 0.035)), za), (hx - 0.04, max(sy * hy, sy * (hy - 0.035)), zb),
                  tint(C["wood"], rng.uniform(-0.12, 0.02)), 0, rng.uniform(0, 50))
    for (za, zb, out) in ((0.0, 0.075, 0.02), (H - 0.055, H, 0.013)):   # plinth and top rim
        for sx in (1, -1):
            box("base", (min(sx * (hx - 0.03), sx * (hx + out)), -hy - out, za), (max(sx * (hx - 0.03), sx * (hx + out)), hy + out, zb), C["iron"])
        for sy in (1, -1):
            box("base", (-hx - out, min(sy * (hy - 0.03), sy * (hy + out)), za), (hx + out, max(sy * (hy - 0.03), sy * (hy + out)), zb), C["iron"])
    for sx in (1, -1):                                    # corner posts
        for sy in (1, -1):
            cx, cy = sx * (hx - 0.012), sy * (hy - 0.012)
            box("base", (cx - 0.036, cy - 0.036, 0.0), (cx + 0.036, cy + 0.036, H + 0.002), C["iron"], bev=0.009)
            for z in (0.13, 0.29):
                rivet("base", (sx * (hx + 0.024), cy - sy * 0.012, z), 0.011, C["iron_lt"])
    for sx in (1, -1):                                    # vertical straps, front and back
        for y in (-ys, ys):
            box("base", (min(sx * (hx - 0.01), sx * (hx + 0.012)), y - 0.032, z0), (max(sx * (hx - 0.01), sx * (hx + 0.012)), y + 0.032, z1), C["iron"])
            for z in (z0 + 0.06, (z0 + z1) / 2, z1 - 0.06):
                rivet("base", (sx * (hx + 0.012), y, z), 0.011, C["iron_lt"])
    zh = H * 0.6                                          # ring handles on both ends
    for sy in (1, -1):
        box("base", (-0.07, min(sy * hy, sy * (hy + 0.016)), zh - 0.05), (0.07, max(sy * hy, sy * (hy + 0.016)), zh + 0.04), C["iron"], bev=0.008)
        for x in (-0.045, 0.045):
            rivet("base", (x, sy * (hy + 0.016), zh + 0.012), 0.01, C["iron_lt"])
        ring("base", (0.0, sy * (hy + 0.034), zh - 0.045), 0.062, 0.012, C["iron_lt"])
    for y in (-ys, ys):                                   # hinge knuckles at the back
        box("base", (-hx - 0.034, y - 0.04, H - 0.07), (-hx - 0.006, y + 0.04, H + 0.006), C["iron"], bev=0.008)
    box("base", (hx + 0.012, -0.078, H - 0.175), (hx + 0.034, 0.078, H - 0.02), C["gold"], bev=0.012, hi=1.2)   # lock plate
    box("base", (hx + 0.03, -0.011, H - 0.155), (hx + 0.038, 0.011, H - 0.118), C["keyhole"], bev=0.0)
    rivet("base", (hx + 0.031, 0.0, H - 0.112), 0.017, C["keyhole"])
    for y in (-0.055, 0.055):
        rivet("base", (hx + 0.034, y, H - 0.15), 0.01, C["gold"])

    # ---------------- lid (built in base coordinates; the hinge becomes its pivot)
    zl = H + 0.004
    prism("lid", arc(0.0, 1.0, -0.028, 28) + [prof(1.0, -0.028)[:1] + (zl + 0.01,), prof(0.0, -0.028)[:1] + (zl + 0.01,)],
          -hy + 0.012, hy - 0.012, C["wood_lid_end"], bev=0.0)
    nl = K["lid_planks"]; gt = 0.006
    for i in range(nl):                                   # curved planks over the arch
        t0, t1 = i / nl + gt, (i + 1) / nl - gt
        band("lid", arc(t0, t1, 0.0, 6), arc(t0, t1, -0.034, 6), -hy + 0.014, hy - 0.014,
             streaks(tint(C["wood"], rng.uniform(-0.08, 0.08)), rng.uniform(0, 50)), bev=0.006)
    nb = 4; bw = (D - 0.08) / nb                          # boards under the lid, seen when it opens
    for i in range(nb):
        xa = -hx + 0.04 + i * bw
        plank("lid", (xa + 0.004, -hy + 0.04, zl + 0.0), (xa + bw - 0.004, hy - 0.04, zl + 0.014),
              tint(C["wood_lid_end"], rng.uniform(-0.1, 0.04)), 1, rng.uniform(0, 50), bev=0.003)
    for y in (-ys, ys):                                   # straps over the arch
        band("lid", arc(0.0, 1.0, 0.016, 30), arc(0.0, 1.0, -0.004, 30), y - 0.032, y + 0.032, C["iron"], bev=0.005)
        for t in (0.1, 0.3, 0.5, 0.7, 0.9):
            x, z = prof(t, 0.017)
            rivet("lid", (x, y, z), 0.011, C["iron_lt"])
    for sy in (1, -1):                                    # iron trim on both arched ends
        y0, y1 = sorted((sy * (hy - 0.045), sy * (hy + 0.008)))
        band("lid", arc(0.0, 1.0, 0.014, 30), arc(0.0, 1.0, -0.05, 30), y0, y1, C["iron"], bev=0.006)
    for sx in (1, -1):                                    # lid rim band
        box("lid", (min(sx * (hx - 0.02), sx * (hx + 0.015)), -hy - 0.012, zl), (max(sx * (hx - 0.02), sx * (hx + 0.015)), hy + 0.012, zl + 0.055), C["iron"])
    for sy in (1, -1):
        box("lid", (-hx - 0.015, min(sy * (hy - 0.02), sy * (hy + 0.012)), zl), (hx + 0.015, max(sy * (hy - 0.02), sy * (hy + 0.012)), zl + 0.055), C["iron"])
    box("lid", (hx + 0.034, -0.042, H - 0.078), (hx + 0.054, 0.042, zl + 0.07), C["gold"], bev=0.01, hi=1.2)   # hasp
    rivet("lid", (hx + 0.054, 0.0, zl + 0.035), 0.012, C["gold"])
    return (-hx - 0.02, 0.0, H + 0.004)                  # hinge


# ------------------------------------------------------------------ mesh objects
def sm(e0, e1, x):
    t = min(max((x - e0) / (e1 - e0), 0.0), 1.0)
    return t * t * (3 - 2 * t)


def make_obj(name, parts, origin, top):
    V, F, LC = [], [], []
    tris = 0
    for bm, col, bev, seg, hi in parts:
        bm.normal_update()
        newf = set()
        if bev > 0:
            edges = [e for e in bm.edges if e.is_manifold and e.calc_face_angle(0.0) > 0.5]
            if edges:
                verts = list({v for e in edges for v in e.verts})
                r = bmesh.ops.bevel(bm, geom=verts + edges, offset=bev, offset_type='OFFSET', segments=seg,
                                    profile=0.5, affect='EDGES', clamp_overlap=True)
                newf = set(r["faces"])
        bm.verts.index_update()
        off = len(V)
        V += [(v.co.x - origin[0], v.co.y - origin[1], v.co.z - origin[2]) for v in bm.verts]
        for f in bm.faces:
            F.append(tuple(off + v.index for v in f.verts))
            tris += len(f.verts) - 2
            k = hi if f in newf else 1.0
            for v in f.verts:
                c = (col(v.co) if callable(col) else col) * (0.80 + 0.26 * sm(0.0, top, v.co.z)) * k
                LC += [min(max(c[0], 0), 1), min(max(c[1], 0), 1), min(max(c[2], 0), 1), 1.0]
        bm.free()
    me = bpy.data.meshes.new(name)
    me.from_pydata(V, [], F)
    me.validate(clean_customdata=False)
    attr = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
    attr.data.foreach_set("color_srgb", LC)
    for p in me.polygons:
        p.use_smooth = True
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    wn = ob.modifiers.new("WeightedNormal", "WEIGHTED_NORMAL")
    wn.mode = "FACE_AREA"; wn.weight = 50; wn.keep_sharp = True
    print("%-24s %6d verts %6d tris" % (name, len(V), tris))
    return ob


def export(objs, name):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    path = os.path.join(OUT, name + ".fbx")
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_unit_scale=True, mesh_smooth_type="FACE",
                             colors_type="LINEAR", add_leaf_bones=False, bake_anim=False, use_mesh_modifiers=True,
                             object_types={"MESH"})


# ------------------------------------------------------------------ preview renders (toon look, as in the style refs)
def toon_material(name):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree; nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    attr = nt.nodes.new("ShaderNodeVertexColor"); attr.layer_name = "Col"
    dif = nt.nodes.new("ShaderNodeBsdfDiffuse")
    s2r = nt.nodes.new("ShaderNodeShaderToRGB")
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.interpolation = "EASE"
    ramp.color_ramp.elements[0].position = 0.18; ramp.color_ramp.elements[0].color = (0.50, 0.50, 0.66, 1)
    ramp.color_ramp.elements[1].position = 0.32; ramp.color_ramp.elements[1].color = (1, 1, 1, 1)
    mul = nt.nodes.new("ShaderNodeMix"); mul.data_type = "RGBA"; mul.blend_type = "MULTIPLY"
    mul.inputs[0].default_value = 1.0
    em = nt.nodes.new("ShaderNodeEmission")
    nt.links.new(dif.outputs[0], s2r.inputs[0])
    nt.links.new(s2r.outputs[0], ramp.inputs[0])
    nt.links.new(attr.outputs[0], mul.inputs[6])
    nt.links.new(ramp.outputs[0], mul.inputs[7])
    nt.links.new(mul.outputs[2], em.inputs[0])
    nt.links.new(em.outputs[0], out.inputs[0])
    return m


def flat_obj(name, bm, col):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me); bm.free()
    n = sum(len(p.vertices) for p in me.polygons)
    attr = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
    attr.data.foreach_set("color_srgb", list(col) * n)
    for p in me.polygons:
        p.use_smooth = True
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def render(base, lid, hinge, kind):
    sc = bpy.context.scene
    for eng in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT", "BLENDER_WORKBENCH"):
        try:
            sc.render.engine = eng
            break
        except TypeError:
            continue
    sc.render.resolution_x, sc.render.resolution_y = 1100, 820
    sc.view_settings.view_transform = "Standard"
    mat = toon_material("Toon")
    world = bpy.data.worlds.new("W"); sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.55, 0.68, 0.80, 1)
    bmg = bmesh.new(); bmesh.ops.create_circle(bmg, cap_ends=True, radius=6, segments=48)
    ground = flat_obj("Ground", bmg, (0.42, 0.62, 0.30, 1))
    bmf = bmesh.new()                                     # 1.8 m stand-in figure for scale
    bmesh.ops.create_cone(bmf, cap_ends=True, segments=16, radius1=0.2, radius2=0.2, depth=1.45,
                          matrix=Matrix.Translation((0, 0, 0.725)))
    bmesh.ops.create_uvsphere(bmf, u_segments=16, v_segments=10, radius=0.16, matrix=Matrix.Translation((0, 0, 1.64)))
    fig = flat_obj("Figure", bmf, (0.62, 0.64, 0.68, 1))
    for o in (base, lid, ground, fig):
        o.data.materials.append(mat)
    sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))
    sun.data.energy = 3.0; sun.data.angle = math.radians(3)
    sun.rotation_euler = (math.radians(48), 0, math.radians(-35))
    sc.collection.objects.link(sun)
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); cam.data.lens = 50
    sc.collection.objects.link(cam); sc.camera = cam
    lid.location = hinge
    os.makedirs(os.path.join(OUT, "previews"), exist_ok=True)

    def shot(fname, campos, target, open_deg, show_fig):
        lid.rotation_euler = (0, -math.radians(open_deg), 0)
        fig.hide_render = not show_fig
        fig.location = (0.1, 1.15, 0)
        d = Vector(target) - Vector(campos)
        cam.location = campos
        cam.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = os.path.join(OUT, "previews", fname)
        bpy.ops.render.render(write_still=True)
        print("rendered", fname)

    shot("chest_%s_closed.png" % kind, (2.3, -1.55, 1.25), (0, 0, 0.33), 0, False)
    shot("chest_%s_open.png" % kind, (2.1, -1.2, 1.7), (0, 0, 0.38), 105, False)
    shot("chest_%s_scale.png" % kind, (3.6, -2.2, 1.6), (0, 0.5, 0.65), 0, True)


def main():
    global K, rng
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["basic"]
    kind = args[0]
    K = KINDS[kind]
    rng = random.Random(K["seed"])
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    os.makedirs(OUT, exist_ok=True)
    hinge = build_chest()
    top = K["H"] + 0.05 + K["LID"]
    tag = kind.capitalize()
    base = make_obj("SM_Chest_%s_Base" % tag, ACC["base"], (0, 0, 0), top)
    lid = make_obj("SM_Chest_%s_Lid" % tag, ACC["lid"], hinge, top)
    hx, hy = K["D"] / 2 + 0.03, K["W"] / 2 + 0.03            # simple collision for the closed chest
    bmc = bmesh.new()
    bmesh.ops.create_cube(bmc, size=1.0, matrix=Matrix.Translation((0, 0, top / 2)) @ Matrix.Diagonal((2 * hx, 2 * hy, top, 1)))
    mc = bpy.data.meshes.new("UCX"); bmc.to_mesh(mc); bmc.free()
    ucx = bpy.data.objects.new("UCX_SM_Chest_%s_Base" % tag, mc)
    bpy.context.scene.collection.objects.link(ucx)
    export([base, ucx], base.name)
    export([lid], lid.name)
    print("size %.2f x %.2f x %.2f m (W x D x H closed); lid hinge at %s m from the base pivot"
          % (K["W"] + 0.05, K["D"] + 0.07, top + 0.02, tuple(round(h, 3) for h in hinge)))
    if "render" in args:
        bpy.data.objects.remove(ucx, do_unlink=True)
        render(base, lid, hinge, kind)


main()
