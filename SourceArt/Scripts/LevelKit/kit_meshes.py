"""LevelKit meshes: builds every standard room mesh in Blender and exports FBX. Imported by build.py inside Blender.

Everything is modelled in Unreal coordinates (meters, +X forward, +Y right, Z up) and placed at 0, 0, 0 in the level.
Blender is right-handed, so export() mirrors Y and reverses the winding. Colors are vertex colors exported as LINEAR
(sRGB looks pale in Unreal), shown by M_Blockout_VertexColor. Never add two-sided copies of visible faces: that
material shows both sides and doubled faces z-fight.

Room-specific meshes (landmarks) live in the room file as extra_meshes(K), which gets this module as K and can use
MB, export, g1, sdp1, rng, C, mixc, sm, n3, rock_chunk and the room data in K.R / K.G.
"""
import json, math, os, random
import numpy as np
import bpy
from mathutils import Vector, noise

import kit_ground as KG

R = None        # room file module
G = None        # kit_ground.Ground
OUT = None
WALLS = None
HGRID = None
rng = random.Random(7)


def init(cfg, ground):
    global R, G, OUT, WALLS, HGRID, rng
    R, G = cfg, ground
    OUT = os.path.join(KG.ROOT, "SourceArt", "Meshes", cfg.PREFIX)
    os.makedirs(OUT, exist_ok=True)
    wpath = os.path.join(KG.saved_dir(), cfg.MAP + "_walls.json")
    if not os.path.exists(wpath):
        raise SystemExit("run the ground step first (no %s)" % wpath)
    WALLS = [tuple(q) for q in json.load(open(wpath))["walls"]]
    rng = random.Random(KG.opt(cfg, "MESH_SEED", 7))
    C.update({k: hexc(v) for k, v in KG.opt(cfg, "MESH_COLORS", {}).items()})   # room palette overrides
    # the imported Landscape is the 1 m heightmap; sample it bilinearly so meshes sit on the real ground
    lin = np.linspace(-KG.HALF, KG.HALF, KG.N_HM)
    GX, GY = np.meshgrid(lin, lin)
    HGRID = G.height(GX, GY)


def ground(x, y):
    fx = np.clip((np.asarray(x, float) + KG.HALF), 0, 2 * KG.HALF - 1e-6)
    fy = np.clip((np.asarray(y, float) + KG.HALF), 0, 2 * KG.HALF - 1e-6)
    i = np.floor(fx).astype(int); j = np.floor(fy).astype(int)
    u = fx - i; v = fy - j
    h = HGRID
    return (h[j, i] * (1 - u) * (1 - v) + h[j, i + 1] * u * (1 - v) + h[j + 1, i] * (1 - u) * v + h[j + 1, i + 1] * u * v)


def g1(x, y):
    return float(ground(np.array([x]), np.array([y]))[0])


def sdp1(x, y):
    return float(G.sd_playable(np.array([float(x)]), np.array([float(y)]))[0])


def hexc(s):
    return np.array([int(s[i:i + 2], 16) / 255 for i in (1, 3, 5)])


def n3(x, y, z):
    return noise.noise(Vector((x, y, z)))


def sm(e0, e1, x):
    t = min(max((x - e0) / (e1 - e0), 0.0), 1.0)
    return t * t * (3 - 2 * t)


def mixc(a, b, t):
    return a * (1 - t) + b * t


def doors():
    return {k: dict(p=tuple(d["p"]), yaw=d["yaw"], style=d.get("style", "stone")) for k, d in R.DOORS.items()}


def stream_pts(s):
    """Stream centerline as stored in layout data (rounded to mm, like the original pipeline)."""
    return s["P"].round(3)


# ------------------------------------------------------------------ mesh builder
class MB:
    """Collects vertices, faces and per-vertex colors in Unreal coordinates."""
    def __init__(self):
        self.v, self.f, self.c = [], [], []

    def add(self, verts, faces, cols, mode="out"):
        """mode: out = closed piece, faces turned outward; up = surface, faces turned up;
        both = two-sided (only for hidden meshes); None = keep the winding as given."""
        o = len(self.v)
        V = np.array(verts, float)
        faces = [tuple(f) for f in faces]
        if mode in ("out", "up") and faces:
            acc = 0.0
            for f in faces:
                for k in range(1, len(f) - 1):
                    a, b, c = V[f[0]], V[f[k]], V[f[k + 1]]
                    acc += np.dot(a, np.cross(b, c)) if mode == "out" else np.cross(b - a, c - a)[2]
            if acc < 0:
                faces = [tuple(reversed(f)) for f in faces]
        if mode == "both":
            faces = faces + [tuple(reversed(f)) for f in faces]
        self.v += [tuple(map(float, p)) for p in verts]
        self.c += [tuple(map(float, c)) for c in cols]
        self.f += [tuple(i + o for i in f) for f in faces]
        return o

    def box(self, center, size, yaw, col, jitter=0.0, tilt=0.0):
        cx, cy, cz = center; sx, sy, sz = [s / 2 for s in size]
        ca, sa = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        verts = []
        for dz in (-sz, sz):
            for dx, dy in ((-sx, -sy), (sx, -sy), (sx, sy), (-sx, sy)):
                jx = rng.uniform(-jitter, jitter); jy = rng.uniform(-jitter, jitter); jz = rng.uniform(-jitter, jitter)
                x = dx + jx; y = dy + jy; z = dz + jz + tilt * dx
                verts.append((cx + x * ca - y * sa, cy + x * sa + y * ca, cz + z))
        faces = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
        cols = [col * (0.82 if i < 4 else 1.0) for i in range(8)]
        return self.add(verts, faces, cols)

    def blob(self, center, radius, col_top, col_bot, sub=2, squash=1.0, rough=0.12, seed=0.0):
        """Icosphere with a soft lumpy surface, colored lighter on top."""
        verts, faces = icosphere(sub)
        out, cols = [], []
        for p in verts:
            d = Vector(p)
            k = 1 + rough * n3(d.x * 2.1 + seed, d.y * 2.1, d.z * 2.1)
            q = (center[0] + d.x * radius * k, center[1] + d.y * radius * k, center[2] + d.z * radius * k * squash)
            out.append(q)
            t = 0.5 + 0.5 * d.z
            cols.append(col_bot * (1 - t) + col_top * t)
        return self.add(out, faces, cols)

    def tube(self, path, radii, col_fn, sides=8, cap=True):
        """Generalized cylinder along a list of points."""
        P = [Vector(p) for p in path]
        verts, cols, faces = [], [], []
        prev_n = None
        for i, p in enumerate(P):
            t = (P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]).normalized()
            n = prev_n if prev_n is not None else (Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((1, 0, 0)))
            n = (n - t * n.dot(t)).normalized(); b = t.cross(n); prev_n = n
            for s in range(sides):
                a = 2 * math.pi * s / sides
                r = radii[i] * (1 + 0.08 * n3(p.x * 0.7, p.y * 0.7, a))
                verts.append(p + (n * math.cos(a) + b * math.sin(a)) * r)
                cols.append(col_fn(i / max(1, len(P) - 1), s / sides))
        for i in range(len(P) - 1):
            for s in range(sides):
                a0 = i * sides + s; a1 = i * sides + (s + 1) % sides
                faces.append((a0, a1, a1 + sides, a0 + sides))
        if cap:
            e = (len(P) - 1) * sides
            faces.append(tuple(range(e, e + sides)))
            faces.append(tuple(reversed(range(0, sides))))
        return self.add(verts, faces, cols)


