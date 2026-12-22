"""Forest_Elite_Claude, "The Spore Hollow": elite room of the surface Forest, replacing Forest_EliteRoom1.
Round 60 m clearing in a mushroom forest: murky bog bowl on the right (low), two root mounds on the left (raised),
three giant mushrooms as cover, mushroom colonies on the ground and on the trees, and the Mother Cap (a 30 m giant
mushroom beyond the far-left wall) as landmark. Exits far (A), left (B) and right (C). Secret: fairy ring in a side
pocket past the bog.

Colors: caps in violet, indigo, lilac and rust with cream stems. Never red (enemy danger), hot pink (exploding plants),
gold (rewards), cyan (exits) or glowing white (health shards).

Build: see LevelKit/build.py. Meters, +X forward (entrance at -X), +Y right.
"""
import json
import math
import os
import numpy as np

MAP = "Forest_Elite_Claude"
LEVEL = "/Game/Levels/Stages/Forest_1/Forest_Elite_Claude"
PREFIX = "Shroom"                    # SM_Shroom_*, T_Shroom_Ground, /Game/Blockout/Shroom, M_Blockout_ShroomGround

# ---------------------------------------------------------------- palettes
GROUND_COLORS = dict(grass="#5a9845", grass_lt="#79b055", grass_dk="#437f3a", moss="#3d7238", forest="#4e4838",
                     sand="#7f7556", pebble="#8d8466", wet="#55594a", flower_y="#b49ae0", flower_w="#e6dcc4")
MESH_COLORS = dict(water="#4e6a52", water_lt="#86a07a", foam="#c9d6b8")
SHROOM = dict(violet=("#7d55b8", "#5a3a8c"), indigo=("#4f5fb0", "#37408a"), lilac=("#b49ae0", "#8f74c4"),
              rust=("#a8643a", "#7c4626"), stem="#e6dcc4", stem_dk="#b9a888", gill="#d6c6a4", spot="#efe6d2")

# ---------------------------------------------------------------- ground
ARENA = dict(r=31.0, power=3)        # round clearing
RIM = dict(height=7.0)


def floor(x, y):
    """Rolling main floor, a little higher toward the left (mounds) side."""
    f = (0.15 + 0.35 * np.sin(0.1 * x - 0.5) * np.cos(0.1 * y + 0.3)
         + 0.2 * np.sin(0.06 * x - 0.18 * y) - 0.015 * y)
    return np.clip(f, -0.9, 1.3)


TERRACE = dict(c=(-38.0, 0.0), h=(8.0, 6.0), top=3.0)          # x -46..-30, y -6..6
ENTRANCE_RAMP = ((-30.0, 0.0), (-21.0, 0.0), 8.0)
OUTCROPS = {     # root mounds, left side; exit B opens between them
    "A": dict(c=(17.0, -19.0), h=(5.0, 5.0), top=3.6,
              ramps=[((12.0, -19.0), (5.0, -19.0)), ((17.0, -14.0), (17.0, -6.0))]),
    "B": dict(c=(-17.0, -19.0), h=(5.0, 5.0), top=3.8,
              ramps=[((-12.0, -19.0), (-5.0, -19.0)), ((-17.0, -14.0), (-17.0, -6.0))]),
}
RAMP_W = 7.0
BOG = (10.0, 16.0)
POOLS = [dict(c=BOG, r=7.5, bed=-2.8, rim_bed=-2.4, steep=0.5)]   # gentle bowl, walkable murky water
POCKETS = [dict(c=(19.0, 31.0), h=(6.0, 3.5))]                     # fairy ring secret, past the bog
LANES = {   # doorway first, portal last; all end facing +X
    "A": [(30.5, -4.0), (37.0, -4.0), (43.0, 2.0), (56.0, 2.0)],
    "B": [(2.0, -30.5), (2.0, -37.0), (8.0, -43.0), (31.0, -43.0)],
    "C": [(-2.0, 30.5), (-2.0, 37.0), (4.0, 43.0), (31.0, 43.0)],
}
LANE_HALF = 3.5
PATHS = [   # desire lines (kit path check): staggered Y-forks, bends around cover and height, open grass center
    # main trail to exit A: off the ramp, around the rock, between the indigo giant and the elite, past the rust giant
    ([(-31, -0.5), (-26, 1.3), (-21, -0.4), (-15, 1), (-10, -0.5), (-6, -1), (-3, -4), (1, -6.5), (4.5, -4.5), (8, -4.8), (12, -3.6),
      (15, -1), (17.5, -0.5), (22, -0.8), (26, -4.2), (30.5, -4),
      (37, -4), (43, 2), (56, 2)], 2.0, 1.3),
    # exit C: early fork to the right, curling round the west rim of the bog
    ([(-15, 1), (-9, 4), (-5, 10), (-6.5, 16), (-5, 20.5), (-6, 24.5), (-3.5, 28), (-2, 30.5), (-2, 37), (4, 43), (31, 43)], 1.5, 1.1),
    # exit B: later fork to the left, weaving between the rock and the two mound ramps
    ([(-3, -4), (-1.5, -9.5), (1.5, -15), (-0.5, -20), (1, -25.5), (2, -30.5), (2, -37), (8, -43), (31, -43)], 1.5, 1.1),
    # faint trail up mound A's north ramp (the view of the Mother Cap)
    ([(12, -3.6), (15.5, -4.5), (17.5, -8), (16, -12), (17.5, -16), (17, -18.5)], 0.9, 0.5),
]

