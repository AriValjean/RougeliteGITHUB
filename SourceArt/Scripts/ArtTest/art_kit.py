"""Art test props: cosmic fantasy Forest look (stylized 3D), built in Blender and exported as FBX + textures.

Run inside Blender: import art_kit, then art_kit.build("rocks" | "cliff" | "tree" | "ribs" | "ground" | "grass" | "textures").
Out: SourceArt/Meshes/ArtTest/SM_*.fbx and SourceArt/Textures/ArtTest/T_*.png

Meters, Z up. Blender +Y becomes Unreal -Y.
Hard surfaces carry no UVs. Their paint comes from vertex colors, read by M_Env_Stylized:
  R = worn light edge   G = ambient occlusion (1 = open)   B = drawn crack line   A = random tone
Ground: R = path   G = occlusion   B = plant color patch (0 = A, 1 = B)   A = slope
Plants (M_Env_Foliage): R = root to tip   G = occlusion   B = patch / random tone   A = wind weight
"""
import math, os, random
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector, noise

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
OUT = os.path.join(ROOT, "SourceArt", "Meshes", "ArtTest")
TEX = os.path.join(ROOT, "SourceArt", "Textures", "ArtTest")


# ------------------------------------------------------------------ noise (numpy)
def _hash(ix, iy, iz, seed):
    h = (ix.astype(np.int64) * 374761393 + iy.astype(np.int64) * 668265263 + iz.astype(np.int64) * 2147483647 + seed * 1274126177) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    h = ((h ^ (h >> 16)) * 2246822519) & 0xFFFFFFFF
    return ((h ^ (h >> 13)) & 0xFFFFFF) / float(0xFFFFFF)


def vnoise(p, seed=0, period=None):
    """Smooth value noise 0..1 for an (N,3) array."""
    f = np.floor(p); t = p - f
    t = t * t * t * (t * (t * 6 - 15) + 10)
    i = f.astype(np.int64)
    r = 0.0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                c = i + np.array([dx, dy, dz])
                if period:
                    c = c % period
                w = (t[:, 0] if dx else 1 - t[:, 0]) * (t[:, 1] if dy else 1 - t[:, 1]) * (t[:, 2] if dz else 1 - t[:, 2])
                r = r + w * _hash(c[:, 0], c[:, 1], c[:, 2], seed)
    return r


def fbm(p, seed=0, octaves=4, period=None):
    a, s, tot, r = 1.0, 1, 0.0, 0.0
    for o in range(octaves):
        r = r + a * vnoise(p * s, seed + o * 17, period * s if period else None)
        tot += a; a *= 0.5; s *= 2
    return r / tot


def voronoi(p, seed=0, period=None):
    """F1, F2 distances and the cell's random value."""
    i = np.floor(p).astype(np.int64)
    f1 = np.full(len(p), 9.0); f2 = np.full(len(p), 9.0); cid = np.zeros(len(p))
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            for dz in (-1, 0, 1):
                c = i + np.array([dx, dy, dz]); k = c % period if period else c
                q = np.stack([_hash(k[:, 0], k[:, 1], k[:, 2], seed + n) for n in (1, 2, 3)], 1) + c
                d = np.linalg.norm(q - p, axis=1)
                near = d < f1
                f2 = np.where(near, f1, np.minimum(f2, d))
                cid = np.where(near, _hash(k[:, 0], k[:, 1], k[:, 2], seed + 4), cid)
                f1 = np.where(near, d, f1)
    return f1, f2, cid


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


# ------------------------------------------------------------------ mesh helpers
def clear():
    bpy.ops.object.select_all(action="SELECT"); bpy.ops.object.delete()
    for m in list(bpy.data.meshes):
        if not m.users: bpy.data.meshes.remove(m)


def new_obj(name, verts, faces, mats=("Surface",)):
    me = bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in verts], [], faces); me.update()
    ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob)
    for m in mats:
        me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
    return ob


def from_arrays(name, co, tris, mats, mat_idx=None):
    """Fast path for big triangle meshes."""
    me = bpy.data.meshes.new(name)
    me.vertices.add(len(co)); me.vertices.foreach_set("co", np.asarray(co, np.float32).ravel())
    n = len(tris)
    me.loops.add(n * 3); me.loops.foreach_set("vertex_index", np.asarray(tris, np.int32).ravel())
    me.polygons.add(n); me.polygons.foreach_set("loop_start", np.arange(0, n * 3, 3, dtype=np.int32))
    for m in mats:
        me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
    if mat_idx is not None:
        me.polygons.foreach_set("material_index", np.asarray(mat_idx, np.int32))
    me.update(calc_edges=True); me.validate()
    me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool))
    ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob)
    return ob


def active(ob):
    bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob


def join(obs, name):
    bpy.ops.object.select_all(action="DESELECT")
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active = obs[0]
    if len(obs) > 1: bpy.ops.object.join()
    obs[0].name = name; obs[0].data.name = name
    return obs[0]