_ICO = {}


def icosphere(sub):
    if sub in _ICO:
        return _ICO[sub]
    t = (1 + 5 ** 0.5) / 2
    V = [Vector(v).normalized() for v in [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t),
                                          (0, 1, -t), (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]]
    F = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
         (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
    for _ in range(sub):
        mid = {}

        def m(a, b):
            k = (min(a, b), max(a, b))
            if k not in mid:
                V.append(((V[a] + V[b]) / 2).normalized()); mid[k] = len(V) - 1
            return mid[k]
        NF = []
        for a, b, c in F:
            ab, bc, ca = m(a, b), m(b, c), m(c, a)
            NF += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
        F = NF
    _ICO[sub] = ([tuple(v) for v in V], F)
    return _ICO[sub]


def export(mb, short, smooth=False):
    """Mirror Y for Blender, build the object and export SM_<Prefix>_<short>.fbx."""
    name = "SM_%s_%s" % (R.PREFIX, short)
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    verts = [(x, -y, z) for x, y, z in mb.v]
    faces = [tuple(reversed(f)) for f in mb.f]          # mirroring flips winding back
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    me.validate(clean_customdata=False)
    attr = me.color_attributes.new("Col", "BYTE_COLOR", "POINT")
    flat = []
    for c in mb.c:
        flat += [min(max(c[0], 0), 1), min(max(c[1], 0), 1), min(max(c[2], 0), 1), 1.0]
    attr.data.foreach_set("color_srgb", flat)
    me.update()
    for p in me.polygons:
        p.use_smooth = smooth
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    path = os.path.join(OUT, name + ".fbx")
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_unit_scale=True, mesh_smooth_type="FACE",
                             colors_type="LINEAR", add_leaf_bones=False, bake_anim=False, use_mesh_modifiers=False)
    print("%-22s %7d verts %7d faces" % (name, len(verts), len(faces)))


# ------------------------------------------------------------------ palette
C = {k: hexc(v) for k, v in dict(
    rock="#948d7e", rock_lt="#ada594", rock_dk="#6f6a5f", sand_rock="#b4a585", moss="#5e9a3e", moss_lt="#7fb84c",
    bark="#6b4c34", bark_dk="#4e3726", wood="#c99c6a", wood_dk="#a77c50", leaf="#5aa043", leaf_lt="#8fcc5a",
    leaf_dk="#3f7d35", water="#3fa9b9", water_lt="#9fe0e4", foam="#f1fbff", wet="#55625e", stone="#a7a294",
    stone_dk="#7e7a6f", plank="#6e5137", plank_dk="#53392a", grass="#62a43f", hill="#4f8c45", hill_far="#79a77a",
    mount="#8ea1b5", snow="#f2f5f8", flower_w="#f4f2e6", flower_l="#c9b8ee").items()}


def rock_chunk(mb, c, size, yaw, moss=True):
    verts, faces = icosphere(1)
    ca, sa = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    out, cols = [], []
    seed = rng.uniform(0, 100)
    for p in verts:
        d = Vector(p)
        k = 1 + 0.22 * n3(d.x * 1.6 + seed, d.y * 1.6, d.z * 1.6)
        x, y, z = d.x * size[0] * k, d.y * size[1] * k, d.z * size[2] * k
        if z < -0.2 * size[2]:
            z = -0.2 * size[2] + (z + 0.2 * size[2]) * 0.3      # flat-ish bottom
        out.append((c[0] + x * ca - y * sa, c[1] + x * sa + y * ca, c[2] + z))
        col = mixc(C["rock"], C["rock_lt"], 0.5 + 0.5 * n3(d.x * 3 + seed, d.y * 3, d.z * 3))
        if moss:
            col = mixc(col, C["moss"], sm(0.45, 0.85, d.z) * 0.9)
        cols.append(col)
    mb.add(out, faces, cols)


