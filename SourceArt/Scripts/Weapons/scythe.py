"""Weapons: the Dark Knight's scythe (anime / fantasy look), built in Blender, painted by baking, exported as FBX + textures.

Run:  blender -b --factory-startup --python scythe.py -- [render] [fast] [mesh]      (mesh = only rewrite the FBX: for socket changes only. Any shape or X0 change moves the UV layout and needs a new bake)
Out:  SourceArt/Meshes/Weapons/Scythe/SM_Scythe_DarkKnight.fbx   slots: Blade, Edge, Metal, Grip, Gem
      T_Scythe_DarkKnight_D.png (sRGB), T_Scythe_DarkKnight_ORM.png (linear)   git-ignored: rebuild with this script
      previews/*.png with "render"; "fast" = rough 1024 color bake and fewer views

Drop-in for BP_Darkknight_WeaponBase: same pivot, length and direction as the mesh it replaces. Shaft along Z, blade
toward -X, right hand about 80 cm below the pivot. Sockets come along in the FBX (SOCKET_ empties): HiltSocket and
BladeTipSocket sit where the old mesh had them, so reach and hit detection stay the same; TrailSocket is on the blade.
All shapes are written in centimeters, X toward the back of the weapon, Z up.
"""
import math, os, random, sys
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "Props"))
import chests as C                                                            # shared: node builder, unwrap, export, toon preview

OUT = os.path.join(C.ROOT, "SourceArt", "Meshes", "Weapons", "Scythe")
NAME = "SM_Scythe_DarkKnight"
MATS = ["body", "edge", "metal", "star", "shaft", "grip", "gem"]
SLOTS = [("Blade", ("body",)), ("Edge", ("edge",)), ("Metal", ("metal", "star")), ("Grip", ("shaft", "grip")), ("Gem", ("gem",))]
X0 = -1.0                                                                     # the shaft's distance from the pivot
SOCKETS = dict(HiltSocket=(-1, 0, -143), BladeTipSocket=(0, 0, 30), TrailSocket=(-65, 0, 24))
PAL = dict(
    body0="#1c1828", body1="#3b1b30", body2="#a01f35", body_hi="#d8586a",
    edge0="#76788c", edge1="#c3c7d6", edge2="#f6f3f7", edge_tip="#f0a9ae",
    metal_dk="#262433", metal="#565a70", metal_lt="#8f96ab", metal_hi="#dfe5ee",
    star0="#8b90a6", star1="#f3f6fa", shaft0="#15131e", shaft1="#2c2438", shaft2="#55425f",
    grip0="#2d1019", grip1="#64202c", grip2="#9c3f43", gem0="#5a0519", gem1="#d8142f", gem2="#ff7a70", shade="#5a4a78",
)
PARTS = []


def lin(k):
    return Vector([c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in C.hexc(PAL[k])])


# ------------------------------------------------------------------ builders
def bez(*pts):
    P = [Vector(p) for p in pts]
    def f(t):
        q = P
        while len(q) > 1:
            q = [a.lerp(b, t) for a, b in zip(q, q[1:])]
        return q[0]
    return f


def tangent(f, t, e=1e-3):
    return (f(min(t + e, 1)) - f(max(t - e, 0))).normalized()


def new_bm():
    bm = bmesh.new()
    return bm, bm.verts.layers.float_vector.new("tf"), bm.edges.layers.int.new("sharp")


def add(bm, seams=False, smooth=True, seed=None):
    PARTS.append(dict(bm=bm, seams=seams, smooth=smooth, seed=len(PARTS) * 7.3 if seed is None else seed))


