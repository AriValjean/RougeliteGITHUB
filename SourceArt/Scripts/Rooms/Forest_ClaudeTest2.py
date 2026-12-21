"""Forest_ClaudeTest2, "The Stump Falls": wide clearing split by a stream, waterfall into a pool, arched bridge to a
side pocket, two raised outcrops, giant stump landmark. Exits far side (A) and left side (B).

Build: see LevelKit/build.py. Meters, +X forward (entrance at -X), +Y right.
"""
import math
import numpy as np

MAP = "Forest_ClaudeTest2"
LEVEL = "/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2"
PREFIX = "Falls"                     # SM_Falls_*, T_Falls_Ground, /Game/Blockout/Falls, M_Blockout_FallsGround

# ---------------------------------------------------------------- ground
ARENA = dict(r=31.0, power=4)        # superellipse "radius" of the fighting floor
RIM = dict(height=7.0)               # rise behind the walls


def floor(x, y):
    """Rolling main floor, a little higher toward the left wall."""
    f = (0.1 + 0.35 * np.sin(0.11 * x + 0.7) * np.cos(0.09 * y - 0.4)
         + 0.2 * np.sin(0.05 * x + 0.21 * y) - 0.02 * y)
    return np.clip(f, -0.9, 1.3)


TERRACE = dict(c=(-38.0, 0.0), h=(8.0, 6.0), top=3.0)          # x -46..-30, y -6..6
ENTRANCE_RAMP = ((-30.0, 0.0), (-21.0, 0.0), 8.0)
OUTCROPS = {
    "A": dict(c=(-18.0, -23.0), h=(5.0, 5.0), top=3.8,
              ramps=[((-13.0, -22.0), (-5.0, -22.0)), ((-18.0, -18.0), (-18.0, -9.0))]),
    "B": dict(c=(20.0, -23.0), h=(5.0, 5.0), top=3.6,
              ramps=[((15.0, -22.0), (7.0, -22.0)), ((20.0, -18.0), (20.0, -10.0))]),
}
RAMP_W = 7.0
STREAMS = [dict(
    pts=[(-12, 38), (-7, 27), (-3, 21.5), (4, 20), (14, 21), (24, 23), (32, 26), (40, 29), (50, 33)],
    bed=-3.3, half=3.0, steep=2.6, gentle_slope=0.33,
    gentle=[(-3.0, -1), (20.0, -1), (20.0, +1)],   # (x on the stream, side): -1 = arena side, +1 = pocket side
    inside_until_x=31.0,                           # beyond this the stream leaves the room through a gorge
    exit_x=31.0, exit_drop=0.08)]
POOLS = [dict(c=(-12.0, 38.0), r=6.5, bed=-3.5, rim_bed=-3.3)]
POCKETS = [dict(c=(13.0, 33.0), h=(17.0, 8.0))]      # x -4..30, y 25..41
LANES = {   # exit passages: doorway first, portal last; they bend so the player leaves facing +X
    "A": [(30.5, 2.0), (37.0, 2.0), (43.0, 8.0), (55.0, 8.0)],
    "B": [(4.0, -30.0), (4.0, -37.0), (10.0, -43.0), (31.0, -43.0)],
}
LANE_HALF = 3.5
PATHS = [   # worn dirt path: entrance to a fork, then to each exit, plus a faint branch to the bridge
    ([(-31, 0), (-21, 0), (-9, -1), (2, -2)], 1.7),
    ([(2, -2), (14, 0), (24, 1.5), (30.5, 2), (37, 2), (43, 8), (55, 8)], 1.5),
    ([(2, -2), (3, -14), (4, -24), (4, -37), (10, -43), (31, -43)], 1.5),
    ([(2, -2), (6, 3), (8, 7)], 1.0),
]

# ---------------------------------------------------------------- meshes
DOORS = {"entrance": dict(p=(-46.0, 0.0), yaw=0.0, style="stone_closed"),
         "A": dict(p=(30.5, 2.0), yaw=0.0, style="stone"),
         "B": dict(p=(4.0, -30.0), yaw=90.0, style="roots")}