# ------------------------------------------------------------------ rock faces over every steep step
def edge_rocks():
    s = 0.5
    lin = np.arange(-KG.HALF + 0.25, KG.HALF - 0.25 + 1e-6, s)
    n = len(lin)
    X, Y = np.meshgrid(lin, lin)
    H = ground(X, Y)
    gy, gx = np.gradient(H, s)
    slope = np.degrees(np.arctan(np.hypot(gx, gy)))
    w = np.clip((slope - 30) / 16, 0, 1)
    keep = (slope[:-1, :-1] > 36) | (slope[1:, :-1] > 36) | (slope[:-1, 1:] > 36) | (slope[1:, 1:] > 36)
    used = np.zeros((n, n), bool)
    used[:-1, :-1] |= keep; used[1:, :-1] |= keep; used[:-1, 1:] |= keep; used[1:, 1:] |= keep
    idx = -np.ones((n, n), int)
    vj, vi = np.nonzero(used)
    idx[vj, vi] = np.arange(len(vj))
    verts, cols = [], []
    for j, i in zip(vj, vi):
        x, y, z = X[j, i], Y[j, i], H[j, i]
        nx, ny, nz = -gx[j, i], -gy[j, i], 1.0
        ln = math.sqrt(nx * nx + ny * ny + nz * nz); nx /= ln; ny /= ln; nz /= ln
        sN = n3(x * 0.22, y * 0.22, z * 0.5)
        band = (z * 0.85 + 0.7 * sN) % 1.0
        ledge = sm(0.72, 0.9, band)
        d = w[j, i] * (0.22 + 0.32 * (0.5 + 0.5 * sN) + 0.28 * ledge)
        verts.append((x + nx * d, y + ny * d, z + nz * d))
        col = mixc(C["rock"], C["rock_lt"], ledge * 0.8)
        col = mixc(col, C["rock_dk"], max(0.0, -sN) * 0.7)
        if z < -1.4:
            col = mixc(col, C["wet"], sm(-1.6, -3.0, z) * 0.6)
        col = mixc(col, C["moss"], sm(0.45, 0.8, nz) * 0.85)     # tops of ledges and the border turn mossy
        cols.append(col * (0.9 + 0.1 * n3(x * 1.7, y * 1.7, z * 1.7)))
    faces = []
    kj, ki = np.nonzero(keep)
    for j, i in zip(kj, ki):
        a, b, c, d = idx[j, i], idx[j, i + 1], idx[j + 1, i + 1], idx[j + 1, i]
        faces.append((a, b, c)); faces.append((a, c, d))
    mb = MB(); mb.add(verts, faces, cols, mode="up")
    # loose boulders along the foot of the walls, never inside the fighting floor or a doorway
    dps = [d["p"] for d in doors().values()]
    for k in range(KG.opt(R, "BOULDERS", 140)):
        for _ in range(30):
            x, y = rng.uniform(-60, 60), rng.uniform(-60, 60)
            sd = sdp1(x, y)
            if 0.8 < sd < 6 and min(math.dist((x, y), dd) for dd in dps) > 7:
                break
        r = rng.uniform(0.5, 1.4)
        rock_chunk(mb, (x, y, g1(x, y) + r * 0.3), (r * 1.3, r * 1.1, r * 0.9), rng.uniform(0, 360))
    export(mb, "Edge")


# ------------------------------------------------------------------ cover rocks (solid, 3 m and taller)
def cover_rocks():
    mb = MB()
    for x, y, h in R.COVER_ROCKS:
        base = min(g1(x + dx, y + dy) for dx in (-2, 0, 2) for dy in (-2, 0, 2))
        yaw = rng.uniform(0, 360)
        rock_chunk(mb, (x, y, base + h * 0.42), (2.2, 1.8, h * 0.62), yaw)
        rock_chunk(mb, (x + 1.6, y - 1.0, base + h * 0.2), (1.2, 1.0, h * 0.35), yaw + 40)
        rock_chunk(mb, (x - 1.4, y + 1.2, base + h * 0.12), (0.9, 0.8, h * 0.22), yaw + 90)
    export(mb, "Rocks")


# ------------------------------------------------------------------ big trees inside the arena: solid trunks, crowns from about 7 m up
def big_trees():
    trunks, crowns = MB(), MB()
    for (x, y) in R.BIG_TREES:
        z = g1(x, y) - 0.4
        path = [(x + 0.25 * math.sin(k * 0.7), y + 0.2 * math.cos(k * 0.6), z + k * 1.2) for k in range(10)]
        radii = [1.25 - 0.65 * min(1, k / 3) - 0.04 * k for k in range(10)]
        trunks.tube(path, radii, lambda a, s: mixc(C["bark"], C["bark_dk"], 0.5 + 0.5 * math.sin(s * 6.28 * 5)), sides=10)
        for k in range(5):                                   # root flare
            a = k * 2 * math.pi / 5 + 0.4
            p0 = (x + math.cos(a) * 0.6, y + math.sin(a) * 0.6, z + 1.3)
            p1 = (x + math.cos(a) * 1.6, y + math.sin(a) * 1.6, z + 0.5)
            p2 = (x + math.cos(a) * 2.4, y + math.sin(a) * 2.4, g1(x + math.cos(a) * 2.4, y + math.sin(a) * 2.4) - 0.2)
            trunks.tube([p0, p1, p2], [0.45, 0.32, 0.12], lambda a_, s: C["bark"], sides=6)
        top = z + 10.8
        for (dx, dy, dz, r) in [(0, 0, 3.2, 3.4), (2.3, 0.8, 1.6, 2.4), (-2.2, -0.6, 1.8, 2.5), (0.6, -2.3, 1.3, 2.3),
                                (-0.6, 2.3, 1.5, 2.3), (0.2, 0.3, 5.3, 2.2)]:
            crowns.blob((x + dx, y + dy, top - 2 + dz), r, C["leaf_lt"], C["leaf_dk"], squash=0.8, seed=x + dx)
        for k in range(3):                                   # branches into the crown, above 7 m
            a = k * 2.1 + x
            crowns.tube([(x, y, z + 7.6), (x + math.cos(a) * 1.8, y + math.sin(a) * 1.8, z + 9.4)], [0.28, 0.12],
                        lambda a_, s: C["bark"], sides=6)
    export(trunks, "TreeTrunks")
    export(crowns, "TreeCrowns", smooth=True)


