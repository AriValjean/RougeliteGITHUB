"""Forest_ClaudeTest2 rebuild ("The Stump Falls"): layout, heightmap and ground painting.

Run with Blender's bundled Python (it has numpy):
  "C:/Program Files/Blender Foundation/Blender 5.2/5.2/python/bin/python.exe" layout.py

Writes:
  SourceArt/Heightmaps/Forest_ClaudeTest2.png   16-bit grayscale, 127 x 127, 1 m per vertex
  SourceArt/Textures/T_Falls_Ground.png         ground colors, 1024 x 1024 over the same 126 x 126 m
  SourceArt/Scripts/ClaudeTest2/layout.json     placements used by meshes.py and the editor build

Frame: meters, +X forward (entrance at -X), +Y to the player's right, Z up. Landscape centered on 0, 0.
Height encoding: 32768 = 0 m, 128 units = 1 m (Landscape scale 100, 100, 100).
"""
import json, math, os, struct, zlib
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
HALF = 63.0          # landscape covers -63..63 m
N_HM = 127           # heightmap vertices per side

# ---------------------------------------------------------------- layout data
ARENA_R = 31.0                       # superellipse "radius" of the fighting floor
TERRACE = dict(c=(-38.0, 0.0), h=(8.0, 6.0), top=3.0)          # x -46..-30, y -6..6
OUTCROPS = {
    "A": dict(c=(-18.0, -23.0), h=(5.0, 5.0), top=3.8,
              ramps=[((-13.0, -22.0), (-5.0, -22.0)), ((-18.0, -18.0), (-18.0, -9.0))]),
    "B": dict(c=(20.0, -23.0), h=(5.0, 5.0), top=3.6,
              ramps=[((15.0, -22.0), (7.0, -22.0)), ((20.0, -18.0), (20.0, -10.0))]),
}
RAMP_W = 7.0
ENTRANCE_RAMP = ((-30.0, 0.0), (-21.0, 0.0), 8.0)
STREAM = [(-12, 38), (-7, 27), (-3, 21.5), (4, 20), (14, 21), (24, 23), (32, 26), (40, 29), (50, 33)]
STREAM_BED = -3.3
STREAM_HALF = 3.0                    # bed 6 m wide
BANK_STEEP = 2.6                     # m per m (about 69 degrees), covered by rock faces
BANK_GENTLE = 0.33                   # about 18 degrees
GENTLE = [(-3.0, -1), (20.0, -1), (20.0, +1)]   # (x on the stream, side): -1 = arena side, +1 = pocket side
POOL = dict(c=(-12.0, 38.0), r=6.5, bed=-3.5)
POCKET = dict(c=(13.0, 33.0), h=(17.0, 8.0))     # x -4..30, y 25..41
BRIDGE = dict(x=8.0, y0=7.0, top0=16.0, top1=26.0, y1=35.0, deck=3.3, walk=6.0)
LANES = {   # exit passages: doorway first, portal last; they bend so the player leaves facing +X
    "A": [(30.5, 2.0), (37.0, 2.0), (43.0, 8.0), (55.0, 8.0)],
    "B": [(4.0, -30.0), (4.0, -37.0), (10.0, -43.0), (31.0, -43.0)],
}
LANE_HALF = 3.5
STUMP = dict(c=(-6.0, -37.0), r=6.5)
PATHS = [   # worn dirt path: entrance to a fork, then to each exit, plus a faint branch to the bridge
    ([(-31, 0), (-21, 0), (-9, -1), (2, -2)], 1.7),
    ([(2, -2), (14, 0), (24, 1.5), (30.5, 2), (37, 2), (43, 8), (55, 8)], 1.5),
    ([(2, -2), (3, -14), (4, -24), (4, -37), (10, -43), (31, -43)], 1.5),
    ([(2, -2), (6, 3), (8, 7)], 1.0),
]
DOORS = {"entrance": ((-46.0, 0.0), 0.0), "A": ((30.5, 2.0), 0.0), "B": ((4.0, -30.0), 90.0)}
COVER_ROCKS = [(-13.0, 9.0, 3.2), (23.0, 9.0, 3.4), (25.0, -8.0, 3.0)]      # x, y, height
BIG_TREES = [(-20.0, -6.0), (-11.0, 13.0), (11.0, -8.0)]   # first one kept off the entrance-to-left-exit sightline
SPAWNS = [(-18, -23), (20, -23), (-26, 9), (-24, -15), (-6, -26), (12, -27), (27, -15),
          (28, 10), (16, 9), (-3, 20.5), (21, 22.5), (18, 35)]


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


