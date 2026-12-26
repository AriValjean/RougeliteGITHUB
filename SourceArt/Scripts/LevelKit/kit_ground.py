"""LevelKit ground: turns a room file (SourceArt/Scripts/Rooms/<Map>.py) into heights, the playable area,
the painted ground texture, the invisible wall outline and the editor manifest. numpy only (no Blender needed).

Frame: meters, +X forward (entrance at -X), +Y to the player's right, Z up. Landscape 127 x 127, 1 m per vertex,
centered on 0, 0. Height encoding: 32768 = 0 m, 128 units = 1 m (Landscape scale 100, 100, 100).
"""
import importlib.util, json, math, os, struct, zlib
import numpy as np

KIT = os.path.dirname(os.path.abspath(__file__))
SCRIPTS = os.path.dirname(KIT)
ROOT = os.path.abspath(os.path.join(SCRIPTS, "..", ".."))
HALF = 63.0          # landscape covers -63..63 m
N_HM = 127           # heightmap vertices per side


# ---------------------------------------------------------------- room file
def load_room(name):
    path = os.path.join(SCRIPTS, "Rooms", name + ".py")
    spec = importlib.util.spec_from_file_location("room_" + name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def opt(cfg, key, default):
    return getattr(cfg, key, default)


def room_dir(cfg):
    d = os.path.join(SCRIPTS, "Rooms", cfg.MAP)
    os.makedirs(d, exist_ok=True)
    return d


def saved_dir():
    d = os.path.join(ROOT, "Saved", "LevelKit")
    os.makedirs(d, exist_ok=True)
    return d


# ---------------------------------------------------------------- helpers
def smoothstep(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3 - 2 * t)


def sd_round_rect(x, y, c, h, r=1.5):
    qx = np.abs(x - c[0]) - (h[0] - r)
    qy = np.abs(y - c[1]) - (h[1] - r)
    out = np.hypot(np.maximum(qx, 0), np.maximum(qy, 0))
    return out + np.minimum(np.maximum(qx, qy), 0) - r


def catmull(points, step=0.5):
    p = [np.array(points[0], float)] + [np.array(q, float) for q in points] + [np.array(points[-1], float)]
    out = []
    for i in range(1, len(p) - 2):
        a, b, c, d = p[i - 1], p[i], p[i + 1], p[i + 2]
        n = max(2, int(np.linalg.norm(c - b) / step))
        for k in range(n):
            t = k / n
            out.append(0.5 * ((2 * b) + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t * t
                              + (-a + 3 * b - 3 * c + d) * t ** 3))
    out.append(p[-2])
    return np.array(out)


def polyline_query(x, y, pts):
    """Distance, nearest point and side (+1 left of travel direction) for every sample."""
    best = np.full(x.shape, np.inf)
    nx = np.zeros(x.shape); ny = np.zeros(x.shape); side = np.zeros(x.shape); s_at = np.zeros(x.shape)
    s0 = 0.0
    for (ax, ay), (bx, by) in zip(pts[:-1], pts[1:]):
        dx, dy = bx - ax, by - ay
        L2 = dx * dx + dy * dy
        t = np.clip(((x - ax) * dx + (y - ay) * dy) / L2, 0, 1)
        px, py = ax + t * dx, ay + t * dy
        d = np.hypot(x - px, y - py)
        m = d < best
        best = np.where(m, d, best)
        nx = np.where(m, px, nx); ny = np.where(m, py, ny)
        side = np.where(m, np.sign(dx * (y - ay) - dy * (x - ax)), side)
        s_at = np.where(m, s0 + t * math.sqrt(L2), s_at)
        s0 += math.sqrt(L2)
    return best, nx, ny, side, s_at


class Noise:
    """Value noise on a random lattice, bilinear with smooth weights."""
    def __init__(self, seed, size=256):
        self.g = np.random.default_rng(seed).random((size, size))
        self.n = size

    def __call__(self, x, y):
        xi = np.floor(x).astype(int); yi = np.floor(y).astype(int)
        fx = x - xi; fy = y - yi
        fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy)
        n, g = self.n, self.g
        a = g[yi % n, xi % n]; b = g[yi % n, (xi + 1) % n]
        c = g[(yi + 1) % n, xi % n]; d = g[(yi + 1) % n, (xi + 1) % n]
        return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy

    def fbm(self, x, y, octaves=4):
        v, amp, f, tot = 0.0, 1.0, 1.0, 0.0
        for o in range(octaves):
            v = v + amp * self(x * f + o * 17.3, y * f - o * 9.1)
            tot += amp; amp *= 0.5; f *= 2.03
        return v / tot