# ------------------------------------------------------------------ arched stone bridges
def bridges():
    """BRIDGES entries: x, y0, top0, top1, y1, deck, walk (+ optional mid, arch_half, arch_cap, buttress_z, yaw).
    The bridge is described running along +Y at x; yaw turns it around (x, y0) for other directions."""
    mb = MB()
    for b in R.BRIDGES:
        x0 = b["x"]; ya, yt0, yt1, yb = b["y0"], b["top0"], b["top1"], b["y1"]
        mid = b.get("mid", (yt0 + yt1) / 2); ah = b.get("arch_half", 6.6); cap = b.get("arch_cap", 3.0)
        yaw = math.radians(b.get("yaw", 0.0))
        ca, sa = math.cos(yaw), math.sin(yaw)

        def W(px, py):                                      # local (along +Y) to world
            dx, dy = px - x0, py - ya
            return (x0 + dx * ca - dy * sa, ya + dx * sa + dy * ca)

        def gw(px, py):
            return g1(*W(px, py))
        gS, gN = gw(x0, ya), gw(x0, yb)

        def deck(y):
            if y <= yt0:
                return gS + 0.05 + (b["deck"] - gS - 0.05) * (y - ya) / (yt0 - ya)
            if y >= yt1:
                return b["deck"] + (gN + 0.05 - b["deck"]) * (y - yt1) / (yb - yt1)
            return b["deck"] + 0.2 * math.cos(math.pi * (y - (yt0 + yt1) / 2) / (yt1 - yt0))

        def under(y):
            dy = (y - mid) / ah
            if abs(dy) >= 1:
                return -1.5
            return min(-1.0 + 4.2 * math.sqrt(1 - dy * dy), cap)

        ys = list(np.arange(ya, yb + 1e-6, 0.5))
        hw = b["walk"] / 2
        verts, cols, faces = [], [], []
        for y in ys:
            d = deck(y)
            foot = min(1.0, (y - ya) / 2.5, (yb - y) / 2.5)
            par = 0.35 + 0.75 * max(0.0, foot)                 # parapet height grows from the ends
            u = under(y) if yt0 - 2.2 < y < yt1 + 2.2 else min(gw(x0 - hw - 1, y), gw(x0 + hw + 1, y)) - 1.0
            ring = [(x0 - hw - 1.0, y, u), (x0 - hw - 1.0, y, d + par), (x0 - hw, y, d + par), (x0 - hw, y, d),
                    (x0 + hw, y, d), (x0 + hw, y, d + par), (x0 + hw + 1.0, y, d + par), (x0 + hw + 1.0, y, u)]
            for k, p in enumerate(ring):
                wx, wy = W(p[0], p[1])
                verts.append((wx, wy, p[2]))
                if k in (3, 4):
                    c = mixc(C["stone"], C["stone_dk"], 0.5 + 0.5 * n3(p[0] * 0.8, y * 0.8, 1.0))
                else:
                    c = mixc(C["stone"], C["stone_dk"], 0.35 + 0.3 * math.sin(p[2] * 3.1))   # coursed blocks
                    c = mixc(c, C["moss"], sm(0.4, 0.8, n3(p[0] * 0.5, y * 0.4, p[2] * 0.6)) * 0.6)
                cols.append(c)
        n = 8
        for r in range(len(ys) - 1):
            for k in range(n):
                a, bq = r * n + k, r * n + (k + 1) % n
                faces.append((a, bq, bq + n, a + n))
        faces.append(tuple(range(n - 1, -1, -1)))
        e = (len(ys) - 1) * n
        faces.append(tuple(range(e, e + n)))
        mb.add(verts, faces, cols)
        for y in np.arange(ya + 2.0, yb - 1.9, 3.0):           # posts along the parapets
            d = deck(y)
            for side in (-1, 1):
                wx, wy = W(x0 + side * (hw + 0.5), y)
                mb.box((wx, wy, d + 0.85), (1.2, 1.2, 1.7), math.degrees(yaw), mixc(C["stone"], C["stone_dk"], 0.3), jitter=0.04)
        for y in (mid - ah + 0.2, mid + ah - 0.2):              # buttresses at the springs
            for side in (-1, 1):
                wx, wy = W(x0 + side * (hw + 0.9), y)
                mb.box((wx, wy, b.get("buttress_z", 0.2)), (1.2, 2.4, 3.2), math.degrees(yaw), C["stone_dk"], jitter=0.08)
    export(mb, "Bridge")


# ------------------------------------------------------------------ doorways (6 x 5 m openings)
def gates():
    """Door styles: stone (open arch), stone_closed (arch with a plank door: the entrance), roots (two twisted roots)."""
    mb = MB()
    for name, d in doors().items():
        (x, y), yaw, style = d["p"], d["yaw"], d["style"]
        if style == "none":                                    # the room file models this doorway itself
            continue
        ca, sa = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        ux, uy = -sa, ca                                       # across the opening

        def at(u, f=0.0):
            return (x + ux * u + ca * f, y + uy * u + sa * f)
        gz = min(g1(*at(u)) for u in (-4.5, -3, 0, 3, 4.5))
        if style == "roots":
            for side in (-1, 1):
                path = []
                for k in range(14):
                    t = k / 13
                    if t < 0.55:
                        u = side * (3.6 - 0.3 * math.sin(t * 9)); z = gz - 0.6 + t / 0.55 * 5.4
                    else:
                        a = (t - 0.55) / 0.45 * (math.pi / 2)
                        u = side * 3.6 * math.cos(a); z = gz + 4.8 + 1.6 * math.sin(a)
                    px, py = at(u, 0.4 * math.sin(t * 5 + side))
                    path.append((px, py, z))
                mb.tube(path, [1.0 - 0.35 * k / 13 for k in range(14)],
                        lambda t, s: mixc(C["bark"], C["moss"], 0.55 * sm(0.5, 0.95, 0.5 + 0.5 * math.sin(s * 6.28))), sides=10)
                for k in range(3):                      # smaller roots wrapped around
                    off = side * (4.3 + 0.4 * k)
                    p0 = at(off, -0.8 + k * 0.8); p1 = at(side * 3.9, 0.2)
                    mb.tube([(p0[0], p0[1], gz - 0.3), (p1[0], p1[1], gz + 1.5 + k), (p1[0], p1[1], gz + 3.8 + k * 0.4)],
                            [0.45, 0.3, 0.15], lambda t, s: C["bark_dk"], sides=6)
            continue
        for side in (-1, 1):                              # stone arch: stacked pillar blocks and voussoirs
            z = gz - 0.6
            for k in range(4):
                hgt = 1.45 + rng.uniform(-0.1, 0.1)
                px, py = at(side * 3.75)
                mb.box((px, py, z + hgt / 2), (1.7, 1.5, hgt), yaw + 90, mixc(C["stone"], C["stone_dk"], rng.random() * 0.5),
                       jitter=0.06)
                z += hgt
        for k in range(7):
            a = math.pi * (k + 0.5) / 7
            u = -math.cos(a) * 3.75; z = gz + 5.0 + math.sin(a) * 1.6
            px, py = at(u)
            blk = mixc(C["stone"], C["stone_dk"], rng.random() * 0.4)
            if k == 3:
                blk = mixc(C["stone"], C["moss"], 0.25)
            mb.box((px, py, z + 0.4), (1.7, 1.3, 1.3), yaw + 90, blk, jitter=0.05, tilt=0)
        for side in (-1, 1):                              # moss on the pillar tops
            px, py = at(side * 3.75)
            mb.blob((px, py, gz + 5.3), 0.9, C["moss_lt"], C["moss"], sub=1, squash=0.45, seed=side)
        if style == "stone_closed":
            for k in range(6):                            # closed plank door: the player came through it
                u = -2.5 + k
                px, py = at(u, 0.3)
                mb.box((px, py, gz + 2.5), (0.25, 0.96, 5.0), yaw + 90, mixc(C["plank"], C["plank_dk"], (k % 2) * 0.6),
                       jitter=0.02)
            for zz in (1.0, 4.0):
                px, py = at(0, 0.1)
                mb.box((px, py, gz + zz), (0.2, 6.0, 0.35), yaw + 90, C["bark_dk"])
    export(mb, "Gates")


