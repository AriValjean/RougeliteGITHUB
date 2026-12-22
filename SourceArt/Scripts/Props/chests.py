"""Props: stylized chests (Genshin / Zelda look), built in Blender, painted by baking, exported as FBX + texture.

Run:  blender -b --factory-startup --python chests.py -- basic [render]
Out:  SourceArt/Meshes/Props/Chests/SM_Chest_<Kind>_Base.fbx, SM_Chest_<Kind>_Lid.fbx (one material slot each, shared UVs)
      SourceArt/Meshes/Props/Chests/T_Chest_<Kind>_D.png  (painted base color, 2048, git-ignored: rebuild with this script)
      previews/*.png with "render" (cel shading + outline, the look the game's toon material should reach)

Modelled in Unreal numbers: meters, front (lock) toward +X, width along Y, Z up, base pivot at the bottom center.
The lid's pivot is its hinge at the back: the Blueprint opens it with Pitch (front rises for positive Pitch).
The look comes from the texture, not from vertex colors: every part is unwrapped into one atlas and Cycles bakes
procedural paint into it: wood grain streaks and knots along each plank, plank tone variation, dark crevices
(ambient occlusion), light worn edges (bevel shader), a painted top-light band on the gold.
The base carries a UCX_ box for simple collision; the lid has none.
"""
import math, os, random, sys
import bpy, bmesh
from mathutils import Matrix, Vector

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
OUT = os.path.join(ROOT, "SourceArt", "Meshes", "Props", "Chests")
MATS = ["wood", "wood_in", "gold", "dark"]


def hexc(s):
    return Vector([int(s[i:i + 2], 16) / 255 for i in (1, 3, 5)])


# One entry per chest kind. Sizes in meters (about a Skyrim chest: long and low).
KINDS = dict(
    basic=dict(
        W=1.10, D=0.62, H=0.42, skirt=0.05, rise=0.13, inset=0.10, straps=0.19, seed=5, tex=2048,
        wood_lt="#8e4b3e", wood_dk="#44201e", wood_in_lt="#5a3029", wood_in_dk="#2a1413",
        gold_lt="#ffeaa0", gold="#d9a843", gold_dk="#74461a", dark="#1c110d",
    ),
)

K = None
rng = random.Random(1)
ACC = {"base": [], "lid": []}


# ------------------------------------------------------------------ part builders (all in base coordinates)
def add(target, bm, mat, bev=0.006, seg=2, gaxis=(0, 1, 0), tone=1.0):
    ACC[target].append(dict(bm=bm, mat=MATS.index(mat), bev=bev, seg=seg, gaxis=Vector(gaxis).normalized(),
                            tone=tone, seed=rng.uniform(0, 100)))


def box(target, lo, hi, mat, **kw):
    c = [(lo[i] + hi[i]) / 2 for i in range(3)]
    s = [hi[i] - lo[i] for i in range(3)]
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(c) @ Matrix.Diagonal((s[0], s[1], s[2], 1.0)))
    add(target, bm, mat, **kw)


def xbox(target, x0, x1, y0, y1, z0, z1, mat, **kw):
    box(target, (min(x0, x1), min(y0, y1), min(z0, z1)), (max(x0, x1), max(y0, y1), max(z0, z1)), mat, **kw)


def band(target, outer, inner, y0, y1, mat, **kw):
    """Closed slab between two profile lines (lists of (x, z), same length) swept from y0 to y1."""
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


def slab(target, poly, origin, eu, ev, en, t0, t1, mat, **kw):
    """2D polygon (u, v) on the plane origin + u*eu + v*ev, extruded along en from t0 to t1 (concave is fine)."""
    bm = bmesh.new()
    O, U, V, N = Vector(origin), Vector(eu), Vector(ev), Vector(en)
    a = [bm.verts.new(O + U * u + V * v + N * t0) for u, v in poly]
    b = [bm.verts.new(O + U * u + V * v + N * t1) for u, v in poly]
    caps = [bm.faces.new(a), bm.faces.new(list(reversed(b)))]
    n = len(poly)
    for k in range(n):
        bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
    bmesh.ops.triangulate(bm, faces=caps, quad_method="BEAUTY", ngon_method="BEAUTY")
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    kw.setdefault("bev", 0.0)
    add(target, bm, mat, **kw)


def cyl(target, c, n, r, h, mat, segs=12, r2=None):
    """Cylinder (or cone) standing on point c along direction n."""
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=segs, radius1=r, radius2=r if r2 is None else r2, depth=h,
                          matrix=Matrix.Translation((0, 0, h / 2)))
    rot = Vector((0, 0, 1)).rotation_difference(Vector(n)).to_matrix().to_4x4()
    bmesh.ops.transform(bm, matrix=Matrix.Translation(c) @ rot, verts=bm.verts)
    add(target, bm, mat, bev=0.0)