COVER_ROCKS = [(-13.0, 9.0, 3.2), (23.0, 9.0, 3.4), (25.0, -8.0, 3.0)]      # x, y, height
BIG_TREES = [(-20.0, -6.0), (-11.0, 13.0), (11.0, -8.0)]   # first one kept off the entrance-to-exit-B sightline
BRIDGES = [dict(x=8.0, y0=7.0, top0=16.0, top1=26.0, y1=35.0, deck=3.3, walk=6.0, mid=20.5)]
WATERFALLS = [dict(pool=0, lip_z=18.5, dir=0.0)]
CLIFFS = dict(level=9.5, height=(14.0, 26.0), open=[(-6.0, -39.0, 15.0)], gorges=[(0, 25.0, 8.0)])
TREES = dict(count=230, avoid=[(-6.0, -39.0, 9.5)], pool_clear=12.0)
TREE_CLEAR = [(-38.0, -24.0, -22.0, -5.0), (-38.0, -24.0, 5.0, 22.0)]   # cleared for the entrance view (x0, x1, y0, y1)
EXTRA_MESHES = [("Stump", True, "Blockout/Landmark")]


def extra_meshes(K):
    """The giant hollow stump (landmark): bark ridges, broken top, roots down the bank, young tree, hanging moss."""
    C, mixc, sm, n3, g1, sdp1 = K.C, K.mixc, K.sm, K.n3, K.g1, K.sdp1
    mb = K.MB()
    cx, cy = -6.0, -39.0
    R = 7.0
    base = min(g1(cx + R * math.cos(a), cy + R * math.sin(a)) for a in np.linspace(0, 6.28, 16)) - 1.0
    rings, sides = 26, 64
    verts, cols, faces = [], [], []
    tops = []
    for s in range(sides):
        a = 2 * math.pi * s / sides
        tops.append(base + 15.5 + 3.5 * n3(math.cos(a) * 1.3, math.sin(a) * 1.3, 4.2) + 1.6 * abs(math.sin(a * 3.5)))
    for r in range(rings + 1):
        t = r / rings
        for s in range(sides):
            a = 2 * math.pi * s / sides
            z = base + (tops[s] - base) * t
            flare = 1 + 0.35 * (1 - t) ** 3
            ridge = 1 + 0.05 * math.sin(a * 23) + 0.025 * math.sin(a * 57) + 0.04 * n3(math.cos(a) * 3, math.sin(a) * 3, z * 0.2)
            rr = R * flare * ridge
            verts.append((cx + rr * math.cos(a), cy + rr * math.sin(a), z))
            col = mixc(C["bark"], C["bark_dk"], 0.5 + 0.5 * math.sin(a * 23))
            col = mixc(col, C["moss"], sm(0.25, 0.6, n3(math.cos(a) * 2, math.sin(a) * 2, z * 0.15)) * (0.4 + 0.6 * t) * 0.8)
            cols.append(col)
    for r in range(rings):
        for s in range(sides):
            a0 = r * sides + s; a1 = r * sides + (s + 1) % sides
            faces.append((a0, a1, a1 + sides, a0 + sides))
    o = len(verts)
    for s in range(sides):                                   # broken rim and hollow top
        a = 2 * math.pi * s / sides
        verts.append((cx + R * 0.86 * math.cos(a), cy + R * 0.86 * math.sin(a), tops[s] - 0.2)); cols.append(C["wood"])
    for s in range(sides):
        a = 2 * math.pi * s / sides
        verts.append((cx + R * 0.72 * math.cos(a), cy + R * 0.72 * math.sin(a), base + 12.5)); cols.append(C["wood_dk"])
    top_ring = rings * sides
    for s in range(sides):
        s1 = (s + 1) % sides
        faces.append((top_ring + s, top_ring + s1, o + s1, o + s))           # cut rim
        faces.append((o + s, o + s1, o + sides + s1, o + sides + s))         # inner wall
    centre = len(verts); verts.append((cx, cy, base + 12.3)); cols.append(C["bark_dk"])
    for s in range(sides):
        faces.append((o + sides + s, o + sides + (s + 1) % sides, centre))
    mb.add(verts, faces, cols)
    for k in range(9):                                       # roots down the bank, stopping at the invisible wall
        a = math.radians(-70 + k * 40 + K.rng.uniform(-8, 8))
        path, radii = [], []
        L0 = K.rng.uniform(9, 15)
        for q in range(12):
            t = q / 11
            d = R * 0.9 + t * L0
            x, y = cx + math.cos(a) * d, cy + math.sin(a) * d
            if q > 2 and sdp1(x, y) < 0.6:
                break
            z = max(g1(x, y) + 0.6 * (1 - t) + 0.2, base + 4.5 * (1 - t) ** 2 + 1.5 if t < 0.2 else -99)
            path.append((x, y, z)); radii.append(1.9 * (1 - t) ** 1.3 + 0.25)
        if len(path) > 2:
            mb.tube(path, radii, lambda t, s: mixc(C["bark"], C["moss"], 0.6 * sm(0.4, 0.9, 0.5 + 0.5 * math.cos(s * 6.28))), sides=9)
    sx, sy = cx + 1.5, cy - 1.0                              # young tree on the broken top
    mb.tube([(sx, sy, base + 12.4), (sx + 0.3, sy, base + 16), (sx + 0.6, sy + 0.2, base + 19.5)], [0.45, 0.32, 0.18],
            lambda t, s: C["bark"], sides=8)
    for (dx, dy, dz, r) in [(0.6, 0.2, 21.2, 2.4), (1.9, 0.9, 20.0, 1.7), (-0.8, -0.6, 20.3, 1.8)]:
        mb.blob((sx + dx, sy + dy, base + dz), r, C["leaf_lt"], C["leaf"], squash=0.85, seed=dz)
    for k in range(14):                                      # moss hanging over the rim
        a = K.rng.uniform(0, 6.28)
        s = int(a / (2 * math.pi) * sides) % sides
        x, y = cx + R * 1.02 * math.cos(a), cy + R * 1.02 * math.sin(a)
        ln = K.rng.uniform(1.5, 4.0)
        mb.box((x, y, tops[s] - ln / 2), (0.5, 0.5, ln), math.degrees(a), C["moss_lt"], jitter=0.12)
    K.export(mb, "Stump")