def blade(spine, edge, h, n=24, barbs=(), hooks=(), vein=None, bevel=0.64):
    """Flat blade between two curves. Cross-section: narrow spine, flat body, a crisp line, then a long ground edge.
    h(t) = half thickness. barbs / hooks: (t, height, length) teeth on the spine / cutting side. vein(t) = its width 0..1."""
    bm, tf, sh = new_bm()
    marks = sorted({round(i / n, 5) for i in range(n)} | {round(b[0] + d, 5) for b in tuple(barbs) + tuple(hooks) for d in (0, 0.004)})
    if marks[-1] > 0.985:
        marks.pop()

    def tooth(teeth, t):
        return sum(a * (1 - (t - t0 - 0.004) / L) ** 1.6 for t0, a, L in teeth if t0 + 0.0039 <= t < t0 + 0.004 + L)

    rows = []
    for t in marks:
        ts, te = tangent(spine, t), tangent(edge, t)
        out_s, out_e = Vector((ts.y, -ts.x)), Vector((-te.y, te.x))
        if out_s.dot(spine(t) - edge(t)) < 0:
            out_s = -out_s
        if out_e.dot(edge(t) - spine(t)) < 0:
            out_e = -out_e
        a, b = tooth(barbs, t), tooth(hooks, t)
        S, E_ = spine(t), edge(t)
        push_s, push_e = (out_s - ts * 0.9) * a, (out_e + te * 0.5) * b              # teeth move only the rim, not the middle
        w = vein(t) if vein else 0.0
        fs = [(0, 0.35), (0.07, 0.92), (0.33 - 0.055 * w - 0.004, 1.0), (0.33 - 0.03 * w, 1 - 0.3 * min(1, max(0.0, w - 0.2) * 3)),
              (0.33 + 0.03 * w, 1 - 0.3 * min(1, max(0.0, w - 0.2) * 3)), (0.33 + 0.055 * w + 0.004, 1.0), (bevel, 0.9)] if vein else \
             [(0, 0.35), (0.1, 0.92), (bevel, 0.9)]
        row = []
        for f, y in fs:
            p = S.lerp(E_, f) + push_s * max(0.0, 1 - f / 0.08)
            pair = []
            for s in (1, -1):
                v = bm.verts.new((p.x, s * y * h(t), p.y)); v[tf] = (t, f, 0); pair.append(v)
            row.append(pair)
        E_ = E_ + push_e
        v = bm.verts.new((E_.x, 0, E_.y)); v[tf] = (t, 1, 0)
        row.append([v, v])
        rows.append((t, w, row))
    tip = bm.verts.new((spine(1).x, 0, spine(1).y)); tip[tf] = (1, 0.8, 0)
    K_ = len(rows[0][2])
    m = lambda k, w: "edge" if k == K_ - 2 else ("gem" if vein and k == 3 and w > 0.2 else "body")
    for (t0, w0, a), (t1, w1, b) in zip(rows, rows[1:]):
        for k in range(K_ - 1):
            for s in (0, 1):
                bm.faces.new((a[k][s], a[k + 1][s], b[k + 1][s], b[k][s])).material_index = MATS.index(m(k, min(w0, w1)))
        bm.faces.new((a[0][0], b[0][0], b[0][1], a[0][1])).material_index = MATS.index("body")
        for k in ((1, 2, 3, 4, 5, K_ - 2, K_ - 1) if vein and min(w0, w1) > 0.2 else (1, K_ - 2, K_ - 1)):
            for s in (0, 1):
                bm.edges.get((a[k][s], b[k][s]))[sh] = 1
    a = rows[-1][2]
    for k in range(K_ - 1):
        for s in (0, 1):
            bm.faces.new((a[k][s], a[k + 1][s], tip)).material_index = MATS.index("edge" if k == K_ - 2 else "body")
    bm.faces.new((a[0][1], a[0][0], tip)).material_index = 0
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.012)                      # where the vein has no width: no zero-size faces
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    add(bm)


