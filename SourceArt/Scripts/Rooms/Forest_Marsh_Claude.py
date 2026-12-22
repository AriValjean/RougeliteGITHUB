"""Forest_Marsh_Claude, "The Drowned Grove": combat room of the surface Forest (rocks and trees, Forest's second).
A round 60 m marsh hollow: a shallow mere fills the middle and right (low, 0.3 m of walkable water), a channel drains it
past the far-right wall into an open lake, where an ancient weeping willow stands on an island (landmark and view
feature). Cover is a drowned grove of tall silver trunks standing in the shallows and on the grassy hummocks, plus four
mossy granite boulders. Raised: a granite knoll (far left) and a peat knoll (near right). Ground cover stays low:
reeds at the waterline, sedge tussocks, lily pads, lilac flowers, puddles. Exits far (A), left (B) and right (C).
Secret: a spring nook behind the peat knoll, where a trickle runs over mossy rocks into a pond.

References: flooded spring woodland (silver trunks, bright grass, dark reflecting water), an open marsh channel with
grassy banks leading to a lake under a forested hill, a small stone cascade into a pond. Colors stay green, grey,
olive and lilac: never red, hot pink, gold, cyan or glowing white.

Build: see LevelKit/build.py. Meters, +X forward (entrance at -X), +Y right.
"""
import json
import math
import os
import numpy as np

MAP = "Forest_Marsh_Claude"
LEVEL = "/Game/Levels/Stages/Forest_1/Forest_Marsh_Claude"
PREFIX = "Marsh"                     # SM_Marsh_*, T_Marsh_Ground, /Game/Blockout/Marsh, M_Blockout_MarshGround

# ---------------------------------------------------------------- palettes
GROUND_COLORS = dict(grass="#69a845", grass_lt="#8dc552", grass_dk="#4c8639", moss="#557f37", forest="#3e4a30",
                     dirt="#8c7553", dirt_dk="#6a573c", sand="#6f6b4c", pebble="#5f5d47", wet="#4a5243",
                     flower_y="#d8cf62", flower_w="#c4b2ea")
MESH_COLORS = dict(water="#46676c", water_lt="#93b4ae", foam="#d9e6dc")
MARSH = dict(bark="#9a9b93", bark_lt="#c4c4ba", bark_dk="#5f625b", lichen="#8f9f45", stain="#55574a",
             leaf="#9cc94f", leaf_lt="#c3e070", leaf_dk="#6f9a3c",
             willow="#a2bf58", willow_lt="#cde07c", willow_dk="#5f8540", wtrunk="#6e6656", wtrunk_dk="#4c463b",
             reed="#6f8f3f", reed_lt="#a9b862", straw="#b9a76d", cattail="#6b4a2e", sedge="#6c9440", sedge_lt="#93b556",
             lily="#4f8a3e", lily_lt="#79ad52", lily_flower="#efe4b4", lilac="#b39ae6", lilac_dk="#8c72c4",
             island="#6f9c45", mud="#4f4a38", log="#6e5e4a")

# ---------------------------------------------------------------- ground
ARENA = dict(r=31.0, power=2.6)       # round hollow
RIM = dict(height=7.0)
WATER_LEVEL = dict(z=-2.1, radius=224.0, cell=1.0)    # mere, channel and lake share one water level
PUDDLES = [(6.0, -25.0, 2.2), (14.0, 25.5, 2.0), (-22.0, 30.5, 1.6)]   # x, y, r (last: spring pond)


def floor(x, y):
    """Low rolling hummocks, with shallow dips for the puddles."""
    f = (0.1 + 0.3 * np.sin(0.12 * x + 0.4) * np.cos(0.1 * y - 0.6)
         + 0.18 * np.sin(0.07 * x - 0.16 * y))
    f = np.clip(f, -0.8, 1.0)
    for px, py, r in PUDDLES:
        f = f - 0.6 * np.exp(-((x - px) ** 2 + (y - py) ** 2) / (r * r))
    return f