def remesh(ob, voxel, it=4):
    active(ob)
    m = ob.modifiers.new("r", "REMESH"); m.mode = "VOXEL"; m.voxel_size = voxel; m.use_smooth_shade = True
    s = ob.modifiers.new("s", "SMOOTH"); s.factor = 0.5; s.iterations = it
    for x in ("r", "s"): bpy.ops.object.modifier_apply(modifier=x)


def coords(ob):
    a = np.empty(len(ob.data.vertices) * 3, np.float32); ob.data.vertices.foreach_get("co", a); return a.reshape(-1, 3).astype(np.float64)


def set_coords(ob, co):
    ob.data.vertices.foreach_set("co", co.astype(np.float32).ravel()); ob.data.update()


def normals(ob):
    a = np.empty(len(ob.data.vertices) * 3, np.float32); ob.data.vertices.foreach_get("normal", a); return a.reshape(-1, 3).astype(np.float64)


def edges(ob):
    a = np.empty(len(ob.data.edges) * 2, np.int32); ob.data.edges.foreach_get("vertices", a); return a.reshape(-1, 2)


def blur(v, e, n, it):
    cnt = np.bincount(e.ravel(), minlength=n).clip(1)
    for _ in range(it):
        if v.ndim == 1:
            v = 0.5 * v + 0.5 * (np.bincount(e[:, 0], v[e[:, 1]], n) + np.bincount(e[:, 1], v[e[:, 0]], n)) / cnt
        else:
            v = np.stack([blur(v[:, k], e, n, 1) for k in range(v.shape[1])], 1)
    return v


def edge_wear(ob, wide=6):
    """Convex edges, 0..1: how far a vertex stands out from its blurred surface."""
    co, no, e = coords(ob), normals(ob), edges(ob)
    b = blur(co, e, len(co), wide)
    d = ((co - b) * no).sum(1)
    d = d / (np.percentile(np.abs(d), 97) + 1e-9)
    return blur(np.clip(d, 0, 1.3), e, len(co), 1)


def bake_ao(ob, dist):
    """Occlusion to vertices with Cycles on the graphics card."""
    s = bpy.context.scene
    s.render.engine = "CYCLES"; s.cycles.device = "GPU"; s.cycles.samples = 64
    if not s.world: s.world = bpy.data.worlds.new("World")
    s.world.light_settings.distance = dist
    me = ob.data
    at = me.color_attributes.get("AO") or me.color_attributes.new("AO", "FLOAT_COLOR", "POINT")
    me.color_attributes.active_color = at
    active(ob)
    bpy.ops.object.bake(type="AO", target="VERTEX_COLORS")
    a = np.empty(len(me.vertices) * 4, np.float32); me.color_attributes["AO"].data.foreach_get("color", a)
    me.color_attributes.remove(me.color_attributes["AO"])
    return a.reshape(-1, 4)[:, 0].astype(np.float64)


def paint(ob, r, g, b, a):
    me = ob.data
    for c in list(me.color_attributes): me.color_attributes.remove(c)
    at = me.color_attributes.new("Col", "FLOAT_COLOR", "POINT")
    col = np.stack([np.broadcast_to(np.asarray(x, np.float64), (len(me.vertices),)) for x in (r, g, b, a)], 1)
    at.data.foreach_set("color", np.clip(col, 0, 1).astype(np.float32).ravel())
    me.color_attributes.active_color = at; me.color_attributes.render_color_index = 0


def export(ob, name=None):
    active(ob); name = name or ob.name
    if not ob.data.uv_layers: ob.data.uv_layers.new(name="UVMap")
    os.makedirs(OUT, exist_ok=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, apply_unit_scale=True, mesh_smooth_type="FACE",
                             colors_type="LINEAR", add_leaf_bones=False, bake_anim=False, use_mesh_modifiers=False, object_types={"MESH"})
    return "%s %d verts %d tris" % (name, len(ob.data.vertices), sum(len(p.vertices) - 2 for p in ob.data.polygons))


# ------------------------------------------------------------------ rocks: cut from planes, like chiselled stone
def boulder(rng, size, cuts, at=(0, 0, 0), upright=0.0, lo=0.62, hi=0.93, tilt=.16):
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=2.0)
    for c in range(cuts):
        n = Vector((rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1) * (1 - upright))).normalized()
        if c < 3: n = Vector((rng.uniform(-.8, .8), rng.uniform(-.8, .8), 1)).normalized()       # break up the flat top
        d = rng.uniform(lo, hi) * (abs(n.x) + abs(n.y) + abs(n.z)) ** 0.5
        bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=n * d, plane_no=n, clear_outer=True)
        h = bmesh.ops.convex_hull(bm, input=bm.verts[:])
        kill = [g for g in h["geom_interior"] + h["geom_unused"] if isinstance(g, bmesh.types.BMVert)]
        if kill: bmesh.ops.delete(bm, geom=list(set(kill)), context="VERTS")
    rot = Matrix.Rotation(rng.uniform(0, 6.28), 4, "Z") @ Matrix.Rotation(rng.uniform(-tilt, tilt), 4, "X") @ Matrix.Rotation(rng.uniform(-tilt, tilt), 4, "Y")
    bm.transform(Matrix.Translation(Vector(at)) @ rot @ Matrix.Diagonal((*[s / 2 for s in size], 1)))
    bmesh.ops.dissolve_limit(bm, angle_limit=0.05, verts=bm.verts, edges=bm.edges)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new("b"); bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new("b", me); bpy.context.collection.objects.link(ob)
    me.materials.append(bpy.data.materials.get("Surface") or bpy.data.materials.new("Surface"))
    return ob