def ramp_h(x, y, top, a, b, w, base):
    ax, ay = a; bx, by = b
    dx, dy = bx - ax, by - ay
    L = math.hypot(dx, dy)
    t = ((x - ax) * dx + (y - ay) * dy) / (L * L)
    lat = np.abs((x - ax) * dy - (y - ay) * dx) / L
    r = top * (1 - t) + base * t - np.maximum(lat - w / 2, 0) * 3.0
    return np.where((t >= -0.05) & (t <= 1.0), r, -np.inf)


def hexc(s):
    return np.array([int(s[i:i + 2], 16) for i in (1, 3, 5)], float)


GROUND_COLORS = dict(
    grass="#62a43f", grass_lt="#86c24e", grass_dk="#4a8a36", moss="#3f7a35", forest="#3d6630",
    dirt="#b08f5e", dirt_dk="#8c6e46", rock="#8b8576", rock_dk="#6c6a60", pebble="#b9ab86",
    wet="#8f8a6c", sand="#cdbb8a", flower_y="#f3dc6a", flower_w="#f4f2e6", stone="#a8a597")


# ---------------------------------------------------------------- the ground of one room
class Ground:
    """Height and playable-area functions built from a room file.

    Room file keys used here (see Rooms/README.md): ARENA, RIM, floor(), TERRACE, ENTRANCE_RAMP, OUTCROPS, RAMP_W,
    STREAMS, POOLS, POCKETS, LANES, LANE_HALF, PATHS, OPEN_WATER.
    """
    def __init__(self, cfg):
        self.cfg = cfg
        self.noise = Noise(opt(cfg, "NOISE_SEED", 11))
        self.streams = []
        for s in opt(cfg, "STREAMS", []):
            s = dict(dict(half=3.0, steep=2.6, gentle_slope=0.33, gentle=[], inside_until_x=1e9, exit_x=1e9,
                          exit_drop=0.0), **s)
            s["P"] = catmull(s["pts"], 1.5)
            self.streams.append(s)
        self.pools = [dict(dict(steep=2.6, wobble=0.0), **p) for p in opt(cfg, "POOLS", [])]
        self.lakes = []        # open water outside the walls: the rim is cut down to a lake bed
        for lk in opt(cfg, "OPEN_WATER", []):
            lk = dict(dict(r=10.0, bed=-3.5, steep=0.4, shallow=-2.4), **lk)
            lk["P"] = catmull(lk["pts"], 1.5) if len(lk["pts"]) > 1 else None
            self.lakes.append(lk)
        self.pockets = [dict(dict(r=4.0), **p) for p in opt(cfg, "POCKETS", [])]
        self.lanes = {k: catmull(v, 1.5) for k, v in cfg.LANES.items()}
        a = dict(dict(r=31.0, power=4.0, c=(0.0, 0.0)), **opt(cfg, "ARENA", {}))
        self.arena = a
        self.rim = dict(dict(height=7.0, start=0.3, end=5.5, bumps=1.5, bump_start=5.0, bump_end=14.0, bump_scale=0.08),
                        **opt(cfg, "RIM", {}))

    # -------- shapes
    def pool_d(self, pl, x, y):
        """Distance from a pool center; wobble (m) makes the shoreline wavy instead of a circle."""
        d = np.hypot(x - pl["c"][0], y - pl["c"][1])
        if pl["wobble"]:
            d = d - pl["wobble"] * (self.noise.fbm(x * 0.15 + 50.0, y * 0.15 - 20.0, 3) - 0.5) * 2.0
        return d

    def floor(self, x, y):
        f = opt(self.cfg, "floor", None)
        return f(x, y) if f else np.zeros(np.shape(x))

    def sd_arena(self, x, y):
        a = self.arena; p = a["power"]
        ky = a["r"] / a.get("ry", a["r"])                   # ry: half width on Y, for oblong arenas (ledge rooms)
        return (np.abs(x - a["c"][0]) ** p + np.abs((y - a["c"][1]) * ky) ** p) ** (1.0 / p) - a["r"]

    def sd_playable(self, x, y):
        cfg = self.cfg
        d = self.sd_arena(x, y)
        t = opt(cfg, "TERRACE", None)
        if t:
            d = np.minimum(d, sd_round_rect(x, y, t["c"], t["h"], 1.0))
        for pk in self.pockets:
            d = np.minimum(d, sd_round_rect(x, y, pk["c"], pk["h"], pk["r"]))
        for pl in self.pools:
            d = np.minimum(d, self.pool_d(pl, x, y) - pl["r"])
        for s in self.streams:
            ds, nx, ny, _, _ = polyline_query(x, y, s["P"])
            d = np.minimum(d, np.where(nx < s["inside_until_x"], ds - (s["half"] + 1.0), np.inf))
        for pts in self.lanes.values():
            d = np.minimum(d, polyline_query(x, y, pts)[0] - opt(cfg, "LANE_HALF", 3.5))
        return d

    def height(self, x, y):
        """Ground height in meters at any x, y (arrays)."""
        cfg, rim = self.cfg, self.rim
        F = self.floor(x, y)
        for k, zs in opt(cfg, "LANE_Z", {}).items():        # passages that start high or low: heights per lane point
            pts = cfg.LANES[k]
            d, _, _, _, s_at = polyline_query(x, y, pts)
            at = np.r_[0.0, np.cumsum([math.dist(a, b) for a, b in zip(pts[:-1], pts[1:])])]
            half = opt(cfg, "LANE_HALF", 3.5)
            w = smoothstep(half + 6.0, half + 0.8, d) * smoothstep(-2.0, 0.3, self.sd_arena(x, y))
            F = F * (1 - w) + np.interp(s_at, at, zs) * w
        sdp = self.sd_playable(x, y)
        rs = opt(cfg, "rim_scale", None)                    # optional function: 0 where a cliff mesh replaces the raised rim
        h = (F + rim["height"] * (rs(x, y) if rs else 1.0) * smoothstep(rim["start"], rim["end"], sdp)
             + rim["bumps"] * smoothstep(rim["bump_start"], rim["bump_end"], sdp)
             * self.noise.fbm(x * rim["bump_scale"], y * rim["bump_scale"], 3))
        t = opt(cfg, "TERRACE", None)
        if t:
            h = np.maximum(h, t["top"] - np.maximum(sd_round_rect(x, y, t["c"], t["h"], 1.0), 0) * 3.0)
            er = opt(cfg, "ENTRANCE_RAMP", None)
            if er:
                a, b, w = er
                h = np.maximum(h, ramp_h(x, y, t["top"], a, b, w, F))
        for o in opt(cfg, "OUTCROPS", {}).values():
            top = o["top"] + 0.15 * (self.noise(x * 0.3, y * 0.3) - 0.5)
            h = np.maximum(h, top - np.maximum(sd_round_rect(x, y, o["c"], o["h"], 1.5), 0) * 3.0)
            for ra, rb in o["ramps"]:
                h = np.maximum(h, ramp_h(x, y, o["top"], ra, rb, opt(cfg, "RAMP_W", 7.0), F))
        for b in opt(cfg, "BASINS", []):                    # sunken areas: c, h, bed, steep, ramps (floor edge, bed end)
            pit = b["bed"] + np.maximum(sd_round_rect(x, y, b["c"], b["h"], b.get("r", 2.5)), 0) * b.get("steep", 3.0)
            for (ax, ay), (bx, by) in b.get("ramps", []):
                dx, dy = bx - ax, by - ay
                L = math.hypot(dx, dy)
                t = ((x - ax) * dx + (y - ay) * dy) / (L * L)
                lat = np.abs((x - ax) * dy - (y - ay) * dx) / L
                rp = F * (1 - t) + b["bed"] * t + np.maximum(lat - opt(cfg, "RAMP_W", 7.0) / 2, 0) * 3.0
                pit = np.where((t >= 0) & (t <= 1.05), np.minimum(pit, rp), pit)
            h = np.minimum(h, pit)
        for s in self.streams:
            ds, nx, ny, side, _ = polyline_query(x, y, s["P"])
            k = np.full(x.shape, s["steep"])
            for gx, gs in s["gentle"]:
                # gentle bank centered where the stream passes x = gx; side +1 = left of the flow
                g = smoothstep(5.5, 4.0, np.abs(nx - gx)) * smoothstep(16.0, 13.0, ds) * (side * gs > 0)
                k = k + (s["gentle_slope"] - k) * g
            bed = s["bed"] - np.where(nx > s["exit_x"], (nx - s["exit_x"]) * s["exit_drop"], 0.0)
            h = np.minimum(h, bed + np.maximum(ds - s["half"], 0) * k)
        for pl in self.pools:
            dp = self.pool_d(pl, x, y)
            h = np.minimum(h, pl["bed"] + smoothstep(2, pl["r"] - 1, dp) * (pl["rim_bed"] - pl["bed"])
                           + np.maximum(dp - pl["r"], 0) * pl["steep"])
        for lk in self.lakes:
            if lk["P"] is None:
                d = np.hypot(x - lk["pts"][0][0], y - lk["pts"][0][1])
            else:
                d = polyline_query(x, y, lk["P"])[0]
            L = lk["bed"] + np.maximum(d - lk["r"], 0) * lk["steep"]
            # inside the walls the lake only ever makes walkable shallows; it deepens smoothly beyond them
            L = np.maximum(L, lk["shallow"] - (lk["shallow"] - lk["bed"]) * smoothstep(0.5, 6.0, sdp))
            h = np.minimum(h, L)
        return h

    def h1(self, x, y):
        return float(self.height(np.array([float(x)]), np.array([float(y)]))[0])

    # -------- painting
    def paint(self, n):
        cfg = self.cfg
        PAL = {k: hexc(v) for k, v in dict(GROUND_COLORS, **opt(cfg, "GROUND_COLORS", {})).items()}
        lin = (np.arange(n) + 0.5) / n * (2 * HALF) - HALF
        X, Y = np.meshgrid(lin, lin)       # row = +Y, column = +X
        H = self.height(X, Y)
        cell = 2 * HALF / n
        gy, gx = np.gradient(H, cell)
        slope = np.degrees(np.arctan(np.hypot(gx, gy)))
        sdp = self.sd_playable(X, Y)
        nz = self.noise.fbm(X * 0.12, Y * 0.12, 4)
        nz2 = self.noise.fbm(X * 0.6 + 40, Y * 0.6 - 30, 3)
        col = PAL["grass"][None, None, :] * np.ones(X.shape)[..., None]
        mix = lambda c, w: col * (1 - w[..., None]) + PAL[c] * w[..., None]
        col = mix("grass_lt", smoothstep(0.45, 0.75, nz) * 0.8)
        col = mix("grass_dk", smoothstep(0.45, 0.2, nz) * 0.8)
        # raised tops a little lighter, pockets mossy, the forest floor beyond the walls darker
        col = mix("grass_lt", smoothstep(2.4, 3.4, H) * (sdp < 0) * 0.35)
        for pk in self.pockets:
            col = mix("moss", (sd_round_rect(X, Y, pk["c"], pk["h"], pk["r"]) < 0) * 0.45 * smoothstep(0.3, 0.7, nz2))
        col = mix("forest", smoothstep(0.5, 4.0, sdp))
        # stream beds and pools: wet pebbles, sandy edge
        low = smoothstep(-1.6, -2.4, H)
        col = mix("sand", smoothstep(-0.9, -1.6, H) * (1 - low) * 0.7)
        col = mix("pebble", low * smoothstep(0.35, 0.6, nz2))
        col = mix("wet", low * smoothstep(0.6, 0.35, nz2) * 0.7)
        # worn dirt paths with soft, wobbly edges
        for entry in opt(cfg, "PATHS", []):          # (points, width) or (points, width at start, width at end)
            pts, w = entry[0], entry[1]
            w_end = entry[2] if len(entry) > 2 else w
            P = catmull(pts, 1.5)
            d, _, _, _, s_at = polyline_query(X, Y, P)
            L = float(np.sum(np.hypot(*np.diff(P, axis=0).T)))
            w = w + (w_end - w) * np.clip(s_at / max(L, 1e-6), 0.0, 1.0)
            wob = w * (0.8 + 0.5 * nz2)
            col = mix("dirt", smoothstep(wob + 0.6, wob - 0.3, d) * 0.92)
            col = mix("dirt_dk", smoothstep(wob * 0.45, 0.0, d) * 0.35 * smoothstep(0.4, 0.7, nz))
        # terrace: mossy flagstones
        t = opt(cfg, "TERRACE", None)
        if t:
            ter = sd_round_rect(X, Y, t["c"], t["h"], 1.0) < -0.3
            cellid = self.noise(np.floor(X / 1.3) * 7.1, np.floor(Y / 1.1) * 3.3)
            joint = (np.abs((X / 1.3) % 1 - 0.5) > 0.44) | (np.abs((Y / 1.1) % 1 - 0.5) > 0.42)
            stone = np.where(joint, 0.0, 1.0) * smoothstep(0.25, 0.4, cellid)
            col = mix("stone", ter * stone * 0.75)
        # rock wherever the ground is steep (the rock-face meshes sit over it)
        rk = smoothstep(26, 40, slope)
        col = mix("rock", rk)
        col = mix("rock_dk", rk * smoothstep(0.5, 0.3, nz2) * 0.6)
        # tiny flowers on the grass
        fl = self.noise(X * 3.1, Y * 3.1)
        grassy = (slope < 20) & (H > -0.9) & (sdp < 1.5)
        col = mix("flower_y", ((fl > 0.93) & grassy & (nz > 0.45)).astype(float) * 0.9)
        col = mix("flower_w", ((fl < 0.05) & grassy).astype(float) * 0.8)
        extra = opt(cfg, "paint_extra", None)               # optional: the room paints over its own ground (cave floors)
        if extra:
            col = extra(X, Y, H, col, self.noise, hexc)
        col = col * (0.92 + 0.08 * nz)[..., None]
        return np.clip(col, 0, 255).astype(np.uint8), H, slope, sdp

    # -------- outline of the playable area
    def contour_segments(self, level, step, saddles=True):
        n = int(2 * HALF / step) + 1
        lin = np.linspace(-HALF, HALF, n)
        X, Y = np.meshgrid(lin, lin)
        D = self.sd_playable(X, Y) - level
        segs = []
        for j in range(n - 1):
            for i in range(n - 1):
                v = [D[j, i], D[j, i + 1], D[j + 1, i + 1], D[j + 1, i]]
                p = [(lin[i], lin[j]), (lin[i + 1], lin[j]), (lin[i + 1], lin[j + 1]), (lin[i], lin[j + 1])]
                cr = []
                for e in range(4):
                    a, b = v[e], v[(e + 1) % 4]
                    if (a < 0) != (b < 0):
                        t = a / (a - b)
                        cr.append((p[e][0] + t * (p[(e + 1) % 4][0] - p[e][0]), p[e][1] + t * (p[(e + 1) % 4][1] - p[e][1])))
                if len(cr) == 2:
                    segs.append(cr)
                elif len(cr) == 4 and saddles:
                    segs += [[cr[0], cr[1]], [cr[2], cr[3]]]
        return segs

    def wall_loop(self, step=0.5, tol=0.6):
        """Outline of the playable area (sd = 0) as a closed polygon, simplified."""
        segs = self.contour_segments(0.0, step)
        key = lambda q: (round(q[0], 4), round(q[1], 4))
        adj = {}
        for a, b in segs:
            adj.setdefault(key(a), []).append(key(b)); adj.setdefault(key(b), []).append(key(a))
        start = min(adj, key=lambda q: q[0])           # leftmost point
        loop, seen, cur = [start], {start}, start
        while True:
            nxt = [q for q in adj[cur] if q not in seen]
            if not nxt:
                break
            cur = nxt[0]
            seen.add(cur)
            loop.append(cur)

        def dp(pts):
            if len(pts) < 3:
                return pts
            a, b = np.array(pts[0]), np.array(pts[-1])
            ab = b - a; L = np.linalg.norm(ab) + 1e-9
            d = [abs(ab[0] * (q[1] - a[1]) - ab[1] * (q[0] - a[0])) / L for q in pts[1:-1]]
            i = int(np.argmax(d)) + 1
            if d[i - 1] > tol:
                return dp(pts[:i + 1])[:-1] + dp(pts[i:])
            return [pts[0], pts[-1]]
        half = len(loop) // 2
        simp = dp(loop[:half + 1])[:-1] + dp(loop[half:] + [loop[0]])[:-1]
        return [(float(a), float(b)) for a, b in simp]