def rivet(target, p, n, r=0.0085):
    cyl(target, Vector(p) - Vector(n) * 0.002, n, r, 0.0075, "gold", segs=6, r2=r * 0.45)


def rivet_line(target, p0, p1, n, spacing=0.06, end=0.03):
    p0, p1 = Vector(p0), Vector(p1)
    L = (p1 - p0).length
    k = max(1, int((L - 2 * end) / spacing))
    for i in range(k + 1):
        rivet(target, p0.lerp(p1, (end + (L - 2 * end) * i / k) / L), n)


def torus_arc(target, c, R, r, a0, a1, plane, mat, M=16, N=8):
    bm = bmesh.new()
    rows = []
    for i in range(M + 1):
        a = a0 + (a1 - a0) * i / M
        row = []
        for j in range(N):
            b = 2 * math.pi * j / N
            rr = R + r * math.cos(b)
            q, w = rr * math.cos(a), rr * math.sin(a)       # in-plane
            s = r * math.sin(b)                              # out of plane
            p = dict(yz=(s, q, w), xz=(q, s, w))[plane]
            row.append(bm.verts.new((c[0] + p[0], c[1] + p[1], c[2] + p[2])))
        rows.append(row)
    for i in range(M):
        for j in range(N):
            bm.faces.new((rows[i][j], rows[i + 1][j], rows[i + 1][(j + 1) % N], rows[i][(j + 1) % N]))
    for row in (rows[0], rows[-1]):
        bm.faces.new(row)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    add(target, bm, mat, bev=0.0)


# ------------------------------------------------------------------ 2D ornament shapes (signed distance + contour)
def circ(u, v, cx, cy, r):
    return math.hypot(u - cx, v - cy) - r


def rect(u, v, x0, y0, x1, y1):
    dx = abs(u - (x0 + x1) / 2) - (x1 - x0) / 2
    dy = abs(v - (y0 + y1) / 2) - (y1 - y0) / 2
    return math.hypot(max(dx, 0), max(dy, 0)) + min(max(dx, dy), 0)


def smin(a, b, k):
    h = max(k - abs(a - b), 0) / k
    return min(a, b) - h * h * k * 0.25


def contour(sdf, u0, u1, v0, v1, h=0.0025, tol=0.0009):
    """Outer outline of sdf < 0 as a simplified polygon (marching squares + Douglas-Peucker)."""
    nu, nv = int((u1 - u0) / h) + 1, int((v1 - v0) / h) + 1
    val = [[sdf(u0 + i * h, v0 + j * h) for j in range(nv)] for i in range(nu)]
    nxt = {}
    def key(p):
        return (round(p[0], 7), round(p[1], 7))
    for i in range(nu - 1):
        for j in range(nv - 1):
            cs = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
            vs = [val[a][b] for a, b in cs]
            ps = [(u0 + a * h, v0 + b * h) for a, b in cs]
            cuts = []
            for k in range(4):
                a, b = vs[k], vs[(k + 1) % 4]
                if (a < 0) != (b < 0):
                    t = a / (a - b)
                    p, q = ps[k], ps[(k + 1) % 4]
                    cuts.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t, k))
            # orient each segment so inside is on the left (counter-clockwise loops)
            for s in range(0, len(cuts) - 1, 2):
                p, q = cuts[s], cuts[s + 1]
                if vs[p[2]] < 0:
                    p, q = q, p
                nxt[key(p)] = (p[0], p[1], key(q))
    loops, seen = [], set()
    for k0 in list(nxt):
        if k0 in seen:
            continue
        loop, k = [], k0
        while k in nxt and k not in seen:
            seen.add(k)
            loop.append(nxt[k][:2])
            k = nxt[k][2]
        if len(loop) > 8:
            loops.append(loop)
    loop = max(loops, key=lambda L: abs(sum(L[i][0] * L[i - 1][1] - L[i - 1][0] * L[i][1] for i in range(len(L)))))
    def rdp(pts):
        if len(pts) < 3:
            return pts
        a, b = Vector(pts[0]), Vector(pts[-1])
        ab = b - a
        best, bi = -1, 0
        for i in range(1, len(pts) - 1):
            p = Vector(pts[i])
            d = abs(ab.x * (a.y - p.y) - ab.y * (a.x - p.x)) / max(ab.length, 1e-9)
            if d > best:
                best, bi = d, i
        if best < tol:
            return [pts[0], pts[-1]]
        return rdp(pts[:bi + 1])[:-1] + rdp(pts[bi:])
    half = len(loop) // 2
    poly = rdp(loop[:half + 1])[:-1] + rdp(loop[half:] + [loop[0]])[:-1]
    area = sum(poly[i - 1][0] * poly[i][1] - poly[i][0] * poly[i - 1][1] for i in range(len(poly)))
    return poly if area > 0 else list(reversed(poly))