def finish_stone(ob, name, voxel, seed, chip=0.03, chip_size=0.5, crack=0.05, crack_size=1.4, soft=5, ao=1.5, squash=(1, 1, 1)):
    """Remesh, chip the surface, draw a few cracks, paint the masks."""
    remesh(ob, voxel, soft)
    co, no = coords(ob), normals(ob)
    f1, f2, cid = voronoi(co / chip_size + 40 + 0.35 * fbm(co / chip_size + 7, seed, 2)[:, None], seed)
    disp = (cid - 0.5) * chip * smooth(0.0, 0.18, f2 - f1)
    warp = np.stack([fbm(co / crack_size * 1.7 + 11 * k, seed + k, 3) for k in range(3)], 1) - 0.5
    g1, g2, _ = voronoi((co / crack_size * np.array(squash)) + 60 + warp * 0.45, seed + 9)
    keep = smooth(0.46, 0.62, fbm(co / (crack_size * 1.6) + 90, seed + 5, 2))        # cracks fade in and out like pen strokes
    line = (1 - smooth(0.0, 1.6 * voxel / crack_size + 0.012, g2 - g1)) * keep
    disp = disp - line * crack
    set_coords(ob, co + no * disp[:, None])
    co = coords(ob); e = edges(ob)
    wear = edge_wear(ob) * (0.55 + 0.6 * fbm(co * 1.3 + 5, seed + 3, 2))
    tone = 0.65 * fbm(co / (chip_size * 4) + 20, seed + 6, 2) + 0.35 * cid
    occ = bake_ao(ob, ao)
    paint(ob, smooth(0.35, 1.0, wear), blur(occ, e, len(co), 2), blur(line, e, len(co), 1), tone)
    active(ob); bpy.ops.object.shade_smooth()
    ob.name = name; ob.data.name = name
    return ob


def build_rocks():
    res = []
    for name, seed, parts in (
        ("SM_Forest_Rock_A", 3, [((2.6, 2.0, 1.9), (0, 0, .55)), ((1.5, 1.3, 1.0), (1.2, .7, .2)), ((1.0, .9, .6), (-1.2, .8, .1))]),
        ("SM_Forest_Rock_B", 11, [((1.9, 1.6, 2.9), (0, 0, 1.0)), ((1.6, 1.3, 1.5), (.8, -.6, .4))]),
        ("SM_Forest_Rock_C", 23, [((1.3, 1.0, .75), (0, 0, .2)), ((.6, .5, .4), (.75, .35, .08))]),
    ):
        clear(); rng = random.Random(seed)
        ob = join([boulder(rng, s, 13, p) for s, p in parts], name)
        res.append(export(finish_stone(ob, name, 0.024 if name[-1] != "C" else 0.013, seed, crack=0.022, crack_size=1.25, chip_size=.6, chip=.017)))
    return res


def build_cliff():
    res = []
    for name, seed, n, H in (("SM_Forest_Cliff_A", 5, 11, 9.0), ("SM_Forest_Cliff_B", 31, 8, 6.0)):
        clear(); rng = random.Random(seed); obs = []
        for i in range(n):                                                         # tall slabs side by side, steps in height
            x = (i / (n - 1) - .5) * (13 if n > 9 else 9)
            h = H * (0.62 + .38 * math.cos((i / (n - 1) - .5) * 2.4)) * rng.uniform(.82, 1.08)
            obs.append(boulder(rng, (rng.uniform(2.6, 3.8), rng.uniform(2.6, 3.8), h * 1.05), 12, (x + rng.uniform(-.4, .4), rng.uniform(-.7, .9), h * .42), upright=.55, lo=.7, hi=.98))
            if rng.random() < .75:
                k = h * rng.uniform(.28, .5)
                obs.append(boulder(rng, (rng.uniform(1.6, 2.6), rng.uniform(1.5, 2.2), k * 1.1), 11, (x + rng.uniform(-.8, .8), -1.9 + rng.uniform(-.5, .3), k * .38), upright=.4))
        ob = join(obs, name)
        res.append(export(finish_stone(ob, name, 0.062, seed, chip=.075, chip_size=1.6, crack=.07, crack_size=3.0, soft=3, ao=4, squash=(1, 1, .5))))
    return res


# ------------------------------------------------------------------ tubes: trunk, roots, branches, ribs
def tube(pts, rad, seg=14, ridges=0, amp=0.0, twist=0.0, phase=0.0, flat=1.0):
    pts = [Vector(p) for p in pts]; V, F = [], []
    up = Vector((0, 0, 1)); prev = None
    for i, p in enumerate(pts):
        t = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
        if prev is None: x = t.orthogonal().normalized()
        else: x = (prev - t * prev.dot(t)).normalized()
        prev = x; y = t.cross(x)
        for s in range(seg):
            a = s / seg * math.tau; r = rad[i] * (1 + amp * math.cos(ridges * a + phase + twist * i))
            V.append(p + x * math.cos(a) * r + y * math.sin(a) * r * flat)
    for i in range(len(pts) - 1):
        for s in range(seg):
            a, b = i * seg + s, i * seg + (s + 1) % seg
            F.append((a, b, b + seg, a + seg))
    F.append(tuple(range(seg - 1, -1, -1))); F.append(tuple(range((len(pts) - 1) * seg, len(pts) * seg)))
    return new_obj("t", V, F)