# ------------------------------------------------------------------ waterfalls, falling water, stream and pool surfaces
def water():
    """WATERFALLS entries: pool (index into POOLS), lip_z, dir (0 = cliff on the +Y side of the pool; degrees,
    counterclockwise seen from above)."""
    cliff, wat = MB(), MB()
    for wf in KG.opt(R, "WATERFALLS", []):
        pool = G.pools[wf["pool"]]
        px, py = pool["c"]
        lip_z = wf["lip_z"]
        th = math.radians(wf.get("dir", 0.0))
        ct, st = math.cos(th), math.sin(th)

        def W(lx, ly):                                    # local offset (cliff toward +Y) to world
            return (px + lx * ct - ly * st, py + lx * st + ly * ct)
        cols_n, rows_n = 48, 30
        verts, cols, faces = [], [], []
        for i in range(cols_n + 1):
            u = -1 + 2 * i / cols_n
            a = u * 1.35
            for r in range(rows_n + 1):
                t = r / rows_n
                top = lip_z + 3.5 * abs(u) ** 1.5 + 2.0 * n3(u * 3, 0, 7) - 1.2 * math.exp(-(u / 0.12) ** 2)
                z = -4.0 + (top + 4.0) * t
                band = (z * 0.55 + 0.6 * n3(u * 2, 0, z * 0.2)) % 1.0
                push = 0.9 * sm(0.7, 0.9, band) + 0.6 * n3(u * 5, z * 0.3, 1.0)
                rad = 9.0 + 2.5 * abs(u) - push * (1 - math.exp(-(u / 0.1) ** 2) * 0.8)
                verts.append(W(math.sin(a) * rad, math.cos(a) * rad + 0.5) + (z,))
                c = mixc(C["rock"], C["rock_lt"], sm(0.7, 0.9, band))
                c = mixc(c, C["wet"], math.exp(-(u / 0.16) ** 2) * 0.8 + sm(2.0, -3.0, z) * 0.4)
                if r == rows_n:
                    c = C["moss"]
                cols.append(c)
        for i in range(cols_n):
            for r in range(rows_n):
                a0 = i * (rows_n + 1) + r
                faces.append((a0, a0 + rows_n + 1, a0 + rows_n + 2, a0 + 1))   # normal toward the pool
        cliff.add(verts, faces, cols, mode=None)
        for k in range(10):                               # grassy cap behind the lip
            u = -1 + k / 4.5
            a = u * 1.35
            cliff.blob(W(math.sin(a) * 12, math.cos(a) * 12) + (lip_z + 3.0 * abs(u) ** 1.5 + 1.0,), 3.2,
                       C["leaf"], C["moss"], sub=1, squash=0.5, seed=k)
        # falling curtain: leaves the lip, arcs out and drops into the pool (seen from both sides)
        nu, nv = 10, 40
        verts, cols, faces = [], [], []
        floor_z = pool["bed"] + 0.5
        for i in range(nu + 1):
            u = -1 + 2 * i / nu
            for j in range(nv + 1):
                t = j / nv
                z = lip_z - 0.6 - t * (lip_z + 0.6 - floor_z)
                out = 1.6 * math.sqrt(t) + 0.3
                wdt = 2.6 + 1.4 * t
                verts.append(W(u * wdt, 8.0 - out - 0.15 * math.cos(u * 1.5)) + (z,))
                streak = 0.5 + 0.5 * math.sin(u * 9.0 + 2.0 * n3(u * 3, t * 4, 0))
                cols.append(mixc(C["water_lt"], C["foam"], streak * 0.7 + 0.3 * t))
        for i in range(nu):
            for j in range(nv):
                a0 = i * (nv + 1) + j
                faces.append((a0, a0 + nv + 1, a0 + nv + 2, a0 + 1))
        wat.add(verts, faces, cols, mode="both")
        for k in range(16):                               # foam where it lands
            a = rng.uniform(0, 6.28); r = rng.uniform(0, 3.5)
            wat.blob(W(math.cos(a) * r * 1.3, 8.0 - 2.2 + math.sin(a) * r * 0.6) + (floor_z,), rng.uniform(0.6, 1.3),
                     C["foam"], C["water_lt"], sub=1, squash=0.45, seed=k)
    if KG.opt(R, "WATERFALLS", []):
        export(cliff, "FallsCliff")
    wl = KG.opt(R, "WATER_LEVEL", None)
    if wl:          # one flat water level for the whole room (marshes, lakes): every dip below it fills
        water_sheet(wat, wl["z"], -KG.HALF, KG.HALF, -KG.HALF, KG.HALF, wl.get("cell", 1.0))
        outer_water(wat, wl["z"], wl.get("radius", 224.0))
    else:
        # stream surfaces, 0.3 m over the bed (walkable, no collision)
        for s in G.streams:
            S = stream_pts(s)
            pts = [S[0]]
            for p in S[1:]:
                if np.linalg.norm(p - pts[-1]) > 0.8:
                    pts.append(p)
            verts, cols, faces = [], [], []
            for k, p in enumerate(pts):
                q0 = pts[max(k - 1, 0)]; q1 = pts[min(k + 1, len(pts) - 1)]
                t = (q1 - q0) / (np.linalg.norm(q1 - q0) + 1e-9); nrm = np.array([-t[1], t[0]])
                z = s["bed"] + 0.3 - (max(0.0, p[0] - s["exit_x"]) * s["exit_drop"])
                for o in (-4.0, -2.0, 0.0, 2.0, 4.0):
                    q = p + nrm * o
                    verts.append((q[0], q[1], z))
                    cols.append(mixc(C["water"], C["water_lt"], abs(o) / 4.0 * 0.8 + 0.15 * n3(q[0] * 0.5, q[1] * 0.5, 0)))
            for k in range(len(pts) - 1):
                for o in range(4):
                    a0 = k * 5 + o
                    faces.append((a0, a0 + 5, a0 + 6, a0 + 1))
            wat.add(verts, faces, cols, mode="up")
        # pool surfaces at the stream level
        for pool in G.pools:
            px, py = pool["c"]
            zs = pool["rim_bed"] + 0.3
            rings = 14
            verts, cols, faces = [(px, py, zs)], [C["water"]], []
            for r in range(1, 4):
                for s_ in range(rings * r):
                    a = 2 * math.pi * s_ / (rings * r)
                    rr = (pool["r"] + 0.6) * r / 3
                    verts.append((px + math.cos(a) * rr, py + math.sin(a) * rr, zs))
                    cols.append(mixc(C["water"], C["water_lt"], (r / 3) ** 2 * 0.7))
            start = [0, 1, 1 + rings, 1 + rings * 3]
            for s_ in range(rings):
                faces.append((0, 1 + (s_ + 1) % rings, 1 + s_))
            for r in range(1, 3):
                inner, outer = start[r], start[r + 1]
                ni, no = rings * r, rings * (r + 1)
                for s_ in range(no):
                    a = outer + s_; b = outer + (s_ + 1) % no
                    ci = inner + int(s_ * ni / no) % ni
                    faces.append((ci, b, a))
                    cj = inner + int((s_ + 1) * ni / no) % ni
                    if cj != ci:
                        faces.append((ci, cj, b))
            wat.add(verts, faces, cols, mode="up")
    if wat.v:
        export(wat, "Water", smooth=True)