def bracket_sdf(u, v):
    """Scrolled corner bracket: an L along the corner trims with round lobes, waists and small finials."""
    d = rect(u, v, -0.012, -0.012, 0.115, 0.04)
    d = smin(d, rect(u, v, -0.012, -0.012, 0.04, 0.115), 0.02)
    d = smin(d, circ(u, v, 0.032, 0.032, 0.03), 0.01)
    for a, b in ((0.128, 0.02), (0.02, 0.128)):
        d = smin(d, circ(u, v, a, b, 0.029), 0.02)
    for a, b in ((0.171, 0.02), (0.02, 0.171)):
        d = smin(d, circ(u, v, a, b, 0.010), 0.014)
    d = max(d, -circ(u, v, 0.086, 0.061, 0.024))
    d = max(d, -circ(u, v, 0.061, 0.086, 0.024))
    return d


def clasp_sdf(u, v):
    d = rect(u, v, -0.072, -0.02, 0.072, 0.03)
    d = smin(d, circ(u, v, 0.0, 0.045, 0.043), 0.02)
    for s in (1, -1):
        d = smin(d, circ(u, v, s * 0.083, 0.024, 0.023), 0.015)
        d = max(d, -circ(u, v, s * 0.05, 0.08, 0.021))
    return d


def lockplate_sdf(u, v):
    d = rect(u, v, -0.048, -0.012, 0.048, 0.085)
    d = smin(d, circ(u, v, 0.0, 0.105, 0.043), 0.02)
    for s in (1, -1):
        d = smin(d, circ(u, v, s * 0.068, 0.012, 0.021), 0.014)
        d = max(d, -circ(u, v, s * 0.058, 0.066, 0.019))
    return smin(d, circ(u, v, 0.0, 0.158, 0.011), 0.012)


def hasp_sdf(u, v):
    return smin(rect(u, v, -0.024, -0.01, 0.024, 0.075), circ(u, v, 0.0, 0.078, 0.024), 0.01)


def padlock_sdf(u, v):
    return smin(rect(u, v, -0.04, 0.0, 0.04, 0.052), circ(u, v, 0.0, 0.056, 0.04), 0.012)