def turned(prof, mat, segs=14, x=0.0, sy=1.0, wrap=0.0, smooth=True, spin=0.0):
    """Turned shape around the shaft: (radius, z) points from top to bottom. wrap = depth of a spiral wrapping."""
    bm, tf, sh = new_bm()
    rows = []
    for i, (r, z) in enumerate(prof):
        if r < 1e-5:
            rows.append([bm.verts.new((x, 0, z))] * segs)
        else:
            row = []
            for k in range(segs):
                a = 2 * math.pi * (k + spin) / segs
                u = (z / 3.2 + k / segs) % 1.0
                q = r + wrap * (1 - abs(2 * u - 1) ** 3)
                row.append(bm.verts.new((x + q * math.cos(a), sy * q * math.sin(a), z)))
            rows.append(row)
        for v in set(rows[-1]):
            v[tf] = (i / (len(prof) - 1), 0, 0)
    for a, b in zip(rows, rows[1:]):
        for k in range(segs):
            vs = []
            for v in (a[k], b[k], b[(k + 1) % segs], a[(k + 1) % segs]):
                if v not in vs:
                    vs.append(v)
            bm.faces.new(vs).material_index = MATS.index(mat)
    for i, (a, b) in enumerate(zip(rows, rows[1:])):
        if a[0] is not b[0] and prof[i][0] > 1e-5 and prof[i + 1][0] > 1e-5:
            bm.edges.get((a[0], b[0])).seam = True
        if 0 < i and prof[i][0] > 1e-5:
            d0, d1 = (Vector(prof[i]) - Vector(prof[i - 1])).normalized(), (Vector(prof[i + 1]) - Vector(prof[i])).normalized()
            if d0.dot(d1) < 0.72:
                for k in range(segs):
                    e = bm.edges.get((a[k], a[(k + 1) % segs])); e.seam = True; e[sh] = 1
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    add(bm, seams=True, smooth=smooth)


def collar(z, w, r, mat="metal"):
    """Raised ring with a center ridge."""
    turned([(1.3, z + w / 2), (r * 0.9, z + w / 2), (r, z + w * 0.36), (r, z + w * 0.16), (r * 1.13, z), (r, z - w * 0.16),
            (r, z - w * 0.36), (r * 0.9, z - w / 2), (1.3, z - w / 2)], mat, segs=16)


def plate(poly, y0, y1, mat, rim=0.9):
    """Cut-out plate standing on both sides of the weapon: outline (x, z), raised center with a sloped rim."""
    for s in (1, -1):
        bm, tf, sh = new_bm()
        n = len(poly)
        c = sum((Vector(p) for p in poly), Vector((0, 0))) / n
        ring = lambda k_, y: [bm.verts.new((c.x + (p[0] - c.x) * k_, s * y, c.y + (p[1] - c.y) * k_)) for p in poly]
        R = [ring(1, 0), ring(1, y0), ring(0.86, y1), ring(0.76, y1), ring(0.7, y1 - rim * 0.45)]
        for a, b in zip(R, R[1:]):
            for k in range(n):
                bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k])).material_index = MATS.index(mat)
        bm.faces.new(R[-1]).material_index = MATS.index("body")
        for r in R[1:]:
            for k in range(n):
                bm.edges.get((r[k], r[(k + 1) % n]))[sh] = 1
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        if sum(f.normal.y * f.calc_area() for f in bm.faces) * s < 0:
            bmesh.ops.reverse_faces(bm, faces=bm.faces)
        for v in bm.verts:
            v[tf] = (0.12, 0.3, 0)
        add(bm, smooth=False)


def star(c, R, y, h):
    """The Pathfinder star on both sides, lying straight on the plate; a cut gem sits in its middle."""
    for s in (1, -1):
        C.ACC["star"] = []
        C.burst_star("star", (c[0], s * y, c[1]), (1, 0, 0), (0, 0, 1), (0, s, 0), R, h, -0.6)
        src = C.ACC["star"][0]["bm"]
        src.verts.layers.float_vector.new("tf"); src.edges.layers.int.new("sharp")
        for f in src.faces:
            f.material_index = MATS.index("star")
        add(src, smooth=False)
        gem((c[0], s * (y + h * 0.35), c[1]), (0, s, 0), 1.45, 1.3)


def gem(c, n, r, h, segs=8, stretch=1.25):
    """Cut stone: girdle, crown facets, flat table; longer along Z."""
    bm, tf, sh = new_bm()
    N = Vector(n); U = Vector((1, 0, 0)); V = Vector((0, 0, stretch))
    def ring(q, d, off=0.0):
        return [bm.verts.new(Vector(c) + (U * math.cos(2 * math.pi * (k + off) / segs) + V * math.sin(2 * math.pi * (k + off) / segs)) * q + N * d) for k in range(segs)]
    a, b, t = ring(r * 1.0, -0.8), ring(r, h * 0.35), ring(r * 0.52, h, 0.5)
    for k in range(segs):
        j = (k + 1) % segs
        bm.faces.new((a[k], a[j], b[j], b[k]))
        bm.faces.new((b[k], b[j], t[k])); bm.faces.new((b[j], t[j], t[k]))
    bm.faces.new(t)
    for f in bm.faces:
        f.material_index = MATS.index("gem")
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if sum(f.normal.dot(N) for f in bm.faces) < 0:
        bmesh.ops.reverse_faces(bm, faces=bm.faces)
    add(bm, smooth=False)