def water_col(x, y, depth):
    """Shallow water near the shore is lighter; slow streaks of sky reflection."""
    c = mixc(C["water"], C["water_lt"], sm(0.6, 0.0, depth) * 0.55)
    return mixc(c, C["water_lt"], sm(0.25, 0.7, n3(x * 0.06, y * 0.11, 0.5)) * 0.3)


def water_sheet(mb, z, x0, x1, y0, y1, cell=1.0):
    """Flat water at height z over every cell where the ground dips below it. The ground hides the parts of a cell
    that are above it, so the visible shoreline is exactly where the water meets the terrain. No collision (walkable
    shallows; deep water must sit outside the walls). Rooms use it for puddles too."""
    xs = np.arange(x0, x1 + 1e-6, cell); ys = np.arange(y0, y1 + 1e-6, cell)
    X, Y = np.meshgrid(xs, ys)
    H = ground(X, Y)
    below = H < z + 0.02
    keep = below[:-1, :-1] | below[1:, :-1] | below[:-1, 1:] | below[1:, 1:]
    used = np.zeros(X.shape, bool)
    used[:-1, :-1] |= keep; used[1:, :-1] |= keep; used[:-1, 1:] |= keep; used[1:, 1:] |= keep
    idx = -np.ones(X.shape, int)
    vj, vi = np.nonzero(used)
    idx[vj, vi] = np.arange(len(vj))
    verts = [(X[j, i], Y[j, i], z) for j, i in zip(vj, vi)]
    cols = [water_col(X[j, i], Y[j, i], z - H[j, i]) for j, i in zip(vj, vi)]
    kj, ki = np.nonzero(keep)
    faces = [(idx[j, i], idx[j, i + 1], idx[j + 1, i + 1], idx[j + 1, i]) for j, i in zip(kj, ki)]
    if faces:
        mb.add(verts, faces, cols, mode="up")


def outer_water(mb, z, radius, cell=7.0):
    """Open water from the Landscape edge out to the backdrop hills; only seen where the cliffs open."""
    n = int(round(radius / cell))
    lin = np.arange(-n, n + 1) * cell
    inner = KG.HALF
    verts, cols, faces, idx = [], [], [], {}

    def v(i, j):
        if (i, j) not in idx:
            x, y = lin[i], lin[j]
            idx[(i, j)] = len(verts)
            verts.append((x, y, z)); cols.append(water_col(x, y, 3.0))
        return idx[(i, j)]
    for j in range(2 * n):
        for i in range(2 * n):
            cx, cy = (lin[i] + lin[i + 1]) / 2, (lin[j] + lin[j + 1]) / 2
            if (abs(cx) < inner and abs(cy) < inner) or math.hypot(cx, cy) > radius:
                continue
            faces.append((v(i, j), v(i + 1, j), v(i + 1, j + 1), v(i, j + 1)))
    mb.add(verts, faces, cols, mode="up")


# ------------------------------------------------------------------ cliffs ringing the room
def contour(level, step=1.0):
    segs = [[(round(a[0], 4), round(a[1], 4)), (round(b[0], 4), round(b[1], 4))]
            for a, b in G.contour_segments(level, step, saddles=False)]
    adj = {}
    for a, b in segs:
        adj.setdefault(a, []).append(b); adj.setdefault(b, []).append(a)
    loops, seen = [], set()
    for st in adj:
        if st in seen:
            continue
        loop, cur = [st], st; seen.add(st)
        while True:
            nx = [q for q in adj[cur] if q not in seen]
            if not nx:
                break
            cur = nx[0]; seen.add(cur); loop.append(cur)
        loops.append(loop)
    return max(loops, key=len)


def resample(loop, step):
    P = np.array(loop + [loop[0]])
    d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]
    s = np.arange(0, d[-1], step)
    return np.c_[np.interp(s, d, P[:, 0]), np.interp(s, d, P[:, 1])]