def keyhole_sdf(u, v):
    return smin(circ(u, v, 0.0, 0.03, 0.0085), rect(u, v, -0.0038, 0.03, 0.0038, 0.058), 0.004)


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
    tone = lambda: rng.uniform(0.86, 1.1)

    # ---------------- base: inside, planks
    fz = 0.07
    xbox("base", -hx + 0.03, hx - 0.03, -hy + 0.03, hy - 0.03, 0.02, fz, "wood_in", bev=0.0)
    for sx in (1, -1):
        xbox("base", sx * (hx - 0.03), sx * (hx - 0.058), -hy + 0.03, hy - 0.03, fz, H - 0.015, "wood_in", bev=0.004)
    for sy in (1, -1):
        xbox("base", -hx + 0.058, hx - 0.058, sy * (hy - 0.03), sy * (hy - 0.058), fz, H - 0.015, "wood_in", bev=0.004, gaxis=(1, 0, 0))
    z0, z1, n, g = 0.07, H - 0.06, 3, 0.007
    ph = (z1 - z0 - g * (n - 1)) / n
    for i in range(n):
        za, zb = z0 + i * (ph + g), z0 + i * (ph + g) + ph
        for sx in (1, -1):
            xbox("base", sx * hx, sx * (hx - 0.034), -hy + 0.03, hy - 0.03, za, zb, "wood", gaxis=(0, 1, 0), tone=tone())
        for sy in (1, -1):
            xbox("base", -hx + 0.03, hx - 0.03, sy * hy, sy * (hy - 0.034), za, zb, "wood", gaxis=(1, 0, 0), tone=tone())

    # ---------------- base: gold frame
    for za, zb, out in ((0.0, 0.07, 0.022), (H - 0.06, H, 0.017)):           # bottom and top bands
        for sx in (1, -1):
            xbox("base", sx * (hx - 0.03), sx * (hx + out), -hy - out, hy + out, za, zb, "gold")
            rivet_line("base", (sx * (hx + out), -hy, (za + zb) / 2), (sx * (hx + out), hy, (za + zb) / 2), (sx, 0, 0))
        for sy in (1, -1):
            xbox("base", -hx - out, hx + out, sy * (hy - 0.03), sy * (hy + out), za, zb, "gold")
            rivet_line("base", (-hx + 0.03, sy * (hy + out), (za + zb) / 2), (hx - 0.03, sy * (hy + out), (za + zb) / 2), (0, sy, 0))
    for sx in (1, -1):                                                        # corner angle trims
        for sy in (1, -1):
            xbox("base", sx * hx, sx * (hx + 0.02), sy * (hy - 0.07), sy * (hy + 0.02), 0.0, H + 0.002, "gold")
            xbox("base", sx * (hx - 0.07), sx * (hx + 0.02), sy * hy, sy * (hy + 0.02), 0.0, H + 0.002, "gold")
            rivet_line("base", (sx * (hx + 0.02), sy * (hy - 0.035), 0.07), (sx * (hx + 0.02), sy * (hy - 0.035), H - 0.06), (sx, 0, 0), 0.05, 0.02)
            rivet_line("base", (sx * (hx - 0.035), sy * (hy + 0.02), 0.07), (sx * (hx - 0.035), sy * (hy + 0.02), H - 0.06), (0, sy, 0), 0.05, 0.02)
    for sx in (1, -1):                                                        # vertical straps, front and back
        for y in (-ys, ys):
            xbox("base", sx * (hx - 0.005), sx * (hx + 0.016), y - 0.03, y + 0.03, 0.07, H - 0.06, "gold")
            rivet_line("base", (sx * (hx + 0.016), y, 0.07), (sx * (hx + 0.016), y, H - 0.06), (sx, 0, 0), 0.05, 0.02)
    # scrolled brackets on every outer panel corner (front, back and both ends)
    poly = contour(bracket_sdf, -0.03, 0.2, -0.03, 0.2)
    for sx in (1, -1):
        for sy in (1, -1):
            for zc, dv in ((0.07, 1), (H - 0.06, -1)):
                o = (sx * hx, sy * (hy - 0.07), zc)
                slab("base", poly, o, (0, -sy, 0), (0, 0, dv), (sx, 0, 0), 0.0, 0.012, "gold")
                for a, b in ((0.128, 0.02), (0.02, 0.128)):
                    cyl("base", Vector(o) + Vector((0, -sy * a, dv * b)) + Vector((sx * 0.011, 0, 0)), (sx, 0, 0), 0.0095, 0.003, "dark")
                rivet("base", Vector(o) + Vector((sx * 0.012, -sy * 0.032, dv * 0.032)), (sx, 0, 0), 0.01)
                o2 = (sx * (hx - 0.07), sy * hy, zc)
                slab("base", poly, o2, (-sx, 0, 0), (0, 0, dv), (0, sy, 0), 0.0, 0.012, "gold")
                for a, b in ((0.128, 0.02), (0.02, 0.128)):
                    cyl("base", Vector(o2) + Vector((-sx * a, 0, dv * b)) + Vector((0, sy * 0.011, 0)), (0, sy, 0), 0.0095, 0.003, "dark")
                rivet("base", Vector(o2) + Vector((-sx * 0.032, sy * 0.012, dv * 0.032)), (0, sy, 0), 0.01)
    for y in (-ys, ys):                                                       # hinge knuckles at the back
        xbox("base", -hx - 0.04, -hx - 0.004, y - 0.035, y + 0.035, H - 0.075, H + 0.004, "gold", bev=0.008)

    # ---------------- lock: plate, staple and padlock (stay on the base)
    lp = contour(lockplate_sdf, -0.11, 0.11, -0.04, 0.19)
    slab("base", lp, (hx, 0.0, H - 0.004), (0, 1, 0), (0, 0, -1), (1, 0, 0), 0.0, 0.027, "gold")
    zs = H - 0.06
    torus_arc("base", (hx + 0.04, 0.0, zs), 0.021, 0.0055, -math.pi / 2, math.pi / 2, "xz", "gold")   # staple
    R = 0.026
    xs, zb = hx + 0.054, zs - R
    torus_arc("base", (xs, 0.0, zb), R, 0.0072, 0.0, math.pi, "yz", "gold")                            # shackle
    for y in (-R, R):
        cyl("base", (xs, y, zb - 0.012), (0, 0, 1), 0.0072, 0.013, "gold", segs=8)
    pl = contour(padlock_sdf, -0.06, 0.06, -0.02, 0.11)
    slab("base", pl, (xs - 0.015, 0.0, zb - 0.008), (0, 1, 0), (0, 0, -1), (1, 0, 0), 0.0, 0.03, "gold", bev=0.004, seg=1)
    kh = contour(keyhole_sdf, -0.02, 0.02, 0.01, 0.07, h=0.001, tol=0.0004)
    slab("base", kh, (xs + 0.015, 0.0, zb - 0.008), (0, 1, 0), (0, 0, -1), (1, 0, 0), -0.001, 0.0025, "dark")

    # ---------------- lid (in base coordinates; the hinge becomes its pivot)
    zl = H + 0.004
    a, s, r, i_ = hx, K["skirt"], K["rise"], K["inset"]
    prof = [(a, zl), (a, zl + s), (a - i_, zl + s + r), (-(a - i_), zl + s + r), (-a, zl + s), (-a, zl)]
    core = offset_line(prof, -0.03)
    band("lid", [(p[0], p[1]) for p in core], [(p[0], zl + 0.03) for p in core], -hy + 0.03, hy - 0.03, "wood_in", bev=0.0)
    gap = 0.0035
    for (p, q, nk) in ((prof[1], prof[2], 2), (prof[2], prof[3], 3), (prof[3], prof[4], 2)):   # planks on the lid faces
        P, Q = Vector(p), Vector(q)
        nrm = seg_normal(p, q)
        for k in range(nk):
            A = P.lerp(Q, k / nk + gap / (Q - P).length * 2)
            B = P.lerp(Q, (k + 1) / nk - gap / (Q - P).length * 2)
            band("lid", [tuple(A), tuple(B)], [tuple(A - nrm * 0.034), tuple(B - nrm * 0.034)], -hy + 0.03, hy - 0.03,
                 "wood", gaxis=(0, 1, 0), tone=tone())
    for sy in (1, -1):                                                        # end panels (grain along X)
        y0, y1 = sorted((sy * (hy - 0.03), sy * (hy - 0.002)))
        band("lid", prof, [(p[0], zl) for p in prof], y0, y1, "wood", gaxis=(1, 0, 0), tone=tone())
    # gold: rim band, straps, end frames, ridge trims
    for sx in (1, -1):
        xbox("lid", sx * (a - 0.025), sx * (a + 0.019), -hy - 0.019, hy + 0.019, zl, zl + s + 0.012, "gold")
        rivet_line("lid", (sx * (a + 0.019), -hy, zl + s / 2 + 0.004), (sx * (a + 0.019), hy, zl + s / 2 + 0.004), (sx, 0, 0))
    for sy in (1, -1):
        xbox("lid", -a - 0.019, a + 0.019, sy * (hy - 0.025), sy * (hy + 0.019), zl, zl + s + 0.012, "gold")
    up, dn = offset_line(prof, 0.016), offset_line(prof, -0.004)
    for y in (-ys, ys):
        band("lid", up, dn, y - 0.03, y + 0.03, "gold", bev=0.005)
    efo, efi = offset_line(prof, 0.016), offset_line(prof, -0.048)
    for sy in (1, -1):
        y0, y1 = sorted((sy * (hy - 0.012), sy * (hy + 0.017)))
        band("lid", efo, efi, y0, y1, "gold", bev=0.005)
    _, cum = sub_line(prof, 0, 0)
    for vi in (2, 3):
        line, _ = sub_line(prof, cum[vi] - 0.045, cum[vi] + 0.045)
        band("lid", offset_line(line, 0.018), offset_line(line, -0.004), -hy - 0.012, hy + 0.012, "gold", bev=0.005)
    # rivets along the lid straps and end frames
    for k in range(1, len(prof) - 2):
        p, q = Vector(prof[k]), Vector(prof[k + 1])
        nrm = seg_normal(prof[k], prof[k + 1])
        L = (q - p).length
        cnt = max(1, int(L / 0.05))
        for j in range(cnt):
            c = p.lerp(q, (j + 0.5) / cnt) + nrm * 0.016
            for y in (-ys, ys):
                rivet("lid", (c.x, y, c.y), (nrm.x, 0, nrm.y))
            c2 = p.lerp(q, (j + 0.5) / cnt) - nrm * 0.016
            for sy in (1, -1):
                rivet("lid", (c2.x, sy * (hy + 0.017), c2.y), (0, sy, 0))
    # clasp plate on the sloped front and the hasp that hangs over the lock plate
    P, Q = Vector(prof[1]), Vector(prof[2])
    ev = (Q - P).normalized()
    en = seg_normal(prof[1], prof[2])
    cp = contour(clasp_sdf, -0.13, 0.13, -0.04, 0.11)
    o = P + ev * 0.01
    slab("lid", cp, (o.x, 0.0, o.y), (0, 1, 0), (ev.x, 0, ev.y), (en.x, 0, en.y), -0.002, 0.012, "gold")
    hp = contour(hasp_sdf, -0.05, 0.05, -0.03, 0.12)
    slab("lid", hp, (hx + 0.029, 0.0, zl + s - 0.005), (0, 1, 0), (0, 0, -1), (1, 0, 0), 0.0, 0.009, "gold", bev=0.003, seg=1)
    rivet("lid", (hx + 0.038, 0.0, zl + s - 0.02), (1, 0, 0), 0.011)
    return (-hx - 0.022, 0.0, zl)                                            # hinge


