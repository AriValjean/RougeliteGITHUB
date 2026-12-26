"""Forest_CaveExit_Claude, "First Light": the way out of the cave system, a wide clearing.
The player starts inside a cave, 3.2 m below the arena, and climbs a grassy ramp through a wide rock mouth into
daylight. Landmark: the Sky Arch, a 27 m natural stone arch on the far side; exit A runs under it. Dell with exit B on
the left (low), rock slab with exit C on the right (high).
References from the user (2026-12-25): wide pale arch with rock layers curving around it, mossy hillside with an old
gnarled tree above a dark opening, leaning mauve rock slab with birches and pines.

Build: see LevelKit/build.py. Meters, +X forward (entrance at -X), +Y right.
"""
import math
import numpy as np

MAP = "Forest_CaveExit_Claude"
LEVEL = "/Game/Levels/Stages/Forest_1/Forest_CaveExit_Claude"
PREFIX = "CaveExit"

GROUND_COLORS = dict(rock="#a8968f", rock_dk="#82716f", dirt="#a98a63", dirt_dk="#86694a", pebble="#b3a596", wet="#7d9455",
                     sand="#93a65a", moss="#5f9640")
MESH_COLORS = dict(rock="#a3918d", rock_lt="#cbb9ab", rock_dk="#786869", sand_rock="#bba99a", wet="#83766f")
PAL = dict(pale="#d6c3b2", pale_lt="#ecdccb", mauve="#a08a90", mauve_dk="#7a6872", crack="#5c4e58", grass="#6cab45", grass_dk="#4a8a38",
           moss="#7fa53a", moss_lt="#a9c44c", moss_dk="#557a30", cave="#565a70", cave_lt="#777a8c", cave_dk="#1d1d2b", vine="#5c8a3e",
           vine_lt="#93b653", bark="#5b4a3c", birch="#e9e5da", birch_dk="#4a453f", leaf="#8cc152", leaf_lt="#bfe07a", leaf_dk="#5a9140",
           pine="#b87a50", pine_dk="#7b5038", needle="#3f7d4b", needle_lt="#69a35a")

# ---------------------------------------------------------------- ground
ARENA = dict(r=31.0, ry=29.0, power=3.0)
RIM = dict(height=6.0)
BED = -3.2                                                         # floor of the cave the player starts in


def floor(x, y):
    f = 0.1 + 0.32 * np.sin(0.1 * x - 0.6) * np.cos(0.12 * y + 0.5) + 0.2 * np.sin(0.05 * x + 0.14 * y)
    return np.clip(f, -0.8, 1.0)


def rim_scale(x, y):
    """Low ground under the cave hill (its mesh replaces the rise) and in the view to the Sky Arch."""
    s = lambda a, b, v: np.clip((v - a) / (b - a), 0, 1)
    hill = s(-24.0, -30.0, x) * s(28.0, 22.0, np.abs(y))
    view = s(26.0, 31.0, x) * s(24.0, 16.0, np.abs(y - 3.0))
    return 1 - np.maximum(hill, 0.75 * view)


OUTCROPS = {"Slab": dict(c=(8.0, 21.8), h=(11.0, 7.3), top=3.2, ramps=[((-3.0, 20.0), (-10.5, 19.6)), ((9.5, 14.5), (10.5, 7.0))])}
RAMP_W = 8.0
BASINS = [dict(c=(-46.0, 0.0), h=(14.0, 8.8), bed=BED, steep=3.0, r=2.0, ramps=[((-20.5, 0.0), (-32.5, 0.0))]),      # the cave and the climb
          dict(c=(6.0, -17.0), h=(10.0, 7.5), bed=-3.0, steep=3.0, r=4.0,
               ramps=[((-12.0, -16.0), (-3.8, -16.0)), ((24.5, -15.5), (15.8, -15.5))]),                           # the dell
          dict(c=(-57.0, 9.0), h=(6.0, 7.0), bed=BED, steep=3.0, r=2.0),                                        # where the passage bends away
          dict(c=(6.0, -27.0), h=(3.8, 5.0), bed=-3.0, steep=3.0, r=1.0)]