# ------------------------------------------------------------------ the scythe (cm; x = 0 is the shaft's center)
def build():
    # the great blade: thick at the joint, sweeping out and down to a needle tip
    peaks = (0.17, 0.30, 0.42, 0.53)
    def vein(t):
        if not 0.09 < t < 0.70:
            return 0.0
        env = min(1, (t - 0.09) / 0.05) * min(1, (0.70 - t) / 0.30)
        return env * (0.42 + 0.95 * max(math.exp(-((t - p) / 0.016) ** 2) for p in peaks))
    blade(bez((5, 35), (-30, 61), (-76, 42), (-87, -21)), bez((-1, 9), (-26, 33), (-63, 24), (-87, -21)),
          lambda t: 1.75 * (1 - t) ** 0.7 + 0.22, n=110, vein=vein,
          barbs=((0.20, 5.2, 0.15), (0.38, 3.8, 0.13), (0.54, 2.6, 0.11)), hooks=((0.10, 4.6, 0.11),))
    # broken wing on the back: four feathers fanning out
    for z0, tip, bulge, w, h in ((30, (22, 56), (11, 36), 7.5, 1.25), (25, (33, 42), (17, 26), 7.0, 1.15),
                                 (18, (34, 24), (18, 13), 6.2, 1.05), (12, (26, 7), (15, 3), 5.2, 0.95)):
        d = (Vector(tip) - Vector((0, z0))).normalized(); q = Vector((-d.y, d.x)) * w / 2
        A = Vector((0, z0))
        blade(bez(A + q, Vector(bulge) + q * 2.3, tip), bez(A - q, Vector(bulge) - q * 0.5, tip), lambda t, h=h: h * (1 - t) ** 0.6 + 0.12,
              n=16, barbs=((0.42, 1.3, 0.2),), bevel=0.55)
    # joint: kite-shaped plate with the star and its gem
    plate([(0.5, 46), (9.4, 31), (7.6, 13), (0, 2), (-8.8, 11.5), (-10.8, 30)], 2.1, 3.3, "metal")
    star((-0.7, 24), 9.6, 2.95, 1.5)

    # shaft, wrapped grips and collars
    turned([(1.5, 8), (1.55, -30), (1.5, -60), (1.5, -119)], "shaft", segs=12)
    for z1, z0 in ((-7, -33), (-59, -101)):
        m = int((z1 - z0) / 0.8)
        turned([(1.45, z1 + 0.1)] + [(1.72, z1 + (z0 - z1) * i / m) for i in range(m + 1)] + [(1.45, z0 - 0.1)], "grip", segs=14, wrap=0.3)
    turned([(2.6, 7.5), (4.1, 7.2), (4.3, 5.2), (3.5, 2.2), (2.7, -1), (2.0, -3.2), (2.35, -4.2), (2.35, -5.4), (1.9, -6.4), (1.4, -7)], "metal", segs=8, smooth=False, spin=0.5)
    collar(-34.5, 3.4, 2.35)
    collar(-57.5, 3.4, 2.35)
    collar(-102.5, 3.4, 2.35)
    # a long gem set in the shaft, held by pointed clasps
    turned([(1.5, -39), (2.5, -43), (2.5, -48), (1.5, -52)], "gem", segs=6, smooth=False)
    for zc, dz in ((-39.6, 1), (-51.4, -1)):
        turned([(1.4, zc + 2.4 * dz), (2.1, zc + 1.6 * dz), (2.5, zc + 0.2 * dz), (2.75, zc - 1.7 * dz), (2.1, zc - 1.9 * dz)][::dz], "metal", segs=6, smooth=False)
    # pommel: gem in a cup, two hooked fins and a spike
    turned([(1.4, -108), (1.9, -109), (2.7, -113), (2.9, -115.5), (2.2, -117), (1.4, -117.4)], "metal", segs=8, smooth=False, spin=0.5)
    turned([(1.7, -116.5), (2.55, -119), (1.7, -122)], "gem", segs=8, smooth=False)
    turned([(1.4, -121), (2.6, -122), (2.9, -123.4), (2.2, -125.2), (1.55, -127), (1.25, -129), (0, -139)], "metal", segs=8, smooth=False, sy=0.8, spin=0.5)
    blade(bez((1, -112), (-9, -113), (-13, -121), (-11, -131)), bez((0, -119), (-5, -119), (-8, -123), (-11, -131)), lambda t: 0.95 * (1 - t) ** 0.6 + 0.12, n=16, bevel=0.55)
    blade(bez((-1, -112), (7, -112.5), (10, -118), (9, -125)), bez((0, -118), (4, -118), (6, -120), (9, -125)), lambda t: 0.85 * (1 - t) ** 0.6 + 0.12, n=14, bevel=0.55)