# ---------------------------------------------------------------- output
def write_png(path, arr, bits):
    h, w = arr.shape[:2]
    if bits == 16:
        raw = b"".join(b"\x00" + arr[r].astype(">u2").tobytes() for r in range(h))
        ihdr = struct.pack(">IIBBBBB", w, h, 16, 0, 0, 0, 0)
    else:
        raw = b"".join(b"\x00" + arr[r].tobytes() for r in range(h))
        ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)

    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def mesh_list(cfg):
    """Every mesh the kit makes for this room: (short name, solid, outliner folder, casts shadow)."""
    m = [("Edge", True, "Blockout/Rock", True)]
    if opt(cfg, "COVER_ROCKS", []):
        m.append(("Rocks", True, "Blockout/Cover", True))
    if opt(cfg, "BIG_TREES", []):
        m += [("TreeTrunks", True, "Blockout/Cover", True), ("TreeCrowns", False, "Blockout/Cover", True)]
    for name, solid, folder in opt(cfg, "EXTRA_MESHES", []):
        m.append((name, solid, folder, True))
    if opt(cfg, "BRIDGES", []):
        m.append(("Bridge", True, "Blockout/Bridge", True))
    m.append(("Gates", True, "Blockout/Exits", True))
    if opt(cfg, "WATERFALLS", []):
        m.append(("FallsCliff", True, "Blockout/Waterfall", True))
    if opt(cfg, "WATERFALLS", []) or opt(cfg, "STREAMS", []) or opt(cfg, "POOLS", []) or opt(cfg, "WATER_LEVEL", None):
        m.append(("Water", False, "Blockout/Waterfall", True))
    m += [("Bushes", False, "Blockout/Trees", True), ("Backdrop", False, "Blockout/Backdrop", False),
          ("FarPines", False, "Blockout/Backdrop", False), ("Walls", False, "Gameplay/InvisibleWalls", False),
          ("Cliffs", False, "Blockout/Cliffs", True)]
    return m