# ---------------------------------------------------------------- meshes
DOORS = {"entrance": dict(p=(-46.0, 0.0), yaw=0.0, style="stone_closed"),
         "A": dict(p=(30.5, -4.0), yaw=0.0, style="stone"),
         "B": dict(p=(2.0, -30.5), yaw=90.0, style="roots"),
         "C": dict(p=(-2.0, 30.5), yaw=90.0, style="roots")}
COVER_ROCKS = [(-6.0, -10.0, 2.9), (26.0, -11.0, 3.0), (-20.0, 18.0, 3.0)]   # x, y, height
GIANTS = [(-11.0, 10.0, 8.0, 4.6, "violet"), (7.0, -9.0, 7.5, 4.2, "indigo"), (22.0, 6.0, 8.6, 5.0, "rust")]  # x, y, h, cap r
MOTHER = (45.0, -25.0)
CLIFFS = dict(level=9.5, height=(14.0, 24.0), open=[(42.0, -22.0, 15.0)])
TREES = dict(count=170, avoid=[(MOTHER[0], MOTHER[1], 12.0)], pool_clear=0.0)
TREE_CLEAR = [(-38.0, -24.0, -22.0, -5.0), (-38.0, -24.0, 5.0, 22.0)]   # entrance view (x0, x1, y0, y1)
EXTRA_MESHES = [("ShroomStems", True, "Blockout/Cover"), ("ShroomCaps", False, "Blockout/Cover"),
                ("MotherCap", True, "Blockout/Landmark"), ("ShroomForest", False, "Blockout/Trees"),
                ("ShroomColonies", False, "Blockout/Trees")]


def _seg_dist(p, pts):
    best = 1e9
    for (ax, ay), (bx, by) in zip(pts[:-1], pts[1:]):
        dx, dy = bx - ax, by - ay
        t = max(0.0, min(1.0, ((p[0] - ax) * dx + (p[1] - ay) * dy) / (dx * dx + dy * dy + 1e-9)))
        best = min(best, math.hypot(p[0] - ax - t * dx, p[1] - ay - t * dy))
    return best