STREAM_PTS = catmull(STREAM, 1.5)
LANE_PTS = {k: catmull(v, 1.5) for k, v in LANES.items()}
NOISE = Noise(11)


def floor_h(x, y):
    f = (0.1 + 0.35 * np.sin(0.11 * x + 0.7) * np.cos(0.09 * y - 0.4)
         + 0.2 * np.sin(0.05 * x + 0.21 * y) - 0.02 * y)
    return np.clip(f, -0.9, 1.3)


def sd_arena(x, y):
    return (np.abs(x) ** 4 + np.abs(y) ** 4) ** 0.25 - ARENA_R


def sd_playable(x, y):
    d = sd_arena(x, y)
    d = np.minimum(d, sd_round_rect(x, y, TERRACE["c"], TERRACE["h"], 1.0))
    d = np.minimum(d, sd_round_rect(x, y, POCKET["c"], POCKET["h"], 4.0))
    d = np.minimum(d, np.hypot(x - POOL["c"][0], y - POOL["c"][1]) - POOL["r"])
    ds, nx, ny, _, _ = polyline_query(x, y, STREAM_PTS)
    d = np.minimum(d, np.where(nx < 31.0, ds - (STREAM_HALF + 1.0), np.inf))
    for pts in LANE_PTS.values():
        d = np.minimum(d, polyline_query(x, y, pts)[0] - LANE_HALF)
    return d


def ramp_h(x, y, top, a, b, w, base):
    ax, ay = a; bx, by = b
    dx, dy = bx - ax, by - ay
    L = math.hypot(dx, dy)
    t = ((x - ax) * dx + (y - ay) * dy) / (L * L)
    lat = np.abs((x - ax) * dy - (y - ay) * dx) / L
    r = top * (1 - t) + base * t - np.maximum(lat - w / 2, 0) * 3.0
    return np.where((t >= -0.05) & (t <= 1.0), r, -np.inf)


def height(x, y):
    """Ground height in meters at any x, y (arrays)."""
    F = floor_h(x, y)
    sdp = sd_playable(x, y)
    h = F + 7.0 * smoothstep(0.3, 5.5, sdp) + 1.5 * smoothstep(5, 14, sdp) * NOISE.fbm(x * 0.08, y * 0.08, 3)
    # entrance terrace and ramp
    t = TERRACE
    h = np.maximum(h, t["top"] - np.maximum(sd_round_rect(x, y, t["c"], t["h"], 1.0), 0) * 3.0)
    a, b, w = ENTRANCE_RAMP
    h = np.maximum(h, ramp_h(x, y, t["top"], a, b, w, F))
    # raised outcrops, merged into the rim on the left wall
    for o in OUTCROPS.values():
        top = o["top"] + 0.15 * (NOISE(x * 0.3, y * 0.3) - 0.5)
        h = np.maximum(h, top - np.maximum(sd_round_rect(x, y, o["c"], o["h"], 1.5), 0) * 3.0)
        for ra, rb in o["ramps"]:
            h = np.maximum(h, ramp_h(x, y, o["top"], ra, rb, RAMP_W, F))
    # stream: steep rock banks except the gentle banks
    ds, nx, ny, side, _ = polyline_query(x, y, STREAM_PTS)
    k = np.full(x.shape, BANK_STEEP)
    for gx, gs in GENTLE:
        g = smoothstep(5.5, 4.0, np.abs(nx - gx)) * smoothstep(16.0, 13.0, ds) * (side * gs > 0)   # side sign: + is left of flow (pocket)
        k = k + (BANK_GENTLE - k) * g
    bed = STREAM_BED - np.where(nx > 31, (nx - 31) * 0.08, 0.0)
    h = np.minimum(h, bed + np.maximum(ds - STREAM_HALF, 0) * k)
    # pool under the waterfall
    dp = np.hypot(x - POOL["c"][0], y - POOL["c"][1])
    h = np.minimum(h, POOL["bed"] + smoothstep(2, POOL["r"] - 1, dp) * (STREAM_BED - POOL["bed"])
                   + np.maximum(dp - POOL["r"], 0) * BANK_STEEP)
    return h


def side_check():
    """The stream flows left to right across the player's view, so its left side is the pocket (+Y)."""
    _, _, _, s, _ = polyline_query(np.array([10.0]), np.array([30.0]), STREAM_PTS)
    assert s[0] > 0, "pocket should be on the left of the flow"