# ------------------------------------------------------------------ objects, UVs, baking
def make_obj(name, parts, origin):
    bm_all = bmesh.new()
    lay_g = bm_all.verts.layers.float_vector.new("gaxis")
    lay_t = bm_all.verts.layers.float.new("tone")
    lay_s = bm_all.verts.layers.float.new("seed")
    for p in parts:
        bm = p["bm"]
        bm.normal_update()
        if p["bev"] > 0:
            edges = [e for e in bm.edges if e.is_manifold and e.calc_face_angle(0.0) > 0.5]
            if edges:
                verts = list({v for e in edges for v in e.verts})
                bmesh.ops.bevel(bm, geom=verts + edges, offset=p["bev"], offset_type="OFFSET", segments=p["seg"],
                                profile=0.5, affect="EDGES", clamp_overlap=True)
        vmap = {}
        for v in bm.verts:
            nv = bm_all.verts.new(v.co - Vector(origin))
            nv[lay_g] = p["gaxis"]; nv[lay_t] = p["tone"]; nv[lay_s] = p["seed"]
            vmap[v] = nv
        for f in bm.faces:
            try:
                nf = bm_all.faces.new([vmap[v] for v in f.verts])
                nf.material_index = p["mat"]
            except ValueError:
                pass
        bm.free()
    me = bpy.data.meshes.new(name)
    bm_all.to_mesh(me)
    bm_all.free()
    for p in me.polygons:
        p.use_smooth = True
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    wn = ob.modifiers.new("WeightedNormal", "WEIGHTED_NORMAL")
    wn.mode = "FACE_AREA"; wn.weight = 50; wn.keep_sharp = True
    tris = sum(len(p.vertices) - 2 for p in me.polygons)
    print("%-24s %6d verts %6d tris" % (name, len(me.vertices), tris))
    return ob