POCKETS = [dict(c=(-41.0, 0.0), h=(10.5, 6.0), r=2.5)]
LANES = {"A": [(30.5, -1.0), (37.0, -1.0), (43.0, 4.0), (58.0, 4.0)],
         "B": [(6.0, -28.5), (6.0, -34.5), (12.0, -41.0), (32.0, -41.0)],
         "C": [(8.0, 28.5), (8.0, 34.5), (14.0, 41.0), (33.0, 41.0)]}
LANE_Z = {"A": [0.0, 0.2, 0.5, 0.8], "B": [-3.0, -3.0, -2.7, -2.4], "C": [3.2, 3.4, 4.2, 4.8]}
LANE_HALF = 3.5


def paint_extra(x, y, h, col, noise, hexc):
    """Bare rock and trodden earth inside the cave; grass creeps in at the mouth."""
    w = np.clip((-33.5 - x + 5.0 * (noise.fbm(x * 0.35, y * 0.35, 3) - 0.5) - 0.9 * np.maximum(np.abs(y) - 3.0, 0) * 0) / 4.0, 0, 1)
    w = w * (np.abs(y) < 18)
    n = noise.fbm(x * 0.5 + 9.0, y * 0.5, 3)[..., None]
    rock = hexc("#6d6a78") * (1 - n) + hexc("#4a4a5c") * n
    trail = np.clip((2.6 - np.abs(y - 0.2)) / 1.4, 0, 1)[..., None] * 0.6
    rock = rock * (1 - trail) + hexc("#857468") * trail
    return col * (1 - w[..., None]) + rock * w[..., None]


PATHS = [
    ([(-50, 0.3), (-44, -0.4), (-38, 0.5), (-32, -0.4), (-26.5, 0.6), (-21, -0.6), (-17, -0.4), (-13, 2.8), (-8, 3.4), (-3, 3.7), (0.8, 0.8),
      (4.6, -2.4), (9, -2.8), (12.5, 0.2), (15.4, 3.6), (19.6, 3.4), (23, 0.2), (26.5, -1.8), (30.5, -1), (37, -1), (43, 4), (58, 4)], 2.0, 1.3),
    # exit B: first fork left, down the near ramp of the dell
    ([(-21, -0.6), (-17.8, -3.8), (-16.2, -8.2), (-17.2, -12.6), (-13.4, -16.2), (-8, -14.4), (-3.4, -17.8), (1.6, -18.0), (5.4, -22.6), (6, -28.5),
      (6, -34.5), (12, -41), (32, -41)], 1.5, 1.1),
    # exit C: second fork right, around the foot of the slab and up its near ramp
    ([(-8, 3.4), (-4.8, 6.6), (-7.6, 11.6), (-13.6, 15.0), (-12.8, 19.4), (-7, 20.4), (-1, 18.4), (4.4, 21.2), (8, 28.5), (8, 34.5), (14, 41),
      (33, 41)], 1.5, 1.1),
    # faint trail to the viewpoint on the slab
    ([(12.5, 0.2), (11.4, 4.8), (11.4, 9.6), (9.2, 14.2), (12.5, 18.6)], 0.9, 0.5),
]

# ---------------------------------------------------------------- meshes
DOORS = {"entrance": dict(p=(-52.0, 0.0), yaw=0.0, style="none"),          # the cave itself, built in extra_meshes
         "A": dict(p=(30.5, -1.0), yaw=0.0, style="roots"),
         "B": dict(p=(6.0, -29.0), yaw=90.0, style="roots"),
         "C": dict(p=(8.0, 28.5), yaw=90.0, style="stone")}
COVER_ROCKS = [(-6.0, -6.0, 3.2), (20.0, -6.5, 3.2), (20.5, 10.5, 3.2), (-20.0, 11.0, 3.0)]
BIG_TREES = [(-13.0, -23.0), (-20.5, 20.0)]
BIRCHES = [(-31.5, 14.5), (-30.0, 17.5), (-27.5, 20.5), (-32.0, -12.8), (-29.5, -17.0), (-25.0, -22.5), (-21.0, -28.0), (-20.0, 28.0), (24.0, 23.5),
           (28.5, 17.5), (26.0, -22.0), (31.5, -12.0), (-6.0, 32.0), (-4.0, -32.5)]