def curve(ctrl, n):
    """Catmull-Rom through control points."""
    c = [Vector(p) for p in ctrl]; c = [c[0] * 2 - c[1]] + c + [c[-1] * 2 - c[-2]]; out = []
    for k in range(n):
        u = k / (n - 1) * (len(c) - 3); i = min(int(u), len(c) - 4); t = u - i
        a, b, d, e = c[i:i + 4]
        out.append(.5 * ((2 * b) + (d - a) * t + (2 * a - 5 * b + 4 * d - e) * t * t + (3 * b - a - 3 * d + e) * t ** 3))
    return out


def leaf_cloud(rng, blobs, per_m2, size):
    """Real leaf shapes (no cut-out texture), shaded like one soft cloud: normals come from the cloud, not the leaf."""
    co, tri, nor, col = [], [], [], []
    zlo = min(c[2] - r[2] for c, r in blobs); zhi = max(c[2] + r[2] for c, r in blobs)
    for c, r in blobs:
        c, r = np.array(c), np.array(r)
        n = int(per_m2 * 4 * math.pi * ((r[0] * r[1]) ** 1.6 / 3 + 2 * (r[0] * r[2]) ** 1.6 / 3) ** (1 / 1.6))
        d = rng.normal(size=(n, 3)); d /= np.linalg.norm(d, axis=1)[:, None]
        d[:, 2] = np.where((d[:, 2] < -.25) & (rng.random(n) < .6), -d[:, 2], d[:, 2])      # fewer leaves underneath
        sh = rng.uniform(.62, 1.04, n) ** .6
        lump = 1 + .22 * (fbm(d * 2.6 + c + 50, 3, 2) - .5) * 2
        p = c + d * r * (sh * lump)[:, None]
        sn = d / r; sn /= np.linalg.norm(sn, axis=1)[:, None]
        ln = sn + rng.normal(size=(n, 3)) * .55; ln /= np.linalg.norm(ln, axis=1)[:, None]
        tip = np.cross(ln, rng.normal(size=(n, 3))); tip /= np.linalg.norm(tip, axis=1)[:, None]
        tip = tip * .8 + sn * .5 + np.array([0, 0, -.35]); tip /= np.linalg.norm(tip, axis=1)[:, None]
        side = np.cross(tip, ln); side /= np.linalg.norm(side, axis=1)[:, None]
        s = size * rng.uniform(.7, 1.35, n)[:, None]
        base = len(co) and sum(len(x) for x in co)
        q = np.stack([p - tip * s * .5, p + side * s * .30 - ln * s * .06, p + tip * s * .62, p - side * s * .30 - ln * s * .06], 1)
        co.append(q.reshape(-1, 3)); b = base + np.arange(n) * 4
        tri.append(np.concatenate([np.stack([b, b + 1, b + 2], 1), np.stack([b, b + 2, b + 3], 1)]))
        mix = sn * .86 + ln * .22; mix /= np.linalg.norm(mix, axis=1)[:, None]
        nor.append(np.repeat(mix, 4, 0))
        h = (p[:, 2] - zlo) / (zhi - zlo) * .45 + (d[:, 2] * .5 + .5) * .55
        occ = smooth(.55, 1.0, sh * lump) * .6 + .4 * smooth(-.6, .5, d[:, 2])
        k = np.stack([h, occ, rng.random(n), np.full(n, .6)], 1); k = np.repeat(k, 4, 0); k[2::4, 3] = 1
        col.append(k)
    return tuple(np.concatenate(x) for x in (co, tri, nor, col))