def unwrap(objs):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(55), island_margin=0.002, scale_to_bounds=False)
    bpy.ops.uv.pack_islands(rotate=True, margin=0.0025)
    bpy.ops.object.mode_set(mode="OBJECT")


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


def paint_common(nb, col, top, ao_dist, ao_min, edge):
    """Crevice darkening, worn light edges and a soft bottom-to-top gradient on top of a painted color."""
    geo = nb.n("ShaderNodeNewGeometry")
    ao = nb.n("ShaderNodeAmbientOcclusion", {"Distance": ao_dist}, samples=16, only_local=True)
    col = nb.vm("SCALE", col, scale=nb.mr(ao.outputs["AO"], 0.0, 1.0, ao_min, 1.0))
    bev = nb.n("ShaderNodeBevel", {"Radius": 0.0045}, samples=8)
    e = nb.mr(nb.vm("DOT_PRODUCT", bev.outputs["Normal"], geo.outputs["True Normal"]), 0.995, 0.86, 0.0, 1.0)
    col = nb.vm("ADD", col, nb.vm("SCALE", col, scale=nb.m("MULTIPLY", e, edge)))
    z = nb.n("ShaderNodeSeparateXYZ", {"Vector": geo.outputs["Position"]}).outputs["Z"]
    col = nb.vm("SCALE", col, scale=nb.mr(z, 0.0, top, 0.8, 1.05))
    return col