PINES = [(34.0, 13.5), (37.5, 17.0), (32.5, 21.5), (35.0, -14.0), (38.0, -18.5), (33.0, -22.5), (-24.5, 26.5), (-15.0, 32.0), (19.0, -29.5),
         (-13.0, -32.5), (21.5, 28.5)]
ARCH = dict(p=(50.0, 4.0), half=13.0, top=23.0)
MOUTH = dict(x=-34.0, half=7.6, top=5.6, foot=BED - 1.2)

CLIFFS = dict(level=9.5, height=(13.0, 21.0), open=[(-45.0, 0.0, 31.0), (50.0, 4.0, 27.0)])
TREES = dict(count=160, avoid=[(-45.0, 0.0, 26.0), (48.0, 4.0, 20.0)], pool_clear=0.0)
TREE_CLEAR = [(27.0, 63.0, -12.0, 20.0)]
BUSH_CLEAR = [(-60.0, -31.5, -11.0, 11.0), (-33.0, -19.0, -7.0, 7.0)]
EXTRA_MESHES = [("CaveHill", True, "Blockout/Cave"), ("CaveInside", True, "Blockout/Cave"), ("CaveRocks", True, "Blockout/Cave"),
                ("CavePlants", False, "Blockout/Cave"), ("OldTree", False, "Blockout/Cave"), ("SkyArch", True, "Blockout/Landmark"),
                ("ArchPlants", False, "Blockout/Landmark"), ("Birches", False, "Blockout/Trees"), ("TallPines", False, "Blockout/Trees")]


def edge_x(y):
    """Entrance-side edge of the arena at a given y."""
    k = min(abs(y) / ARENA["ry"], 0.93)
    return -ARENA["r"] * (1 - k ** ARENA["power"]) ** (1 / ARENA["power"])