def assemble():
    bm = bmesh.new()
    lt = bm.verts.layers.float_vector.new("tf"); ls = bm.verts.layers.float.new("seed")
    lr, lu, lm, _ = [bm.faces.layers.int.new(n) for n in ("rivet", "seams", "part_mat", "side")]
    sharp = []
    for p in PARTS:
        b = p["bm"]; tf = b.verts.layers.float_vector["tf"]; sh = b.edges.layers.int["sharp"]
        vm = {}
        for v in b.verts:
            w = bm.verts.new((v.co + Vector((X0, 0, 0))) / 100); w[lt] = v[tf]; w[ls] = p["seed"]; vm[v] = w
        for f in b.faces:
            g = bm.faces.new([vm[v] for v in f.verts]); g.smooth = p["smooth"]; g[lu] = int(p["seams"]); g[lm] = f.material_index
        for e in b.edges:
            k = bm.edges.get([vm[v] for v in e.verts])
            k.seam = e.seam
            if e[sh]:
                sharp.append(k)
        b.free()
    n0 = len(bm.faces)
    bm.normal_update()
    for e in bm.edges:
        e.smooth = not (len(e.link_faces) == 2 and e.calc_face_angle(0.0) > math.radians(48))
    for e in sharp:
        e.smooth = False
    C.cull_hidden(bm, lr, False)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
    me = bpy.data.meshes.new(NAME); bm.to_mesh(me)
    print("zero-size faces:", sum(f.calc_area() < 1e-10 for f in bm.faces))
    print("%d of %d faces kept, %d tris" % (len(bm.faces), n0, sum(len(f.verts) - 2 for f in bm.faces)))
    bm.free()
    ob = bpy.data.objects.new(NAME, me)
    bpy.context.scene.collection.objects.link(ob)
    wn = ob.modifiers.new("WeightedNormal", "WEIGHTED_NORMAL"); wn.keep_sharp = True
    return ob