def build_tree():
    res = []
    for name, seed, H, lean in (("SM_Forest_Tree_A", 4, 7.6, 1.0), ("SM_Forest_Tree_B", 19, 5.6, -.8)):
        clear(); rng = random.Random(seed); npr = np.random.default_rng(seed); k = H / 7.6
        spine = curve([(0, 0, -.4), (.1 * lean, .05, .9 * k), (.55 * lean, .25, 2.6 * k), (.15 * lean, .5, 4.4 * k), (.6 * lean, .35, 6.0 * k)], 40)
        obs = [tube(spine, [(.62 * (1 - i / 39) ** 1.25 + .17 + .5 * math.exp(-i / 3.2)) * k ** .6 for i in range(40)], 30, 6, .13, .10)]
        for r in range(8):                                                         # roots that grip the ground
            a = r / 8 * math.tau + rng.uniform(-.25, .25); L = rng.uniform(1.5, 2.7) * k; w = rng.uniform(-.5, .5)
            f = lambda d, z, da=0: (math.cos(a + da) * d, math.sin(a + da) * d, z)
            p = curve([f(.1, 1.1 * k), f(.5 * k, .55 * k), f(L * .55, .16, w * .4), f(L * .85, .05, w), f(L * 1.1, -.35, w * 1.2)], 18)
            obs.append(tube(p, [(.27 * (1 - i / 17) + .05) * k ** .5 for i in range(18)], 12, 3, .12, .2, flat=1.25))
        blobs = []; top = spine[-1]
        blobs.append((tuple(top + Vector((0, 0, .75 * k))), (1.9 * k, 1.9 * k, .85 * k)))
        for b in range(8):                                                         # layered, flat cloud pads
            i = 17 + int(b * 2.6); s = spine[i]; a = b * 2.399 + rng.uniform(-.3, .3); L = rng.uniform(1.6, 2.7) * k * (1.15 - b * .05)
            e = s + Vector((math.cos(a) * L, math.sin(a) * L, (.7 + rng.uniform(0, .7)) * k))
            m = (s + e) / 2 + Vector((0, 0, -.18 * k)); c = curve([s, m, e], 14)
            obs.append(tube(c, [(.17 * (1 - j / 13) + .035) * k ** .5 for j in range(14)], 10, 3, .1, .2))
            R = rng.uniform(1.05, 1.65) * k; blobs.append((tuple(e + Vector((0, 0, .25 * k))), (R, R * rng.uniform(.85, 1.1), R * .46)))
        t = join(obs, "trunk"); remesh(t, .026, 3)
        co, no = coords(t), normals(t); ang = np.arctan2(co[:, 1], co[:, 0])
        grain = fbm(np.stack([np.cos(ang) * 3.2 + co[:, 2] * .5, np.sin(ang) * 3.2, co[:, 2] * .55], 1) * 1.7 + 30, seed, 3)
        groove = 1 - smooth(0, .10, np.abs(grain - .5))
        set_coords(t, co - no * (groove * .022)[:, None])
        e = edges(t); wear = edge_wear(t, 5); occ = bake_ao(t, 1.2)
        T = (coords(t), smooth(.3, 1, wear), blur(occ, e, len(co), 2), blur(groove, e, len(co), 1) * .8, fbm(co * .8 + 9, seed, 2))
        t.data.calc_loop_triangles(); tt = np.empty(len(t.data.loop_triangles) * 3, np.int32); t.data.loop_triangles.foreach_get("vertices", tt)
        tt = tt.reshape(-1, 3); tn = normals(t)
        lc, lt, ln, lk = leaf_cloud(npr, blobs, 135, .235 * k ** .4)
        ob = from_arrays(name, np.concatenate([T[0], lc]), np.concatenate([tt, lt + len(co)]), ("Trunk", "Leaves"), np.r_[np.zeros(len(tt), int), np.ones(len(lt), int)])
        K = np.concatenate([np.stack(T[1:], 1), lk]); paint(ob, *K.T)
        ob.data.normals_split_custom_set_from_vertices(np.concatenate([tn, ln]).astype(np.float32))
        bpy.data.objects.remove(t)
        res.append(export(ob))
    return res


# ------------------------------------------------------------------ giant ribs over the path
def build_ribs():
    clear(); rng = random.Random(8); obs = []; N = 9; L = 19.0
    sp = lambda u: Vector(((u - .5) * L, .5 * math.sin(u * 3), 6.3 + 1.5 * math.sin(math.pi * (.15 + .75 * u)) - 1.3 * u))
    for i in range(N * 2 - 1):                                                     # vertebrae
        u = i / (N * 2 - 2); c = sp(u); s = (1.15 - .35 * abs(u - .45)) * .62
        obs.append(tube([c + Vector((-.52, 0, 0)), c + Vector((-.44, 0, .02)), c + Vector((-.1, 0, 0)), c + Vector((.2, 0, 0)), c + Vector((.44, 0, .02)), c + Vector((.52, 0, 0))],
                        [s * .75, s, s * .74, s * .74, s, s * .75], 16))
        if i % 2 == 0:
            h = 1.15 + .9 * math.sin(math.pi * min(u * 1.2, 1))
            obs.append(tube(curve([c, c + Vector((-.15, 0, h * .55)), c + Vector((-.65, 0, h))], 8), [.42, .36, .31, .27, .23, .19, .14, .07], 10, flat=.55))
    for i in range(N):
        u = i / (N - 1); c = sp(u); w = (4.6 + 1.5 * math.sin(math.pi * (.1 + .8 * u))) * (1 - .18 * u)
        for sd in (-1, 1):
            broken = (i, sd) in ((2, 1), (6, -1), (8, 1)); q = rng.uniform(-.35, .35); z = c.z
            ctrl = [c, c + Vector((.1, sd * w * .42, .42)), Vector((c.x + .3 + q * .3, c.y + sd * w * .93, z * .66)), Vector((c.x + .55 + q, c.y + sd * w * 1.0, z * .28)), Vector((c.x + .7 + q, c.y + sd * w * .74, -.9))]
            p = curve(ctrl, 34); r = [(.36 + .13 * math.sin(math.pi * k / 33) - .16 * (k / 33) ** 2 + .16 * math.exp(-k / 2)) for k in range(34)]
            if broken: p = p[:rng.choice([15, 18])]; r = r[:len(p)]; r[-1] *= .5
            obs.append(tube(p, r, 16, 2, .10, .02, flat=.74))
    ob = join(obs, "SM_Forest_GiantRibs_A")
    finish_stone(ob, "SM_Forest_GiantRibs_A", .045, 8, chip=.035, chip_size=.9, crack=.035, crack_size=1.7, soft=5, ao=1.6)
    return [export(ob)]