def extra_meshes(K):
    mixc, n3, sm, g1, rng = K.mixc, K.n3, K.sm, K.g1, K.rng
    rng.seed(11)
    P = {k: K.hexc(v) for k, v in PAL.items()}
    M = MOUTH
    pl = K.MB()

    def leaves(mb, x, y, z, r, n=4, a="moss_lt", b="moss_dk"):
        for _ in range(n):
            mb.blob((x + rng.uniform(-r, r), y + rng.uniform(-r, r), z + rng.uniform(-r, r) * 0.6), r * rng.uniform(0.45, 0.8),
                    mixc(P[a], P["moss"], rng.random() * 0.6), P[b], sub=1, squash=0.7, seed=x + z)

    def section(th, half, top, foot):
        """Outline of the cave at an angle: 0 = right foot, pi = left foot."""
        c, s = math.cos(th), math.sin(th)
        return half * math.copysign(abs(c) ** 0.8, c), foot + (top - foot) * max(s, 0.0) ** 0.72

    # ---- the hill: rings that grow from the cave mouth outward, so the rock layers curve around the opening
    nt, nr = 121, 44
    TH = np.linspace(0, math.pi, nt)
    V, C, F = [], [], []

    def hill_point(th, r):
        ya, za = section(th, M["half"], M["top"], M["foot"])
        k = 0.45 * n3(math.cos(th) * 2.2, math.sin(th) * 2.2, 3.0)
        ya *= 1 + k * 0.10; za += k * 0.9
        ys, zs = 27.0 * math.copysign(abs(math.cos(th)) ** 0.85, math.cos(th)), M["foot"] + 23.0 * max(math.sin(th), 0) ** 0.8
        zs += 2.2 * n3(ys * 0.07, 1.0, 5.0) * math.sin(th)
        y, z = ya + (ys - ya) * r, za + (zs - za) * r
        front = edge_x(y) - 1.4 - 2.0 * math.exp(-(y / 10.0) ** 2)
        x = front - 9.5 * r ** 1.35 * (0.35 + 0.65 * math.sin(th)) + 1.8 * math.sin(th) * (1 - sm(0, 0.16, r))      # the lip leans out
        lay = (r * 6.5 + 0.45 * n3(math.cos(th) * 1.4, math.sin(th) * 1.4, 7.0)) % 1.0                           # curved layers
        x += 0.75 * sm(0.0, 0.55, lay) * sm(1.0, 0.85, lay) * sm(0.95, 0.6, r) + 0.7 * n3(y * 0.16, z * 0.16, 2.0) + 0.25 * n3(y * 0.6, z * 0.6, 8.0)
        return x, y, z, lay
    for i, th in enumerate(TH):
        for q in range(nr):
            r = (q / (nr - 1)) ** 1.15
            x, y, z, lay = hill_point(th, r)
            c = mixc(P["pale"], P["pale_lt"], 0.5 + 0.5 * n3(y * 0.15, z * 0.2, 1.0))
            c = mixc(c, P["mauve"], sm(0.18, 0.55, r + 0.25 * n3(y * 0.12, z * 0.12, 4.0)) * 0.85)
            c = mixc(c, P["mauve_dk"], sm(0.25, 0.6, n3(th * 9.0, r * 1.2, 6.0)) * 0.6)                          # streaks running down the slab
            c = mixc(c, P["crack"], sm(0.86, 0.95, lay) * 0.55)
            c = mixc(c, P["cave"], sm(0.05, 0.0, r) * 0.6)
            g = sm(0.52, 0.72, r + 0.30 * n3(y * 0.2, z * 0.2, 9.0)) * sm(0.15, 0.5, math.sin(th) + 0.4 * r)
            c = mixc(c, mixc(P["moss"], P["grass_dk"], 0.5 + 0.5 * n3(y * 0.3, z * 0.3, 2.0)), g)
            V.append((x, y, z)); C.append(c)
        x, y, z, _ = hill_point(th, 1.0)
        for bx, up in ((-3.5, 0.9), (-9.0, 0.6), (-15.0, -7.0)):
            V.append((max(x + bx, -62.0), y, z + up * math.sin(th))); C.append(mixc(P["grass"], P["grass_dk"], 0.5 + 0.5 * n3(y * 0.2, bx, 1.0)))
    m = nr + 3
    for i in range(nt - 1):
        for q in range(m - 1):
            F.append((i * m + q, i * m + q + 1, (i + 1) * m + q + 1, (i + 1) * m + q))
    hill = K.MB(); hill.add(V, F, C, mode=None)
    K.export(hill, "CaveHill", smooth=False)

    # ---- inside: dark blue-grey rock that narrows and bends away into the dark
    line = [(-31.8, 0.0), (-35.0, 0.0), (-39.0, 0.0), (-44.0, 0.0), (-49.0, 0.0), (-53.0, 0.4), (-56.0, 2.5), (-58.0, 6.0), (-58.6, 10.0)]
    size = [(7.6, 5.6), (7.4, 5.5), (7.2, 5.2), (7.0, 4.6), (6.6, 3.8), (5.2, 3.0), (3.8, 2.2), (3.4, 1.8), (3.2, 1.6)]
    L = K.KG.catmull(line, 0.7)
    dl = np.r_[0, np.cumsum(np.hypot(*np.diff(L, axis=0).T))]
    d0 = np.r_[0, np.cumsum([math.dist(a, b) for a, b in zip(line[:-1], line[1:])])]; d0 = d0 / d0[-1] * dl[-1]
    V, C, F = [], [], []; ns = 49
    for i, p in enumerate(L):
        t = L[min(i + 1, len(L) - 1)] - L[max(i - 1, 0)]; t = t / (np.linalg.norm(t) + 1e-9); nn = np.array([t[1], -t[0]])
        half, top = (np.interp(dl[i], d0, [s[j] for s in size]) for j in (0, 1))
        for q in range(ns):
            th = math.pi * q / (ns - 1)
            u, z = section(th, half, top, M["foot"])
            if i == 0:                                              # meets the lip of the hill
                x, y, z, _ = hill_point(th, 0.0); x -= 0.05
            else:
                w = sm(0, 5, i)
                k = (0.9 * n3(p[0] * 0.35, th * 2.6, 1.0) + 0.45 * abs(n3(p[0] * 0.9, th * 6.0, 5.0))) * w
                u *= 1 + 0.10 * k; z += k * 0.6 * math.sin(th)
                x, y = p[0] + nn[0] * u, p[1] + nn[1] * u
            c = mixc(P["cave"], P["cave_lt"], 0.5 + 0.5 * n3(x * 0.5, y * 0.5, z * 0.7))
            c = mixc(P["pale"], c, sm(0, 6, i))
            V.append((x, y, z)); C.append(mixc(c, P["cave_dk"], sm(5.0, 21.0, dl[i]) ** 0.8))
    F = [(i * ns + q, i * ns + q + 1, (i + 1) * ns + q + 1, (i + 1) * ns + q) for i in range(len(L) - 1) for q in range(ns - 1)]
    F.append(tuple((len(L) - 1) * ns + q for q in range(ns)))
    ins = K.MB(); ins.add(V, F, C, mode=None)
    K.export(ins, "CaveInside")

    # ---- broken blocks at the mouth and along the cave walls
    old = {k: K.C[k] for k in ("rock", "rock_lt")}
    rk = K.MB()
    for sg in (-1, 1):
        for k in range(7):
            x = -33.5 - k * 2.6 + rng.uniform(-0.5, 0.5); r = rng.uniform(0.8, 1.5)
            K.C["rock"], K.C["rock_lt"] = mixc(P["mauve_dk"], P["cave"], min(1, k / 3)), mixc(P["pale"], P["cave_lt"], min(1, k / 3))
            y = sg * (6.9 + rng.uniform(0.0, 0.5))
            K.rock_chunk(rk, (x, y, g1(x, sg * 5.5) + r * 0.25), (r * 1.1, r * 0.9, r * rng.uniform(0.8, 1.5)), rng.uniform(0, 360), moss=k < 3)
        K.C["rock"], K.C["rock_lt"] = P["mauve"], P["pale_lt"]
        for x, y, r in ((-33.0, 9.4, 1.9), (-31.8, 11.8, 1.4), (-33.4, 8.0, 1.5)):
            K.rock_chunk(rk, (x + rng.uniform(-0.3, 0.3), sg * y, g1(x, sg * y) + r * 0.3), (r * 1.2, r, r * 1.1), rng.uniform(0, 360))
    K.C.update(old)
    K.export(rk, "CaveRocks")

    # ---- growth on the hill: hanging vines along the lip, ferns and bushes on the slab, grass tufts in front
    for k in range(64):
        th = rng.uniform(0.28, math.pi - 0.28); x, y, z, _ = hill_point(th, rng.uniform(0.0, 0.05))
        ln = rng.uniform(0.8, 2.6) * (0.55 if abs(y) < 4 else 1.0)
        x += 0.35
        pl.tube([(x, y, z + 0.1), (x + 0.1, y, z - ln * 0.5), (x + 0.05, y + rng.uniform(-0.15, 0.15), z - ln)], [0.06, 0.05, 0.02], lambda t, s: P["vine"], sides=4, cap=False)
        for j in range(7):
            t = (j + 0.2) / 7
            pl.blob((x + rng.uniform(-0.1, 0.2), y + rng.uniform(-0.22, 0.22), z - ln * t), rng.uniform(0.17, 0.27) * (1.25 - 0.7 * t), P["vine_lt"], P["vine"], sub=0, squash=0.9, seed=k + j)
        leaves(pl, x - 0.1, y, z + 0.15, 0.45, 3)
    for k in range(120):
        th = rng.uniform(0.3, math.pi - 0.3); r = rng.uniform(0.3, 1.0)
        x, y, z, _ = hill_point(th, r)
        if z > 2 and rng.random() < 0.25 + r * 0.75:
            leaves(pl, x + 0.2, y, z + 0.2, rng.uniform(0.5, 1.1) * (0.6 + 0.6 * r), 4)
    K.export(pl, "CavePlants", smooth=True)

    # ---- the old mossy tree above the mouth, on the left like in the reference
    ot = K.MB()
    tx, ty, tz, _ = hill_point(math.radians(112), 0.80)
    tz -= 0.6
    bark = lambda t, s: mixc(P["bark"], P["moss"], sm(0.2, 0.8, 0.5 + 0.5 * math.sin(s * 6.28 - 1.2) + 0.3 * n3(t * 6, s * 5, 2.0)))
    ot.tube([(tx, ty, tz - 1.5), (tx + 0.4, ty - 0.2, tz + 1.4), (tx + 0.2, ty + 0.2, tz + 3.2), (tx, ty, tz + 4.4)], [2.2, 1.6, 1.5, 1.2], bark, sides=14)
    for a, ln, up in ((-1.2, 8.5, 2.0), (-0.45, 6.5, 5.5), (0.35, 6.0, 6.5), (1.1, 8.0, 3.4), (1.9, 7.0, 5.0), (3.0, 6.0, 5.5), (4.1, 6.5, 4.0)):
        a += rng.uniform(-0.1, 0.1); ca, sa = math.cos(a), math.sin(a)
        pts = [(tx, ty, tz + 3.4), (tx + ca * ln * 0.35, ty + sa * ln * 0.35, tz + 4.0 + up * 0.15), (tx + ca * ln * 0.7, ty + sa * ln * 0.7, tz + 3.9 + up * 0.55),
               (tx + ca * ln, ty + sa * ln, tz + 4.2 + up)]
        ot.tube(pts, [0.85, 0.6, 0.42, 0.16], bark, sides=9)
        ex, ey, ez = pts[-1]
        for j in range(3):
            b = a + rng.uniform(-0.9, 0.9); q = (ex + math.cos(b) * 2.0, ey + math.sin(b) * 2.0, ez + rng.uniform(0.5, 1.8))
            ot.tube([pts[2] if j == 0 else (ex, ey, ez), q], [0.18, 0.05], bark, sides=5, cap=False)
            leaves(ot, q[0], q[1], q[2], 1.35, 5, "leaf_lt", "leaf_dk")
    for a in (-0.9, -0.2, 0.6, 1.3, 2.4):                               # roots gripping the rock, down toward the mouth
        pts = [(tx + 0.5, ty, tz + 0.8)]
        for j in range(1, 6):
            th = math.radians(112) + a * 0.06 * j; r = 0.80 - 0.10 * j
            x, y, z, _ = hill_point(th, max(r, 0.08)); pts.append((x + 0.15, y, z))
        cut = 4 + rng.randint(0, 2); ot.tube(pts[:cut], [0.7, 0.5, 0.4, 0.28, 0.18, 0.1][:cut], bark, sides=7)
    K.export(ot, "OldTree", smooth=True)

    # ---- the Sky Arch: a natural stone arch over the way out
    ax, ay = ARCH["p"]; h, top = ARCH["half"], ARCH["top"]
    base = min(g1(ax, ay - h), g1(ax, ay + h)) - 2.0
    n, ns = 60, 26
    V, C, F = [], [], []
    ctr = []
    for i in range(n):
        t = i / (n - 1); a = math.pi * t
        y = ay - h * math.copysign(abs(math.cos(a)) ** 0.72, math.cos(a)) * (1.06 if t < 0.5 else 1.0)
        z = base + (top - base) * math.sin(a) ** 0.62 + 1.6 * math.sin(a) * n3(t * 3, 1.0, 1.0)
        x = ax + 3.0 * math.cos(a) + 1.5 * math.sin(a * 2.0)
        ctr.append((x, y, z))
    ctr = np.array(ctr)
    for i in range(n):
        t = i / (n - 1)
        T = ctr[min(i + 1, n - 1)] - ctr[max(i - 1, 0)]; T = T / np.linalg.norm(T)
        N = np.cross(T, (1.0, 0.0, 0.0)); N /= np.linalg.norm(N); B = np.cross(T, N)
        rad = 2.7 + 2.9 * abs(2 * t - 1) ** 2.2
        for s in range(ns):
            a = 2 * math.pi * s / ns
            d = N * math.cos(a) + B * math.sin(a) * 1.15
            p = ctr[i] + d * rad
            band = (p[2] * 0.34 + 0.5 * n3(p[0] * 0.1, p[1] * 0.1, 3.0)) % 1.0
            k = 1 + 0.30 * n3(p[0] * 0.2, p[1] * 0.2, p[2] * 0.2) + 0.12 * n3(p[0] * 0.6, p[1] * 0.6, p[2] * 0.6) + 0.05 * sm(0.5, 0.75, band) * sm(1.0, 0.9, band)
            p = ctr[i] + d * rad * k
            c = mixc(P["pale"], P["pale_lt"], 0.5 + 0.5 * n3(p[0] * 0.2, p[1] * 0.2, p[2] * 0.3))
            c = mixc(c, P["mauve"], sm(0.35, 0.8, band) * 0.6); c = mixc(c, P["crack"], sm(0.93, 0.99, band) * 0.5)
            c = mixc(c, P["moss"], sm(0.55, 0.85, d[2]) * 0.95)
            V.append(tuple(p)); C.append(c)
    F = [(i * ns + s, i * ns + (s + 1) % ns, (i + 1) * ns + (s + 1) % ns, (i + 1) * ns + s) for i in range(n - 1) for s in range(ns)]
    sa_ = K.MB(); sa_.add(V, F, C, mode="out")
    K.C["rock"], K.C["rock_lt"] = P["mauve"], P["pale_lt"]
    for sg in (-1, 1):
        for k in range(7):
            x, y, r = ax + rng.uniform(-7, 5), ay + sg * (h + rng.uniform(1.5, 7)), rng.uniform(1.4, 3.0)
            K.rock_chunk(sa_, (x, y, g1(x, y) + r * 0.3), (r * 1.2, r, r * 1.1), rng.uniform(0, 360))
    K.C.update(old)
    K.export(sa_, "SkyArch")
    ap = K.MB()
    for i in range(12, n - 12, 2):
        x, y, z = ctr[i] + np.array([rng.uniform(-1.8, 1.8), 0, 2.7])
        leaves(ap, x, y, z + 0.1, rng.uniform(0.7, 1.3), 4)
        if rng.random() < 0.55:
            ln = rng.uniform(2.0, 5.0); q = ctr[i] + np.array([-2.9, 0, 0.4])
            ap.tube([(q[0], q[1], q[2] + 1.2), (q[0] - 0.35, q[1], q[2]), (q[0] - 0.3, q[1], q[2] - ln)], [0.12, 0.1, 0.03], lambda t, s: P["vine"], sides=4, cap=False)
            for j in range(4):
                ap.blob((q[0] - 0.35, q[1], q[2] - ln * (j + 0.3) / 4), rng.uniform(0.25, 0.45), P["vine_lt"], P["vine"], sub=1, squash=1.3, seed=i + j)
    for i in (24, 33):                                                    # two small trees on top
        x, y, z = ctr[i] + np.array([0, 0, 2.4])
        ap.tube([(x, y, z), (x + 0.3, y, z + 1.6), (x + 0.1, y + 0.3, z + 3.0)], [0.3, 0.22, 0.12], lambda t, s: P["bark"], sides=6)
        leaves(ap, x + 0.1, y + 0.2, z + 3.6, 1.5, 6, "leaf_lt", "leaf_dk")
    K.export(ap, "ArchPlants", smooth=True)

    # ---- birches and tall pines around the clearing, all outside the walls
    def outside(x, y, d=1.6):
        for _ in range(20):
            s = K.sdp1(x, y)
            if s >= d:
                break
            gx, gy = K.sdp1(x + .3, y) - K.sdp1(x - .3, y), K.sdp1(x, y + .3) - K.sdp1(x, y - .3)
            l = math.hypot(gx, gy) + 1e-6; x += gx / l * 0.4; y += gy / l * 0.4
        return x, y
    bm = K.MB()
    for x, y in BIRCHES:
        for j in range(rng.choice((2, 2, 3))):
            px, py = outside(x + rng.uniform(-0.8, 0.8), y + rng.uniform(-0.8, 0.8)); z = g1(px, py) - 0.4
            H = rng.uniform(10.0, 14.0); a = rng.uniform(0, 6.28); ln = rng.uniform(0.8, 2.2)
            path = [(px + math.cos(a) * ln * t ** 1.5, py + math.sin(a) * ln * t ** 1.5, z + H * t) for t in np.linspace(0, 1, 12)]
            bm.tube(path, [0.30 * (1 - 0.72 * t) for t in np.linspace(0, 1, 12)],
                    lambda t, s, q=px: mixc(P["birch"], P["birch_dk"], sm(0.22, 0.4, n3(t * 26 + q, s * 1.5, 1.0)) + 0.8 * sm(0.08, 0.0, t)), sides=8)
            for b in range(8):
                t = rng.uniform(0.42, 1.0); i = min(int(t * 11), 11); c0 = path[i]; b1 = rng.uniform(0, 6.28); d = rng.uniform(0.8, 2.3) * (1.25 - t * 0.6)
                q = (c0[0] + math.cos(b1) * d, c0[1] + math.sin(b1) * d, c0[2] + 0.5)
                bm.tube([c0, q], [0.07, 0.03], lambda t, s: P["birch_dk"], sides=4, cap=False)
                bm.blob(q, rng.uniform(0.8, 1.3), mixc(P["leaf_lt"], P["leaf"], rng.random()), P["leaf_dk"], sub=1, squash=0.7, seed=q[0])
                bm.blob((q[0], q[1], q[2] - 1.1), rng.uniform(0.4, 0.65), P["leaf"], P["leaf_dk"], sub=1, squash=1.5, seed=q[1])       # hanging leaves
    K.export(bm, "Birches")
    pm = K.MB()
    for x, y in PINES:
        px, py = outside(x, y, 2.2); z = g1(px, py) - 0.5; H = rng.uniform(17, 23); w = rng.uniform(-0.8, 0.8)
        path = [(px + w * math.sin(t * 2.2), py + 0.4 * math.sin(t * 3 + x), z + H * t) for t in np.linspace(0, 1, 9)]
        pm.tube(path, [0.5 * (1 - 0.7 * t) for t in np.linspace(0, 1, 9)], lambda t, s: mixc(P["pine_dk"], P["pine"], sm(0.1, 0.5, t)), sides=9)
        for b in range(9):
            t = rng.uniform(0.62, 1.0); c0 = path[min(int(t * 8), 8)]; a = b * 2.4; d = rng.uniform(1.0, 3.0) * (1.4 - t * 0.7)
            q = (c0[0] + math.cos(a) * d, c0[1] + math.sin(a) * d, z + H * t + 0.6)
            pm.tube([(c0[0], c0[1], z + H * t - 0.4), q], [0.14, 0.05], lambda t, s: P["pine"], sides=5, cap=False)
            pm.blob(q, rng.uniform(1.3, 2.0), P["needle_lt"], P["needle"], sub=1, squash=0.45, seed=q[0])
    K.export(pm, "TallPines")


