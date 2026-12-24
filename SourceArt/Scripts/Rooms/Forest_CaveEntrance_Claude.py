"""Forest_CaveEntrance_Claude, "The Carved Cliff": ledge arena and the only way into the cave system.
A pale limestone cliff full of carved dwellings (Ghar il-Kbir, Cappadocia) stands along the far and right sides.
High ledge on the left (exit B leaves from its top), low basin on the far right that ends at the cave mouth (exit A),
exit C through a gap in the cliff on the right side, at main floor height. The cave mouth is open in half of the runs;
otherwise the Rockfall mesh fills it. Secret or chest: a carved side room off the basin.

Build: see LevelKit/build.py. Meters, +X forward (entrance at -X), +Y right.
"""
import json
import math
import os
import numpy as np

MAP = "Forest_CaveEntrance_Claude"
LEVEL = "/Game/Levels/Stages/Forest_1/Forest_CaveEntrance_Claude"
PREFIX = "CaveEntrance"

GROUND_COLORS = dict(dirt="#c9ab78", dirt_dk="#a98a5c", rock="#c9b387", rock_dk="#a08a66", pebble="#cdbb90", wet="#b9a67c",
                     sand="#d8c594", moss="#6d9a45")
MESH_COLORS = dict(rock="#c8b083", rock_lt="#e2cfa2", rock_dk="#9a8059", sand_rock="#d6c194", wet="#a48d66")
PAL = dict(lime="#dcc597", lime_lt="#f0dfb8", lime_dk="#b0946a", shade="#8a7258", hole="#352c3c", hole_lt="#574a56",
           bone="#efe8d6", horn="#cfc3a6", post="#5d4433", cloth="#4d5f8c", iron="#4a4650", ember="#ffb648", flame="#ffe08a",
           ivy="#5a9a46", ivy_lt="#8cc65a", ivy_dk="#3d7436", dust="#cdb68a", tunnel="#6a5a5c", tunnel_dk="#2b2533")

# ---------------------------------------------------------------- ground
ARENA = dict(r=31.0, ry=25.0, power=4.0)
RIM = dict(height=7.0)


def floor(x, y):
    return np.clip(0.1 + 0.28 * np.sin(0.11 * x + 0.5) * np.cos(0.12 * y - 0.4) + 0.14 * np.sin(0.06 * x - 0.15 * y), -0.8, 1.0)


def rim_scale(x, y):
    """No raised ground behind the carved cliff: it would fill the lowest windows."""
    s = lambda a, b, v: np.clip((v - a) / (b - a), 0, 1)
    return 1 - np.maximum(s(25.0, 28.0, x) * s(-29.0, -24.0, y), s(24.2, 26.0, y) * s(-20.5, -18.5, x))


TERRACE = dict(c=(-38.0, 0.0), h=(8.0, 6.0), top=3.0)
ENTRANCE_RAMP = ((-30.0, 0.0), (-21.5, 0.0), 8.0)
OUTCROPS = {"Ledge": dict(c=(6.0, -20.0), h=(12.0, 5.5), top=3.5,
                          ramps=[((-6.0, -19.5), (-13.5, -19.5)), ((18.0, -19.0), (25.5, -19.0))])}
RAMP_W = 6.5
BASINS = [dict(c=(18.5, 11.5), h=(13.5, 11.0), bed=-3.3, steep=3.0, r=4.0,
               ramps=[((-4.6, 12.0), (5.2, 12.0)), ((23.5, -9.3), (23.5, 0.8))]),
          dict(c=(36.0, 11.0), h=(5.5, 5.5), bed=-3.4, steep=3.0, r=2.0),            # floor of the cave mouth
          dict(c=(20.0, 27.0), h=(4.6, 5.0), bed=-3.3, steep=3.0, r=1.5)]            # carved side room
POCKETS = [dict(c=(36.0, 11.0), h=(5.2, 5.2), r=2.0), dict(c=(20.0, 26.5), h=(4.2, 4.5), r=1.5)]
LANES = {"A": [(32.0, 11.0), (40.5, 11.0), (46.5, 15.0), (59.0, 15.0)],
         "B": [(4.0, -25.5), (4.0, -32.0), (10.0, -39.0), (30.0, -39.0)],
         "C": [(-14.0, 25.5), (-14.0, 32.5), (-8.0, 39.5), (9.0, 39.5)]}