# ------------------------------------------------------------------ the ground of the test scene
HALF = 46.0


def path_y(x): return 2.6 * np.sin(x * .105) + .9 * np.sin(x * .23 + 1)


def height(x, y):
    p = np.stack([x, y, np.zeros_like(x)], 1); d = np.abs(y - path_y(x))
    side = smooth(9, 27, d + 5 * (fbm(p * .07 + 9, 2, 3) - .5))
    h = side * (4.2 + 4.5 * fbm(p * .05 + 31, 4, 3)) + .55 * (fbm(p * .16 + 3, 6, 3) - .5) * smooth(1.5, 6, d)
    h = h + 3.2 * smooth(17, 44, x) + smooth(33, 46, np.abs(y)) * 3.5                # the path climbs toward the far end
    h = h - .10 * (1 - smooth(1.2, 2.4, d))
    return h


def path_mask(x, y):
    p = np.stack([x, y, np.zeros_like(x)], 1)
    d = np.abs(y - path_y(x)) + 1.1 * (fbm(p * .55 + 70, 12, 3) - .5)
    return 1 - smooth(1.55, 2.05, d)


def patch(x, y):
    p = np.stack([x, y, np.zeros_like(x)], 1)
    return smooth(.47, .55, fbm(p * .13 + 15, 21, 4))


def stones(rng):
    """Flagstones: Voronoi cells along the path, shrunk and bevelled."""
    pts = []; tries = 0
    while tries < 26000:
        tries += 1; x = rng.uniform(-HALF + 2, HALF - 2); y = float(path_y(np.array([x]))[0]) + rng.uniform(-2.5, 2.5)
        if all((x - a) ** 2 + (y - b) ** 2 > .72 ** 2 for a, b in pts[-400:]) and all((x - a) ** 2 + (y - b) ** 2 > .72 ** 2 for a, b in pts): pts.append((x, y))
    P = np.array(pts); d = np.abs(P[:, 1] - path_y(P[:, 0])); obs = []
    for i, (px, py) in enumerate(pts):
        if d[i] > 1.55 or rng.random() < .10: continue
        poly = [(px + 1.1 * math.cos(a * math.tau / 24), py + 1.1 * math.sin(a * math.tau / 24)) for a in range(24)]
        near = np.where((np.abs(P - P[i]) < 2.4).all(1))[0]
        for j in near:
            if j == i: continue
            mx, my = (P[i] + P[j]) / 2; nx, ny = P[j] - P[i]; out = []
            for a in range(len(poly)):
                A, B = poly[a], poly[(a + 1) % len(poly)]
                da = (A[0] - mx) * nx + (A[1] - my) * ny; db = (B[0] - mx) * nx + (B[1] - my) * ny
                if da <= 0: out.append(A)
                if da * db < 0: t = da / (da - db); out.append((A[0] + (B[0] - A[0]) * t, A[1] + (B[1] - A[1]) * t))
            poly = out
            if len(poly) < 3: break
        if len(poly) < 3: continue
        cx, cy = np.mean(poly, 0); g = .90; z = float(height(np.array([cx]), np.array([cy]))[0])
        tx, ty = rng.uniform(-.035, .035), rng.uniform(-.035, .035); V = []
        for s, dz in ((g, -.16), (g, .035), (g * .90, .075)):
            V += [(cx + (a - cx) * s, cy + (b - cy) * s, z + dz + (tx * (a - cx) + ty * (b - cy))) for a, b in poly]
        n = len(poly); F = [tuple(range(2 * n, 3 * n))]
        for r in range(2): F += [(r * n + a, r * n + (a + 1) % n, (r + 1) * n + (a + 1) % n, (r + 1) * n + a) for a in range(n)]
        obs.append((V, F, rng.random()))
    return obs