TERRACE = dict(c=(-38.0, 0.0), h=(8.0, 6.0), top=3.0)          # x -46..-30, y -6..6
ENTRANCE_RAMP = ((-30.0, 0.0), (-21.0, 0.0), 8.0)
OUTCROPS = {
    "A": dict(c=(16.0, -16.0), h=(5.5, 4.5), top=3.4,            # granite knoll, far left
              ramps=[((10.5, -16.0), (3.5, -16.0)), ((16.0, -11.5), (16.0, -4.0))]),
    "B": dict(c=(-19.0, 18.0), h=(4.5, 4.0), top=2.8,            # peat knoll, near right
              ramps=[((-19.0, 14.0), (-19.0, 7.0)), ((-14.5, 19.0), (-8.0, 19.0))]),
}
RAMP_W = 7.0
POOLS = [dict(c=(4.0, 9.0), r=8.5, bed=-2.4, rim_bed=-2.4, steep=0.38, wobble=2.5),    # the mere: gentle shore
         dict(c=(9.5, 11.0), r=6.0, bed=-2.4, rim_bed=-2.4, steep=0.38, wobble=2.5),    # (joins the two lobes)
         dict(c=(14.0, 15.0), r=6.5, bed=-2.4, rim_bed=-2.4, steep=1.5, wobble=1.5),    # deep end: steep peat bank
         dict(c=(-14.5, -19.0), r=3.8, bed=-2.4, rim_bed=-2.4, steep=0.38, wobble=1.5)] # reed pond, near left
STREAMS = [dict(   # the channel draining the mere past the far-right wall into the lake
    pts=[(14, 15), (20, 17.5), (26, 16), (31, 14), (38, 13.5), (46, 15)],
    bed=-2.4, half=2.6, steep=1.5, gentle_slope=0.4, gentle=[(22.0, 1), (22.0, -1)],   # a ford at x 22
    inside_until_x=30.0, exit_x=30.0, exit_drop=0.1)]
OPEN_WATER = [dict(pts=[(43, 22), (52, 15), (64, 12)], r=10.0, bed=-3.6, steep=0.38)]   # the willow lake
WILLOW = (52.0, 15.0)
POCKETS = [dict(c=(-22.0, 29.0), h=(5.0, 4.0))]     # spring nook behind the peat knoll (secret)
LANES = {   # doorway first, portal last; all end facing +X
    "A": [(30.5, -6.0), (37.0, -6.0), (43.0, -12.0), (56.0, -12.0)],
    "B": [(-6.0, -30.5), (-6.0, -37.0), (0.0, -43.0), (28.0, -43.0)],
    "C": [(6.0, 30.5), (6.0, 37.0), (12.0, 43.0), (31.0, 43.0)],
}
LANE_HALF = 3.5
PATHS = [   # desire lines: staggered Y-forks, bending around trunks, knolls and the mere shore
    # main trail to exit A: off the ramp, along the south shore of the mere, over the foot of the granite knoll ramp
    ([(-31, -0.5), (-26.5, 1.4), (-22, -0.6), (-17, -1.5), (-13, -0.4), (-9.5, -3.2), (-7, -4.6), (-2, -5.8), (3, -4.6), (8, -5.6),
      (12, -4.2), (15.5, -1.6), (19, -2.4), (23, -5.9), (26.5, -6.2), (30.5, -6), (37, -6), (43, -12), (56, -12)], 2.0, 1.3),
    # exit C: early fork right, along the west shore of the mere and past the peat knoll
    ([(-17, -1.5), (-13.5, 3), (-12.5, 7.5), (-8, 11), (-5, 14), (-6, 18.5), (-2.5, 22), (-2.8, 26), (2, 28.5),
      (6, 30.5), (6, 37), (12, 43), (31, 43)], 1.5, 1.1),
    # exit B: later fork left, weaving between the trunks and the granite boulder
    ([(-7, -4.6), (-5, -9.5), (-7.5, -15), (-6, -20.5), (-8, -25.5), (-6, -30.5), (-6, -37), (0, -43), (28, -43)], 1.5, 1.1),
    # faint trail up the granite knoll's north ramp (view over the mere to the willow)
    ([(12, -4.2), (15, -5.5), (17.5, -8.5), (15.5, -12), (17, -15.5)], 0.9, 0.5),
    # faint trail up the peat knoll's south ramp
    ([(-13.5, 3), (-15.5, 7), (-19.5, 9.5), (-18.5, 13), (-19, 16.5)], 0.9, 0.5),
]