def cliffs():
    """CLIFFS: level (distance outside the playable area), height (min, max) above 0, open (circles x, y, r with no
    cliff), gorges (stream index, x_gt, dist: no cliff where a stream leaves)."""
    cf = dict(dict(level=9.5, height=(14.0, 26.0), open=[], gorges=[]), **KG.opt(R, "CLIFFS", {}))
    mb = MB()
    loop = resample(contour(cf["level"]), 1.5)
    n = len(loop)
    area = 0.5 * np.sum(loop[:, 0] * np.roll(loop[:, 1], -1) - np.roll(loop[:, 0], -1) * loop[:, 1])
    if area < 0:
        loop = loop[::-1]
    skip = np.zeros(n, bool)
    edge = KG.HALF - 1.5
    for k, (x, y) in enumerate(loop):
        for cx, cy, cr in cf["open"]:
            if math.dist((x, y), (cx, cy)) < cr:
                skip[k] = True
        for gi, xg, dist in cf["gorges"]:
            S = stream_pts(G.streams[gi])
            if x > xg and np.min(np.hypot(S[:, 0] - x, S[:, 1] - y)) < dist:
                skip[k] = True
        if x > edge or x < -edge or y > edge or y < -edge:       # past the Landscape edge
            skip[k] = True
    rows = 18
    runs, cur = [], []
    for k in range(n):
        if skip[k]:
            if len(cur) > 2:
                runs.append(cur)
            cur = []
        else:
            cur.append(k)
    if len(cur) > 2:
        if runs and runs[0][0] == 0:
            runs[0] = cur + runs[0]
        else:
            runs.append(cur)
    h0, h1 = cf["height"]
    for run in runs:
        verts, cols, faces = [], [], []
        for idx_k, k in enumerate(run):
            x, y = loop[k]
            p0, p1 = loop[(k - 1) % n], loop[(k + 1) % n]
            t = (p1 - p0) / (np.linalg.norm(p1 - p0) + 1e-9)
            inward = np.array([-t[1], t[0]])
            base = g1(x, y) - 4.0
            top = 0.0 + h0 + (h1 - h0) * (0.5 + 0.5 * n3(x * 0.035, y * 0.035, 3.0))
            fade = min(1.0, idx_k / 3, (len(run) - 1 - idx_k) / 3)   # ends of a run step down
            top = base + (top - base) * (0.55 + 0.45 * fade)
            for r in range(rows + 1):
                tt = r / rows
                z = base + (top - base) * tt
                band = (z * 0.32 + 0.8 * n3(x * 0.08, y * 0.08, z * 0.05)) % 1.0
                push = 0.6 * sm(0.65, 0.88, band) + 0.7 * n3(x * 0.15, y * 0.15, z * 0.12) - 1.2 * tt ** 3
                q = np.array([x, y]) + inward * push
                verts.append((q[0], q[1], z))
                c = mixc(C["sand_rock"], C["rock"], 0.5 + 0.5 * n3(x * 0.05, y * 0.05, z * 0.15))
                c = mixc(c, C["rock_lt"], sm(0.65, 0.88, band) * 0.7)
                c = mixc(c, C["moss"], sm(0.65, 0.88, band) * sm(0.2, 0.8, n3(x * 0.3, y * 0.3, z)) * 0.8)
                cols.append(c)
            for (back, dz, col) in ((2.5, 0.6, C["moss"]), (7.0, 0.2, C["moss"]), (9.0, -12.0, C["rock_dk"])):
                q = np.array([x, y]) - inward * back                # cap: back over the top and down behind
                verts.append((q[0], q[1], top + dz)); cols.append(col)
        m = rows + 4
        for a in range(len(run) - 1):
            for r in range(m - 1):
                i0 = a * m + r
                faces.append((i0, i0 + 1, i0 + m + 1, i0 + m))     # normal toward the arena
        mb.add(verts, faces, cols, mode=None)
    export(mb, "Cliffs")
    return loop, skip


# ------------------------------------------------------------------ bushes along the edge (soft, no collision)
def bushes():
    mb = MB()
    wl = resample(list(WALLS), 2.4)
    dps = [d["p"] for d in doors().values()]
    streams = [stream_pts(s) for s in G.streams]
    wlev = KG.opt(R, "WATER_LEVEL", None)
    count = 0
    for row, off in enumerate((0.6, 2.4)):
        for (x, y) in wl:
            if min(math.dist((x, y), d) for d in dps) < 6.5:
                continue
            if any(np.min(np.hypot(S[:, 0] - x, S[:, 1] - y)) < 5 for S in streams):
                continue
            if any(x0 < x < x1 and y0 < y < y1 for x0, x1, y0, y1 in KG.opt(R, "BUSH_CLEAR", [])):
                continue
            if rng.random() < 0.25:
                continue
            if wlev and g1(x, y) < wlev["z"] + 0.3:
                continue
            gxv = sdp1(x + 0.5, y) - sdp1(x - 0.5, y); gyv = sdp1(x, y + 0.5) - sdp1(x, y - 0.5)
            ln = math.hypot(gxv, gyv) + 1e-9
            bx, by = x + gxv / ln * off + rng.uniform(-0.6, 0.6), y + gyv / ln * off + rng.uniform(-0.6, 0.6)
            z = g1(bx, by)
            sz = rng.uniform(0.8, 1.3) * (1.25 if row else 1.0)
            for k in range(rng.randint(3, 5)):
                dx, dy = rng.uniform(-1, 1) * sz, rng.uniform(-1, 1) * sz
                mb.blob((bx + dx, by + dy, z + 0.3 * sz + rng.uniform(0, 0.4)), sz * rng.uniform(0.6, 0.9),
                        mixc(C["leaf_lt"], C["leaf"], rng.random() * 0.5), C["leaf_dk"], sub=1, squash=0.75, seed=bx + k)
            if rng.random() < 0.35:
                fc = C["flower_w"] if rng.random() < 0.6 else C["flower_l"]
                for k in range(5):
                    mb.blob((bx + rng.uniform(-1, 1) * sz, by + rng.uniform(-1, 1) * sz, z + 0.9 * sz), 0.14, fc, fc, sub=0)
            count += 1
    print("bushes:", count)
    export(mb, "Bushes", smooth=True)