def build_ground():
    clear(); n = 420; g = np.linspace(-HALF, HALF, n); X, Y = np.meshgrid(g, g); x, y = X.ravel(), Y.ravel(); z = height(x, y)
    i = np.arange(n * n).reshape(n, n); a, b, c, d = (k.ravel() for k in (i[:-1, :-1], i[:-1, 1:], i[1:, 1:], i[1:, :-1]))
    ob = from_arrays("SM_ArtTest_Ground", np.stack([x, y, z], 1), np.concatenate([np.stack([a, b, c], 1), np.stack([a, c, d], 1)]), ("Ground",))
    no = normals(ob); paint(ob, path_mask(x, y), 1, patch(x, y), smooth(.28, .5, 1 - no[:, 2])); res = [export(ob)]
    clear(); rng = random.Random(2); V, F, tone = [], [], []
    for v, f, t in stones(rng):
        o = len(V); V += v; F += [tuple(q + o for q in k) for k in f]; tone += [t] * len(v)
    ob = new_obj("SM_ArtTest_PathStones", V, F)
    active(ob); m = ob.modifiers.new("b", "BEVEL"); m.width = .022; m.segments = 2; m.limit_method = "ANGLE"; bpy.ops.object.modifier_apply(modifier="b")
    m = ob.modifiers.new("t", "TRIANGULATE"); bpy.ops.object.modifier_apply(modifier="t")
    for _ in range(2):
        bm = bmesh.new(); bm.from_mesh(ob.data); bmesh.ops.subdivide_edges(bm, edges=[e for e in bm.edges if e.calc_length() > .12], cuts=1, use_grid_fill=True); bm.to_mesh(ob.data); bm.free()
    co, no = coords(ob), normals(ob); set_coords(ob, co + np.array([0, 0, 1]) * ((fbm(co * 5, 3, 3) - .5) * .022)[:, None])
    k, _, cid = voronoi(np.floor(co / .02) * .02 / .72 * np.array([1, 1, 0]) + 9, 4)
    ex = np.clip((co[:, 2] - height(co[:, 0], co[:, 1]) - .02) / .05, 0, 1)
    paint(ob, smooth(.25, .9, edge_wear(ob, 3)) * .8, .35 + .65 * ex, 0, fbm(co * .9 + 4, 8, 2)); active(ob); bpy.ops.object.shade_smooth_by_angle(angle=.6)
    res.append(export(ob)); return res


# ------------------------------------------------------------------ grass and flowers
def blades(rng, x, y, z, h, w, pt, tilt=(0, 0)):
    n = len(x); a = rng.uniform(0, math.tau, n); fx, fy = np.cos(a), np.sin(a); bend = rng.uniform(.15, .75, n) * h
    co = np.empty((n, 7, 3)); col = np.empty((n, 7, 4)); tone = rng.random(n)
    for k, (t, ww) in enumerate(((0, 1), (.36, .92), (.72, .6))):
        for s, sg in enumerate((-1, 1)):
            q = k * 2 + s
            co[:, q, 0] = x + fx * bend * t * t - fy * w * ww * .5 * sg; co[:, q, 1] = y + fy * bend * t * t + fx * w * ww * .5 * sg; co[:, q, 2] = z + h * t - .03
            col[:, q] = np.stack([np.full(n, t), np.full(n, .25 + .75 * t), pt * .8 + tone * .2, np.full(n, t * t)], 1)
    co[:, 6] = np.stack([x + fx * bend, y + fy * bend, z + h], 1); col[:, 6] = np.stack([np.ones(n), np.ones(n), pt * .8 + tone * .2, np.ones(n)], 1)
    b = np.arange(n)[:, None] * 7; f = np.array([[0, 1, 3], [0, 3, 2], [2, 3, 5], [2, 5, 4], [4, 5, 6]])
    tri = (b[:, None, :] + f[None]).reshape(-1, 3)
    nor = np.stack([-fx * .18, -fy * .18, np.ones(n)], 1); nor /= np.linalg.norm(nor, axis=1)[:, None]
    return co.reshape(-1, 3), tri, np.repeat(nor, 7, 0), col.reshape(-1, 4)


def foliage_obj(name, parts, mats, idx):
    co, tri, nor, col, mi, o = [], [], [], [], [], 0
    for (c, t, n, k), m in zip(parts, idx):
        co.append(c); tri.append(t + o); nor.append(n); col.append(k); mi.append(np.full(len(t), m)); o += len(c)
    co, tri, nor, col, mi = map(np.concatenate, (co, tri, nor, col, mi))
    ob = from_arrays(name, co, tri, mats, mi); paint(ob, *col.T); ob.data.normals_split_custom_set_from_vertices(nor.astype(np.float32)); return ob


def flowers(rng, x, y, z, s):
    """Eight-pointed star flowers, a small nod to the starseed logo."""
    n = len(x); co, col = [], []; tri = []; h = rng.uniform(.28, .6, n) * s / .11; tx, ty = rng.uniform(-.35, .35, (2, n))
    o = 0; ang = np.arange(16) / 16 * math.tau
    for i in range(n):
        c = np.array([x[i], y[i], z[i] + h[i]]); r = np.where(np.arange(16) % 4 == 0, 1.0, np.where(np.arange(16) % 2 == 0, .66, .24)) * s[i]
        ring = np.stack([np.cos(ang) * r, np.sin(ang) * r, np.cos(ang) * r * tx[i] + np.sin(ang) * r * ty[i] + r * .25], 1) + c
        co.append(np.vstack([c, ring])); k = np.zeros((17, 4)); k[:, 0] = np.r_[0, np.minimum(r / s[i], 1)]; k[:, 1] = 1; k[:, 2] = rng.random(); k[:, 3] = .8; col.append(k)
        tri.append(np.array([[o, o + 1 + j, o + 1 + (j + 1) % 16] for j in range(16)])); o += 17
    co = np.concatenate(co); nor = np.tile([0, 0, 1.0], (len(co), 1))
    st = blades(rng, x, y, z, h + .01, np.full(n, .018), np.ones(n)); st[0][6::7, :2] = np.stack([x, y], 1)
    return (co, np.concatenate(tri), nor, np.concatenate(col)), st