# ---------------------------------------------------------------- meshes
DOORS = {"entrance": dict(p=(-46.0, 0.0), yaw=0.0, style="stone_closed"),
         "A": dict(p=(30.5, -6.0), yaw=0.0, style="roots"),
         "B": dict(p=(-6.0, -30.5), yaw=90.0, style="stone"),
         "C": dict(p=(6.0, 30.5), yaw=90.0, style="roots")}
COVER_ROCKS = [(-20.0, -10.0, 3.0), (-1.0, -24.0, 3.0), (24.0, 8.0, 3.0), (8.5, 22.5, 2.9)]   # mossy granite
SNAGS = [   # the drowned grove: x, y, height, lean (m at the top), twin trunk
    (-1.0, 3.5, 15.0, 1.4, False), (7.0, 12.0, 17.0, 0.6, False), (11.0, 2.5, 16.0, 0.8, True),
    (17.0, 6.0, 18.0, 0.5, False), (-13.0, -8.0, 15.5, 1.2, False), (2.0, -10.0, 16.5, 0.7, False),
    (-1.5, -15.5, 14.5, 0.9, True), (2.0, 16.5, 16.0, 1.3, False), (21.5, 1.0, 15.0, 0.6, True)]
CLIFFS = dict(level=9.5, height=(14.0, 24.0), open=[(50.0, 15.0, 24.0)], gorges=[(0, 28.0, 8.0)])
TREES = dict(count=160, avoid=[(48.0, 15.0, 20.0)], pool_clear=0.0)
TREE_CLEAR = [(-38.0, -24.0, -22.0, -5.0), (-38.0, -24.0, 5.0, 22.0),   # entrance view (x0, x1, y0, y1)
              (27.0, 47.0, 2.0, 23.0)]                                   # the view over the lake to the willow
EXTRA_MESHES = [("Snags", True, "Blockout/Cover"), ("SnagCrowns", False, "Blockout/Cover"),
                ("Willow", False, "Blockout/Landmark"), ("MarshForest", False, "Blockout/Trees"),
                ("MarshPlants", False, "Blockout/Plants"), ("Puddles", False, "Blockout/Water")]


def _willow_view(x, y, gap=9.0):
    """True inside the corridor from the entrance to the willow, kept clear of trunks beyond the walls."""
    return x > 24 and _seg_dist((x, y), [PLAYER_START_XY, WILLOW]) < gap


PLAYER_START_XY = (-32.5, 0.0)


def _seg_dist(p, pts):
    best = 1e9
    for (ax, ay), (bx, by) in zip(pts[:-1], pts[1:]):
        dx, dy = bx - ax, by - ay
        t = max(0.0, min(1.0, ((p[0] - ax) * dx + (p[1] - ay) * dy) / (dx * dx + dy * dy + 1e-9)))
        best = min(best, math.hypot(p[0] - ax - t * dx, p[1] - ay - t * dy))
    return best


