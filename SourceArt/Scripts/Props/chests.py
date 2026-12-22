"""Props: stylized chests (anime / fantasy look), built in Blender, painted by baking, exported as FBX + textures.

Run:  blender -b --factory-startup --python chests.py -- basic [render] [fast]
Out:  SourceArt/Meshes/Props/Chests/SM_Chest_<Kind>_Base.fbx, SM_Chest_<Kind>_Lid.fbx (slots: Wood, Metal, Star; shared UVs)
      T_Chest_<Kind>_D.png    painted base color (sRGB)            \\ git-ignored: rebuild with this script
      T_Chest_<Kind>_ORM.png  R = occlusion, G = roughness, B = metal (linear: turn sRGB off in Unreal)
      previews/*.png with "render" (cel shading + outline, the look the game's toon material should reach)
      "fast" bakes a rough 1024 color texture and renders three views for a quick look (run without it before importing).

Modelled in Unreal numbers: meters, front (star) toward +X, width along Y, Z up, base pivot at the bottom center.
The lid's pivot is its hinge at the back: the Blueprint opens it with Pitch (front rises for positive Pitch).
The look comes from the texture, not from vertex colors: every part is unwrapped into one atlas and Cycles bakes
procedural paint into it: brush daubs and grain lines along each plank, warm light edges, shadows that shift toward
plum instead of black, painted sheen on the metal.
Rules that keep it clean: parts never share a surface (each layer stands out by its own amount, see OUT_*), faces that
can never be seen are deleted before unwrapping, and all rivets share one spot in the texture.
The base carries a UCX_ box for simple collision; the lid has none.
"""
import math, os, random, sys
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
OUT = os.path.join(ROOT, "SourceArt", "Meshes", "Props", "Chests")
MATS = ["wood", "wood_in", "metal", "star", "dark", "rivet"]

# How far each metal layer stands out from the wood. All different, so no two surfaces ever overlap.
OUT_STRAP, OUT_PLATE, OUT_POST, OUT_BAND, OUT_FOOT = 0.013, 0.016, 0.020, 0.025, 0.033


def hexc(s):
    return Vector([int(s[i:i + 2], 16) / 255 for i in (1, 3, 5)])


# One entry per chest kind. Sizes in meters (about a Skyrim chest: long and low).
KINDS = dict(
    basic=dict(
        W=1.10, D=0.64, H=0.43, skirt=0.055, rise=0.135, inset=0.115, straps=0.25, seed=5, tex=2048,
        taper=0.075, lid_taper=0.05,
        # plain wood and iron: gold is kept for the better chests
        wood_hi="#cfa070", wood_lt="#86593c", wood_dk="#4a2f25", wood_in_lt="#553829", wood_in_dk="#2d1d1a",
        metal_hi="#c2cdd3", metal_lt="#79848c", metal="#4c555e", metal_dk="#2a2e36", metal_shade="#5c5f70",
        star="#f1f5f6", star_dk="#8793a0", dark="#17141a", shade="#6a4560", glint=(0.62, 0.72, 0.82), rough=(0.45, 0.62),
    ),
)

K = None
rng = random.Random(1)
ACC = {"base": [], "lid": []}


# ------------------------------------------------------------------ part builders (all in base coordinates)
def add(target, bm, mat, bev=0.006, seg=2, gaxis=(0, 1, 0), tone=1.0, rivet=False, flat=False, seams=False, frame_=None):
    ACC[target].append(dict(bm=bm, mat=MATS.index(mat), bev=bev, seg=seg, gaxis=Vector(gaxis).normalized(),
                            tone=tone, seed=rng.uniform(0, 100), rivet=rivet, flat=flat, seams=seams, frame_=frame_))


def xbox(target, x0, x1, y0, y1, z0, z1, mat, **kw):
    lo, hi = (min(x0, x1), min(y0, y1), min(z0, z1)), (max(x0, x1), max(y0, y1), max(z0, z1))
    c = [(lo[i] + hi[i]) / 2 for i in range(3)]
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal([hi[i] - lo[i] for i in range(3)] + [1.0]))
    add(target, bm, mat, **kw)