def extra_meshes(K):
    C, mixc, n3, g1, sdp1, rng = K.C, K.mixc, K.n3, K.g1, K.sdp1, K.rng
    P = {k: (K.hexc(v[0]), K.hexc(v[1])) if isinstance(v, tuple) else K.hexc(v) for k, v in SHROOM.items()}
    caps = ["violet", "indigo", "lilac", "rust"]

    def shroom(ms, mc, x, y, h, cr, kind, z0=None, lean=0.0, sides=None, rings=None, spots=0):
        """Stem tube + closed cap (dome, curled rim, gill underside)."""
        z = g1(x, y) if z0 is None else z0
        big = cr > 1.5
        sides = sides or (16 if big else 7)
        rings = rings or (6 if big else 3)
        la = rng.uniform(0, 6.28)
        rs = max(0.05, cr * 0.21)
        path = [(x + lean * t * t * math.cos(la), y + lean * t * t * math.sin(la), z - 0.25 + (h + 0.25) * t)
                for t in (0.0, 0.25, 0.5, 0.75, 1.0)]
        radii = [rs * 1.7, rs * 1.15, rs, rs * 0.92, rs * 0.85]
        ms.tube(path, radii, lambda t, s: mixc(P["stem_dk"], P["stem"], min(1.0, t * 1.6)), sides=max(6, sides // 2))
        tx, ty, tz = path[-1]
        top, dk = P[kind]
        ch = cr * 0.55
        verts, cols, faces = [(tx, ty, tz + ch)], [top], []
        for k in range(1, rings + 1):
            phi = 1.85 * k / rings
            for s in range(sides):
                a = 2 * math.pi * s / sides
                wob = 1 + 0.06 * n3(math.cos(a) * 2 + x, math.sin(a) * 2 + y, k)
                if phi <= math.pi / 2:
                    r, zz = cr * math.sin(phi) * wob, tz + ch * math.cos(phi)
                else:
                    r, zz = cr * (1 - 0.1 * (phi - math.pi / 2)) * wob, tz - (phi - math.pi / 2) * cr * 0.35
                verts.append((tx + r * math.cos(a), ty + r * math.sin(a), zz))
                cols.append(mixc(top, dk, (k / rings) ** 1.5))
        for s in range(sides):
            faces.append((0, 1 + s, 1 + (s + 1) % sides))
        for k in range(rings - 1):
            o = 1 + k * sides
            for s in range(sides):
                s1 = (s + 1) % sides
                faces.append((o + s, o + sides + s, o + sides + s1, o + s1))
        last = 1 + (rings - 1) * sides
        gi = len(verts)
        for s in range(sides):                                  # gill ring, then the center under the cap
            a = 2 * math.pi * s / sides
            verts.append((tx + cr * 0.8 * math.cos(a), ty + cr * 0.8 * math.sin(a), tz - cr * 0.12))
            cols.append(P["gill"])
        cen = len(verts); verts.append((tx, ty, tz - 0.02)); cols.append(P["gill"])
        for s in range(sides):
            s1 = (s + 1) % sides
            faces.append((last + s, gi + s, gi + s1, last + s1))
            faces.append((gi + s1, gi + s, cen))
        mc.add(verts, faces, cols)
        for _ in range(spots):                                  # pale spots on top
            a = rng.uniform(0, 6.28); ph = rng.uniform(0.25, 1.2)
            mc.blob((tx + cr * 0.97 * math.sin(ph) * math.cos(a), ty + cr * 0.97 * math.sin(ph) * math.sin(a),
                     tz + ch * math.cos(ph) * 0.97), cr * rng.uniform(0.05, 0.09), P["spot"], P["spot"], sub=0, squash=0.5)

    def cluster(mb, x, y, n, scale, kind=None, z0=None):
        for _ in range(n):
            dx, dy = rng.uniform(-1, 1) * scale, rng.uniform(-1, 1) * scale
            h = rng.uniform(0.3, 1.0) * scale
            shroom(mb, mb, x + dx, y + dy, h, h * rng.uniform(0.35, 0.6), kind or rng.choice(caps),
                   z0=None if z0 is None else z0 + rng.uniform(-0.1, 0.1), lean=h * 0.25)

    paths = [e[0] for e in PATHS]
    dps = [d["p"] for d in K.doors().values()]
    lanes = list(LANES.values())

    def free(x, y, path_gap=2.6, door_gap=6.0):
        return (min(_seg_dist((x, y), p) for p in paths) > path_gap
                and min(math.dist((x, y), d) for d in dps) > door_gap)

    # ---- giant mushrooms in the arena: solid stems, caps at 7 m or more
    stems, capm = K.MB(), K.MB()
    for x, y, h, cr, kind in GIANTS:
        shroom(stems, capm, x, y, h, cr, kind, z0=min(g1(x + dx, y + dy) for dx in (-1, 1) for dy in (-1, 1)),
               lean=0.6, spots=9)
    K.export(stems, "ShroomStems")
    K.export(capm, "ShroomCaps", smooth=True)

    # ---- the Mother Cap: stem with a skirt, spiral of shelf fungi, mycelium toes, a crowd at its foot
    mm = K.MB()
    mx, my = MOTHER
    mz = min(g1(mx + 4 * math.cos(a), my + 4 * math.sin(a)) for a in np.linspace(0, 6.28, 12)) - 0.5
    shroom(mm, mm, mx, my, 30.0, 15.0, "indigo", z0=mz, lean=2.5, sides=40, rings=10, spots=40)
    rs = 15.0 * 0.21
    skirt = [(mx + rs * 1.6 * math.cos(a), my + rs * 1.6 * math.sin(a), mz + 19.0 - 0.6 * math.sin(a * 5))
             for a in np.linspace(0, 6.28, 30)]
    mm.tube(skirt, [0.55] * len(skirt), lambda t, s: P["gill"], sides=6, cap=True)
    for k in range(9):
        a = k * 0.9; zz = mz + 3 + k * 1.7
        mm.blob((mx + rs * 1.25 * math.cos(a), my + rs * 1.25 * math.sin(a), zz), 1.6 - k * 0.08,
                P["rust"][0], P["rust"][1], sub=1, squash=0.3, seed=k)
    for k in range(7):
        a = k * 2 * math.pi / 7 + 0.3
        pts = [(mx + math.cos(a) * d, my + math.sin(a) * d, g1(mx + math.cos(a) * d, my + math.sin(a) * d) + 0.4 * (1 - d / 12))
               for d in (3.0, 6.0, 9.0, 12.0)]
        mm.tube(pts, [1.4, 0.9, 0.5, 0.2], lambda t, s: P["stem_dk"], sides=7)
    for k in range(9):
        a = rng.uniform(0, 6.28); d = rng.uniform(6, 11)
        x, y = mx + math.cos(a) * d, my + math.sin(a) * d
        h = rng.uniform(2.5, 5.5)
        shroom(mm, mm, x, y, h, h * 0.45, rng.choice(caps), spots=4)
    K.export(mm, "MotherCap", smooth=False)

    # ---- the forest ring: giant mushrooms between the trees, shelf fungi on trunks
    fm = K.MB()
    tpath = os.path.join(K.KG.room_dir(K.R), "trees.json")
    trees = json.load(open(tpath))["trees"] if os.path.exists(tpath) else []
    spots, tries = [], 0
    while len(spots) < 55 and tries < 30000:
        tries += 1
        x, y = rng.uniform(-60, 60), rng.uniform(-60, 60)
        sd = sdp1(x, y)
        if not (2.5 < sd < 13.0) or math.dist((x, y), MOTHER) < 13:
            continue
        if min(math.dist((x, y), d) for d in dps) < 7 or any(_seg_dist((x, y), ln) < 6 for ln in lanes):
            continue
        if any(math.dist((x, y), (t["x"], t["y"])) < 3.5 for t in trees) or any(math.dist((x, y), s) < 4.5 for s in spots):
            continue
        spots.append((x, y))
        h = rng.uniform(6, 10) + 0.5 * (sd - 2.5)
        shroom(fm, fm, x, y, h, h * rng.uniform(0.28, 0.38), rng.choice(caps), lean=rng.uniform(0.3, 1.5), spots=5)
        cluster(fm, x, y, rng.randint(2, 4), 1.2)
    trunk_r = dict(Tree_A=0.45, Tree_B=0.45, Tree_Pine=0.35, Tree_Slim=0.3)
    for t in trees:
        if rng.random() > 0.45:
            continue
        r = trunk_r.get(t["mesh"], 0.4) * t["s"]
        a0 = rng.uniform(0, 6.28)
        for k in range(rng.randint(2, 4)):                       # shelf fungi stacked up one side of the trunk
            a = a0 + rng.uniform(-0.6, 0.6); zz = t["z"] + 1.2 + k * rng.uniform(0.5, 0.9)
            w = rng.uniform(0.35, 0.6) * t["s"]
            fm.blob((t["x"] + (r + w * 0.4) * math.cos(a), t["y"] + (r + w * 0.4) * math.sin(a), zz), w,
                    P["rust"][0] if k % 2 else P["lilac"][0], P["rust"][1], sub=1, squash=0.28, seed=zz)
        cluster(fm, t["x"] + (r + 0.5) * math.cos(a0 + 3.1), t["y"] + (r + 0.5) * math.sin(a0 + 3.1), rng.randint(2, 4), 0.7)
    print("ring mushrooms:", len(spots), "trees with fungi from", len(trees))
    K.export(fm, "ShroomForest", smooth=True)

    # ---- colonies on the fighting floor: soft (no collision), never on paths or in the open middle
    cm = K.MB()
    n = 0
    wl = K.resample(list(K.WALLS), 3.0)
    for (x, y) in wl:
        if rng.random() < 0.45:
            continue
        gx = sdp1(x + 0.5, y) - sdp1(x - 0.5, y); gy = sdp1(x, y + 0.5) - sdp1(x, y - 0.5)
        ln = math.hypot(gx, gy) + 1e-9
        off = rng.uniform(0.8, 2.5)
        cx, cy = x - gx / ln * off, y - gy / ln * off
        if free(cx, cy):
            cluster(cm, cx, cy, rng.randint(3, 7), rng.uniform(0.6, 1.1)); n += 1
    for x, y, h, cr, kind in GIANTS:                              # around the giant stems
        for k in range(4):
            a = k * 1.57 + rng.uniform(-0.4, 0.4); d = rng.uniform(2.4, 3.4)
            if free(x + math.cos(a) * d, y + math.sin(a) * d, 2.2):
                cluster(cm, x + math.cos(a) * d, y + math.sin(a) * d, rng.randint(3, 6), 0.8, kind); n += 1
    for k in range(14):                                           # bog rim
        a = 2 * math.pi * k / 14 + rng.uniform(-0.15, 0.15)
        x, y = BOG[0] + math.cos(a) * 9.5, BOG[1] + math.sin(a) * 9.5
        if sdp1(x, y) < -0.8 and free(x, y):
            cluster(cm, x, y, rng.randint(3, 6), 0.9); n += 1
    for o in OUTCROPS.values():                                   # mound bases, between the ramps
        (ox, oy), (hx, hy) = o["c"], o["h"]
        for k in range(12):
            a = 2 * math.pi * k / 12
            x, y = ox + math.cos(a) * (hx + 1.6), oy + math.sin(a) * (hy + 1.6)
            if sdp1(x, y) < -0.8 and free(x, y) and all(_seg_dist((x, y), [ra, rb]) > RAMP_W / 2 + 0.8 for ra, rb in o["ramps"]):
                cluster(cm, x, y, rng.randint(2, 5), 0.8); n += 1
    px, py = POCKETS[0]["c"]                                      # the fairy ring (secret clue)
    for k in range(16):
        a = 2 * math.pi * k / 16
        x, y = px + math.cos(a) * 2.6, py + math.sin(a) * 2.6
        h = rng.uniform(0.5, 0.8)
        shroom(cm, cm, x, y, h, h * 0.5, "lilac")
    print("floor colonies:", n)
    K.export(cm, "ShroomColonies", smooth=True)


# ---------------------------------------------------------------- gameplay
SPAWNS = [(-17, -19), (17, -19), (-24, 10), (-22, -8), (-6, -26), (10, -27), (26, -12),
          (27, 8), (20, -2), (10, 16), (-12, 24), (14, 26)]
ACTORS = dict(landscape="Landscape_0")
PLAYER_START = (-32.5, 0.0)
DIRECTOR = (-41.0, -4.0)
ELITE = (6.0, 0.0)                    # Elite_EnemyTest stand-in, facing the entrance (placed by hand)
PORTALS = {"A": dict(actor="BP_BasePortal_C_0", label="BP_BasePortal_ExitA_Far"),
           "B": dict(actor="BP_BasePortal_C_1", label="BP_BasePortal_ExitB_Left"),
           "C": dict(actor="BP_BasePortal_C_2", label="BP_BasePortal_ExitC_Right")}

# ---------------------------------------------------------------- checks
PROBES = {"terrace": (-38, 0), "ramp mid": (-25.5, 0), "arena center": (0, 0), "A top": (17, -20),
          "B top": (-17, -20), "bog center": BOG, "bog edge west": (-1, 16), "pocket": (19, 31),
          "mother base": MOTHER, "door A": (30.5, -4), "door B": (2, -30.5), "door C": (-2, 30.5)}
WALK_TARGETS = {"A top": (17, -20), "B top": (-17, -20), "bog center": BOG, "pocket": (19, 31), "terrace": (-38, 0)}
SIGHTLINES = {"exit A": (30.5, -4, 5.5), "exit B": (2, -30.5, 6.0), "exit C": (-2, 30.5, 6.0),
              "mother cap": (40, -21, 30), "A top": (17, -19, 5), "B top": (-17, -19, 5), "bog": (10, 16, -1)}