def extra_meshes(K):
    mixc, n3, g1, sdp1, rng, sm = K.mixc, K.n3, K.g1, K.sdp1, K.rng, K.sm
    P = {k: K.hexc(v) for k, v in MARSH.items()}
    WZ = WATER_LEVEL["z"]
    paths = [e[0] for e in PATHS]
    dps = [d["p"] for d in K.doors().values()]
    lanes = list(LANES.values())

    def near_path(x, y, gap):
        return min(_seg_dist((x, y), p) for p in paths) < gap

    def bark_col(zz, z0, s, seed):
        """Furrowed grey bark, silvery low down, lichen streaks, a dark water stain at the foot."""
        t = zz - z0
        c = mixc(P["bark_dk"], P["bark"], 0.5 + 0.5 * math.sin(s * 6.283 * 7 + 1.7 * n3(seed, s * 3, t * 0.3)))
        c = mixc(c, P["bark_lt"], sm(5.0, 0.8, t) * 0.55)
        c = mixc(c, P["lichen"], sm(0.25, 0.75, n3(seed + s * 2.5, t * 0.35, 3.1)) * 0.7 * sm(9.0, 2.0, t))
        return mixc(c, P["stain"], sm(max(WZ, z0) + 0.9, max(WZ, z0) + 0.2, zz) * 0.8)

    def snag(trunks, crowns, x, y, h, lean, twin, r0=0.62, leaves=1.0):
        """Tall bare trunk, flared foot, roots into the mud, thin branches and sparse spring leaves above 8 m."""
        z0 = min(g1(x + dx, y + dy) for dx in (-1, 1) for dy in (-1, 1)) - 0.5
        la = rng.uniform(0, 6.283)
        stems = [(x, y, la, r0)]
        if twin:
            a = rng.uniform(0, 6.283)
            stems = [(x + 0.55 * math.cos(a), y + 0.55 * math.sin(a), a, r0 * 0.8),
                     (x - 0.55 * math.cos(a), y - 0.55 * math.sin(a), a + math.pi, r0 * 0.75)]
        for k, (sx, sy, a, r) in enumerate(stems):
            hh = h * (1.0 if k == 0 else 0.85)
            ln = lean if not twin else 1.2 + lean
            path = [(sx + ln * (t ** 1.6) * math.cos(a) + 0.15 * math.sin(t * 7 + x),
                     sy + ln * (t ** 1.6) * math.sin(a) + 0.15 * math.cos(t * 6 + y), z0 + hh * t)
                    for t in np.linspace(0, 1, 10)]
            radii = [r * (1.7 - 0.7 * min(1, t * 6)) * (1 - 0.55 * t) for t in np.linspace(0, 1, 10)]
            seed = x * 0.37 + k
            trunks.tube(path, radii, lambda t, s, z0=z0, hh=hh, seed=seed: bark_col(z0 + hh * t, z0, s, seed), sides=10)
            tx, ty, tz = path[-1]
            for b in range(rng.randint(4, 6)):                    # branches from the top third, all above 8 m
                bt = rng.uniform(0.62, 0.95)
                bx = sx + ln * bt ** 1.6 * math.cos(a); by = sy + ln * bt ** 1.6 * math.sin(a); bz = z0 + hh * bt
                ba = rng.uniform(0, 6.283); bl = rng.uniform(2.0, 4.2) * (1.1 - bt * 0.4)
                ex, ey, ez = bx + math.cos(ba) * bl, by + math.sin(ba) * bl, bz + bl * rng.uniform(0.5, 1.0)
                crowns.tube([(bx, by, bz), ((bx + ex) / 2, (by + ey) / 2, (bz + ez) / 2 + 0.2), (ex, ey, ez)],
                            [r * 0.3, r * 0.18, 0.05], lambda t, s: P["bark"], sides=5)
                if rng.random() < leaves:                         # leaves: share of branch tips with a spring tuft
                    sz = rng.uniform(0.9, 1.6) * (0.55 if leaves < 0.6 else 1.0)
                    crowns.blob((ex + rng.uniform(-0.3, 0.3), ey + rng.uniform(-0.3, 0.3), ez + rng.uniform(-0.1, 0.4)),
                                sz, mixc(P["leaf_lt"], P["leaf"], rng.random() * 0.5), P["leaf_dk"], sub=1, squash=0.7, seed=ex)
                for q in range(2):                                # bare twigs
                    ta = ba + rng.uniform(-0.9, 0.9); tl = bl * 0.45
                    crowns.tube([(ex, ey, ez), (ex + math.cos(ta) * tl, ey + math.sin(ta) * tl, ez + tl * rng.uniform(0.3, 0.8))],
                                [0.05, 0.02], lambda t, s: P["bark"], sides=4, cap=False)
            if rng.random() < leaves:
                crowns.blob((tx, ty, tz + 0.3), rng.uniform(0.7, 1.2), P["leaf_lt"], P["leaf_dk"], sub=1, squash=0.75, seed=tx)
        for k in range(5):                                        # roots: soft, so they never trip the player
            a = k * 1.2566 + rng.uniform(-0.3, 0.3)
            p0 = (x + math.cos(a) * r0 * 0.8, y + math.sin(a) * r0 * 0.8, z0 + 1.2)
            p1 = (x + math.cos(a) * r0 * 2.2, y + math.sin(a) * r0 * 2.2, z0 + 0.6)
            ex, ey = x + math.cos(a) * r0 * 3.6, y + math.sin(a) * r0 * 3.6
            p2 = (ex, ey, max(g1(ex, ey), WZ - 0.3) - 0.15)
            crowns.tube([p0, p1, p2], [r0 * 0.45, r0 * 0.3, r0 * 0.1],
                        lambda t, s, z0=z0: bark_col(z0 + 1.2 - t, z0, s, 9.0), sides=6)

    # ---- the drowned grove inside the arena: solid trunks, soft roots and crowns
    tr, cr = K.MB(), K.MB()
    for x, y, h, lean, twin in SNAGS:
        snag(tr, cr, x, y, h, lean, twin, leaves=0.35)
    K.export(tr, "Snags")
    K.export(cr, "SnagCrowns", smooth=True)

    # ---- the ancient willow on its island in the lake (landmark, beyond the walls)
    wm = K.MB()
    wx, wy = WILLOW
    rings, sides = 6, 28
    verts, cols, faces = [(wx, wy, WZ + 1.1)], [P["island"]], []
    for r in range(1, rings + 1):
        t = r / rings
        for s in range(sides):
            a = 2 * math.pi * s / sides
            rr = 8.0 * t * (1 + 0.18 * n3(math.cos(a) * 1.5, math.sin(a) * 1.5, 2.0))
            zz = WZ + 1.1 - 1.9 * t ** 2.2
            verts.append((wx + rr * math.cos(a), wy + rr * math.sin(a), zz))
            cols.append(mixc(P["island"], P["mud"], sm(0.55, 0.9, t)))
    for s in range(sides):
        faces.append((0, 1 + s, 1 + (s + 1) % sides))
    for r in range(rings - 1):
        o = 1 + r * sides
        for s in range(sides):
            s1 = (s + 1) % sides
            faces.append((o + s, o + s1, o + sides + s1, o + sides + s))
    wm.add(verts, faces, cols, mode="up")
    wcol = lambda t, s: mixc(P["wtrunk_dk"], P["wtrunk"], 0.5 + 0.5 * math.sin(s * 6.283 * 5 + t * 4))
    base = WZ + 0.6
    wm.tube([(wx, wy, base - 0.6), (wx + 0.3, wy - 0.2, base + 2.5), (wx + 0.2, wy + 0.3, base + 5.0), (wx - 0.2, wy, base + 6.5)],
            [3.0, 2.2, 2.0, 1.8], wcol, sides=16)
    limbs = []
    for k in range(6):                                            # limbs arching out of the split trunk
        a = k * 1.047 + rng.uniform(-0.25, 0.25)
        L = rng.uniform(6.5, 9.0)
        p = [(wx + math.cos(a) * 0.8, wy + math.sin(a) * 0.8, base + 6.0),
             (wx + math.cos(a) * L * 0.4, wy + math.sin(a) * L * 0.4, base + 10.5),
             (wx + math.cos(a) * L * 0.8, wy + math.sin(a) * L * 0.8, base + 14.0),
             (wx + math.cos(a) * L, wy + math.sin(a) * L, base + 15.0)]
        wm.tube(p, [1.1, 0.8, 0.5, 0.25], wcol, sides=9)
        limbs.append(p[-1])
    for k in range(7):                                            # roots into the water
        a = k * 0.897 + 0.3
        wm.tube([(wx + math.cos(a) * 1.8, wy + math.sin(a) * 1.8, base + 1.5),
                 (wx + math.cos(a) * 4.0, wy + math.sin(a) * 4.0, base),
                 (wx + math.cos(a) * 6.5, wy + math.sin(a) * 6.5, WZ - 0.6)], [0.9, 0.55, 0.2], wcol, sides=7)
    crown = []                                                    # broad dome of leaf masses, top about 21 m
    for (lx, ly, lz) in limbs:
        crown.append((lx, ly, lz + 1.5, 5.0))
    for k in range(7):
        a = k * 0.898 + 0.4; d = rng.uniform(2.0, 5.5)
        crown.append((wx + math.cos(a) * d, wy + math.sin(a) * d, base + 18.0 + rng.uniform(-1, 1.5), 5.2))
    crown.append((wx, wy, base + 20.0, 5.5))
    for (cx, cy, cz, r) in crown:
        wm.blob((cx, cy, cz), r, P["willow_lt"], P["willow_dk"], sub=2, squash=0.55, seed=cx + cz)
    for k in range(620):                                          # hanging curtains, longest at the rim
        a = rng.uniform(0, 6.283); rr = 13.0 * math.sqrt(rng.uniform(0.08, 1.0))
        ax, ay = wx + math.cos(a) * rr, wy + math.sin(a) * rr
        az = base + 16.5 - (rr / 13.0) ** 2 * 4.5 + rng.uniform(-0.6, 0.6)
        L = (az - (WZ + rng.uniform(0.4, 2.5))) * (0.55 + 0.45 * (rr / 13.0)) * rng.uniform(0.85, 1.0)
        ox, oy = math.cos(a), math.sin(a)
        tx, ty = -oy, ox                                          # ribbons face outward
        w0 = rng.uniform(0.45, 0.7)
        sway = rng.uniform(0.2, 0.9)
        vs, cs, fs = [], [], []
        for q in range(5):
            t = q / 4
            px = ax + ox * sway * t * t; py = ay + oy * sway * t * t; pz = az - L * t
            w = w0 * (1 - 0.65 * t)
            vs += [(px - tx * w / 2, py - ty * w / 2, pz), (px + tx * w / 2, py + ty * w / 2, pz)]
            c = mixc(P["willow"], P["willow_lt"], t * 0.7 + 0.2 * n3(ax, ay, t))
            cs += [c, c]
        for q in range(4):
            fs.append((2 * q, 2 * q + 1, 2 * q + 3, 2 * q + 2))
        wm.add(vs, fs, cs, mode=None)                             # single-sided: the blockout material shows both
    K.export(wm, "Willow", smooth=True)

    # ---- the forest ring: tall silver trunks between the trees, standing in the shallows at the lake
    fm = K.MB()
    tpath = os.path.join(K.KG.room_dir(K.R), "trees.json")
    trees = json.load(open(tpath))["trees"] if os.path.exists(tpath) else []
    spots, tries = [], 0
    while len(spots) < 50 and tries < 30000:
        tries += 1
        x, y = rng.uniform(-62, 62), rng.uniform(-62, 62)
        sd = sdp1(x, y)
        if not (2.0 < sd < 14.0) or math.dist((x, y), WILLOW) < 13 or _willow_view(x, y):
            continue
        if min(math.dist((x, y), d) for d in dps) < 7 or any(_seg_dist((x, y), ln) < 6 for ln in lanes):
            continue
        if any(math.dist((x, y), (t["x"], t["y"])) < 3.0 for t in trees) or any(math.dist((x, y), s) < 4.0 for s in spots):
            continue
        spots.append((x, y))
        snag(fm, fm, x, y, rng.uniform(15, 23), rng.uniform(0.3, 1.8), rng.random() < 0.2,
             r0=rng.uniform(0.4, 0.6), leaves=rng.uniform(0.4, 0.8))
    print("ring trunks:", len(spots))
    K.export(fm, "MarshForest", smooth=True)

    # ---- low marsh plants (soft): reeds and cattails at the waterline, sedge tussocks, lily pads, lilac flowers, logs
    pm = K.MB()

    def blades(mb, x, y, z, n, hmin, hmax, spread, c0, c1, cattails=0.0):
        for _ in range(n):
            bx, by = x + rng.uniform(-spread, spread), y + rng.uniform(-spread, spread)
            hb = rng.uniform(hmin, hmax); a = rng.uniform(0, 6.283); w = rng.uniform(0.06, 0.11)
            lx, ly = math.cos(a) * hb * rng.uniform(0.05, 0.25), math.sin(a) * hb * rng.uniform(0.05, 0.25)
            px, py = -math.sin(a) * w, math.cos(a) * w
            mb.add([(bx - px, by - py, z), (bx + px, by + py, z), (bx + lx, by + ly, z + hb)], [(0, 1, 2)],
                   [c0, c0, c1], mode=None)
            if rng.random() < cattails:
                mb.blob((bx + lx * 0.85, by + ly * 0.85, z + hb * 0.85), 0.07, P["cattail"], P["cattail"], sub=0, squash=3.0)

    nreed = ntus = nlily = nflow = 0
    lin = np.arange(-60.0, 60.01, 1.25)
    for x in lin:
        for y in lin:
            jx, jy = x + rng.uniform(-0.7, 0.7), y + rng.uniform(-0.7, 0.7)
            zg = g1(jx, jy); sd = sdp1(jx, jy)
            if sd > 15 or min(math.dist((jx, jy), d) for d in dps) < 5.5 or near_path(jx, jy, 1.8):
                continue
            inside = sd < -0.5
            if WZ - 0.3 < zg < WZ + 0.35:                         # the waterline
                if rng.random() < (0.45 if inside else 0.85):
                    blades(pm, jx, jy, max(zg, WZ) - 0.1, rng.randint(7, 14), 0.9, 1.8 if inside else 2.3, 0.6,
                           P["reed"], mixc(P["reed_lt"], P["straw"], rng.random() * 0.6), cattails=0.18)
                    nreed += 1
            elif zg < WZ - 0.25:                                  # open water: lily pads
                if rng.random() < (0.07 if inside else 0.05):
                    for q in range(rng.randint(3, 7)):
                        lx, ly = jx + rng.uniform(-1.4, 1.4), jy + rng.uniform(-1.4, 1.4)
                        rr = rng.uniform(0.35, 0.8); a0 = rng.uniform(0, 6.283)
                        vs = [(lx, ly, WZ + 0.04)] + [(lx + rr * math.cos(a0 + 0.62 * s), ly + rr * math.sin(a0 + 0.62 * s), WZ + 0.04)
                                                      for s in range(10)]
                        c = mixc(P["lily"], P["lily_lt"], rng.random() * 0.6)
                        pm.add(vs, [(0, 1 + s, 2 + s) for s in range(9)], [c * 0.85] + [c] * 10, mode="up")
                        if rng.random() < 0.15:
                            pm.blob((lx, ly, WZ + 0.12), 0.16, P["lily_flower"], P["lily_flower"], sub=1, squash=0.6)
                    nlily += 1
            elif WZ + 0.35 <= zg < WZ + 1.8 and rng.random() < (0.08 if inside else 0.3):    # damp ground: sedge
                pm.blob((jx, jy, zg + 0.05), rng.uniform(0.3, 0.45), P["sedge"], P["mud"], sub=1, squash=0.5, seed=jx)
                blades(pm, jx, jy, zg + 0.1, rng.randint(9, 14), 0.45, 0.85, 0.3, P["sedge"], P["sedge_lt"])
                ntus += 1
            elif zg >= WZ + 1.8 and not inside and sd < 6 and rng.random() < 0.035:            # lilac along the edge
                for q in range(rng.randint(3, 6)):
                    fx, fy = jx + rng.uniform(-0.8, 0.8), jy + rng.uniform(-0.8, 0.8)
                    hb = rng.uniform(0.6, 1.0)
                    blades(pm, fx, fy, g1(fx, fy), 2, hb * 0.9, hb, 0.05, P["sedge"], P["sedge_lt"])
                    for f in range(4):
                        pm.blob((fx + rng.uniform(-0.15, 0.15), fy + rng.uniform(-0.15, 0.15), g1(fx, fy) + hb + rng.uniform(-0.1, 0.12)),
                                0.1, P["lilac"], P["lilac_dk"], sub=0)
                nflow += 1
    for x, y, h in COVER_ROCKS:                                    # sedge at the foot of the boulders
        for k in range(4):
            a = k * 1.5708 + rng.uniform(-0.4, 0.4)
            bx, by = x + math.cos(a) * 2.8, y + math.sin(a) * 2.8
            if not near_path(bx, by, 1.8):
                blades(pm, bx, by, g1(bx, by), rng.randint(8, 12), 0.4, 0.8, 0.4, P["sedge"], P["sedge_lt"]); ntus += 1
    for (x, y, L, a) in [(36.0, 24.0, 6.5, 0.6), (40.0, 7.0, 5.0, -0.4), (33.5, 17.5, 4.5, 1.9), (-24.5, 33.5, 4.0, 0.2)]:
        ca, sa = math.cos(a), math.sin(a)                         # fallen logs, half sunk, all beyond the walls
        pts = [(x + ca * L * t, y + sa * L * t, max(g1(x + ca * L * t, y + sa * L * t), WZ - 0.15) + 0.1) for t in (-0.5, 0, 0.5)]
        pm.tube(pts, [0.38, 0.42, 0.3], lambda t, s: mixc(P["log"], P["lichen"], sm(0.3, 0.8, math.sin(s * 6.283)) * 0.6), sides=8)
    cx, cy = -22.0, 34.2                                          # the spring: a trickle over mossy rocks into the pond
    cz = g1(cx, cy)
    for k, (dx, dy, dz, s) in enumerate([(0, 0.8, 2.2, 1.6), (-1.6, 0.5, 1.2, 1.2), (1.7, 0.4, 1.0, 1.3),
                                          (-0.6, -0.6, 0.3, 0.9), (0.9, -0.9, 0.2, 0.8), (0.0, 1.6, 3.4, 1.4)]):
        K.rock_chunk(pm, (cx + dx, cy + dy, cz + dz), (s * 1.2, s, s * 0.8), rng.uniform(0, 360))
    vs, cs, fs = [], [], []
    trickle = [(cx, cy + 1.2, cz + 4.3), (cx + 0.1, cy + 0.2, cz + 3.4), (cx - 0.1, cy - 0.6, cz + 1.6), (cx, cy - 1.6, cz + 0.1),
               (cx, cy - 2.6, g1(-22.0, 30.5) + 0.3)]
    for q, (px, py, pz) in enumerate(trickle):
        vs += [(px - 0.35, py, pz), (px + 0.35, py, pz)]
        cs += [mixc(K.C["water_lt"], K.C["foam"], 0.4 + 0.15 * q)] * 2
    for q in range(len(trickle) - 1):
        fs.append((2 * q, 2 * q + 1, 2 * q + 3, 2 * q + 2))
    pm.add(vs, fs, cs, mode=None)
    for k in range(6):
        pm.blob((cx + rng.uniform(-0.5, 0.5), cy - 2.6 + rng.uniform(-0.4, 0.4), g1(-22.0, 30.5) + 0.32), rng.uniform(0.2, 0.4),
                K.C["foam"], K.C["water_lt"], sub=1, squash=0.4, seed=k)
    print("reeds:", nreed, "tussocks:", ntus, "lily clusters:", nlily, "lilac:", nflow)
    K.export(pm, "MarshPlants", smooth=True)

    # ---- puddles on the hummocks (flat water in the floor's dips)
    qm = K.MB()
    for x, y, r in PUDDLES:
        K.water_sheet(qm, g1(x, y) + 0.33, x - 1.8 * r, x + 1.8 * r, y - 1.8 * r, y + 1.8 * r, 0.5)
    K.export(qm, "Puddles", smooth=True)