LANE_Z = {"A": [-3.4, -3.5, -4.9, -6.5], "B": [3.5, 3.7, 4.5, 5.0], "C": [0.2, 0.4, 0.8, 1.2]}
LANE_HALF = 3.5
PATHS = [
    # main trail, down the west ramp into the basin and on to the cave
    ([(-31, -0.5), (-26.5, 1.2), (-22, 0.2), (-17.5, 1.6), (-13, 0.4), (-9, 2.6), (-7, 6.8), (-4.8, 11), (0, 13.2), (4.5, 11.6),
      (8.6, 8.4), (14, 7.2), (18.8, 8.6), (22.5, 12.8), (27, 13.2), (32, 11), (40.5, 11), (46.5, 15), (59, 15)], 2.0, 1.3),
    # exit B: first fork left, up the west ramp of the ledge
    ([(-22, 0.2), (-18.6, -2.2), (-18.8, -7), (-21, -12), (-18.5, -17), (-13.5, -19.6), (-7, -18.8), (-1, -20.8), (4, -25.5), (4, -32),
      (10, -39), (30, -39)], 1.5, 1.1),
    # exit C: second fork right, along the foot of the cliff
    ([(-17.5, 1.6), (-14.4, 4.6), (-14, 9), (-17, 13), (-16.6, 17.5), (-13.4, 21), (-14, 25.5), (-14, 32.5), (-8, 39.5), (9, 39.5)], 1.5, 1.1),
    # faint trail: along the ledge, down its far ramp and into the basin by the other ramp
    ([(-1, -20.8), (4.5, -18.2), (10, -19.8), (16, -18), (22, -19.6), (26.6, -16.6), (25.4, -11.5), (22.6, -7), (24.6, -2), (22.2, 2.2),
      (23.2, 7), (22.5, 12.8)], 0.9, 0.6),
]

# ---------------------------------------------------------------- meshes
DOORS = {"entrance": dict(p=(-46.0, 0.0), yaw=0.0, style="stone_closed"),
         "A": dict(p=(40.5, 11.0), yaw=0.0, style="none"),          # carved into the cliff by extra_meshes
         "B": dict(p=(4.0, -25.5), yaw=90.0, style="stone"),
         "C": dict(p=(-14.0, 26.5), yaw=90.0, style="roots")}
COVER_ROCKS = [(-8.5, 15.5, 3.0), (13.0, -8.8, 3.0), (11.5, 3.6, 3.0)]
BIG_TREES = [(-11.5, -8.0), (1.0, -5.0), (3.0, 20.8)]
PILLARS = [(12.5, 15.5, 7.0), (22.5, 17.0, 3.0)]                   # x, y, height: carved columns, one broken
CLIFFS = dict(level=9.5, height=(13.0, 22.0), open=[(40.0, -14.0, 14.0), (45.0, 2.0, 16.0), (45.0, 20.0, 18.0), (30.0, 38.0, 16.0), (12, 42, 9)])
TREES = dict(count=170, avoid=[(36.0, 11.0, 13.0)], pool_clear=0.0)
TREE_CLEAR = [(-38.0, -24.0, -22.0, -5.0), (-38.0, -24.0, 5.0, 22.0), (27.0, 63.0, -34.0, 40.0), (-7.0, 34.0, 24.0, 37.0)]

BUSH_CLEAR = [(28.0, 63.0, 2.0, 20.0), (14.0, 26.0, 22.5, 34.0)]     # none in the cave or the side room
EXTRA_MESHES = [("CarvedCliff", True, "Blockout/CarvedCliff"), ("CaveMouth", True, "Blockout/CaveMouth"),
                ("CavePassage", True, "Blockout/CaveMouth"), ("Rockfall", True, "Blockout/Rockfall"),
                ("CaveWarning", False, "Blockout/CaveMouth"), ("CaveFlames", False, "Blockout/CaveMouth"),
                ("Pillars", True, "Blockout/Cover"), ("CliffPlants", False, "Blockout/CarvedCliff"),
                ("Chimneys", False, "Blockout/Backdrop")]

MESH_BLUEPRINTS = {"Rockfall": "/Game/Systems/RoomFlowSystem/BP_CaveRockfall"}      # hides itself when Is Cave Open

# foot of the carved cliff (snapped to 0.8 m outside the playable edge); right: the short rock shoulder left of exit C
CLIFF_LINE = [(27.0, -26.5), (31.0, -20.0), (32.5, -10.0), (32.5, -2.0), (32.5, 3.5), (32.5, 11.0), (32.5, 18.5), (30.0, 23.0), (26.5, 25.5),
              (25.0, 28.0), (24.5, 31.0), (20.0, 32.0), (15.5, 31.0), (15.0, 28.0), (13.0, 26.5), (6.0, 26.5), (-3.0, 26.5), (-9.0, 26.8),
              (-9.8, 30.0), (-9.6, 33.0)]
SHOULDER = [(-18.4, 33.5), (-18.3, 30.0), (-19.2, 26.8), (-24.0, 25.6), (-29.0, 22.5), (-32.0, 17.0)]
MOUTH = dict(x=32.5, y=11.0, half=5.4, top=5.4, floor=-3.4, back=40.5)      # the cave mouth: 11 m wide, about 9 m high