def wood_mat(name, lt, dk, top, ao_dist, ao_min):
    mat = bpy.data.materials.new(name); nb = NB(mat)
    geo = nb.n("ShaderNodeNewGeometry")
    ga = nb.n("ShaderNodeAttribute", attribute_name="gaxis").outputs["Vector"]
    tn = nb.n("ShaderNodeAttribute", attribute_name="tone").outputs["Fac"]
    sd = nb.n("ShaderNodeAttribute", attribute_name="seed").outputs["Fac"]
    pos = geo.outputs["Position"]
    along = nb.vm("DOT_PRODUCT", pos, ga)
    across = nb.vm("DOT_PRODUCT", pos, nb.vm("NORMALIZE", nb.vm("CROSS_PRODUCT", ga, geo.outputs["True Normal"])))
    fine = nb.n("ShaderNodeCombineXYZ", {"X": nb.m("MULTIPLY", across, 42.0), "Y": nb.m("MULTIPLY", along, 1.6), "Z": sd})
    n1 = nb.n("ShaderNodeTexNoise", {"Vector": fine.outputs[0], "Scale": 1.0, "Detail": 4.0, "Roughness": 0.55}).outputs["Fac"]
    blot = nb.n("ShaderNodeCombineXYZ", {"X": nb.m("MULTIPLY", across, 7.0), "Y": nb.m("MULTIPLY", along, 2.4), "Z": nb.m("ADD", sd, 31.0)})
    n2 = nb.n("ShaderNodeTexNoise", {"Vector": blot.outputs[0], "Scale": 1.0, "Detail": 1.0}).outputs["Fac"]
    knot = nb.mr(n2, 0.66, 0.74, 0.0, 1.0)                                    # occasional dark knots
    g = nb.m("SUBTRACT", nb.m("ADD", n1, nb.m("MULTIPLY", n2, 0.35)), nb.m("MULTIPLY", knot, 0.35))
    col = nb.ramp(g, [(0.42, dk), (0.62, lt), (0.8, lt * 1.12)])
    col = nb.vm("SCALE", col, scale=tn)
    col = paint_common(nb, col, top, ao_dist, ao_min, 0.55)
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": col}).outputs[0]})
    return mat


def gold_mat(name, lt, mid, dk, top):
    mat = bpy.data.materials.new(name); nb = NB(mat)
    geo = nb.n("ShaderNodeNewGeometry")
    nz = nb.n("ShaderNodeSeparateXYZ", {"Vector": geo.outputs["True Normal"]}).outputs["Z"]
    wob = nb.n("ShaderNodeTexNoise", {"Vector": geo.outputs["Position"], "Scale": 9.0, "Detail": 2.0}).outputs["Fac"]
    t = nb.m("ADD", nb.mr(nz, -1.0, 1.0, 0.0, 0.85), nb.m("MULTIPLY", wob, 0.22))
    col = nb.ramp(t, [(0.32, dk), (0.56, mid), (0.88, lt)])
    col = paint_common(nb, col, top, 0.03, 0.35, 0.8)
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": col}).outputs[0]})
    return mat


def flat_mat(name, col):
    mat = bpy.data.materials.new(name); nb = NB(mat)
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": (col[0], col[1], col[2], 1)}).outputs[0]})
    return mat


def bake(objs, size, path, top):
    lin = lambda h: Vector([c ** 2.2 for c in hexc(K[h])])                  # palette is sRGB, shaders are linear
    mats = [wood_mat("wood", lin("wood_lt"), lin("wood_dk"), top, 0.05, 0.5),
            wood_mat("wood_in", lin("wood_in_lt"), lin("wood_in_dk"), top, 0.3, 0.3),
            gold_mat("gold", lin("gold_lt"), lin("gold"), lin("gold_dk"), top),
            flat_mat("dark", lin("dark"))]
    img = bpy.data.images.new(os.path.splitext(os.path.basename(path))[0], size, size, alpha=False)
    for m in mats:
        node = m.node_tree.nodes.new("ShaderNodeTexImage"); node.image = img
        m.node_tree.nodes.active = node
    for o in objs:
        idx = [0] * len(o.data.polygons)
        o.data.polygons.foreach_get("material_index", idx)
        o.data.materials.clear()                                             # (clear() also zeroes face indices)
        for m in mats:
            o.data.materials.append(m)
        o.data.polygons.foreach_set("material_index", idx)
        o.data.update()
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = 24
    sc.render.bake.margin = 8
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.bake(type="EMIT")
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
def toon_mat(name, img=None, col=None):
    mat = bpy.data.materials.new(name); nb = NB(mat)
    if img is not None:
        base = nb.n("ShaderNodeTexImage", image=img).outputs["Color"]
    else:
        rgb = nb.n("ShaderNodeRGB")
        rgb.outputs[0].default_value = (col[0], col[1], col[2], 1)
        base = rgb.outputs[0]
    s2r = nb.n("ShaderNodeShaderToRGB", {"Shader": nb.n("ShaderNodeBsdfDiffuse").outputs[0]})
    light = nb.ramp(s2r.outputs["Color"], [(0.36, Vector((0.58, 0.48, 0.64))), (0.44, Vector((1.0, 0.97, 0.92)))])
    lit = nb.vm("MULTIPLY", base, light)
    lw = nb.n("ShaderNodeLayerWeight", {"Blend": 0.25}).outputs["Facing"]                # thin warm rim light
    rim = nb.vm("SCALE", lit, scale=nb.m("MULTIPLY", nb.mr(lw, 0.72, 0.9, 0.0, 1.0), 0.35))
    out = nb.vm("ADD", lit, rim)
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": out}).outputs[0]})
    return mat