# ---------------------------------------------------------------- gameplay
SPAWNS = [(16, -17), (-19, 19), (-23, -15), (-10, -26), (5, -22), (26, -18), (27, 3), (21, 23), (2, 25), (6, 8),
          (-11, 13), (13, -8)]
ACTORS = dict(landscape="Landscape_1")
PLAYER_START = (-32.5, 0.0)
DIRECTOR = (-41.0, -4.0)
PORTALS = {"A": dict(actor="BP_BasePortal_C_0", label="BP_BasePortal_ExitA_Far"),
           "B": dict(actor="BP_BasePortal_C_1", label="BP_BasePortal_ExitB_Left"),
           "C": dict(actor="BP_BasePortal_C_2", label="BP_BasePortal_ExitC_Right")}

# ---------------------------------------------------------------- checks
PROBES = {"reed pond": (-14.5, -19), "terrace": (-38, 0), "ramp mid": (-25.5, 0), "arena center": (0, 0), "mere": (4, 9), "deep end": (14, 15),
          "ford": (22, 17), "A top": (16, -16), "B top": (-19, 18), "pocket": (-22, 29), "far-right shore": (27, 14),
          "willow": WILLOW, "door A": (30.5, -6), "door B": (-6, -30.5), "door C": (6, 30.5)}
WALK_TARGETS = {"reed pond": (-14.5, -19), "A top": (16, -16), "B top": (-19, 18), "mere": (4, 9), "ford": (22, 17), "pocket": (-22, 29),
                "terrace": (-38, 0)}
SIGHTLINES = {"exit A": (30.5, -6, 5.5), "exit B": (-6, -30.5, 6.0), "exit C": (6, 30.5, 6.0), "willow": (52, 15, 18),
              "A top": (16, -16, 5), "B top": (-19, 18, 4.5), "mere": (6, 9, -1.5)}