# ---------------------------------------------------------------- painting
def hexc(s):
    return np.array([int(s[i:i + 2], 16) for i in (1, 3, 5)], float)


PAL = {k: hexc(v) for k, v in dict(
    grass="#62a43f", grass_lt="#86c24e", grass_dk="#4a8a36", moss="#3f7a35", forest="#3d6630",
    dirt="#b08f5e", dirt_dk="#8c6e46", rock="#8b8576", rock_dk="#6c6a60", pebble="#b9ab86",
    wet="#8f8a6c", sand="#cdbb8a", flower_y="#f3dc6a", flower_w="#f4f2e6", stone="#a8a597").items()}


def paint(n):
    lin = (np.arange(n) + 0.5) / n * (2 * HALF) - HALF
    X, Y = np.meshgrid(lin, lin)       # row = +Y, column = +X
    H = height(X, Y)
    cell = 2 * HALF / n
    gy, gx = np.gradient(H, cell)
    slope = np.degrees(np.arctan(np.hypot(gx, gy)))
    sdp = sd_playable(X, Y)
    nz = NOISE.fbm(X * 0.12, Y * 0.12, 4)
    nz2 = NOISE.fbm(X * 0.6 + 40, Y * 0.6 - 30, 3)
    col = PAL["grass"][None, None, :] * np.ones(X.shape)[..., None]
    mix = lambda c, w: col * (1 - w[..., None]) + PAL[c] * w[..., None]
    col = mix("grass_lt", smoothstep(0.45, 0.75, nz) * 0.8)
    col = mix("grass_dk", smoothstep(0.45, 0.2, nz) * 0.8)
    # raised tops a little lighter, the pocket mossy, the forest floor beyond the walls darker
    col = mix("grass_lt", smoothstep(2.4, 3.4, H) * (sdp < 0) * 0.35)
    col = mix("moss", (sd_round_rect(X, Y, POCKET["c"], POCKET["h"], 4.0) < 0) * 0.45 * smoothstep(0.3, 0.7, nz2))
    col = mix("forest", smoothstep(0.5, 4.0, sdp))
    # stream bed and pool: wet pebbles, sandy edge
    ds, nx, _, _, _ = polyline_query(X, Y, STREAM_PTS)
    dp = np.hypot(X - POOL["c"][0], Y - POOL["c"][1])
    low = smoothstep(-1.6, -2.4, H)
    col = mix("sand", smoothstep(-0.9, -1.6, H) * (1 - low) * 0.7)
    col = mix("pebble", low * smoothstep(0.35, 0.6, nz2))
    col = mix("wet", low * smoothstep(0.6, 0.35, nz2) * 0.7)
    # worn dirt paths with soft, wobbly edges
    for pts, w in PATHS:
        d = polyline_query(X, Y, catmull(pts, 1.5))[0]
        wob = w * (0.8 + 0.5 * nz2)
        col = mix("dirt", smoothstep(wob + 0.6, wob - 0.3, d) * 0.92)
        col = mix("dirt_dk", smoothstep(wob * 0.45, 0.0, d) * 0.35 * smoothstep(0.4, 0.7, nz))
    # terrace: mossy flagstones
    ter = sd_round_rect(X, Y, TERRACE["c"], TERRACE["h"], 1.0) < -0.3
    cellid = NOISE(np.floor(X / 1.3) * 7.1, np.floor(Y / 1.1) * 3.3)
    joint = (np.abs((X / 1.3) % 1 - 0.5) > 0.44) | (np.abs((Y / 1.1) % 1 - 0.5) > 0.42)
    stone = np.where(joint, 0.0, 1.0) * smoothstep(0.25, 0.4, cellid)
    col = mix("stone", ter * stone * 0.75)
    # rock wherever the ground is steep (the rock-face meshes sit over it)
    rk = smoothstep(26, 40, slope)
    col = mix("rock", rk)
    col = mix("rock_dk", rk * smoothstep(0.5, 0.3, nz2) * 0.6)
    # tiny flowers on the grass, never on the arena center lane
    fl = NOISE(X * 3.1, Y * 3.1)
    grassy = (slope < 20) & (H > -0.9) & (sdp < 1.5)
    col = mix("flower_y", ((fl > 0.93) & grassy & (nz > 0.45)).astype(float) * 0.9)
    col = mix("flower_w", ((fl < 0.05) & grassy).astype(float) * 0.8)
    # soft shading so height steps read even before lighting
    col = col * (0.92 + 0.08 * nz)[..., None]
    return np.clip(col, 0, 255).astype(np.uint8), H, slope, sdp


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
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def wall_loop(step=0.5, tol=0.6):
    """Outline of the playable area (sd = 0) as a closed polygon, simplified."""
    n = int(2 * HALF / step) + 1
    lin = np.linspace(-HALF, HALF, n)
    X, Y = np.meshgrid(lin, lin)
    D = sd_playable(X, Y)
    # marching squares, collect segments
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
            elif len(cr) == 4:
                segs += [[cr[0], cr[1]], [cr[2], cr[3]]]
    # chain segments into the longest loop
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
    # Douglas-Peucker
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