# ---------------------------------------------------------------- gameplay
SPAWNS = [(3, 21), (14, 21), (0, -14), (11, -20), (25, 6), (26, -7), (-21, -17), (-23, 14), (-3, -26), (16, 5), (-9, -9), (-14, 9), (21, 18)]
ACTORS = dict(landscape="Landscape_0")
PLAYER_START = (-45.0, 0.0)
DIRECTOR = (-48.0, -3.0)
PORTALS = {"A": dict(actor="BP_BasePortal_C_0", label="BP_BasePortal_ExitA_SkyArch"),
           "B": dict(actor="BP_BasePortal_C_1", label="BP_BasePortal_ExitB_Dell"),
           "C": dict(actor="BP_BasePortal_C_2", label="BP_BasePortal_ExitC_Slab")}

# ---------------------------------------------------------------- checks
PROBES = {"start": (-45, 0), "ramp middle": (-26.5, 0), "center": (0, 0), "slab": (8, 20), "dell": (6, -17), "door A": (30.5, -1), "portal A": (58, 4),
          "door B": (6, -29), "portal B": (32, -41), "door C": (8, 28.5), "portal C": (33, 41)}
WALK_TARGETS = {"arena center": (0, 0), "slab": (8, 20), "dell": (6, -17), "cave back": (-50, 0)}
SIGHTLINES = {"exit A": (30.5, -1, 5.5), "sky arch": (48, 4, 20.0)}