# ------------------------------------------------------------------ paint
def paint(kind, mode):
    mat = bpy.data.materials.new(kind); nb = C.NB(mat)
    mul, plus, sub = (lambda a, b: nb.m("MULTIPLY", a, b)), (lambda a, b: nb.m("ADD", a, b)), (lambda a, b: nb.m("SUBTRACT", a, b))
    geo = nb.n("ShaderNodeNewGeometry")
    pos, nor = geo.outputs["Position"], geo.outputs["Normal"]
    sep = lambda v: nb.n("ShaderNodeSeparateXYZ", {"Vector": v}).outputs
    p, nn = sep(pos), sep(nor)
    a = sep(nb.n("ShaderNodeAttribute", attribute_name="tf").outputs["Vector"])
    t, f = a["X"], a["Y"]
    seed = nb.n("ShaderNodeAttribute", attribute_name="seed").outputs["Fac"]
    diag = plus(p["X"], mul(p["Z"], 0.8))
    shard = mul(nb.mr(nb.noise(mul(diag, 15.0), 3.0, seed, 0.0), 0.60, 0.635, 0.0, 1.0),   # slanted painted glints, fading along their length
                nb.mr(nb.noise(mul(p["X"], 9.0), mul(p["Z"], 9.0), plus(seed, 9.0), 1.0), 0.42, 0.62, 0.0, 1.0))
    light = plus(mul(nn["Z"], 0.35), mul(nn["X"], -0.22))                               # painted key light from the blade side
    daub = nb.daubs(mul(p["X"], 34.0), mul(p["Z"], 34.0), seed)
    rough, metal, hi, ew = 0.5, 1.0, lin("metal_hi"), 0.8
    if kind == "body":
        brush = nb.daubs(mul(t, 9.0), mul(f, 7.0), seed)
        g = plus(plus(mul(t, 0.92), mul(sub(brush, 0.5), 0.26)), mul(sub(nb.noise(mul(t, 14.0), mul(f, 3.0), seed, 1.0), 0.5), 0.35))
        col = nb.ramp(g, [(0.05, lin("body0")), (0.42, lin("body1")), (0.95, lin("body2"))])
        lines = nb.mr(nb.noise(mul(f, 34.0), mul(t, 5.0), seed, 1.0), 0.57, 0.66, 0.0, 0.4)   # long brush strokes along the blade
        col = nb.mix(lines, col, nb.vm("SCALE", col, scale=1.9))
        col = nb.mix(mul(shard, nb.mr(t, 0.0, 1.0, 0.12, 0.3)), col, lin("body_hi"))
        inlay = mul(nb.mr(nb.m("ABSOLUTE", sub(f, 0.575)), 0.007, 0.013, 1.0, 0.0), nb.mr(t, 0.02, 0.9, 0.75, 0.2))   # thin engraved line beside the edge
        col = nb.mix(inlay, col, lin("metal_lt"))
        hi, rough, ew = lin("metal_lt"), nb.mr(brush, 0.0, 1.0, 0.34, 0.5), 0.75
    elif kind == "edge":
        col = nb.ramp(plus(nb.mr(f, 0.56, 1.0, 0.0, 0.92), mul(sub(daub, 0.5), 0.3)), [(0.12, lin("edge0")), (0.34, lin("edge1")), (0.62, lin("edge1")), (0.76, lin("edge2"))])
        col = nb.mix(mul(nb.mr(t, 0.45, 1.0, 0.0, 0.62), nb.mr(f, 1.0, 0.6, 0.35, 1.0)), col, nb.vm("MULTIPLY", col, lin("edge_tip")))
        col = nb.mix(mul(shard, 0.6), col, lin("edge2"))
        hi, rough = lin("edge2"), 0.24
    elif kind in ("metal", "star"):
        v = plus(plus(nb.mr(light, -0.5, 0.5, 0.12, 0.72), mul(sub(daub, 0.4), 0.3)), mul(shard, 0.2))
        col = nb.ramp(v, [(0.1, lin("metal_dk")), (0.42, lin("metal")), (0.75, lin("metal_lt")), (1.0, lin("metal_hi"))]) if kind == "metal" else \
            nb.ramp(plus(v, 0.18), [(0.25, lin("star0")), (0.85, lin("star1"))])
        rough = nb.mr(daub, 0.0, 1.0, 0.3, 0.46)
    elif kind == "shaft":
        v = plus(mul(nb.noise(mul(p["X"], 190.0), mul(p["Z"], 9.0), mul(p["Y"], 190.0), 2.0), 0.8), mul(light, 0.6))
        col = nb.ramp(v, [(0.2, lin("shaft0")), (0.45, lin("shaft1")), (0.72, lin("shaft2"))])
        hi, rough, metal, ew = lin("shaft2"), 0.42, 0.0, 0.5
    elif kind == "grip":
        ang = nb.m("ARCTAN2", p["Y"], sub(p["X"], X0 / 100))
        u = nb.m("FRACT", plus(plus(mul(p["Z"], 100 / 3.2), mul(ang, 1 / (2 * math.pi))), 100.0))
        d = nb.m("ABSOLUTE", sub(u, 0.5))                                                # 0 = middle of a strap, 0.5 = its rim
        v = plus(plus(nb.mr(d, 0.0, 0.5, 0.72, 0.1), mul(sub(daub, 0.5), 0.35)), mul(light, 0.35))
        col = nb.ramp(v, [(0.12, lin("grip0")), (0.45, lin("grip1")), (0.85, lin("grip2"))])
        hi, rough, metal, ew = lin("grip2"), 0.7, 0.0, 0.3
    else:
        v = plus(plus(nb.mr(light, -0.4, 0.4, 0.2, 0.85), mul(sub(daub, 0.5), 0.35)), mul(shard, 0.25))
        col = nb.ramp(v, [(0.1, lin("gem0")), (0.5, lin("gem1")), (0.95, lin("gem2"))])
        hi, rough, metal, ew = lin("gem2"), 0.15, 0.0, 0.9
    ao = nb.n("ShaderNodeAmbientOcclusion", {"Distance": 0.025}, samples=24, only_local=True).outputs["AO"]
    if mode == "orm":
        c = nb.n("ShaderNodeCombineXYZ", {"X": nb.mr(ao, 0.0, 1.0, 0.4, 1.0), "Y": rough, "Z": metal}).outputs[0]
    else:
        c = nb.mix(mul(nb.mr(ao, 0.3, 0.9, 1.0, 0.0), 0.35 if kind == "gem" else 0.75), col, nb.vm("MULTIPLY", col, lin("shade")))
        bev = nb.n("ShaderNodeBevel", {"Radius": 0.0035}, samples=12)
        e = nb.mr(nb.vm("DOT_PRODUCT", bev.outputs["Normal"], nor), 0.985, 0.92, 0.0, 1.0)
        brk = nb.mr(nb.n("ShaderNodeTexNoise", {"Vector": pos, "Scale": 45.0, "Detail": 1.0}).outputs["Fac"], 0.36, 0.56, 0.3, 1.0)
        c = nb.mix(mul(mul(mul(e, brk), nb.mr(ao, 0.6, 0.9, 0.0, 1.0)), ew), c, hi)
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": c}).outputs[0]})
    return mat