def extra_meshes(K):
    mixc, n3, sm, g1, rng = K.mixc, K.n3, K.sm, K.g1, K.rng
    rng.seed(7)                                     # same windows and rocks whether all meshes are built or only this job
    P = {k: K.hexc(v) for k, v in PAL.items()}
    G = K.G
    M = MOUTH

    def sd(x, y):
        return float(G.sd_playable(np.array([float(x)]), np.array([float(y)]))[0])

    def snap(p, level=0.8):
        x, y = p
        for _ in range(6):
            s = sd(x, y); gx = (sd(x + .2, y) - sd(x - .2, y)) / .4; gy = (sd(x, y + .2) - sd(x, y - .2)) / .4
            g2 = gx * gx + gy * gy + 1e-6
            x -= gx * (s - level) / g2; y -= gy * (s - level) / g2
        return x, y

    def line(pts, step=0.4, mouth=False):
        """Resampled, snapped and smoothed foot line; the part across the cave mouth stays straight."""
        q = np.array(pts, float)
        d = np.r_[0, np.cumsum(np.hypot(*np.diff(q, axis=0).T))]
        s = np.arange(0, d[-1], step)
        L = np.c_[np.interp(s, d, q[:, 0]), np.interp(s, d, q[:, 1])]
        out = []
        for x, y in L:
            if mouth and x > 28 and abs(y - M["y"]) < 7.0:
                out.append((M["x"], y))
            else:
                sx, sy = snap((x, y))
                out.append((sx, sy) if math.dist((sx, sy), (x, y)) < 4.5 else (x, y))
        out = np.array(out)
        for _ in range(8):
            out[1:-1] = (out[:-2] + 2 * out[1:-1] + out[2:]) / 4
        d = np.r_[0, np.cumsum(np.hypot(*np.diff(out, axis=0).T))]
        s = np.arange(0, d[-1], step)
        return np.c_[np.interp(s, d, out[:, 0]), np.interp(s, d, out[:, 1])], s

    def in_arch(u, v, w, h):
        return abs(u) < w / 2 and 0 <= v and (v < h - w / 2 or u * u + (v - h + w / 2) ** 2 < w * w / 4)

    plants = K.MB()

    def leaves(x, y, z, r, n=4):
        for _ in range(n):
            plants.blob((x + rng.uniform(-r, r), y + rng.uniform(-r, r), z + rng.uniform(-r, r) * 0.8), r * rng.uniform(0.45, 0.8),
                        mixc(P["ivy_lt"], P["ivy"], rng.random()), P["ivy_dk"], sub=1, squash=0.8, seed=x + z)

    def facade(mb, pts, top_fn, back_fn, openings=True, mouth=False, seed=0.0):
        L, S = line(pts, mouth=mouth)
        n = len(L); dz = 0.4
        T = np.gradient(L, axis=0); T /= np.linalg.norm(T, axis=1)[:, None] + 1e-9
        N = np.c_[T[:, 1], -T[:, 0]]                                 # into the rock: the lines run with the arena on their left
        foot = np.array([min(g1(x, y), g1(x - nx, y - ny)) for (x, y), (nx, ny) in zip(L, N)]) - 1.2
        top = np.array([top_fn(x, y, s) for (x, y), s in zip(L, S)])
        my = [(k, y) for k, (x, y) in enumerate(L) if mouth and x > 28]
        sm0 = S[min(my, key=lambda q: abs(q[1] - M["y"]))[0]] if mouth else -99
        holes = []                                                   # s, z, width, height
        if openings:
            for tier, (h0, gap) in enumerate(((0.3, 7.5), (6.6, 6.0), (12.0, 7.0), (17.0, 8.0))):
                s = 3.0 + tier * 1.7
                while s < S[-1] - 3.0:
                    k = int(s / 0.4); base = foot[k] + 1.2 + h0 + rng.uniform(-0.3, 0.6)
                    w = rng.uniform(1.3, 1.7) if tier else rng.uniform(1.5, 1.9)
                    h = w * rng.uniform(1.6, 1.95)
                    clear = abs(s - sm0) > M["half"] + 2.6 or base > M["top"] + 2.2
                    curve = np.linalg.norm(T[min(k + 4, n - 1)] - T[max(k - 4, 0)]) < 0.55
                    if clear and curve and base + h < top[k] - 1.6:
                        holes.append((s, base, w, h))
                        if tier and rng.random() < 0.45 and base + h < top[k] - 2.5:
                            holes.append((s + w + 0.8, base, w * 0.85, h * 0.85)); s += w
                    s += gap * rng.uniform(0.75, 1.3)
        rows = int((top.max() - foot.min()) / dz) + 2

        def push(s, x, y, z, ztop, zfoot):
            """Distance into the rock (+) at a spot of the face."""
            t = z - zfoot
            band = (z * 0.31 + 0.7 * n3(x * 0.07, y * 0.07, z * 0.06 + seed)) % 1.0
            d = 0.6 * sm(5.6, 6.6, t) + 0.9 * sm(11.2, 12.2, t) + 1.1 * sm(16.4, 17.4, t)      # three carved terraces
            d -= 0.5 * sm(0.45, 0.7, band) * sm(1.0, 0.8, band) + 1.1 * n3(s * 0.11, z * 0.05, 2.0 + seed) + 0.35 * n3(x * 0.5, y * 0.5, z * 0.45)
            crack = abs(n3(s * 0.16, z * 0.03, 9.0 + seed))
            d += 0.7 * sm(0.05, 0.0, crack)
            d += 1.5 * sm(ztop - 2.2, ztop, z) ** 2
            return d, band, crack
        idx = -np.ones((n, rows), int)
        V, C = [], []
        for i in range(n):
            x, y = L[i]; nx, ny = N[i]; s = S[i]
            zf, zt = foot[i], top[i]
            near = [h for h in holes if abs(h[0] - s) < h[2] / 2 + 1.4]
            for r in range(rows):
                z = zf + (zt - zf) * r / (rows - 1)
                d, band, crack = push(s, x, y, z, zt, zf)
                c = mixc(P["lime"], P["lime_lt"], 0.5 + 0.5 * n3(x * 0.12, y * 0.12, z * 0.35))
                c = mixc(c, P["lime_dk"], sm(0.72, 0.9, band) * sm(1.0, 0.9, band) * 0.7 + sm(0.10, 0.0, crack) * 0.5)
                c = mixc(c, P["shade"], sm(1.6, 0.0, z - zf - 1.0) * 0.4)
                c = mixc(c, P["ivy"], sm(zt - 1.2, zt, z) * 0.55)
                for hs, hz, w, h in near:
                    u, v = s - hs, z - hz
                    if -0.7 < v < h + 0.7 and abs(u) < w / 2 + 0.7:
                        hd = push(hs, *L[min(int(hs / 0.4), n - 1)], hz + h / 2, zt, zf)[0]
                        e = max(abs(u) - w / 2, v - h, -v, 0.0)
                        d = d + (hd - d) * sm(0.7, 0.15, e)
                        if in_arch(u, v, w + 0.25, h + 0.12):
                            d = hd + 1.3; c = mixc(P["hole_lt"], P["hole"], sm(0.0, h * 0.5, v))
                if mouth and abs(s - sm0) < 9 and z < M["top"] + 3.0:
                    d *= sm(M["half"] - 0.5, M["half"] + 3.0, math.hypot(s - sm0, max(0.0, z - 0.0)))
                idx[i, r] = len(V)
                V.append((x + nx * d, y + ny * d, z)); C.append(c)
        F = []

        def in_mouth(i, r):
            if not mouth:
                return False
            z = V[idx[i, r]][2]
            return arch_z(S[i] - sm0) > z
        for i in range(n - 1):
            for r in range(rows - 1):
                if in_mouth(i, r) and in_mouth(i + 1, r) and in_mouth(i, r + 1) and in_mouth(i + 1, r + 1):
                    continue
                F.append((idx[i, r], idx[i + 1, r], idx[i + 1, r + 1], idx[i, r + 1]))
        capd = ((1.2, 0.5, P["ivy"]), (3.5, 1.1, P["ivy_dk"]), (1e9, 0.4, P["ivy_dk"]), (2e9, -16.0, P["lime_dk"]))
        cap = []
        W = np.exp(-0.5 * (np.arange(-45, 46) / 16.0) ** 2)          # the top follows a much smoother line: it must not fold at corners
        NC = np.c_[[np.convolve(np.pad(N[:, k], 45, mode="edge"), W, "valid") for k in (0, 1)]].T
        NC /= np.linalg.norm(NC, axis=1)[:, None]
        for i in range(n):
            x, y, _ = V[idx[i, rows - 1]]; nx, ny = NC[i]; b = back_fn(x, y); row = [idx[i, rows - 1]]
            for bk, up, col in capd:
                b1 = b if bk == 1e9 else b + 1.5 if bk == 2e9 else bk
                row.append(len(V)); V.append((x + nx * b1, y + ny * b1, top[i] + up + (0.6 * n3(x * 0.2, y * 0.2, bk % 7) if up > 0 else 0))); C.append(col)
            cap.append(row)
        for i in range(n - 1):
            for q in range(len(capd)):
                F.append((cap[i][q], cap[i + 1][q], cap[i + 1][q + 1], cap[i][q + 1]))
        mid_f = F[len(F) // 2]
        F.append(tuple(cap[0][::-1]) + (idx[0, 0],)); F.append(tuple(cap[-1]) + (idx[-1, 0],))      # closed ends
        a, b, c = (np.array(V[k]) for k in mid_f[:3])       # turn the faces toward the arena
        nr = np.cross(b - a, c - a); k = mid_f[0] // rows
        if np.dot(nr[:2], N[min(k, n - 1)]) > 0:
            F = [tuple(reversed(f)) for f in F]
        mb.add(V, F, C, mode=None)
        for hs, hz, w, h in holes:                                  # carved frames and sills
            k = min(int(hs / 0.4), n - 1); (x, y), (nx, ny), (tx, ty) = L[k], N[k], T[k]
            hd = push(hs, x, y, hz + h / 2, top[k], foot[k])[0]
            yaw = math.degrees(math.atan2(ty, tx))

            def at(u, out):
                return x + tx * u + nx * (hd - out), y + ty * u + ny * (hd - out)
            col = mixc(P["lime_lt"], P["lime"], rng.random() * 0.5)
            for sgn in (-1, 1):
                mb.box((*at(sgn * (w / 2 + 0.14), 0.05), hz + (h - w / 2) / 2), (0.34, 0.4, h - w / 2), yaw, col, jitter=0.03)
            for q in range(5):
                a = math.pi * (q + 0.5) / 5
                mb.box((*at(math.cos(a) * (w / 2 + 0.14), 0.05), hz + h - w / 2 + math.sin(a) * (w / 2 + 0.14)), (0.52, 0.42, 0.42), yaw, col, jitter=0.05)
            if hz - foot[k] > 4:
                mb.box((*at(0, 0.18), hz - 0.12), (w + 1.0, 0.7, 0.26), yaw, col, jitter=0.03)
                if rng.random() < 0.3:
                    px, py = at(rng.uniform(-0.5, 0.5), 0.3); leaves(px, py, hz - 0.5, 0.6)
        for _ in range(int(S[-1] / 3.2)):                          # plants on the terraces
            k = rng.randrange(4, n - 4); t = rng.choice((6.4, 12.0, 17.2))
            z = foot[k] + t
            if z < top[k] - 1.5 and not (mouth and abs(S[k] - sm0) < 6 and z < M["top"] + 2):
                d = push(S[k], *L[k], z, top[k], foot[k])[0] - 0.2
                leaves(L[k][0] + N[k][0] * d, L[k][1] + N[k][1] * d, z, rng.uniform(0.5, 1.0), 5)
        return L, S, N, top

    def arch_z(u):
        """Height of the cave mouth's outline at a distance u from its middle."""
        e = abs(u) / M["half"]
        return -99.0 if e >= 1 else (M["top"] - 0.4) - (M["top"] + 1.2) * (1 - math.sqrt(1 - e ** 3.2))

    # ---- the carved cliff
    cliff = K.MB()

    def top_far(x, y, s):
        t = 19.0 + 4.5 * n3(x * 0.05, y * 0.05, 4.0) + 1.2 * n3(x * 0.3, y * 0.3, 1.0)
        t += 8.0 * math.exp(-((y - 9.0) / 9.0) ** 2) * sm(24, 31, x)                   # the tall part over the cave mouth
        t -= 7.5 * sm(6.0, -10.0, x) * sm(15, 22, y) + 9.0 * sm(-15.0, -27.0, y)
        return t
    facade(cliff, CLIFF_LINE, top_far, lambda x, y: 6.0 + 9.0 * sm(16, 28, x) * sm(26, 20, y) * sm(-24, -12, y), mouth=True)
    facade(cliff, SHOULDER, lambda x, y, s: 11.5 - 7.0 * sm(-19, -32, x) + 1.5 * n3(x * 0.2, y * 0.2, 1.0), lambda x, y: 4.0,
           openings=False, seed=5.0)
    state = rng.getstate()                          # rocks over the joint with the left wall; the other meshes keep their random numbers
    for dx, dy, z, r in ((0.0, 0.0, 4.0, 1.7), (0.3, -0.2, 6.0, 1.7), (0.0, 0.1, 8.1, 1.7), (0.3, -0.1, 10.2, 1.6), (0.1, 0.0, 12.1, 1.5), (0.4, -0.1, 13.6, 1.2)):
        K.rock_chunk(cliff, (27.6 + dx, -25.4 + dy, z), (r, r * 0.95, r * 1.05), rng.uniform(0, 40), moss=z > 13)
    rng.setstate(state)
    K.export(cliff, "CarvedCliff", smooth=True)

    # ---- the cave mouth: rough vault, carved gateway at the back, then the passage down
    cm = K.MB()
    us = np.linspace(-1, 1, 41)
    xs = np.linspace(M["x"] - 0.5, M["back"] + 0.4, 12)
    V, F, C = [], [], []
    for i, x in enumerate(xs):
        t = i / (len(xs) - 1)
        for q, u0 in enumerate(us):
            u = math.copysign(abs(u0) ** 0.6, u0) * M["half"] * 0.9999
            z = max(arch_z(u), M["floor"] - 1.0)
            y = M["y"] + u
            k = 0.5 * n3(x * 0.5, y * 0.4, z * 0.4) * (0 if i == 0 else 1)
            V.append((x, y + k * (u / M["half"]), z + k))
            c = mixc(P["lime"], P["lime_dk"], 0.5 + 0.5 * n3(x * 0.4, y * 0.4, z * 0.5))
            C.append(mixc(c, P["tunnel"], 0.25 + 0.6 * t))
    m = len(us)
    F = [(i * m + q, i * m + q + 1, (i + 1) * m + q + 1, (i + 1) * m + q) for i in range(len(xs) - 1) for q in range(m - 1)]
    cm.add(V, F, C, mode=None)
    for q in range(17):                                              # rough arch stones around the opening
        a = math.pi * (q + 0.5) / 17
        u = math.cos(a) * (M["half"] + 0.35)
        z = max(arch_z(math.cos(a) * M["half"] * 0.985), M["floor"] - 0.3) + 0.35 * math.sin(a)
        K.rock_chunk(cm, (M["x"] - 0.1, M["y"] + u, z), (0.9, rng.uniform(0.75, 1.05), rng.uniform(0.7, 1.0)), rng.uniform(0, 40), moss=False)
    bx, fy, fz = M["back"], M["y"], M["floor"] - 0.1
    wall_c = mixc(P["lime"], P["tunnel"], 0.45)
    for y0, y1, z0, z1 in ((-6.5, -3.0, -1, 9.5), (3.0, 6.5, -1, 9.5), (-3.0, 3.0, 5.0, 9.5)):       # back wall around the 6 x 5 m doorway
        cm.box((bx + 0.6, fy + (y0 + y1) / 2, fz + (z0 + z1) / 2), (1.0, y1 - y0, z1 - z0), 0, wall_c)
    for j, (off, wd, proud) in enumerate(((3.35, 0.7, 0.5), (4.1, 0.8, 0.25))):                       # stepped carved frame
        col = mixc(P["lime_lt"], P["lime"], 0.3 + 0.4 * j)
        for sg in (-1, 1):
            cm.box((bx - proud / 2, fy + sg * off, fz + 2.5 + 0.35 * j), (0.8 + proud, wd, 5.2 + 0.7 * j), 0, col, jitter=0.03)
        cm.box((bx - proud / 2, fy, fz + 5.35 + 0.72 * j), (0.8 + proud, 2 * off + wd + 0.2, 0.72), 0, col, jitter=0.03)
    for sg in (-1, 1):
        cm.box((bx - 0.75, fy + sg * 3.35, fz + 0.35), (1.6, 1.3, 0.7), 0, P["lime_dk"], jitter=0.04)
    for q in range(5):                                               # carved teeth under the lintel's edge
        cm.box((bx - 0.75, fy - 2.4 + q * 1.2, fz + 6.75), (0.5, 0.6, 0.5), 0, P["lime_lt"], jitter=0.03)
    K.export(cm, "CaveMouth")

    ps = K.MB()
    lane = K.KG.catmull(LANES["A"][1:], 1.0)
    V, F, C = [], [], []
    ring = [(-3.4, -0.8), (-3.5, 1.5), (-3.3, 3.4), (-2.2, 4.8), (0, 5.4), (2.2, 4.8), (3.3, 3.4), (3.5, 1.5), (3.4, -0.8)]
    for i, p in enumerate(lane):
        q0, q1 = lane[max(i - 1, 0)], lane[min(i + 1, len(lane) - 1)]
        t = (q1 - q0) / (np.linalg.norm(q1 - q0) + 1e-9); nn = np.array([-t[1], t[0]])
        gz = g1(p[0] + (0.8 if i == 0 else 0), p[1])
        if i == 0:
            t, nn = np.array([1.0, 0.0]), np.array([0.0, 1.0])
            p = p + t * 0.3                                          # starts inside the back wall of the cave mouth
        square = [(-3.3, -0.8), (-3.3, 1.5), (-3.3, 3.6), (-3.3, 5.3), (0, 5.3), (3.3, 5.3), (3.3, 3.6), (3.3, 1.5), (3.3, -0.8)]
        for (u, z) in (square if i < 2 else ring):
            k = 0.35 * n3(p[0] * 0.6 + u, p[1] * 0.6, z) if i else 0.0
            V.append((p[0] + nn[0] * (u + k), p[1] + nn[1] * (u + k), gz + z + k))
            C.append(mixc(P["tunnel"], P["tunnel_dk"], sm(1, 9, i)))
    m = len(ring)
    F = [(i * m + q, i * m + q + 1, (i + 1) * m + q + 1, (i + 1) * m + q) for i in range(len(lane) - 1) for q in range(m - 1)]
    F.append(tuple((len(lane) - 1) * m + q for q in range(m)))
    ps.add(V, F, C, mode=None)
    for sg in (-1, 1):                                               # dark rock behind the jambs, so no daylight shows
        ps.box((M["back"] + 2.2, M["y"] + sg * 4.3 + (1.0 if sg > 0 else 0.0), M["floor"] + 2.5), (3.6, 1.6, 9.0), 0, P["tunnel_dk"])
    ps.box((M["back"] + 2.2, M["y"], M["floor"] + 6.4), (3.6, 9.0, 1.4), 0, P["tunnel_dk"])
    K.export(ps, "CavePassage")

    # ---- the rockfall that fills the mouth when the cave is closed
    rf = K.MB()
    old = {k: K.C[k] for k in ("rock", "rock_lt")}

    def heap(x, y):
        u = (y - M["y"]) / M["half"]
        full = max(arch_z(u * M["half"] * 0.95), M["floor"]) + 1.0
        return M["floor"] + (full - M["floor"]) * sm(28.6 + 1.6 * abs(u), 34.0, x) ** 0.8
    for k in range(230):
        x = rng.uniform(29.2, 36.5); y = M["y"] + rng.uniform(-1, 1) * (M["half"] + 0.3 * (x < 32))
        ztop = heap(x, y)
        r = rng.uniform(0.45, 1.0) + (0.7 if rng.random() < 0.22 else 0.0) + 0.25 * sm(31, 34, x)
        z = max(ztop - r * rng.uniform(0.4, 1.0), g1(x, y) + r * 0.2)
        if abs(y - M["y"]) + r * 0.9 > M["half"] + 0.7 and x > 31.5:
            continue
        tint = rng.random()
        K.C["rock"], K.C["rock_lt"] = mixc(P["lime"], P["lime_dk"], tint * 0.8), mixc(P["lime_lt"], P["lime"], tint)
        K.rock_chunk(rf, (x, y, z), (r * rng.uniform(0.9, 1.3), r, r * rng.uniform(0.7, 1.0)), rng.uniform(0, 360), moss=False)
    for k in range(16):                                              # big blocks behind, so no gap shows the passage
        y = M["y"] + rng.uniform(-3.8, 3.8); z = rng.uniform(M["floor"], M["top"] - 1.0)
        K.C["rock"], K.C["rock_lt"] = P["shade"], P["lime_dk"]
        K.rock_chunk(rf, (36.8, y, z), (2.0, 2.3, 2.0), rng.uniform(0, 360), moss=False)
    K.C.update(old)
    for (x, y, z, sz, yaw, tilt) in ((30.4, 8.2, -2.3, (3.6, 0.9, 0.7), 35, 0.45), (30.9, 13.6, -1.6, (1.0, 2.8, 0.8), 20, 0.2),
                                      (31.6, 10.8, 0.4, (2.6, 1.1, 0.7), -50, -0.4)):                  # pieces of the carved gateway
        rf.box((x, y, z), sz, yaw, P["lime_lt"], jitter=0.06, tilt=tilt)
    for (x, y, z, a) in ((28.8, 14.8, -2.7, 0.7), (30.0, 5.9, -2.2, 2.2)):                              # column drums
        ca, sa = math.cos(a) * 0.9, math.sin(a) * 0.9
        rf.tube([(x - ca, y - sa, z), (x + ca, y + sa, z + 0.15)], [0.62, 0.6], lambda t, s: mixc(P["lime_lt"], P["lime_dk"], (int(s * 12) % 2) * 0.5), sides=12)
    K.export(rf, "Rockfall")

    # ---- warning at the mouth: horned skull posts and braziers
    w, fl = K.MB(), K.MB()
    for sg in (-1, 1):
        x, y = 29.8, M["y"] + sg * 7.0
        z = g1(x, y)
        w.tube([(x, y, z - 0.4), (x + 0.06, y, z + 1.8), (x, y + 0.05, z + 3.4)], [0.17, 0.14, 0.12], lambda t, s: P["post"], sides=7)
        w.box((x, y, z + 2.5), (0.14, 1.5, 0.14), 0, P["post"])
        w.box((x - 0.1, y, z + 1.85), (0.05, 0.75, 1.2), 0, P["cloth"], jitter=0.04)
        w.blob((x, y, z + 3.75), 0.42, P["bone"], mixc(P["bone"], P["lime_dk"], 0.3), sub=2, squash=0.9)
        w.blob((x - 0.26, y, z + 3.45), 0.24, P["bone"], P["horn"], sub=1, squash=0.8)
        for e in (-1, 1):
            w.blob((x - 0.34, y + e * 0.17, z + 3.8), 0.11, P["hole"], P["hole"], sub=1)
            w.tube([(x, y + e * 0.3, z + 4.0), (x, y + e * 0.75, z + 4.15), (x - 0.05, y + e * 0.95, z + 4.75)], [0.13, 0.1, 0.02], lambda t, s: P["horn"], sides=6)
        bx2, by2 = 31.4, M["y"] + sg * 4.6
        z = g1(bx2, by2)
        w.tube([(bx2, by2, z - 0.2), (bx2, by2, z + 0.8), (bx2, by2, z + 1.2)], [0.5, 0.35, 0.6], lambda t, s: P["lime_dk"], sides=8)
        for q in range(4):
            fl.blob((bx2 + rng.uniform(-0.15, 0.15), by2 + rng.uniform(-0.15, 0.15), z + 1.35 + q * 0.28), 0.36 - q * 0.07, P["flame"], P["ember"], sub=1, squash=1.3)
    K.export(w, "CaveWarning")
    K.export(fl, "CaveFlames", smooth=True)

    # ---- carved columns in the basin (cover)
    pm = K.MB()
    for x, y, h in PILLARS:
        z = g1(x, y) - 0.3
        flute = lambda t, s: mixc(P["lime_lt"], P["lime_dk"], (int(s * 16) % 2) * 0.45)
        pm.box((x, y, z + 0.4), (2.6, 2.6, 0.8), 8, P["lime"], jitter=0.05)
        if h > 5:
            pm.tube([(x, y, z + 0.7), (x, y, z + h * 0.5), (x, y, z + h - 0.7)], [0.98, 0.9, 0.86], flute, sides=16)
            pm.box((x, y, z + h - 0.5), (2.0, 2.0, 0.5), 8, P["lime"], jitter=0.04)
            pm.box((x, y, z + h), (2.7, 2.7, 0.55), 8, P["lime_lt"], jitter=0.05)
        else:
            pm.tube([(x, y, z + 0.7), (x, y, z + h * 0.6), (x + 0.1, y, z + h + 0.2)], [0.98, 0.94, 0.9], flute, sides=16)
            pm.tube([(x + 1.9, y - 1.6, z + 0.9), (x + 3.4, y - 2.2, z + 0.95)], [0.88, 0.86], flute, sides=16)
        leaves(x + 0.9, y + 0.9, z + 0.8, 0.5)
    K.export(pm, "Pillars")

    # ---- rock spires behind the cliff
    ch = K.MB()
    for x, y, r, h in ((46, -14, 4.2, 27), (52, -5, 3.6, 31), (54, 25, 4.4, 33), (46, 33, 3.8, 28), (35, 41, 3.4, 25), (57, 9, 4.6, 36)):
        path = [(x + 0.6 * math.sin(t * 5 + x), y + 0.5 * math.cos(t * 4 + y), 2 + (h - 2) * t) for t in np.linspace(0, 1, 12)]
        ch.tube(path, [r * (1.15 - 0.72 * t ** 0.9) * (1 + 0.08 * math.sin(t * 22)) for t in np.linspace(0, 1, 12)],
                lambda t, s: mixc(P["lime"], P["lime_dk"], 0.5 + 0.5 * math.sin(t * 24)), sides=12)
        ch.blob((path[-1][0], path[-1][1], h + 0.6), r * 0.62, P["shade"], P["lime_dk"], sub=2, squash=0.6, seed=x)
    K.export(ch, "Chimneys")
    K.export(plants, "CliffPlants")


# ---------------------------------------------------------------- gameplay
SPAWNS = [(9, -20), (0, -17.5), (27, -13), (24, 19), (9, 18), (28, 5), (-22, -14), (-23, 15), (-5, 21), (14, -3), (-3, -10), (-6, 8)]
ACTORS = dict(landscape="Landscape_1")
PLAYER_START = (-32.5, 0.0)
DIRECTOR = (-41.0, -4.0)
PORTALS = {"A": dict(actor="BP_BasePortal_C_0", label="BP_BasePortal_ExitA_Cave"),
           "B": dict(actor="BP_BasePortal_C_1", label="BP_BasePortal_ExitB_Ledge"),
           "C": dict(actor="BP_BasePortal_C_2", label="BP_BasePortal_ExitC_Right")}

SYMBOL_POS = {"A": (30.8, 11.0, 3.6)}                              # in front of the cave mouth, not under its vault

# ---------------------------------------------------------------- checks
PROBES = {"terrace": (-38, 0), "center": (0, 0), "ledge": (6, -20), "basin": (18, 11), "side room": (20, 28), "cave mouth": (36, 11),
          "door A": (40.5, 11), "portal A": (59, 15), "door B": (4, -25.5), "portal B": (30, -39), "door C": (-14, 25.5), "portal C": (9, 39.5)}
WALK_TARGETS = {"ledge": (6, -20), "basin": (18, 11), "side room": (20, 28), "terrace": (-38, 0), "cave mouth": (36, 11)}
SIGHTLINES = {"exit A": (38, 11, 1.0), "exit B": (4, -25.5, 6.5), "exit C": (-14, 25.5, 3.5), "ledge": (6, -20, 5), "basin": (20, 11, -1)}