def build_grass():
    res = []; rng = np.random.default_rng(6)
    clear(); n = 130; r = .42 * np.sqrt(rng.random(n)); a = rng.uniform(0, math.tau, n); x, y = r * np.cos(a), r * np.sin(a)
    ob = foliage_obj("SM_Forest_GrassClump_A", [blades(rng, x, y, np.zeros(n), rng.uniform(.28, .62, n) * (1.15 - r), rng.uniform(.03, .05, n), np.zeros(n))], ("Grass",), [0]); res.append(export(ob))
    N = 950000; x, y = rng.uniform(-HALF, HALF, (2, N)); d = np.hypot(x * .8, y)
    dens = np.where(d < 17, 1, .32) * (1 - path_mask(x, y)); p = np.stack([x, y, np.zeros(N)], 1); clump = fbm(p * .9 + 3, 5, 2)
    e = .15; slope = np.hypot(height(x + e, y) - height(x - e, y), height(x, y + e) - height(x, y - e)) / (2 * e)
    ok = (rng.random(N) < dens * smooth(.02, .30, clump)) & (slope < .95); x, y, d, clump = x[ok], y[ok], d[ok], clump[ok]; z = height(x, y); pt = patch(x, y); n = len(x)
    near = 1 - smooth(1.5, 3.2, np.abs(y - path_y(x))); far = smooth(15, 24, d)
    h = rng.uniform(.17, .36, n) * (.65 + clump * .8) * (1 - .45 * near) * (1 + .5 * far); w = rng.uniform(.036, .060, n) * (1 + 1.0 * far)
    for q, m in enumerate(((x < 0) & (y < 0), (x < 0) & (y >= 0), (x >= 0) & (y < 0), (x >= 0) & (y >= 0))):
        clear(); parts = [blades(rng, x[m], y[m], z[m], h[m], w[m], pt[m])]
        fm = np.where(m & (np.abs(y - path_y(x)) > 1.9) & (d < 26) & (fbm(np.stack([x, y, x * 0], 1) * .35 + 80, 33, 2) > .56))[0]
        fm = rng.choice(fm, min(260, len(fm)), replace=False); fl, st = flowers(rng, x[fm], y[fm], z[fm], rng.uniform(.07, .13, len(fm)))
        ob = foliage_obj("SM_ArtTest_Meadow_%d" % q, parts + [st, fl], ("Grass", "Flower"), [0, 0, 1]); res.append(export(ob))
    return res


# ------------------------------------------------------------------ tiling paint texture
def build_textures():
    n = 1024; os.makedirs(TEX, exist_ok=True); g = (np.arange(n) + .5) / n; X, Y = np.meshgrid(g, g); p = np.stack([X.ravel(), Y.ravel(), np.zeros(n * n)], 1)
    w = np.stack([fbm(p * 4 + [0, 0, k * 3.5], 5 + k, 3, 4) for k in range(2)] + [np.zeros(n * n)], 1) - np.array([.5, .5, 0])
    _, _, c1 = voronoi(p * np.array([7, 7, 0]) + w * 1.5 + [0, 0, .5], 3, 7); _, _, c2 = voronoi(p * np.array([17, 17, 0]) + w * 2.0 + [0, 0, .5], 8, 17)
    R = .5 * c1 + .3 * c2 + .2 * fbm(p * 5, 9, 4, 5)                                   # flat patches of tone, like gouache
    G = fbm(np.stack([p[:, 0] * 6 + w[:, 0], p[:, 1] * 48 + w[:, 1] * 6, p[:, 2]], 1), 14, 2, None); G = .5 + (G - .5) * 1.4     # strokes
    f1, f2, _ = voronoi(p * np.array([5, 5, 0]) + w * 1.1 + [0, 0, .5], 12, 5); B = (1 - smooth(.0, .05, f2 - f1)) * smooth(.45, .6, fbm(p * 6, 22, 2, 6))
    # blend the stroke channel over its seam
    G2 = G.reshape(n, n); f = smooth(0, .12, g); G2 = G2 * f[:, None] + np.roll(G2, n // 2, 0) * (1 - f[:, None]); G2 = G2 * f[None] + np.roll(G2, n // 2, 1) * (1 - f[None])
    px = np.stack([np.clip(R, 0, 1), np.clip(G2.ravel(), 0, 1), np.clip(B, 0, 1), np.ones(n * n)], 1).astype(np.float32)
    im = bpy.data.images.new("T_Stylized_Paint", n, n, alpha=False); im.colorspace_settings.name = "Non-Color"; im.pixels.foreach_set(px.ravel())
    im.filepath_raw = os.path.join(TEX, "T_Stylized_Paint.png"); im.file_format = "PNG"; im.save(); return ["T_Stylized_Paint"]


def build(what): return {"rocks": build_rocks, "cliff": build_cliff, "tree": build_tree, "ribs": build_ribs, "ground": build_ground, "grass": build_grass, "textures": build_textures}[what]()