def bake(ob, size, path, mode, samples):
    """Bakes at twice the size and averages down, so thin painted lines stay whole."""
    name = os.path.splitext(os.path.basename(path))[0]
    big = bpy.data.images.new(name + "_x2", size * 2, size * 2, alpha=False)
    img = bpy.data.images.new(name, size, size, alpha=False)
    if mode == "orm":
        big.colorspace_settings.name = img.colorspace_settings.name = "Non-Color"
    idx = C.face_ints(ob.data, "part_mat")
    ob.data.materials.clear()
    for k in MATS:
        m = paint(k, mode); ob.data.materials.append(m)
        node = m.node_tree.nodes.new("ShaderNodeTexImage"); node.image = big; m.node_tree.nodes.active = node
    ob.data.polygons.foreach_set("material_index", idx); ob.data.update()
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"; sc.cycles.device = "CPU"; sc.cycles.samples = samples
    sc.render.bake.margin = 10; sc.render.bake.margin_type = "EXTEND"
    bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.object.bake(type="EMIT")
    px = np.empty(size * size * 16, np.float32); big.pixels.foreach_get(px)
    img.pixels.foreach_set(px.reshape(size, 2, size, 2, 4).mean(axis=(1, 3)).ravel()); img.update()
    bpy.data.images.remove(big)
    img.filepath_raw = path; img.file_format = "PNG"; img.save()
    print("baked", path)
    return img