def plank(target, o, along, up, out, L, h, t, mat="wood", wob=0.0028, **kw):
    """Hand-cut board: starts at o, runs L along `along`, h along `up`, its face at `out` 0; long edges waver a little."""
    o, A, U, N = Vector(o), Vector(along), Vector(up), Vector(out)
    m = max(2, int(L / 0.09))
    ph = [rng.uniform(0, 6.28) for _ in range(6)]
    bm = bmesh.new()
    rows = []
    for i in range(m + 1):
        s = L * i / m
        w = lambda k: wob * (math.sin(s * 9 + ph[k]) * 0.6 + math.sin(s * 23 + ph[k + 1]) * 0.4)
        dep = 0.0014 * math.sin(s * 11 + ph[4])
        p = o + A * s
        rows.append([bm.verts.new(p + U * (w(0)) + N * dep), bm.verts.new(p + U * (h + w(2)) + N * dep),
                     bm.verts.new(p + U * h - N * t), bm.verts.new(p - N * t)])
    for i in range(m):
        for k in range(4):
            bm.faces.new((rows[i][k], rows[i][(k + 1) % 4], rows[i + 1][(k + 1) % 4], rows[i + 1][k]))
    bm.faces.new(rows[0]); bm.faces.new(rows[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    add(target, bm, mat, bev=0.0065, gaxis=along, tone=rng.uniform(0.84, 1.14), **kw)


RING_NZ = 0.9


def ring(target, xo, yo, xi, yi, z0, z1, mat, **kw):
    """One-piece rectangular frame (no overlapping corners)."""
    bm = bmesh.new()
    cs = [(1, 1), (-1, 1), (-1, -1), (1, -1)]
    v = {(k, w, z): bm.verts.new((sx * (xo if w else xi), sy * (yo if w else yi), z1 if z else z0))
         for k, (sx, sy) in enumerate(cs) for w in (0, 1) for z in (0, 1)}
    for k in range(4):
        j = (k + 1) % 4
        for a, b in (((1, 0), (1, 1)), ((1, 1), (0, 1)), ((0, 1), (0, 0)), ((0, 0), (1, 0))):
            bm.faces.new((v[(k,) + a], v[(j,) + a], v[(j,) + b], v[(k,) + b]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    add(target, bm, mat, frame_=((xo + xi) / 2, (yo + yi) / 2), **kw)


def band(target, outer, inner, y0, y1, mat, **kw):
    """Closed slab between two profile lines (lists of (x, z), same length) swept from y0 to y1."""
    y0, y1 = sorted((y0, y1))
    bm = bmesh.new()
    m = len(outer)
    vo0 = [bm.verts.new((x, y0, z)) for x, z in outer]
    vo1 = [bm.verts.new((x, y1, z)) for x, z in outer]
    vi0 = [bm.verts.new((x, y0, z)) for x, z in inner]
    vi1 = [bm.verts.new((x, y1, z)) for x, z in inner]
    for k in range(m - 1):
        bm.faces.new((vo0[k], vo0[k + 1], vo1[k + 1], vo1[k]))
        bm.faces.new((vi0[k], vi1[k], vi1[k + 1], vi0[k + 1]))
        bm.faces.new((vo0[k], vi0[k], vi0[k + 1], vo0[k + 1]))
        bm.faces.new((vo1[k], vo1[k + 1], vi1[k + 1], vi1[k]))
    for k in (0, m - 1):
        bm.faces.new((vo0[k], vo1[k], vi1[k], vi0[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    add(target, bm, mat, **kw)


def slab(target, poly, origin, eu, ev, en, t0, t1, mat, round_=0.005, **kw):
    """2D polygon (u, v) on the plane origin + u*eu + v*ev, extruded along en from t0 to t1, with a rounded front rim."""
    bm = bmesh.new()
    O, U, V, N = Vector(origin), Vector(eu), Vector(ev), Vector(en)
    tm = t1 - round_
    a = [bm.verts.new(O + U * u + V * v + N * t0) for u, v in poly]
    b = [bm.verts.new(O + U * u + V * v + N * tm) for u, v in poly]
    back, cap = bm.faces.new(a), bm.faces.new(b)
    n = len(poly)
    for k in range(n):
        bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    for e in back.edges[:] + cap.edges[:] + [bm.edges.get((a[k], b[k])) for k in (0, n // 2)]:
        e.seam = True
    if round_ > 0:                                                           # two inset steps = a rounded edge
        for w, up in ((0.3, 0.7), (0.7, 0.3)):
            bmesh.ops.inset_region(bm, faces=[cap], thickness=round_ * w, depth=0.0, use_even_offset=True)
            for v in cap.verts:
                v.co += N * round_ * up
    bmesh.ops.triangulate(bm, faces=[back, cap], quad_method="BEAUTY", ngon_method="BEAUTY")
    add(target, bm, mat, bev=0.0, seams=True, **kw)


def frame(n):
    """Rotation whose Z is n and whose Y points up (so painted top light lands on top)."""
    n = Vector(n).normalized()
    up = Vector((0, 0, 1)) if abs(n.z) < 0.9 else Vector((-1, 0, 0))
    x = up.cross(n).normalized()
    return Matrix((x, n.cross(x), n)).transposed().to_4x4()


def lathe(target, c, n, prof, mat, segs=12, **kw):
    """Turned shape: (radius, height) points along direction n, standing on c. The underside stays open."""
    bm = bmesh.new()
    rows = []
    for r, h in prof:
        if r < 1e-6:
            rows.append([bm.verts.new((0, 0, h))] * segs)
        else:
            rows.append([bm.verts.new((r * math.cos(2 * math.pi * k / segs), r * math.sin(2 * math.pi * k / segs), h)) for k in range(segs)])
    for a, b in zip(rows, rows[1:]):
        for k in range(segs):
            vs = []
            for v in (a[k], a[(k + 1) % segs], b[(k + 1) % segs], b[k]):
                if v not in vs:
                    vs.append(v)
            bm.faces.new(vs)
    for i, (a, b) in enumerate(zip(rows, rows[1:])):                         # cut lengthwise, and at every steep step
        if a[0] is not b[0] and max(prof[i][0], prof[i + 1][0]) > 0 and min(prof[i][0], prof[i + 1][0]) > 1e-6:
            bm.edges.get((a[0], b[0])).seam = True
        if i > 0 and prof[i][0] > 1e-6:
            d0, d1 = (Vector(prof[i]) - Vector(prof[i - 1])).normalized(), (Vector(prof[i + 1]) - Vector(prof[i])).normalized()
            if d0.dot(d1) < 0.6:
                for k in range(segs):
                    bm.edges.get((a[k], a[(k + 1) % segs])).seam = True
    bmesh.ops.transform(bm, matrix=Matrix.Translation(c) @ frame(n), verts=bm.verts)
    bm.normal_update()
    add(target, bm, mat, bev=0.0, seams=True, **kw)


def rivet(target, p, n, r=0.0125):
    lathe(target, Vector(p) - Vector(n) * 0.001, n, [(r, 0), (r * 0.86, r * 0.42), (r * 0.45, r * 0.68), (0, r * 0.76)],
          "rivet", segs=10, rivet=True)


def rivet_line(target, p0, p1, n, spacing=0.09, end=0.05):
    p0, p1 = Vector(p0), Vector(p1)
    L = (p1 - p0).length
    k = max(1, round((L - 2 * end) / spacing))
    for i in range(k + 1):
        rivet(target, p0.lerp(p1, (end + (L - 2 * end) * i / k) / L), n)


def burst_star(target, c, eu, ev, en, R, h, t0):
    """The Pathfinder star (user's reference): eight slim ridged arms, long up and down, shorter sideways, half as long
    on the diagonals, with blunt tips. R = length of the upper arm."""
    C, U, V, N = Vector(c), Vector(eu), Vector(ev), Vector(en)
    arms = [0.86, 0.53, 1.0, 0.53, 0.86, 0.53, 1.09, 0.53]                    # counter-clockwise from +u
    bm = bmesh.new()
    top = bm.verts.new(C + N * h)
    rim, low, ridge = [], [], []
    def outer(a, q, off=0.0):
        d, o = U * math.cos(a) + V * math.sin(a), V * math.cos(a) - U * math.sin(a)
        p = C + d * q + o * off
        rim.append(bm.verts.new(p + N * 0.002)); low.append(bm.verts.new(p + N * t0))
    for k, L in enumerate(arms):
        a = math.pi / 4 * k
        ridge.append(bm.verts.new(C + (U * math.cos(a) + V * math.sin(a)) * R * (L - 0.02) + N * 0.0045))
        outer(a, R * L, -R * 0.018); outer(a, R * L, R * 0.018)
        outer(a + math.pi / 8, R * 0.2)
    n = len(rim)
    for k in range(8):
        i = 3 * k
        bm.faces.new((top, rim[i - 1], rim[i], ridge[k])); bm.faces.new((ridge[k], rim[i], rim[i + 1]))
        bm.faces.new((top, ridge[k], rim[i + 1], rim[i + 2]))
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((rim[i], low[i], low[j], rim[j]))
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if top in f.verts])
    bm.normal_update()
    if next(f for f in bm.faces if top in f.verts).normal.dot(N) < 0:
        bmesh.ops.reverse_faces(bm, faces=bm.faces)
    add(target, bm, "star", bev=0.0, flat=True)


# ------------------------------------------------------------------ polylines (lid profile)
def seg_normal(p, q):
    t = (Vector(q) - Vector(p)).normalized()
    return Vector((t.y, -t.x))                             # outward for counter-clockwise (x right, z up)


def offset_line(pts, d):
    out = []
    for i, p in enumerate(pts):
        ns = []
        if i > 0:
            ns.append(seg_normal(pts[i - 1], p))
        if i < len(pts) - 1:
            ns.append(seg_normal(p, pts[i + 1]))
        m = (ns[0] + ns[-1]).normalized()
        out.append(tuple(Vector(p) + m * (d / max(m.dot(ns[0]), 0.3))))
    return out


def sub_line(pts, s0, s1):
    """Part of a polyline between arc lengths s0 and s1 (and the cumulative lengths of its points)."""
    cum = [0.0]
    for i in range(1, len(pts)):
        cum.append(cum[-1] + (Vector(pts[i]) - Vector(pts[i - 1])).length)
    def at(s):
        for i in range(1, len(pts)):
            if s <= cum[i] or i == len(pts) - 1:
                t = (s - cum[i - 1]) / max(cum[i] - cum[i - 1], 1e-9)
                return tuple(Vector(pts[i - 1]).lerp(Vector(pts[i]), min(max(t, 0), 1)))
    return [at(s0)] + [pts[i] for i in range(len(pts)) if s0 < cum[i] < s1] + [at(s1)], cum


# ------------------------------------------------------------------ the chest
def build_chest():
    W, D, H = K["W"], K["D"], K["H"]
    hx, hy, ys = D / 2, W / 2, K["straps"]
    zb0, zb1, zt0 = 0.022, 0.092, H - 0.064                                   # bottom band, start of the top band
    P = zt0 - zb1                                                             # visible panel height

    # ---------------- base: inside and planks
    xbox("base", -hx + 0.03, hx - 0.03, -hy + 0.03, hy - 0.03, 0.03, 0.075, "wood_in", bev=0.0)
    n, g = 3, 0.006
    for k in range(4):                                                        # inner boards
        za, zc = 0.075 + (H - 0.09) * k / 4, 0.075 + (H - 0.09) * (k + 1) / 4
        for s in (1, -1):
            xbox("base", s * (hx - 0.03), s * (hx - 0.056), -hy + 0.03, hy - 0.03, za, zc, "wood_in", bev=0.004, seg=1, tone=rng.uniform(0.85, 1.12))
            xbox("base", -hx + 0.056, hx - 0.056, s * (hy - 0.03), s * (hy - 0.056), za, zc, "wood_in", bev=0.004, seg=1, gaxis=(1, 0, 0), tone=rng.uniform(0.85, 1.12))
    z0, z1 = zb1 - 0.012, zt0 + 0.012
    ph = (z1 - z0 - g * (n - 1)) / n
    for i in range(n):
        za = z0 + i * (ph + g)
        for s in (1, -1):
            plank("base", (s * hx, -hy + 0.02, za), (0, 1, 0), (0, 0, 1), (s, 0, 0), 2 * hy - 0.04, ph, 0.03)
            plank("base", (-hx + 0.02, s * hy, za), (1, 0, 0), (0, 0, 1), (0, s, 0), 2 * hx - 0.04, ph, 0.03)

    # ---------------- base: metal frame (one-piece bands, posts between them, feet under the corners)
    ring("base", hx + OUT_BAND, hy + OUT_BAND, hx - 0.04, hy - 0.04, zb0, zb1, "metal", bev=0.009)
    ring("base", hx + OUT_BAND, hy + OUT_BAND, hx - 0.062, hy - 0.062, zt0, H, "metal", bev=0.009)
    for z in ((zt0 + H) / 2, (zb0 + zb1) / 2 + 0.012):                       # (top first: rivet 1 is the painted one)
        low = z < H / 2
        for s in (1, -1):
            e = 0.10 if low else 0.05
            rivet_line("base", (s * (hx + OUT_BAND), -hy, z), (s * (hx + OUT_BAND), hy, z), (s, 0, 0), end=e)
            rivet_line("base", (-hx, s * (hy + OUT_BAND), z), (hx, s * (hy + OUT_BAND), z), (0, s, 0), end=e)
    for sx in (1, -1):
        for sy in (1, -1):
            xbox("base", sx * (hx - 0.022), sx * (hx + OUT_POST), sy * (hy - 0.022), sy * (hy + OUT_POST), zb1 - 0.02, zt0 + 0.02, "metal", bev=0.009)
            xbox("base", sx * (hx - 0.075), sx * (hx + OUT_FOOT), sy * (hy - 0.075), sy * (hy + OUT_FOOT), 0.0, 0.066, "metal", bev=0.011)
            rivet("base", (sx * (hx + OUT_FOOT), sy * (hy - 0.022), 0.036), (sx, 0, 0), 0.0135)
            rivet("base", (sx * (hx - 0.022), sy * (hy + OUT_FOOT), 0.036), (0, sy, 0), 0.0135)
    for s in (1, -1):                                                         # upright straps, in line with the lid straps
        for y in (-ys, ys):
            xbox("base", s * (hx - 0.01), s * (hx + OUT_STRAP), y - 0.032, y + 0.032, zb1 - 0.02, zt0 + 0.02, "metal", bev=0.007)
            zr = [zb1 + P * f for f in (0.14, 0.38, 0.62, 0.86)]
            for z in zr:
                rivet("base", (s * (hx + OUT_STRAP), y, z), (s, 0, 0))

    # straight corner plates beside the posts, riveted like the straps
    for sx in (1, -1):
        for sy in (1, -1):
            xbox("base", sx * (hx - 0.01), sx * (hx + OUT_PLATE), sy * (hy - 0.068), sy * (hy - 0.012), zb1 - 0.02, zt0 + 0.02, "metal", bev=0.007)
            xbox("base", sx * (hx - 0.068), sx * (hx - 0.012), sy * (hy - 0.01), sy * (hy + OUT_PLATE), zb1 - 0.02, zt0 + 0.02, "metal", bev=0.007)
            for f in (0.14, 0.38, 0.62, 0.86):
                rivet("base", (sx * (hx + OUT_PLATE), sy * (hy - 0.044), zb1 + P * f), (sx, 0, 0))
                rivet("base", (sx * (hx - 0.044), sy * (hy + OUT_PLATE), zb1 + P * f), (0, sy, 0))

    # ---------------- lid (in base coordinates; the hinge becomes its pivot)
    zl = H + 0.004
    a, s_, r, i_ = hx, K["skirt"], K["rise"], K["inset"]
    prof = [(a, zl), (a, zl + s_), (a - i_, zl + s_ + r), (-(a - i_), zl + s_ + r), (-a, zl + s_), (-a, zl)]
    core = [(a, zl + 0.02)] + prof[1:-1] + [(-a, zl + 0.02)]                  # starts inside the rim band
    band("lid", offset_line(core, -0.028), offset_line(core, -0.046), -hy + 0.02, hy - 0.02, "wood_in", bev=0.0)
    for (p, q, nk) in ((prof[1], prof[2], 2), (prof[2], prof[3], 3), (prof[3], prof[4], 2)):
        A, B = Vector(p), Vector(q)
        nrm, d = seg_normal(p, q), (B - A).normalized()
        L = (B - A).length
        h = (L - g * (nk - 1)) / nk
        for k in range(nk):
            o = A + d * (k * (h + g))
            plank("lid", (o.x, -hy + 0.02, o.y), (0, 1, 0), (d.x, 0, d.y), (nrm.x, 0, nrm.y), 2 * hy - 0.04, h, 0.028)
    for s in (1, -1):                                                         # end boards, cut along the profile
        h = s_ + r
        nb = 3
        for k in range(nb):
            za, zz = h * k / nb + 0.002, h * (k + 1) / nb - 0.002
            wx = lambda z: a - i_ * max(0.0, z - s_) / r - 0.004
            zsn = [za] + ([s_] if za < s_ < zz else []) + [zz]
            pts = [(wx(z), zl + z) for z in zsn] + [(-wx(z), zl + z) for z in reversed(zsn)]
            slab("lid", pts, (0, s * (hy - 0.046), 0), (1, 0, 0), (0, 0, 1), (0, s, 0), 0.0, 0.044 + 0.001 * k, "wood",
                 round_=0.005, gaxis=(1, 0, 0), tone=rng.uniform(0.84, 1.14))
    ring("lid", hx + OUT_BAND, hy + OUT_BAND, hx - 0.056, hy - 0.056, zl, zl + s_ + 0.006, "metal", bev=0.009)
    zr = zl + s_ / 2 + 0.003
    for s in (1, -1):
        rivet_line("lid", (s * (hx + OUT_BAND), -hy, zr), (s * (hx + OUT_BAND), hy, zr), (s, 0, 0))
    for s in (1, -1):
        rivet_line("lid", (-hx, s * (hy + OUT_BAND), zr), (hx, s * (hy + OUT_BAND), zr), (0, s, 0))
    pf = [(a, zl + 0.03)] + prof[1:-1] + [(-a, zl + 0.03)]                    # metal starts inside the rim band
    for y in (-ys, ys):                                                       # (no middle strap: the stars lie there)
        band("lid", offset_line(pf, OUT_STRAP), offset_line(pf, -0.006), y - 0.032, y + 0.032, "metal", bev=0.007)
    for s in (1, -1):
        band("lid", offset_line(pf, 0.021), offset_line(pf, -0.04), s * (hy - 0.03), s * (hy + OUT_POST), "metal", bev=0.009)
    _, cum = sub_line(pf, 0, 0)
    for vi in (2, 3):
        line, _ = sub_line(pf, cum[vi] - 0.034, cum[vi] + 0.034)
        band("lid", offset_line(line, 0.017), offset_line(line, -0.006), -hy + 0.01, hy - 0.01, "metal", bev=0.007)
    for k in (1, 2, 3):                                                       # rivets on lid straps and end frames
        p, q = Vector(pf[k]), Vector(pf[k + 1])
        nrm = seg_normal(pf[k], pf[k + 1])
        L = (q - p).length
        fr = (0.3, 0.6) if k == 1 else ((0.4, 0.7) if k == 3 else (0.2, 0.4, 0.6, 0.8))
        for f in fr:
            c = p.lerp(q, f)
            for y in (-ys, ys):
                rivet("lid", (c.x + nrm.x * OUT_STRAP, y, c.y + nrm.y * OUT_STRAP), (nrm.x, 0, nrm.y))
        cnt = 2 if k != 2 else 4
        for j in range(cnt):
            c = p.lerp(q, (j + 0.5) / cnt) - nrm * 0.011
            for s in (1, -1):
                rivet("lid", (c.x, s * (hy + OUT_POST), c.y), (0, s, 0))
    # the star, twice, lying straight on the boards: on the sloped front and large on the lid top (the game camera looks down)
    A, B = Vector(prof[1]), Vector(prof[2])
    ev, en = (B - A).normalized(), seg_normal(prof[1], prof[2])
    c = Vector((A.x, 0, A.y)) + Vector((ev.x, 0, ev.y)) * 0.076 + Vector((en.x, 0, en.y)) * 0.002   # clears the uneven boards
    burst_star("lid", c, (0, 1, 0), (ev.x, 0, ev.y), (en.x, 0, en.y), 0.061, 0.014, -0.0035)
    burst_star("lid", (0.006, 0, prof[2][1] + 0.002), (0, 1, 0), (-1, 0, 0), (0, 0, 1), 0.15, 0.024, -0.004)

    # hinge barrels at the back
    hz, hxb = zl - 0.002, -hx - OUT_BAND - 0.006
    for y in (-ys, ys):
        lathe("base", (hxb, y - 0.045, hz), (0, 1, 0), [(0, 0), (0.0125, 0.0), (0.0135, 0.003), (0.0135, 0.087), (0.0125, 0.09), (0, 0.09)], "metal", segs=12)
    return (hxb, 0.0, hz)


# ------------------------------------------------------------------ objects, UVs, baking
def warp(co):
    """Whole-chest shape: the base narrows toward the ground, the lid toward its top."""
    H = K["H"]
    if co.z < H:
        s = 1 - K["taper"] * (1 - co.z / H)
        return Vector((co.x * s, co.y * s, co.z))
    s = 1 - K["lid_taper"] * max(0.0, co.z - H - K["skirt"]) / K["rise"]
    return Vector((co.x, co.y * s, co.z))


def make_obj(name, parts, origin):
    bm_all = bmesh.new()
    lay_g = bm_all.verts.layers.float_vector.new("gaxis")
    lay_t = bm_all.verts.layers.float.new("tone")
    lay_s = bm_all.verts.layers.float.new("seed")
    lay_r = bm_all.faces.layers.int.new("rivet")                             # 0 = normal part, else rivet number
    lay_u = bm_all.faces.layers.int.new("seams")
    lay_f = bm_all.faces.layers.int.new("side")
    nriv = 0
    for p in parts:
        bm = p["bm"]
        bm.normal_update()
        if p["bev"] > 0:
            edges = [e for e in bm.edges if e.is_manifold and e.calc_face_angle(0.0) > 0.5]
            if edges:
                verts = list({v for e in edges for v in e.verts})
                bmesh.ops.bevel(bm, geom=verts + edges, offset=p["bev"], offset_type="OFFSET", segments=p["seg"],
                                profile=0.5, affect="EDGES", clamp_overlap=True)
        if p["rivet"]:
            nriv += 1
        vmap = {}
        for v in bm.verts:
            nv = bm_all.verts.new(warp(v.co) - Vector(origin))
            nv[lay_g] = p["gaxis"]; nv[lay_t] = p["tone"]; nv[lay_s] = p["seed"]
            vmap[v] = nv
        for f in bm.faces:
            nf = bm_all.faces.new([vmap[v] for v in f.verts])
            nf.material_index = p["mat"]
            nf.smooth = not p["flat"]
            nf[lay_r] = nriv if p["rivet"] else 0
            nf[lay_u] = int(p["seams"])
            if p["frame_"] and abs(f.normal.z) > RING_NZ:                     # which side of a flat frame this is
                c = f.calc_center_median()
                dx, dy = abs(c.x) - p["frame_"][0], abs(c.y) - p["frame_"][1]
                nf[lay_f] = (1 if c.x > 0 else 2) if dx > dy else (3 if c.y > 0 else 4)
        for e in bm.edges:
            if e.seam:
                bm_all.edges.get((vmap[e.verts[0]], vmap[e.verts[1]])).seam = True
        bm.free()
    n0 = len(bm_all.faces)
    cull_hidden(bm_all, lay_r, name.endswith("Base"))
    for e in bm_all.edges:
        e.smooth = not (len(e.link_faces) == 2 and e.calc_face_angle(0.0) > math.radians(42))
    me = bpy.data.meshes.new(name)
    bm_all.to_mesh(me)
    print("%-24s %d of %d faces kept" % (name, len(bm_all.faces), n0))
    bm_all.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    wn = ob.modifiers.new("WeightedNormal", "WEIGHTED_NORMAL")
    wn.mode = "FACE_AREA"; wn.weight = 50; wn.keep_sharp = True
    print("%-24s %6d verts %6d tris" % (name, len(me.vertices), sum(len(p.vertices) - 2 for p in me.polygons)))
    return ob


def cull_hidden(bm, lay_r, is_base):
    """Delete faces no ray can leave from: backs of boards, ends buried in metal, the underside on the ground."""
    bm.normal_update()
    tree = BVHTree.FromBMesh(bm)
    r2 = random.Random(7)
    dirs = []
    while len(dirs) < 60:
        d = Vector((r2.uniform(-1, 1), r2.uniform(-1, 1), r2.uniform(-1, 1)))
        if 0.1 < d.length < 1:
            dirs.append(d.normalized())
    dead = []
    for f in bm.faces:
        if f[lay_r]:
            continue
        if is_base and f.normal.z < -0.95 and f.calc_center_median().z < 0.045:
            dead.append(f); continue
        vs = [v.co for v in f.verts]
        c = f.calc_center_median()
        if len(vs) == 4:
            nu = min(14, 2 + int((vs[1] - vs[0]).length / 0.03)); nv = min(14, 2 + int((vs[3] - vs[0]).length / 0.03))
            pts = [vs[0].lerp(vs[1], (i + .5) / nu).lerp(vs[3].lerp(vs[2], (i + .5) / nu), (j + .5) / nv) for i in range(nu) for j in range(nv)]
        else:
            pts = [c] + [c.lerp(v, 0.5) for v in vs] + [c.lerp(v, 0.9) for v in vs]
        n = f.normal
        seen = any(d.dot(n) > 0.05 and tree.ray_cast(p + n * 0.0004, d, 5.0)[0] is None for p in pts for d in dirs)
        if not seen:
            dead.append(f)
    bmesh.ops.delete(bm, geom=dead, context="FACES")


def face_ints(me, name):
    ids = [0] * len(me.polygons)
    me.attributes[name].data.foreach_get("value", ids)
    return ids


def unwrap(objs):
    """UVs for everything except repeated rivets; those copy the first rivet, parked one tile over while baking.
    Boxes and planks: smart projection. Cut-out plates, turned parts and tubes: along the seams their builders set."""
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
        o.data.uv_layers.new(name="UVMap")
    bpy.context.view_layer.objects.active = objs[0]
    bpy.context.scene.tool_settings.mesh_select_mode = (False, False, True)

    def select(want):
        for n, o in enumerate(objs):
            me = o.data
            riv, sm = face_ints(me, "rivet"), face_ints(me, "seams")
            me.vertices.foreach_set("select", [False] * len(me.vertices))
            me.edges.foreach_set("select", [False] * len(me.edges))
            me.polygons.foreach_set("select", [(r == 0 or (n == 0 and r == 1)) and want(s) for r, s in zip(riv, sm)])

    select(lambda s: s == 0)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(50), island_margin=0.002, scale_to_bounds=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    for o in objs:                                                           # pull the four strips of each flat frame apart
        uv = o.data.uv_layers.active.data
        for p, k in zip(o.data.polygons, face_ints(o.data, "side")):
            for l in p.loop_indices if k else ():
                uv[l].uv.x += 10.0 * k
    select(lambda s: s == 1)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.uv.unwrap(method="ANGLE_BASED", margin=0.002)
    bpy.ops.object.mode_set(mode="OBJECT")
    select(lambda s: True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.uv.select_all(action="SELECT")
    bpy.ops.uv.average_islands_scale()
    bpy.ops.uv.pack_islands(rotate=True, margin=0.0025, margin_method="FRACTION", shape_method="CONCAVE")
    bpy.ops.object.mode_set(mode="OBJECT")
    used = 0.0
    for n, o in enumerate(objs):
        uv = o.data.uv_layers.active.data
        for p, k in zip(o.data.polygons, face_ints(o.data, "rivet")):
            if k == 0 or (n == 0 and k == 1):
                q = [uv[l].uv for l in p.loop_indices]
                used += abs(sum(q[i - 1].x * q[i].y - q[i].x * q[i - 1].y for i in range(len(q)))) / 2
    size = 1024                                                              # islands on top of each other would bleed paint
    grid = np.zeros((size, size), np.int32)
    for n, o in enumerate(objs):
        o.data.calc_loop_triangles()
        uv = o.data.uv_layers.active.data
        riv = face_ints(o.data, "rivet")
        for t in o.data.loop_triangles:
            if riv[t.polygon_index] == 0 or (n == 0 and riv[t.polygon_index] == 1):
                q = np.array([uv[l].uv for l in t.loops]) * size
                x0, y0 = np.maximum(np.floor(q.min(0)).astype(int), 0)
                x1, y1 = np.minimum(np.ceil(q.max(0)).astype(int) + 1, size)
                X, Y = np.meshgrid(np.arange(x0, x1) + 0.5137, np.arange(y0, y1) + 0.4871)
                e = [(q[i - 2][0] - q[i][0]) * (Y - q[i][1]) - (q[i - 2][1] - q[i][1]) * (X - q[i][0]) for i in range(3)]
                grid[y0:y1, x0:x1] += ((e[0] > 0) & (e[1] > 0) & (e[2] > 0)) | ((e[0] < 0) & (e[1] < 0) & (e[2] < 0))
    print("atlas used: %.0f%%, overlapping: %.2f%%" % (used * 100, 100.0 * (grid > 1).mean()))
    src = None
    for o in objs:
        me = o.data
        uv = me.uv_layers.active.data
        groups = {}
        for p, i in zip(me.polygons, face_ints(me, "rivet")):
            if i:
                groups.setdefault(i, []).extend(p.loop_indices)
        for i in sorted(groups):
            if src is None:
                src = [uv[l].uv.copy() for l in groups[i]]
                continue
            for l, c in zip(groups[i], src):
                uv[l].uv = (c.x + 1.0, c.y)


def unpark(objs):
    for o in objs:
        for d in o.data.uv_layers.active.data:
            if d.uv.x > 1.0:
                d.uv.x -= 1.0


class NB:
    """Small helper for building shader node graphs."""
    def __init__(self, mat):
        mat.use_nodes = True
        self.nt = mat.node_tree
        self.nt.nodes.clear()

    def link_or_set(self, x, sock):
        if isinstance(x, bpy.types.NodeSocket):
            self.nt.links.new(x, sock)
        else:
            sock.default_value = x

    def n(self, typ, inputs=None, **props):
        node = self.nt.nodes.new(typ)
        for k, v in props.items():
            setattr(node, k, v)
        for k, v in (inputs or {}).items():
            self.link_or_set(v, node.inputs[k])
        return node

    def vm(self, op, a, b=None, scale=None):
        node = self.nt.nodes.new("ShaderNodeVectorMath"); node.operation = op
        self.link_or_set(a, node.inputs[0])
        if b is not None:
            self.link_or_set(b, node.inputs[1])
        if scale is not None:
            self.link_or_set(scale, node.inputs[3])
        return node.outputs["Value"] if op in ("DOT_PRODUCT", "LENGTH", "DISTANCE") else node.outputs["Vector"]

    def m(self, op, a, b=0.0):
        node = self.nt.nodes.new("ShaderNodeMath"); node.operation = op
        self.link_or_set(a, node.inputs[0])
        self.link_or_set(b, node.inputs[1])
        return node.outputs[0]

    def mr(self, x, f0, f1, t0, t1):
        return self.n("ShaderNodeMapRange", {"Value": x, "From Min": f0, "From Max": f1, "To Min": t0, "To Max": t1}).outputs["Result"]

    def ramp(self, x, stops):
        r = self.n("ShaderNodeValToRGB")
        r.color_ramp.interpolation = "EASE"
        els = r.color_ramp.elements
        while len(els) < len(stops):
            els.new(0.5)
        for e, (pos, col) in zip(els, stops):
            e.position = pos; e.color = (col[0], col[1], col[2], 1.0)
        self.nt.links.new(x, r.inputs[0])
        return r.outputs[0]


    def mix(self, f, a, b):
        """a where f = 0, b where f = 1 (colors)."""
        return self.vm("ADD", self.vm("SCALE", a, scale=self.m("SUBTRACT", 1.0, f)), self.vm("SCALE", b, scale=f))

    def noise(self, x, y, z, detail=2.0):
        v = self.n("ShaderNodeCombineXYZ", {"X": x, "Y": y, "Z": z}).outputs[0]
        return self.n("ShaderNodeTexNoise", {"Vector": v, "Scale": 1.0, "Detail": detail}).outputs["Fac"]

    def daubs(self, x, y, z):
        """One random value per brush daub (stretched cells)."""
        v = self.n("ShaderNodeCombineXYZ", {"X": x, "Y": y, "Z": z}).outputs[0]
        c = self.n("ShaderNodeTexVoronoi", {"Vector": v, "Scale": 1.0}, feature="SMOOTH_F1").outputs["Color"]
        return self.n("ShaderNodeSeparateXYZ", {"Vector": c}).outputs["X"]


def finish(nb, col, hi, shade, top, ao_dist, ao_lo, edge, rough, metal, mode):
    """Shared last layers: plum crevices, light worn edges, darker toward the ground. mode: color or orm."""
    geo = nb.n("ShaderNodeNewGeometry")
    ao = nb.n("ShaderNodeAmbientOcclusion", {"Distance": ao_dist}, samples=24, only_local=True).outputs["AO"]
    if mode == "orm":
        c = nb.n("ShaderNodeCombineXYZ", {"X": nb.mr(ao, 0.0, 1.0, 0.35, 1.0), "Y": rough, "Z": metal}).outputs[0]
    else:
        pos = geo.outputs["Position"]
        occ = nb.m("MULTIPLY", nb.mr(ao, ao_lo, 0.92, 1.0, 0.0), 0.8)
        c = nb.mix(occ, col, nb.vm("MULTIPLY", col, shade))
        bev = nb.n("ShaderNodeBevel", {"Radius": 0.006}, samples=12)
        e = nb.mr(nb.vm("DOT_PRODUCT", bev.outputs["Normal"], geo.outputs["Normal"]), 0.985, 0.92, 0.0, 1.0)
        brk = nb.mr(nb.n("ShaderNodeTexNoise", {"Vector": pos, "Scale": 22.0, "Detail": 1.0}).outputs["Fac"], 0.36, 0.56, 0.25, 1.0)
        open_ = nb.mr(ao, 0.66, 0.92, 0.0, 1.0)                               # never highlight inside a crevice
        c = nb.mix(nb.m("MULTIPLY", nb.m("MULTIPLY", nb.m("MULTIPLY", e, brk), open_), edge), c, hi)
        z = nb.n("ShaderNodeSeparateXYZ", {"Vector": pos}).outputs["Z"]
        low = nb.m("MULTIPLY", nb.mr(z, 0.0, top * 0.6, 1.0, 0.0), 0.42)
        c = nb.mix(low, c, nb.vm("MULTIPLY", c, shade))
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": c}).outputs[0]})


def wood_mat(name, hi, lt, dk, shade, top, ao_dist, ao_lo, edge, mode):
    mat = bpy.data.materials.new(name); nb = NB(mat)
    geo = nb.n("ShaderNodeNewGeometry")
    ga = nb.n("ShaderNodeAttribute", attribute_name="gaxis").outputs["Vector"]
    tn = nb.n("ShaderNodeAttribute", attribute_name="tone").outputs["Fac"]
    sd = nb.n("ShaderNodeAttribute", attribute_name="seed").outputs["Fac"]
    pos = geo.outputs["Position"]
    al = nb.vm("DOT_PRODUCT", pos, ga)
    nrm = nb.vm("SCALE", nb.vm("FLOOR", nb.vm("ADD", nb.vm("SCALE", geo.outputs["True Normal"], scale=5.0), (0.5, 0.5, 0.5))), scale=0.2)
    ac = nb.vm("DOT_PRODUCT", pos, nb.vm("NORMALIZE", nb.vm("CROSS_PRODUCT", ga, nrm)))   # (rounded normal: no grain jump inside a board)
    mul = lambda a, b: nb.m("MULTIPLY", a, b)
    # broad brush daubs along the board, over a soft light / dark drift
    d1 = nb.daubs(mul(ac, 46.0), mul(al, 4.5), sd)
    drift = nb.noise(mul(ac, 9.0), mul(al, 2.2), nb.m("ADD", sd, 40.0), 1.0)
    t = nb.m("ADD", mul(d1, 0.42), mul(drift, 0.62))
    col = nb.ramp(t, [(0.26, dk), (0.52, lt), (0.86, lt.lerp(hi, 0.45))])
    # grain: contour lines of a stretched noise, which bend around "knots" like real boards
    n = nb.noise(mul(ac, 11.0), mul(al, 1.3), nb.m("ADD", sd, 11.0), 1.0)
    fr = nb.m("FRACT", mul(n, 9.0))
    line = nb.mr(nb.m("ABSOLUTE", nb.m("SUBTRACT", fr, 0.5)), 0.0, 0.12, 1.0, 0.0)
    fade = nb.mr(nb.noise(mul(ac, 20.0), mul(al, 4.0), nb.m("ADD", sd, 77.0), 1.0), 0.34, 0.56, 0.0, 0.85)
    col = nb.mix(mul(line, fade), col, nb.vm("MULTIPLY", dk, shade * 1.35))
    lit = nb.mr(nb.m("ABSOLUTE", nb.m("SUBTRACT", fr, 0.68)), 0.0, 0.08, 1.0, 0.0)      # light lip beside each line
    col = nb.mix(mul(mul(lit, fade), 0.5), col, hi)
    col = nb.vm("SCALE", col, scale=tn)
    finish(nb, col, hi, shade, top, ao_dist, ao_lo, edge, 0.72, 0.0, mode)
    return mat


def metal_mat(name, hi, lt, mid, dk, shade, top, mode, lift=0.0, ao_dist=0.028, facet=0.0):
    mat = bpy.data.materials.new(name); nb = NB(mat)
    geo = nb.n("ShaderNodeNewGeometry")
    pos = geo.outputs["Position"]
    nrm = nb.n("ShaderNodeSeparateXYZ", {"Vector": geo.outputs["Normal"]})
    nz = nb.m("ADD", nrm.outputs["Z"], nb.m("MULTIPLY", nrm.outputs["Y"], -2.0 * facet))   # facet: one side of a ridge lighter
    p = nb.n("ShaderNodeSeparateXYZ", {"Vector": pos})
    x, y, z = p.outputs["X"], p.outputs["Y"], p.outputs["Z"]
    mul, plus = (lambda a, b: nb.m("MULTIPLY", a, b)), (lambda a, b: nb.m("ADD", a, b))
    diag = plus(plus(y, mul(x, 0.9)), mul(z, 0.75))                            # slanted sheen, as painted on metal
    daub = nb.daubs(mul(diag, 15.0), mul(nb.m("SUBTRACT", y, z), 6.0), mul(x, 9.0))
    sheen = nb.mr(nb.noise(mul(diag, 6.5), 3.0, 0.0, 0.0), 0.55, 0.64, 0.0, 1.0)
    t = plus(plus(nb.mr(nz, -1.0, 1.0, 0.1 + lift, 0.82 + lift), mul(daub, 0.16)), mul(sheen, 0.13))
    col = nb.ramp(t, [(0.2, dk), (0.5, mid), (0.72, lt), (0.98, lt.lerp(hi, 0.6))])
    finish(nb, col, hi, shade, top, ao_dist, 0.3, 0.85, nb.mr(daub, 0.0, 1.0, *K["rough"]), 1.0, mode)
    return mat


def flat_mat(name, col, mode):
    mat = bpy.data.materials.new(name); nb = NB(mat)
    c = (0.4, 0.9, 0.0, 1) if mode == "orm" else (col[0], col[1], col[2], 1)
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": c}).outputs[0]})
    return mat


def bake(objs, size, path, top, mode, samples):
    """Bakes at twice the size and averages down: thin grain lines would break into dashes otherwise."""
    def lin(h):                                                              # palette is sRGB, shaders are linear
        return Vector([c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in hexc(K[h])])
    sh, gs = lin("shade"), lin("metal_shade")                                 # iron darkens to blue, wood to plum
    mats = [wood_mat("wood", lin("wood_hi"), lin("wood_lt"), lin("wood_dk"), sh, top, 0.035, 0.3, 0.75, mode),
            wood_mat("wood_in", lin("wood_lt"), lin("wood_in_lt"), lin("wood_in_dk"), sh, top, 0.25, 0.1, 0.35, mode),
            metal_mat("metal", lin("metal_hi"), lin("metal_lt"), lin("metal"), lin("metal_dk"), gs, top, mode),
            metal_mat("star", lin("star"), lin("star"), lin("metal_lt"), lin("star_dk"), gs, top, mode, lift=0.2, ao_dist=0.006, facet=0.3),
            flat_mat("dark", lin("dark"), mode),
            metal_mat("rivet", lin("metal_hi"), lin("metal_lt"), lin("metal"), lin("metal_dk"), gs, top, mode, lift=0.14, ao_dist=0.012)]
    name = os.path.splitext(os.path.basename(path))[0]
    img = bpy.data.images.new(name + "_x2", size * 2, size * 2, alpha=False)
    small = bpy.data.images.new(name, size, size, alpha=False)
    if mode == "orm":
        img.colorspace_settings.name = small.colorspace_settings.name = "Non-Color"
    for m in mats:
        node = m.node_tree.nodes.new("ShaderNodeTexImage"); node.image = img
        m.node_tree.nodes.active = node
    for o in objs:
        idx = [0] * len(o.data.polygons)
        o.data.attributes["part_mat"].data.foreach_get("value", idx)
        o.data.materials.clear()                                             # (clear() also zeroes face indices)
        for m in mats:
            o.data.materials.append(m)
        o.data.polygons.foreach_set("material_index", idx)
        o.data.update()
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = samples
    sc.render.bake.margin = 10
    sc.render.bake.margin_type = "EXTEND"
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.bake(type="EMIT")
    px = np.empty(size * size * 16, np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(size, 2, size, 2, 4).mean(axis=(1, 3))
    small.pixels.foreach_set(px.ravel())
    small.update()
    bpy.data.images.remove(img)
    img = small
    img.filepath_raw = path
    img.file_format = "PNG"
    img.save()
    print("baked", path)
    return img


def export(objs, path):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_unit_scale=True, mesh_smooth_type="FACE",
                             add_leaf_bones=False, bake_anim=False, use_mesh_modifiers=True, object_types={"MESH"})


# ------------------------------------------------------------------ preview renders (cel shading + outline)
def toon_mat(name, img=None, col=None, orm=None):
    mat = bpy.data.materials.new(name); nb = NB(mat)
    if img is not None:
        base = nb.n("ShaderNodeTexImage", image=img).outputs["Color"]
    else:
        rgb = nb.n("ShaderNodeRGB")
        rgb.outputs[0].default_value = (col[0], col[1], col[2], 1)
        base = rgb.outputs[0]
    s2r = nb.n("ShaderNodeShaderToRGB", {"Shader": nb.n("ShaderNodeBsdfDiffuse").outputs[0]})
    out = nb.vm("MULTIPLY", base, nb.ramp(s2r.outputs["Color"], [(0.34, Vector((0.56, 0.47, 0.66))), (0.46, Vector((1.0, 0.98, 0.95)))]))
    if orm is not None:                                                      # crisp toon highlight, metal only
        metal = nb.n("ShaderNodeSeparateXYZ", {"Vector": nb.n("ShaderNodeTexImage", image=orm).outputs["Color"]}).outputs["Z"]
        gl = nb.n("ShaderNodeShaderToRGB", {"Shader": nb.n("ShaderNodeBsdfAnisotropic", {"Roughness": 0.32}).outputs[0]}).outputs["Color"]
        sp = nb.mr(nb.vm("DOT_PRODUCT", gl, (0.33, 0.33, 0.33)), 1.1, 1.5, 0.0, 0.45)
        out = nb.vm("ADD", out, nb.vm("SCALE", K["glint"], scale=nb.m("MULTIPLY", sp, metal)))
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": out}).outputs[0]})
    return mat


def outline(ob, mat, width=0.0035):
    ob.data.materials.append(mat)
    so = ob.modifiers.new("Outline", "SOLIDIFY")
    so.thickness = width; so.offset = 1.0; so.use_flip_normals = True; so.use_rim = False
    so.material_offset = len(ob.data.materials) - 1


def render(base, lid, hinge, img, orm, kind, fast):
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_EEVEE"
    sc.render.resolution_x, sc.render.resolution_y = 1400, 1050
    sc.view_settings.view_transform = "Standard"
    world = bpy.data.worlds.new("W"); sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.62, 0.76, 0.90, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
    chest = toon_mat("ChestToon", img=img, orm=orm)
    line = bpy.data.materials.new("Line"); nb = NB(line)
    line.use_backface_culling = True
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": (0.022, 0.016, 0.022, 1)}).outputs[0]})
    for o in (base, lid):
        o.data.materials.clear()
        o.data.materials.append(chest)
        for p in o.data.polygons:
            p.material_index = 0
        outline(o, line)
    bmg = bmesh.new(); bmesh.ops.create_circle(bmg, cap_ends=True, radius=30, segments=64)
    gm = bpy.data.meshes.new("Ground"); bmg.to_mesh(gm); bmg.free()
    ground = bpy.data.objects.new("Ground", gm); sc.collection.objects.link(ground)
    ground.data.materials.append(toon_mat("GroundToon", col=Vector((0.20, 0.36, 0.13))))
    bmf = bmesh.new()
    bmesh.ops.create_cone(bmf, cap_ends=True, segments=16, radius1=0.2, radius2=0.2, depth=1.45, matrix=Matrix.Translation((0, 0, 0.725)))
    bmesh.ops.create_uvsphere(bmf, u_segments=16, v_segments=10, radius=0.16, matrix=Matrix.Translation((0, 0, 1.64)))
    fm = bpy.data.meshes.new("Figure"); bmf.to_mesh(fm); bmf.free()
    fig = bpy.data.objects.new("Figure", fm); sc.collection.objects.link(fig)
    fig.data.materials.append(toon_mat("FigToon", col=Vector((0.45, 0.47, 0.52))))
    sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))
    sun.data.energy = 3.2; sun.data.angle = math.radians(4)
    sun.data.shadow_maximum_resolution = 0.0004; sun.data.use_shadow_jitter = True
    sc.eevee.shadow_ray_count = 3; sc.eevee.shadow_step_count = 10
    sc.collection.objects.link(sun)
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam"))
    sc.collection.objects.link(cam); sc.camera = cam
    lid.location = hinge
    os.makedirs(os.path.join(OUT, "previews"), exist_ok=True)

    def shot(tag, campos, target, open_deg=0, show_fig=False, lens=60, light=(-0.55, 0.42, -0.72)):
        if fast and tag not in ("closed", "detail", "top"):
            return
        sun.rotation_euler = Vector(light).to_track_quat("-Z", "Y").to_euler()
        lid.rotation_euler = (0, -math.radians(open_deg), 0)
        fig.hide_render = not show_fig
        fig.location = (0.1, 1.15, 0)
        cam.data.lens = lens
        cam.location = campos
        cam.rotation_euler = (Vector(target) - Vector(campos)).to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = os.path.join(OUT, "previews", "chest_%s_%s.png" % (kind, tag))
        bpy.ops.render.render(write_still=True)

    shot("closed", (2.2, -1.45, 1.15), (0, 0, 0.29))
    shot("open", (2.7, -1.55, 1.75), (-0.15, 0, 0.52), 100, lens=54)
    shot("front", (2.5, 0.0, 0.75), (0, 0, 0.32))
    shot("back", (-2.2, 1.45, 1.15), (0, 0, 0.29), light=(0.55, -0.42, -0.72))
    shot("side", (0.5, -2.6, 0.8), (0, 0, 0.32), light=(-0.45, 0.6, -0.66))
    shot("detail", (1.5, -0.5, 0.75), (0.25, 0, 0.42), lens=80)
    shot("top", (1.9, -0.9, 2.3), (0, 0, 0.35))                              # about the game camera's angle
    shot("scale", (3.6, -2.2, 1.6), (0, 0.5, 0.65), 0, True, lens=45)


def main():
    global K, rng
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["basic"]
    kind, fast = args[0], "fast" in args
    K = KINDS[kind]
    rng = random.Random(K["seed"])
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    os.makedirs(OUT, exist_ok=True)
    hinge = build_chest()
    top = K["H"] + 0.004 + K["skirt"] + K["rise"] + 0.02
    tag = kind.capitalize()
    base = make_obj("SM_Chest_%s_Base" % tag, ACC["base"], (0, 0, 0))
    lid = make_obj("SM_Chest_%s_Lid" % tag, ACC["lid"], hinge)
    lid.location = hinge                                                     # closed pose while unwrapping and baking
    for o in (base, lid):
        idx = [p.material_index for p in o.data.polygons]
        o.data.attributes.new("part_mat", "INT", "FACE").data.foreach_set("value", idx)
    unwrap([base, lid])
    size, smp = (1024, 3) if fast else (K["tex"], 9)
    img = bake([base, lid], size, os.path.join(OUT, "T_Chest_%s_D.png" % tag), top, "color", smp)
    orm = None if fast else bake([base, lid], size, os.path.join(OUT, "T_Chest_%s_ORM.png" % tag), top, "orm", max(4, smp // 2))
    unpark([base, lid])
    # one material slot per kind of material, so wood, iron and star can be edited separately in Unreal
    slots = [("Wood", ("wood", "wood_in")), ("Metal", ("metal", "rivet", "dark")), ("Star", ("star",))]
    exp = {n: bpy.data.materials.new("M_Chest_%s_%s" % (tag, n)) for n, _ in slots}
    for o in (base, lid):
        kinds = [MATS[i] for i in face_ints(o.data, "part_mat")]
        used = [(n, ks) for n, ks in slots if any(k in ks for k in kinds)]
        o.data.materials.clear()
        for n, _ in used:
            o.data.materials.append(exp[n])
        o.data.polygons.foreach_set("material_index", [next(i for i, (_, ks) in enumerate(used) if k in ks) for k in kinds])
    hx, hy = K["D"] / 2 + 0.03, K["W"] / 2 + 0.03
    bmc = bmesh.new()
    bmesh.ops.create_cube(bmc, size=1.0, matrix=Matrix.Translation((0, 0, top / 2)) @ Matrix.Diagonal((2 * hx, 2 * hy, top, 1)))
    mc = bpy.data.meshes.new("UCX"); bmc.to_mesh(mc); bmc.free()
    ucx = bpy.data.objects.new("UCX_" + base.name, mc)
    bpy.context.scene.collection.objects.link(ucx)
    lid.location = (0, 0, 0)
    export([base, ucx], os.path.join(OUT, base.name + ".fbx"))
    export([lid], os.path.join(OUT, lid.name + ".fbx"))
    bpy.data.objects.remove(ucx, do_unlink=True)
    print("size %.2f x %.2f x %.2f m (W x D x H closed); lid hinge at %s m from the base pivot"
          % (K["W"] + 2 * OUT_BAND, K["D"] + 2 * OUT_BAND, top, tuple(round(h, 3) for h in hinge)))
    if "render" in args:
        render(base, lid, hinge, img, orm, kind, fast)


if __name__ == "__main__":
    main()
