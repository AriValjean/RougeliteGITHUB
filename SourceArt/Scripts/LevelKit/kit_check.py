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
    pok = path_check(cfg, G)
    return ok and pok


STRAIGHT_MAX = 12.0      # m: longest ruler-straight path run allowed inside the arena
STRAIGHT_TOL = 0.6       # m: how far a run may wander from its chord and still count as straight


def _dir(a, b):
    v = np.array(b, float) - np.array(a, float)
    return v / (np.hypot(*v) + 1e-9)


def _ang(u, v):
    return float(np.degrees(np.arccos(np.clip(np.dot(u, v), -1.0, 1.0))))


def path_check(cfg, G):
    """Dirt paths must read as desire lines, not a ruler-straight cross (user rule, 2026-12-21):
    no straight run over STRAIGHT_MAX inside the arena; junctions are staggered Y-forks with at most 3 arms,
    no T (a branch at 75-105 degrees to both other arms), forks at least 20 degrees apart; paths never cross
    except at a junction. Only the part inside the arena counts (exit lanes may be straight)."""
    entries = KG.opt(cfg, "PATHS", [])
    if not entries:
        return True
    P = [KG.catmull(e[0], 0.5) for e in entries]
    inside = lambda p: float(G.sd_arena(np.array([p[0]]), np.array([p[1]]))[0]) < -1.0
    ok = True
    for k, Q in enumerate(P):                                   # 1. straight runs
        ins = [inside(q) for q in Q]
        best, n, where = 0.0, len(Q), None
        for i in range(n):
            if not ins[i]:
                continue
            j = i + 2
            while j < n and ins[j]:
                a, b = Q[i], Q[j]; ab = b - a; L = float(np.hypot(*ab))
                seg = Q[i:j + 1]
                dev = np.abs((seg[:, 0] - a[0]) * ab[1] - (seg[:, 1] - a[1]) * ab[0]) / max(L, 1e-9)
                if dev.max() > STRAIGHT_TOL:
                    break
                if L > best:
                    best, where = L, (a, b)
                j += 1
        bad = best > STRAIGHT_MAX
        ok &= not bad
        at = " from (%.0f, %.0f) to (%.0f, %.0f)" % (where[0][0], where[0][1], where[1][0], where[1][1]) if where is not None else ""
        print("path %d: longest straight run inside %.1f m%s %s" % (k, best, at, "TOO STRAIGHT (max %.0f)" % STRAIGHT_MAX if bad else "ok"))
    # 2. junctions: path ends inside the arena, joined to other path ends or to another path's middle
    arms = []                                                   # (point, direction)
    for k, Q in enumerate(P):
        for end, nxt in ((Q[0], Q[min(8, len(Q) - 1)]), (Q[-1], Q[max(-9, -len(Q))])):
            if not inside(end):
                continue
            arms.append((end, _dir(end, nxt), k))
            for m, R in enumerate(P):
                if m == k:
                    continue
                dd = np.hypot(R[:, 0] - end[0], R[:, 1] - end[1]); i = int(np.argmin(dd))
                if dd[i] < 1.5 and 8 <= i <= len(R) - 9:          # joins the middle of path m: two arms there
                    arms.append((R[i], _dir(R[i], R[i + 8]), m)); arms.append((R[i], _dir(R[i], R[i - 8]), m))
    clusters = []
    for p, d, k in arms:
        for c in clusters:
            if np.hypot(*(c["p"] - p)) < 2.5:
                if not any(_ang(d, e) < 10 for e in c["d"]):
                    c["d"].append(d)
                break
        else:
            clusters.append(dict(p=np.array(p, float), d=[d]))
    for c in clusters:
        D = c["d"]
        if len(D) < 2:
            continue
        msg = []
        if len(D) > 3:
            msg.append("%d arms (cross): split it into staggered Y-forks" % len(D))
        pair = [_ang(D[i], D[j]) for i in range(len(D)) for j in range(i + 1, len(D))]
        if min(pair) < 20:
            msg.append("arms %.0f deg apart (under 20)" % min(pair))
        for i in range(len(D)):
            others = [_ang(D[i], D[j]) for j in range(len(D)) if j != i]
            if len(others) >= 2 and all(75 <= a <= 105 for a in others):
                msg.append("T-junction: a branch leaves at a right angle; angle it 25-60 deg off the way forward")
                break
        ok &= not msg
        print("junction at (%.0f, %.0f): %d arms, angles %s %s" % (c["p"][0], c["p"][1], len(D),
              "/".join("%.0f" % a for a in sorted(pair)), "; ".join(msg) if msg else "ok"))
    # 3. crossings away from junctions
    for k in range(len(P)):
        for m in range(k + 1, len(P)):
            A, B = P[k], P[m]
            dd = np.hypot(A[:, None, 0] - B[None, :, 0], A[:, None, 1] - B[None, :, 1])
            i, j = np.unravel_index(np.argmin(dd), dd.shape)
            if dd[i, j] < 0.6 and inside(A[i]) and not any(np.hypot(*(c["p"] - A[i])) < 3.0 for c in clusters):
                ok = False
                print("paths %d and %d cross at (%.0f, %.0f) away from a junction" % (k, m, A[i][0], A[i][1]))
    print("PATH CHECK:", "PASS" if ok else "FAIL")
    return ok