# ---------------------------------------------------------------- gameplay
SPAWNS = [(-18, -23), (20, -23), (-26, 9), (-24, -15), (-6, -26), (12, -27), (27, -15),
          (28, 10), (16, 9), (-3, 20.5), (21, 22.5), (18, 35)]
PLAYER_START = (-32.5, 0.0)
DIRECTOR = (-41.0, -4.0)
PORTALS = {"A": dict(actor="BP_BasePortal_C_0", label="BP_BasePortal_ExitA_Far"),
           "B": dict(actor="BP_BasePortal_C_1", label="BP_BasePortal_ExitB_Left")}

# ---------------------------------------------------------------- checks
PROBES = {"terrace": (-38, 0), "ramp mid": (-25.5, 0), "arena center": (0, 0), "A top": (-18, -24),
          "B top": (20, -24), "stream at bridge": (8, 20.4), "pocket": (13, 33), "pool": (-12, 38),
          "bridge foot south": (8, 7), "bridge foot north": (8, 35), "rim behind stump": (-6, -37)}
WALK_TARGETS = {"A top": (-18, -24), "B top": (20, -24), "stream at bridge": (8, 20.4), "stream west": (-5, 25),
                "pool": (-12, 38), "pocket": (13, 33), "terrace": (-38, 0)}
SIGHTLINES = {"exit A": (30.5, 2, 5.5), "exit B": (4, -30, 6.0), "stump top": (-6, -35, 16),
              "A top": (-18, -23, 5), "B top": (20, -23, 5)}