def outline(ob, mat, width=0.0045):
    ob.data.materials.append(mat)
    so = ob.modifiers.new("Outline", "SOLIDIFY")
    so.thickness = width; so.offset = 1.0; so.use_flip_normals = True; so.use_rim = False
    so.material_offset = len(ob.data.materials) - 1


def render(base, lid, hinge, img, kind):
    sc = bpy.context.scene
    for eng in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT"):
        try:
            sc.render.engine = eng
            break
        except TypeError:
            continue
    sc.render.resolution_x, sc.render.resolution_y = 1200, 900
    sc.view_settings.view_transform = "Standard"
    world = bpy.data.worlds.new("W"); sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.62, 0.76, 0.90, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
    chest = toon_mat("ChestToon", img=img)
    line = bpy.data.materials.new("Line"); nb = NB(line)
    line.use_backface_culling = True
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": (0.045, 0.022, 0.018, 1)}).outputs[0]})
    for o in (base, lid):
        o.data.materials.clear()
        o.data.materials.append(chest)
        for p in o.data.polygons:
            p.material_index = 0
        outline(o, line)
    bmg = bmesh.new(); bmesh.ops.create_circle(bmg, cap_ends=True, radius=8, segments=64)
    gm = bpy.data.meshes.new("Ground"); bmg.to_mesh(gm); bmg.free()
    ground = bpy.data.objects.new("Ground", gm); sc.collection.objects.link(ground)
    ground.data.materials.append(toon_mat("GroundToon", col=Vector((0.25, 0.45, 0.16))))
    bmf = bmesh.new()
    bmesh.ops.create_cone(bmf, cap_ends=True, segments=16, radius1=0.2, radius2=0.2, depth=1.45, matrix=Matrix.Translation((0, 0, 0.725)))
    bmesh.ops.create_uvsphere(bmf, u_segments=16, v_segments=10, radius=0.16, matrix=Matrix.Translation((0, 0, 1.64)))
    fm = bpy.data.meshes.new("Figure"); bmf.to_mesh(fm); bmf.free()
    fig = bpy.data.objects.new("Figure", fm); sc.collection.objects.link(fig)
    fig.data.materials.append(toon_mat("FigToon", col=Vector((0.45, 0.47, 0.52))))
    sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))
    sun.data.energy = 3.2; sun.data.angle = math.radians(2)
    sun.rotation_euler = Vector((-0.55, 0.42, -0.72)).to_track_quat("-Z", "Y").to_euler()
    sc.collection.objects.link(sun)
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); cam.data.lens = 50
    sc.collection.objects.link(cam); sc.camera = cam
    lid.location = hinge
    os.makedirs(os.path.join(OUT, "previews"), exist_ok=True)

    def shot(fname, campos, target, open_deg, show_fig):
        lid.rotation_euler = (0, -math.radians(open_deg), 0)
        fig.hide_render = not show_fig
        fig.location = (0.1, 1.15, 0)
        cam.location = campos
        cam.rotation_euler = (Vector(target) - Vector(campos)).to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = os.path.join(OUT, "previews", fname)
        bpy.ops.render.render(write_still=True)
        print("rendered", fname)

    shot("chest_%s_closed.png" % kind, (2.2, -1.45, 1.15), (0, 0, 0.3), 0, False)
    shot("chest_%s_open.png" % kind, (2.0, -1.15, 1.65), (0, 0, 0.36), 100, False)
    shot("chest_%s_front.png" % kind, (2.3, 0.0, 0.75), (0, 0, 0.33), 0, False)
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
    top = K["H"] + 0.004 + K["skirt"] + K["rise"] + 0.02
    tag = kind.capitalize()
    base = make_obj("SM_Chest_%s_Base" % tag, ACC["base"], (0, 0, 0))
    lid = make_obj("SM_Chest_%s_Lid" % tag, ACC["lid"], hinge)
    lid.location = hinge                                                     # closed pose while unwrapping and baking
    unwrap([base, lid])
    img = bake([base, lid], K["tex"], os.path.join(OUT, "T_Chest_%s_D.png" % tag), top)
    exp = bpy.data.materials.new("M_Chest_%s" % tag)
    for o in (base, lid):
        o.data.materials.clear()
        o.data.materials.append(exp)
        for p in o.data.polygons:
            p.material_index = 0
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
          % (K["W"] + 0.04, K["D"] + 0.04, top, tuple(round(h, 3) for h in hinge)))
    if "render" in args:
        render(base, lid, hinge, img, kind)


main()