# ------------------------------------------------------------------ far backdrop: forested hills, mountains, far pines
def backdrop():
    mb, pines = MB(), MB()
    na, nr = 160, 12
    verts, cols, faces = [], [], []
    for i in range(na):
        a = 2 * math.pi * i / na
        for r in range(nr):
            rad = 140 + r * 26
            h = (20 + 30 * (0.5 + 0.5 * n3(math.cos(a) * 3, math.sin(a) * 3, r * 0.3))) * math.sin(math.pi * r / (nr - 1)) ** 0.7
            h += 8 * (r / nr)
            verts.append((math.cos(a) * rad, math.sin(a) * rad, h - 6))
            cols.append(mixc(C["hill"], C["hill_far"], r / (nr - 1) * 0.8))
    for i in range(na):
        for r in range(nr - 1):
            a0 = i * nr + r; a1 = ((i + 1) % na) * nr + r
            faces.append((a0, a1, a1 + 1, a0 + 1))
    mb.add(verts, faces, cols, mode="up")
    for k in range(14):
        a = 2 * math.pi * k / 14 + rng.uniform(-0.15, 0.15)
        rad = rng.uniform(560, 720)
        h = rng.uniform(120, 230)
        cx, cy = math.cos(a) * rad, math.sin(a) * rad
        verts, faces, cols = [(cx, cy, h)], [], [C["snow"]]
        ring = 9
        for lv, (fr, col) in enumerate(((0.3, C["snow"]), (0.55, C["mount"]), (1.0, C["mount"]))):
            for s in range(ring):
                aa = 2 * math.pi * s / ring
                rr = h * 0.9 * fr * (1 + 0.25 * n3(cx * 0.01 + s, cy * 0.01, lv))
                verts.append((cx + math.cos(aa) * rr, cy + math.sin(aa) * rr, h * (1 - fr) - 10))
                cols.append(col * (0.85 + 0.15 * math.cos(aa - 0.8)))
        for s in range(ring):
            faces.append((0, 1 + (s + 1) % ring, 1 + s))
        for lv in range(2):
            o = 1 + lv * ring
            for s in range(ring):
                faces.append((o + s, o + (s + 1) % ring, o + ring + (s + 1) % ring, o + ring + s))
        mb.add(verts, faces, cols)
    export(mb, "Backdrop")
    cone_v = [(0, 0, 1)] + [(math.cos(2 * math.pi * s / 6), math.sin(2 * math.pi * s / 6), 0) for s in range(6)]
    cone_f = [(0, 1 + (s + 1) % 6, 1 + s) for s in range(6)] + [tuple(range(6, 0, -1))]
    for k in range(1700):
        a = rng.uniform(0, 6.28); rad = rng.uniform(75, 330)
        x, y = math.cos(a) * rad, math.sin(a) * rad
        if rad > 140:
            r = (rad - 140) / 26
            h0 = (20 + 30 * (0.5 + 0.5 * n3(math.cos(a) * 3, math.sin(a) * 3, r * 0.3))) * max(0, math.sin(math.pi * r / 11)) ** 0.7 + 8 * r / 12 - 6
        else:
            h0 = -4 + 8 * (rad - 75) / 65
        s = rng.uniform(5, 9) * (1 + rad / 300)
        col = mixc(C["leaf_dk"], C["hill"], rng.random() * 0.6)
        pines.add([(x + v[0] * s * 0.32, y + v[1] * s * 0.32, h0 + v[2] * s) for v in cone_v], cone_f, [col * 1.15] + [col] * 6)
    export(pines, "FarPines")


# ------------------------------------------------------------------ forest ring: positions for the Lake tree meshes
def tree_spots():
    """Writes Rooms/<Map>/trees.json. Only on request (build.py ... meshes trees_new), so a rebuild never moves the
    placed trees. TREES: count, avoid (circles x, y, r), pool_clear."""
    tc = dict(dict(count=230, avoid=[], pool_clear=12.0), **KG.opt(R, "TREES", {}))
    wl = KG.opt(R, "WATER_LEVEL", None)
    spots = []
    lanes = [np.array(v) for v in R.LANES.values()]
    dps = [d["p"] for d in doors().values()]
    tries = 0
    while len(spots) < tc["count"] and tries < 40000:
        tries += 1
        x, y = rng.uniform(-62, 62), rng.uniform(-62, 62)
        sd = sdp1(x, y)
        if not (2.5 < sd < 13.5):
            continue
        if any(math.dist((x, y), (cx, cy)) < cr for cx, cy, cr in tc["avoid"]):
            continue
        if min(math.dist((x, y), d) for d in dps) < 7:
            continue
        if any(min(math.dist((x, y), tuple(p)) for p in ln) < 6.0 for ln in lanes):
            continue
        if any(math.dist((x, y), p["c"]) < tc["pool_clear"] for p in G.pools):
            continue
        if wl and g1(x, y) < wl["z"] + 0.4:                  # never in the water
            continue
        if any(math.dist((x, y), (s["x"], s["y"])) < 3.2 for s in spots):
            continue
        kind = rng.choices(["Tree_A", "Tree_B", "Tree_Pine", "Tree_Slim"], [3, 3, 2, 2])[0]
        spots.append(dict(x=round(x, 2), y=round(y, 2), z=round(g1(x, y) - 0.3, 2), mesh=kind,
                          yaw=round(rng.uniform(0, 360), 1), s=round(rng.uniform(0.85, 1.35), 2)))
    json.dump(dict(trees=spots), open(os.path.join(KG.room_dir(R), "trees.json"), "w"), indent=0)
    print("tree spots:", len(spots))


# ------------------------------------------------------------------ invisible walls along the edge of the playable area
def walls():
    """One closed strip, 24 m over the ground. Hidden in game; the editor script makes it block Pawn only."""
    mb = MB()
    verts, faces = [], []
    for (x, y) in WALLS:
        g = g1(x, y)
        verts += [(x, y, g - 3.0), (x, y, g + 24.0)]
    n = len(WALLS)
    for k in range(n):
        a, b = 2 * k, 2 * ((k + 1) % n)
        faces.append((a, b, b + 1, a + 1))
    mb.add(verts, faces, [C["water_lt"]] * len(verts), mode="both")   # hidden, so two-sided is fine here
    export(mb, "Walls")


def build(jobs=None):
    """Runs the jobs in a fixed order (the random sequence depends on it). jobs: None = all."""
    want = lambda k: jobs is None or k in jobs
    order = [("edge", edge_rocks), ("rocks", cover_rocks if KG.opt(R, "COVER_ROCKS", []) else None),
             ("trees", big_trees if KG.opt(R, "BIG_TREES", []) else None),
             ("extra", (lambda: R.extra_meshes(__import__(__name__))) if hasattr(R, "extra_meshes") else None),
             ("bridge", bridges if KG.opt(R, "BRIDGES", []) else None), ("gates", gates), ("water", water),
             ("bushes", bushes), ("backdrop", backdrop), ("walls", walls), ("cliffs", cliffs)]
    for k, fn in order:
        if fn and want(k):
            fn()
    if jobs and "trees_new" in jobs:
        tree_spots()