# ------------------------------------------------------------------ preview
def render(ob, img, orm, fast):
    C.K = dict(glint=(0.62, 0.66, 0.78))
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_EEVEE"; sc.view_settings.view_transform = "Standard"
    w = bpy.data.worlds.new("W"); sc.world = w; w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (0.60, 0.68, 0.80, 1); w.node_tree.nodes["Background"].inputs[1].default_value = 0.62
    toon = C.toon_mat("Toon", img=img, orm=orm)
    glow = bpy.data.materials.new("Glow"); nb = C.NB(glow)
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": nb.n("ShaderNodeTexImage", image=img).outputs["Color"], "Strength": 1.35}).outputs[0]})
    line = bpy.data.materials.new("Line"); nb = C.NB(line); line.use_backface_culling = True
    nb.n("ShaderNodeOutputMaterial", {"Surface": nb.n("ShaderNodeEmission", {"Color": (0.016, 0.010, 0.020, 1)}).outputs[0]})
    idx = [1 if MATS[i] == "gem" else 0 for i in C.face_ints(ob.data, "part_mat")]
    ob.data.materials.clear(); ob.data.materials.append(toon); ob.data.materials.append(glow)
    ob.data.polygons.foreach_set("material_index", idx)
    C.outline(ob, line, 0.0024)
    sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN")); sun.data.energy = 3.2; sun.data.angle = 0.07
    sc.collection.objects.link(sun)
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); sc.collection.objects.link(cam); sc.camera = cam
    os.makedirs(os.path.join(OUT, "previews"), exist_ok=True)

    def shot(tag, frm, at, lens=60, res=(1400, 1050), roll=0.0):
        if fast and tag not in ("full", "head"):
            return
        sc.render.resolution_x, sc.render.resolution_y = res
        d = Vector(at) - Vector(frm)
        side = -1 if frm[1] < 0 else 1
        sun.rotation_euler = Vector((0.45, -0.62 * side, -0.62)).to_track_quat("-Z", "Y").to_euler()
        cam.data.lens = lens; cam.location = frm
        cam.rotation_euler = (d.to_track_quat("-Z", "Y").to_matrix() @ Matrix.Rotation(roll, 3, "Z")).to_euler()
        sc.render.filepath = os.path.join(OUT, "previews", "scythe_%s.png" % tag)
        bpy.ops.render.render(write_still=True)

    shot("full", (-0.25, -4.2, -0.35), (-0.25, 0, -0.42), lens=68, res=(1000, 1500))
    shot("head", (-0.55, -1.9, 0.25), (-0.27, 0, 0.17), lens=55)
    shot("angle", (-2.6, -2.9, 0.3), (-0.2, 0, -0.38), lens=62, res=(1000, 1500))
    shot("back", (0.9, 3.2, 0.7), (-0.2, 0, 0.1), lens=70)
    shot("grip", (-0.7, -1.7, -0.5), (0.0, 0, -0.78), lens=55, res=(1000, 1300))


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    fast = "fast" in args
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    os.makedirs(OUT, exist_ok=True)
    build()
    ob = assemble()
    C.unwrap([ob])
    size, smp = (1024, 3) if fast else (2048, 9)
    mesh_only = "mesh" in args
    img = None if mesh_only else bake(ob, size, os.path.join(OUT, "T_Scythe_DarkKnight_D.png"), "color", smp)
    orm = None if fast or mesh_only else bake(ob, size, os.path.join(OUT, "T_Scythe_DarkKnight_ORM.png"), "orm", 5)
    kinds = [MATS[i] for i in C.face_ints(ob.data, "part_mat")]
    ob.data.materials.clear()
    for n, _ in SLOTS:
        ob.data.materials.append(bpy.data.materials.new("M_Scythe_DarkKnight_" + n))
    ob.data.polygons.foreach_set("material_index", [next(i for i, (_, ks) in enumerate(SLOTS) if k in ks) for k in kinds])
    em = []
    for n, c in SOCKETS.items():
        e = bpy.data.objects.new("SOCKET_" + n, None); bpy.context.scene.collection.objects.link(e)
        e.parent = ob; e.location = Vector(c) / 100; em.append(e)
        e.scale = (0.01,) * 3; e.rotation_euler.x = math.radians(90)              # cancels the FBX unit and axis change: clean sockets in Unreal
    bpy.context.view_layer.update()
    bpy.ops.object.select_all(action="DESELECT")
    for o in [ob] + em:
        o.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, NAME + ".fbx"), use_selection=True, apply_unit_scale=True, mesh_smooth_type="FACE",
                             add_leaf_bones=False, bake_anim=False, use_mesh_modifiers=True, object_types={"MESH", "EMPTY"})
    print("size cm:", [round(d * 100, 1) for d in ob.dimensions])
    if "render" in args and not mesh_only:
        render(ob, img, orm, fast)


if __name__ == "__main__":
    main()