def main():
    side_check()
    # heightmap
    lin = np.linspace(-HALF, HALF, N_HM)
    X, Y = np.meshgrid(lin, lin)
    H = height(X, Y)
    hm = np.clip(np.round(32768 + H * 128), 0, 65535).astype(np.uint16)
    write_png(os.path.join(ROOT, "SourceArt", "Heightmaps", "Forest_ClaudeTest2.png"), hm, 16)
    # ground texture
    tex, Ht, slope, sdp = paint(1024)
    write_png(os.path.join(ROOT, "SourceArt", "Textures", "T_Falls_Ground.png"), tex, 8)

    # checks on the fighting floor (inside the walls, off the steep faces)
    inside = sdp < -0.5
    floor = inside & (Ht > -1.2) & (Ht < 1.6)
    walk = inside & (slope < 33)
    print("main floor height %.2f .. %.2f m, steepest walkable %.1f deg, steepest main floor %.1f deg"
          % (Ht[floor].min(), Ht[floor].max(), slope[walk].max(), slope[floor & (slope < 33)].max()))
    print("lowest inside %.2f m, highest inside %.2f m" % (Ht[inside].min(), Ht[inside].max()))
    q = lambda px, py: float(height(np.array([float(px)]), np.array([float(py)]))[0])
    probes = {"terrace": (-38, 0), "ramp mid": (-25.5, 0), "arena center": (0, 0), "A top": (-18, -24),
              "A east ramp mid": (-9, -22), "A north ramp mid": (-18, -13.5), "B top": (20, -24),
              "B west ramp mid": (11, -22), "B north ramp mid": (20, -14), "stream at bridge": (8, 20.4),
              "bank top arena at bridge": (8, 14.5), "pocket": (13, 33), "pool": (-12, 38),
              "gentle bank x-3 mid": (-3, 16.5), "gentle bank x20 arena mid": (20, 17), "door A": DOORS["A"][0],
              "door B": DOORS["B"][0], "lane A end": LANES["A"][-1], "lane B end": LANES["B"][-1],
              "bridge foot south": (8, 7), "bridge foot north": (8, 35), "rim behind stump": STUMP["c"]}
    for k, (px, py) in probes.items():
        print("  %-26s (%6.1f, %6.1f)  %6.2f m" % (k, px, py, q(px, py)))

    data = dict(
        terrace=TERRACE, outcrops=OUTCROPS, ramp_w=RAMP_W, entrance_ramp=ENTRANCE_RAMP,
        stream=STREAM_PTS.round(3).tolist(), stream_bed=STREAM_BED, stream_half=STREAM_HALF,
        pool=POOL, pocket=POCKET, bridge=BRIDGE, lanes=LANES, lane_half=LANE_HALF, stump=STUMP,
        doors={k: dict(p=v[0], yaw=v[1], z=q(*v[0])) for k, v in DOORS.items()},
        cover_rocks=[dict(p=(x, y), h=hh, z=q(x, y)) for x, y, hh in COVER_ROCKS],
        big_trees=[dict(p=p, z=q(*p)) for p in BIG_TREES],
        spawns=[dict(p=p, z=q(*p)) for p in SPAWNS],
        walls=wall_loop(),
        portals={k: dict(p=v[-1], z=q(*v[-1])) for k, v in LANES.items()},
        player_start=dict(p=(-40.0, 0.0), z=q(-40, 0)),
        director=dict(p=(-41.0, -4.0), z=q(-41, -4)),
    )
    with open(os.path.join(HERE, "layout.json"), "w") as f:
        json.dump(data, f, indent=1)
    print("walls: %d corners" % len(data["walls"]))


if __name__ == "__main__":
    main()
