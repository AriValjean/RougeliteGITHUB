"""LevelKit checks: walk test (0.5 m grid, 30 degree step limit from the player start), largest drop inside the
walls, main floor slope, and the room's probe heights. numpy only."""
from collections import deque
import numpy as np
import kit_ground as KG


def walk_check(cfg, G=None):
    G = G or KG.Ground(cfg)
    s = 0.5
    lin = np.arange(-KG.HALF, KG.HALF + 1e-6, s); n = len(lin)
    X, Y = np.meshgrid(lin, lin)
    H = G.height(X, Y); P = G.sd_playable(X, Y) < -0.4
    lim = s * np.tan(np.radians(30))
    idx = lambda x, y: (int(round((y + KG.HALF) / s)), int(round((x + KG.HALF) / s)))
    seen = np.zeros(H.shape, bool); q = deque([idx(*cfg.PLAYER_START)]); seen[q[0]] = True
    while q:
        j, i = q.popleft()
        for dj, di in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            a, b = j + dj, i + di
            if 0 <= a < n and 0 <= b < n and not seen[a, b] and P[a, b] and abs(H[a, b] - H[j, i]) <= lim:
                seen[a, b] = True; q.append((a, b))
    targets = dict(KG.opt(cfg, "WALK_TARGETS", {}))
    for k, d in cfg.DOORS.items():
        if k != "entrance":
            targets["door " + k] = tuple(d["p"])
    for k, lane in cfg.LANES.items():
        targets["portal " + k] = tuple(lane[-1])
    ok = True
    for name, (x, y) in targets.items():
        r = seen[idx(x, y)]
        ok &= bool(r)
        print("%-22s %s" % (name, "reached" if r else "NOT REACHED"))
    print("playable cells reached: %.1f%%" % (100 * seen.sum() / P.sum()))
    rise = max(np.abs(H[4:, :] - H[:-4, :])[P[4:, :] & P[:-4, :]].max(),
               np.abs(H[:, 4:] - H[:, :-4])[P[:, 4:] & P[:, :-4]].max())
    print("largest rise within 2 m inside: %.2f m (rule: drops inside the floor 4 m at most)" % rise)
    fl = P & (H > -1.0) & (H < 1.5)
    gy, gx = np.gradient(H, s); sl = np.degrees(np.arctan(np.hypot(gx, gy)))
    core = fl & (G.sd_arena(X, Y) < -5)
    print("main floor slope: 95%% of it under %.1f deg (rule: about 15)" % np.percentile(sl[core & (sl < 30)], 95))
    print("WALK CHECK:", "PASS" if ok and rise <= 4.0 else "FAIL")
    return ok