def nav_box(G, walls):
    W = np.array(walls)
    lin = np.arange(-HALF, HALF + 1e-6, 1.0)
    X, Y = np.meshgrid(lin, lin)
    inside = G.sd_playable(X, Y) < 0
    H = G.height(X, Y)[inside]
    x0, x1 = W[:, 0].min() - 1, W[:, 0].max() + 1
    y0, y1 = W[:, 1].min() - 1, W[:, 1].max() + 1
    z0, z1 = math.floor(H.min()) - 2, math.ceil(H.max()) + 8
    # NavMeshBoundsVolume brush is 200 cm across, so scale = size in m / 2
    return dict(location=[(x0 + x1) * 50, (y0 + y1) * 50, (z0 + z1) * 50], scale=[(x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2])


def write_manifest(cfg, G, walls):
    """Everything the editor build script needs, in Saved/LevelKit/<Map>.json."""
    pre = cfg.PREFIX
    trees_path = os.path.join(room_dir(cfg), "trees.json")
    trees = json.load(open(trees_path))["trees"] if os.path.exists(trees_path) else []
    boxes = opt(cfg, "TREE_CLEAR", [])     # (x0, x1, y0, y1) boxes cleared by hand after placement
    trees = [t for t in trees if not any(b[0] < t["x"] < b[1] and b[2] < t["y"] < b[3] for b in boxes)]
    act = dict(dict(player_start="PlayerStart_0", director="BP_RoomDirector_C_0", nav="NavMeshBoundsVolume_0",
                    spawn_prefix="BP_SpawnPoint_C_", landscape="Landscape_1"), **opt(cfg, "ACTORS", {}))
    ps, dr = cfg.PLAYER_START, cfg.DIRECTOR
    level_obj = cfg.LEVEL + "." + cfg.LEVEL.split("/")[-1]
    man = dict(
        map=cfg.MAP, level=cfg.LEVEL, level_object=level_obj, prefix=pre,
        asset_folder="/Game/Blockout/" + pre,
        src_dir=os.path.join(ROOT, "SourceArt", "Meshes", pre).replace("\\", "/") + "/",
        ground_texture=os.path.join(ROOT, "SourceArt", "Textures", "T_%s_Ground.png" % pre).replace("\\", "/"),
        ground_material="/Game/Blockout/Materials/M_Blockout_%sGround" % pre,
        meshes=[dict(name="SM_%s_%s" % (pre, n), solid=s, folder=f, shadow=sh, walls=(n == "Walls"),
                     blueprint=opt(cfg, "MESH_BLUEPRINTS", {}).get(n))
                for n, s, f, sh in mesh_list(cfg)],
        trees=trees, tree_asset_prefix=opt(cfg, "TREE_ASSET_PREFIX", "/Game/Blockout/Lake/SM_Lake_"),
        tree_label_prefix=pre + "_Tree_",
        actors=act,
        spawns=[dict(p=list(p), z=G.h1(*p), yaw=math.degrees(math.atan2(-p[1], -p[0]))) for p in cfg.SPAWNS],
        player_start=dict(p=list(ps), z=G.h1(*ps)),
        director=dict(p=list(dr), z=G.h1(*dr)),
        portals=[dict(actor=v["actor"], label=v["label"], p=list(cfg.LANES[k][-1]), z=G.h1(*cfg.LANES[k][-1]),
                      yaw=v.get("yaw", 90.0)) for k, v in cfg.PORTALS.items()],
        # index = the portal's Portal Index (order of LANES); yaw points out of the arena (first piece of the lane)
        exit_symbols=[dict(name="ExitSymbol_" + k, p=list(cfg.DOORS[k]["p"]), z=G.h1(*cfg.DOORS[k]["p"]) + 7.0, index=i,
                           yaw=math.degrees(math.atan2(l[1][1] - l[0][1], l[1][0] - l[0][0])),
                           fixed=list(opt(cfg, "SYMBOL_POS", {}).get(k, [])) or None)
                      for i, (k, l) in enumerate(cfg.LANES.items()) if k in cfg.DOORS],
        nav=nav_box(G, walls),
        sightlines={k: list(v) for k, v in opt(cfg, "SIGHTLINES", {}).items()},
    )
    path = os.path.join(saved_dir(), cfg.MAP + ".json")
    json.dump(man, open(path, "w"), indent=1)
    return path


def build_ground(cfg):
    """Heightmap, ground texture, wall outline, probes and the manifest."""
    G = Ground(cfg)
    lin = np.linspace(-HALF, HALF, N_HM)
    X, Y = np.meshgrid(lin, lin)
    H = G.height(X, Y)
    hm = np.clip(np.round(32768 + H * 128), 0, 65535).astype(np.uint16)
    hm_path = os.path.join(ROOT, "SourceArt", "Heightmaps", cfg.MAP + ".png")
    write_png(hm_path, hm, 16)
    tex, Ht, slope, sdp = G.paint(1024)
    write_png(os.path.join(ROOT, "SourceArt", "Textures", "T_%s_Ground.png" % cfg.PREFIX), tex, 8)

    inside = sdp < -0.5
    floor = inside & (Ht > -1.2) & (Ht < 1.6)
    print("main floor height %.2f .. %.2f m; lowest inside %.2f m, highest inside %.2f m"
          % (Ht[floor].min(), Ht[floor].max(), Ht[inside].min(), Ht[inside].max()))
    for k, (px, py) in opt(cfg, "PROBES", {}).items():
        print("  %-26s (%6.1f, %6.1f)  %6.2f m" % (k, px, py, G.h1(px, py)))
    walls = G.wall_loop()
    json.dump(dict(walls=walls), open(os.path.join(saved_dir(), cfg.MAP + "_walls.json"), "w"))
    print("walls: %d corners" % len(walls))
    print("heightmap:", hm_path)
    print("manifest:", write_manifest(cfg, G, walls))
    return G
