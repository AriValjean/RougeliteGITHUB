"""Chrome suit for SKM_Quinn: chrome plates and recessed nebula lines along the body curves (two materials: M_Nebula, M_Chrome).
Left half is modelled, then mirrored. Every line is a curve drawn on the body; the mesh is cut exactly along its edges, so they stay crisp."""
import bpy, numpy as np, math, time
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree
import suit_base as sb
MM = .001
TAU = math.tau

# ---------- where things are on the body ----------
SP = np.array([[-.024, .90], [-.030, 1.0], [-.030, 1.06], [-.030, 1.136], [-.025, 1.224], [-.005, 1.395], [.015, 1.47], [.022, 1.53]])
LEG = np.array([[.112, -.027, .955], [.131, -.017, .498], [.147, 0, .081]])
ARM = np.array([[.161, .025, 1.428], [.324, .018, 1.212], [.455, -.144, 1.054], [.491, -.196, .996]])

class Body:
    def __init__(s, V, F): s.b = BVHTree.FromPolygons(V.tolist(), F.tolist())
    def ray(s, o, d):
        h = s.b.ray_cast(Vector(o), Vector(d).normalized(), .4)
        if h[0] is None: h = s.b.find_nearest(Vector(o) + Vector(d).normalized() * .1)
        return np.array(h[0])
    def at(s, k, a, t):
        r = math.radians(a); c, n = math.cos(r), math.sin(r)
        if k == 't': return s.ray((0, np.interp(t, SP[:, 1], SP[:, 0]), t), (n, -c, 0))
        if k == 'l':
            z = LEG[::-1, 2]; return s.ray((np.interp(t, z, LEG[::-1, 0]), np.interp(t, z, LEG[::-1, 1]), t), (n, -c, 0))
        if k == 'ft': return s.ray((.158, -.055, t), (n, -c, 0))
        i = min(int(t), 2); f = t - i; o = ARM[i] + (ARM[i + 1] - ARM[i]) * f
        def dr(j): v = ARM[j + 1] - ARM[j]; return v / np.linalg.norm(v)
        d = dr(i)
        if f < .25 and i > 0: d = dr(i - 1) * (.5 - f * 2) + d * (.5 + f * 2)
        if f > .75 and i < 2: d = d * (1.5 - (f - .75) * 2 - .0) + dr(i + 1) * ((f - .75) * 2)
        d /= np.linalg.norm(d); out = np.array([.79, .0, .6]); out = out - d * (out @ d); out /= np.linalg.norm(out); fr = np.cross(out, d)
        if fr[1] > 0: fr = -fr
        return s.ray(o, out * n + fr * c)

def spline(P, closed=False, step=.0015, sharp=False):
    P = np.asarray(P, float); n = len(P)
    if sharp:
        Q = np.vstack([P, P[:1]]) if closed else P; out = [Q[i] + (Q[i + 1] - Q[i]) * np.linspace(0, 1, max(2, int(np.linalg.norm(Q[i + 1] - Q[i]) / step)), endpoint=False)[:, None] for i in range(len(Q) - 1)]
        return np.vstack(out + ([] if closed else [P[-1:]]))
    G = np.vstack([P[-1], P, P[0], P[1]]) if closed else np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]])
    out = []
    for i in range(n if closed else n - 1):
        a, b, c, d = G[i:i + 4]; k = [0]
        for u, v in ((a, b), (b, c), (c, d)): k.append(k[-1] + max(np.linalg.norm(v - u), 1e-6) ** .5)
        T = np.linspace(k[1], k[2], max(2, int(np.linalg.norm(c - b) / step)), endpoint=False)[:, None]
        A1 = (k[1] - T) / (k[1] - k[0]) * a + (T - k[0]) / (k[1] - k[0]) * b; A2 = (k[2] - T) / (k[2] - k[1]) * b + (T - k[1]) / (k[2] - k[1]) * c; A3 = (k[3] - T) / (k[3] - k[2]) * c + (T - k[2]) / (k[3] - k[2]) * d
        B1 = (k[2] - T) / (k[2] - k[0]) * A1 + (T - k[0]) / (k[2] - k[0]) * A2; B2 = (k[3] - T) / (k[3] - k[1]) * A2 + (T - k[1]) / (k[3] - k[1]) * A3
        out.append((k[2] - T) / (k[2] - k[1]) * B1 + (T - k[1]) / (k[2] - k[1]) * B2)
    if not closed: out.append(P[-1:])
    return np.vstack(out)

class Curve:
    """A line on the body. s = signed sideways distance, k = how full the line is (tapers to a point at open ends)."""
    def __init__(c, body, spec, closed=False, taper=(0, 0), sharp=False):
        P = spline([body.at(*q) for q in spec], closed, sharp=sharp); N = np.empty_like(P)
        for _ in range(3):
            for i in range(len(P)): h = body.b.find_nearest(Vector(P[i])); P[i] = h[0]; N[i] = h[1]
            for _ in range(7 if sharp else 25):
                Q = P.copy()
                if closed: Q = .5 * P + .25 * (np.roll(P, 1, 0) + np.roll(P, -1, 0))
                else: Q[1:-1] = .5 * P[1:-1] + .25 * (P[2:] + P[:-2])
                P = Q
        NN = N.copy()
        for _ in range(20): NN = NN + np.roll(NN, 1, 0) + np.roll(NN, -1, 0) if closed else np.vstack([NN[:1], NN[1:-1] + NN[2:] + NN[:-2], NN[-1:]]); NN /= np.linalg.norm(NN, axis=1, keepdims=True)
        T = np.roll(P, -1, 0) - np.roll(P, 1, 0) if closed else np.gradient(P, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True)
        c.P, c.N, c.T, c.closed, c.taper = P, NN, T, closed, taper
        c.L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
        c.kd = KDTree(len(P)); [c.kd.insert(p, i) for i, p in enumerate(P)]; c.kd.balance()
    def field(c, V, N, R=.018):
        n = len(V); s = np.full(n, 1.); u = np.zeros(n)
        lo, hi = c.P.min(0) - R, c.P.max(0) + R; idx = np.where(((V > lo) & (V < hi)).all(1))[0]
        for i in idx:
            _, j, d = c.kd.find(V[i])
            if d > R or N[i] @ c.N[j] < .2: continue
            w = V[i] - c.P[j]; a = w @ c.T[j]; u[i] = c.L[j] + a
            if not c.closed and (u[i] < -.001 or u[i] > c.L[-1] + .001): continue
            side = np.cross(c.N[j], c.T[j]); s[i] = w @ side / max(np.linalg.norm(w - a * c.T[j] - (w @ c.N[j]) * c.N[j]), 1e-9) * math.sqrt(max(d * d - a * a, 0))
        if not c.closed:
            k = np.ones(n)
            if c.taper[0]: k = np.minimum(k, np.sqrt(np.clip(u / c.taper[0], 0, 1)))
            if c.taper[1]: k = np.minimum(k, np.sqrt(np.clip((c.L[-1] - u) / c.taper[1], 0, 1)))
            m = s < 1; s[m] = s[m] / np.maximum(k[m], .05)
        return s, u

# ---------- exact cutting ----------
class Mesh:
    def mix(m, a, b, t):
        """Blend two points. Sideways distances (m.sc) that are out of range on either end stay out of range."""
        R = m.A[a] * (1 - t) + m.A[b] * t; R[m.sc[None] & ((np.abs(m.A[a]) > .5) | (np.abs(m.A[b]) > .5))] = 1.; return R
    def __init__(m, V, F, A): m.V, m.F, m.A, m.lock = V, F, A, np.zeros(len(V), bool); m.sc = np.zeros(A.shape[1], bool); m.fixed = 0
    def cut(m, col, level, reach=.011):
        f = m.A[:, col] - level; ok = np.abs(m.A[:, col]) < reach; hit = ok[m.F].sum(1) >= 2; rest = m.F[~hit]; whole = m.F; m.F = m.F[hit]
        E = np.sort(np.concatenate([m.F[:, [0, 1]], m.F[:, [1, 2]], m.F[:, [2, 0]]]), 1)
        E = E[ok[E].all(1) & (f[E[:, 0]] * f[E[:, 1]] < 0)]
        if not len(E): m.F = whole; return
        E = np.unique(E, axis=0); a, b = E[:, 0], E[:, 1]; t = f[a] / (f[a] - f[b])
        # slide nearly-there points onto the line, so no sliver triangles appear
        v = np.concatenate([a, b]); w = np.concatenate([b, a]); q = np.concatenate([t, 1 - t]); g = (q < .28) & ~m.lock[v]; v, w, q = v[g], w[g], q[g]
        o = np.argsort(-q); best = np.full(len(m.V), -1); bq = np.zeros(len(m.V)); best[v[o]] = w[o]; bq[v[o]] = q[o]
        mv = np.where(best >= 0)[0]; bt = best[mv]; keep = (best[bt] < 0) | (mv < bt); mv, bt = mv[keep], bt[keep]; r = bq[mv][:, None]
        nV = m.V[mv] * (1 - r) + m.V[bt] * r; nA = m.mix(mv, bt, r); oV, oA = m.V[mv].copy(), m.A[mv].copy(); m.V[mv] = nV; m.A[mv] = nA; m.A[mv, col] = level
        nk = m.A.shape[1] - 3; undo = np.zeros(len(m.V), bool)
        for _ in range(3):      # a slide must never fold a triangle over
            tn = np.cross(m.V[m.F[:, 1]] - m.V[m.F[:, 0]], m.V[m.F[:, 2]] - m.V[m.F[:, 0]]); tl = np.linalg.norm(tn, axis=1); bad = (tn * m.A[m.F[:, 0], nk:]).sum(1) < .35 * tl
            u_ = np.zeros(len(m.V), bool); u_[m.F[bad].ravel()] = True; u_ &= ~undo; w_ = u_[mv]
            if not w_.any(): break
            m.V[mv[w_]] = oV[w_]; m.A[mv[w_]] = oA[w_]; undo |= u_
        m.fixed = getattr(m, 'fixed', 0) + int(undo[mv].sum()); m.lock[mv[~undo[mv]]] = True
        f = m.A[:, col] - level; z = np.abs(f) < 1e-9; m.lock |= z & ok
        g = f[a] * f[b] < -1e-18; E = E[g]; a, b = E[:, 0], E[:, 1]; t = (f[a] / (f[a] - f[b]))[:, None]; n = len(m.V)
        V2 = m.V[a] * (1 - t) + m.V[b] * t; A2 = m.mix(a, b, t); A2[:, col] = level
        m.V = np.vstack([m.V, V2]); m.A = np.vstack([m.A, A2]); m.lock = np.concatenate([m.lock, np.ones(len(V2), bool)])
        key = a * n + b; o = np.argsort(key); key = key[o]; F = m.F; mid = np.full(F.shape, -1)
        for k in range(3):
            x = np.minimum(F[:, k], F[:, (k + 1) % 3]) * n + np.maximum(F[:, k], F[:, (k + 1) % 3]); p = np.searchsorted(key, x); p = np.minimum(p, len(key) - 1); h = key[p] == x; mid[h, k] = n + o[p[h]]
        c = (mid >= 0).sum(1); out = [F[c == 0]]
        for k in range(3):
            i = (c == 1) & (mid[:, k] >= 0); A_, B_, C_ = F[i, k], F[i, (k + 1) % 3], F[i, (k + 2) % 3]; M_ = mid[i, k]
            out += [np.stack([A_, M_, C_], 1), np.stack([M_, B_, C_], 1)]
            i = (c == 2) & (mid[:, k] < 0); A_, B_, C_ = F[i, k], F[i, (k + 1) % 3], F[i, (k + 2) % 3]; P_, Q_ = mid[i, (k + 1) % 3], mid[i, (k + 2) % 3]
            out += [np.stack([C_, Q_, P_], 1)]
            d1 = np.linalg.norm(m.V[A_] - m.V[P_], axis=1) < np.linalg.norm(m.V[B_] - m.V[Q_], axis=1)
            out += [np.stack([A_, B_, P_], 1)[d1], np.stack([A_, P_, Q_], 1)[d1], np.stack([A_, B_, Q_], 1)[~d1], np.stack([B_, P_, Q_], 1)[~d1]]
        i = c == 3
        if i.any(): A_, B_, C_ = F[i].T; x, y, z_ = mid[i].T; out += [np.stack(q_, 1) for q_ in ((A_, x, z_), (x, B_, y), (z_, y, C_), (x, y, z_))]
        m.F = np.vstack(out + [rest])

def prof(x, X, Y): return np.interp(x, X, Y)
ss = sb.ss

# ---------- the design (angles: 0 front, 90 her left side, 180 back) ----------
def design(B):
    C = lambda *s, closed=False, taper=(0, 0), sharp=False: Curve(B, s, closed, taper, sharp)
    ring = lambda k, f, n=24: Curve(B, [(k, a, f(math.radians(a))) for a in np.arange(n) * 360 / n], True)
    cos = math.cos
    front = C(('t', 23, 1.505), ('t', 31, 1.475), ('t', 46, 1.425), ('t', 57, 1.355), ('t', 62, 1.28), ('t', 56, 1.21), ('t', 42, 1.14), ('t', 38, 1.08), ('t', 47, 1.015), ('t', 66, .96), ('l', 74, .89), ('l', 86, .79), ('l', 91, .67), ('l', 92, .57), ('l', 98, .50), ('l', 102, .435))
    back = C(('t', 150, 1.53), ('t', 146, 1.49), ('t', 135, 1.42), ('t', 138, 1.33), ('t', 152, 1.22), ('t', 158, 1.12), ('t', 150, 1.04), ('t', 130, .985), ('l', 128, .90), ('l', 108, .80), ('l', 92, .69))
    side = C(('t', 92, 1.285), ('t', 90, 1.20), ('t', 94, 1.12), ('t', 101, 1.05), ('t', 112, 1.00), ('t', 128, .978), taper=(.03, 0))
    arm1 = C(('a', 74, .695), ('a', 76, .85), ('a', 82, 1.05), ('a', 80, 1.325)); arm2 = C(('a', 79, 1.365), ('a', 70, 1.6), ('a', 66, 1.9), ('a', 70, 2.15), ('a', 78, 2.5), ('a', 80, 2.82), taper=(0, .03))
    calf = C(('l', 103, .425), ('l', 116, .34), ('l', 112, .24), ('l', 96, .15), ('l', 93, .10), ('l', 92, .06), ('l', 92, .03))
    lights = [(front, 4.4), (back, 4.4), (side, 2.4), (arm1, 3.4), (arm2, 3.4), (calf, 3.6), (ring('a', lambda t: .625 + .07 * cos(t - 1.57)), 2.8)]
    plates = [  # curves, a point inside, height in mm, light along the edge: (which curve, half width) or None
        ([C(('a', 90, .575), ('a', 52, .49), ('a', 18, .40), ('a', 10, .24), ('a', 34, .06), ('a', 62, -.02), ('a', 90, -.045), ('a', 118, -.02), ('a', 146, .06), ('a', 170, .24), ('a', 162, .40), ('a', 128, .49), closed=True, sharp=True)], ('a', 90, .3), 5.0, None),
        ([ring('a', lambda t: 1.27 + .08 * cos(t - 1.57)), ring('a', lambda t: 1.93 - .03 * cos(t - 1.57))], ('a', 90, 1.6), 4.0, (0, 2.8)),
        ([ring('l', lambda t: .436 + .032 * cos(t)), ring('l', lambda t: .125 + .020 * cos(t))], ('l', 0, .3), 4.2, (0, 2.8)),
        ([C(('l', 0, .618), ('l', 30, .596), ('l', 54, .545), ('l', 36, .500), ('l', 0, .470), ('l', -36, .500), ('l', -54, .545), ('l', -30, .596), closed=True, sharp=True)], ('l', 0, .54), 4.2, None),
        ([C(('t', -8, 1.412), ('t', 8, 1.412), ('t', 26, 1.435), ('t', 37, 1.40), ('t', 44, 1.34), ('t', 46, 1.27), ('t', 39, 1.212), ('t', 25, 1.182), ('t', 8, 1.168), ('t', -8, 1.168))], ('t', 20, 1.3), 4.5, None),
        ([C(('t', 187, 1.462), ('t', 173, 1.462), ('t', 153, 1.425), ('t', 148, 1.37), ('t', 158, 1.28), ('t', 166, 1.17), ('t', 167, 1.08), ('t', 157, 1.02), ('t', 165, .985), ('t', 173, .962), ('t', 187, .962))], ('t', 170, 1.3), 4.0, None),
    ]
    laps = []   # overlapping plates: curve, raised side (+1 up / -1 down), height
    for u in (.20, .33): laps.append((C(('a', 32, u - .012), ('a', 60, u + .040), ('a', 90, u + .085), ('a', 120, u + .040), ('a', 148, u - .012), sharp=True), 1, 2.4))
    for z in (.392, .352): laps.append((C(('l', -62, z + .016), ('l', 0, z - .020), ('l', 62, z + .016), sharp=True), 1, 2.2))
    for z, h in ((1.118, 3.0), (1.058, 3.0), (.998, 3.0)): laps.append((C(('t', -8, z), ('t', 8, z), ('t', 22, z + .018), ('t', 34, z + .040), ('t', 43, z + .050)), 1, h))
    for z in (1.262, 1.214, 1.166, 1.118, 1.070, 1.025): laps.append((C(('t', 188, z), ('t', 172, z), ('t', 163, z + .012), ('t', 156, z + .022)), 1, 2.0))
    for i, z in enumerate((1.245, 1.205, 1.165, 1.125, 1.085)): laps.append((C(('t', 66 - 4 * i, z - .012), ('t', 73 - 2.5 * i, z + .004), ('t', 82, z + .012), ('t', 88 + i, z + .010)), 1, 2.2))
    laps += [
        (C(('t', 67, .962), ('t', 58, .950), ('l', 34, .875), ('l', 4, .80), ('l', -40, .735), ('l', -90, .715), ('l', -140, .735), ('l', 180, .76), ('l', 140, .80), ('l', 117, .85)), 1, 3.6, .003),
        (C(('l', 82, .665), ('l', 50, .672), ('l', 10, .690), ('l', -30, .680), ('l', -75, .645), ('l', -120, .625), ('l', -165, .635), ('l', 150, .655), ('l', 102, .668)), 1, 3.2),
        (C(('l', 86, .625), ('l', 50, .632), ('l', 10, .645), ('l', -30, .636), ('l', -75, .600), ('l', -120, .580), ('l', -165, .590), ('l', 150, .610), ('l', 100, .622)), 1, 2.6),
        (ring('a', lambda t: .93 + .05 * cos(t - 1.57)), 1, 2.4), (ring('a', lambda t: 1.06 + .05 * cos(t - 1.57)), 1, 2.4),
        (ring('a', lambda t: 2.03 - .02 * cos(t - 1.57)), 1, 1.6),
        (ring('l', lambda t: .084 + .014 * cos(t)), 1, 2.4),
    ]
    engrave = [(0, 13.5, .14, .58), (1, -13.5, .08, .58), (5, 11.5, .10, .60), (4, 10.5, .08, .45)]   # thin lines beside a light: light, offset mm, from, to
    sole = ring('ft', lambda t: .026, 36)
    return lights, plates, laps, engrave, sole

CONTOUR = (2, 3, 4)      # plates with a thin line inside their edge: shin, knee, chest

def region(E, n, s, curves_s, seed, V):
    """Everything reachable from the seed without crossing the curves."""
    bad = np.zeros(len(E), bool)
    for s in curves_s: a, b = s[E[:, 0]], s[E[:, 1]]; bad |= (np.abs(a) < .009) & (np.abs(b) < .009) & (a * b <= 0)
    G = E[~bad]; lab = np.arange(n); A = np.concatenate([G[:, 0], G[:, 1]]); Bb = np.concatenate([G[:, 1], G[:, 0]]); o = np.argsort(A); A, Bb = A[o], Bb[o]; st = np.searchsorted(A, np.arange(n + 1))
    vis = np.zeros(n, bool); q = [int(np.argmin(((V - seed) ** 2).sum(1)))]; vis[q[0]] = True
    while q:
        f = np.array(q); nb = np.concatenate([Bb[st[i]:st[i + 1]] for i in f]); nb = np.unique(nb[~vis[nb]]); vis[nb] = True; q = nb.tolist()
    return vis

def build(V, F, log=print):
    t0 = time.time(); N = sb.normals(V, F); body = Body(V, F)
    lights, plates, laps, engrave, sole = design(body); log('curves', time.time() - t0)
    # left half, neck opening
    v_ok = (V[:, 0] > -.004) & (V[:, 2] < 1.545 + (V[:, 1] - .02) * .25); f = v_ok[F].all(1); use = np.unique(F[f]); mp = np.full(len(V), -1); mp[use] = np.arange(len(use)); F = mp[F[f]]; V = V[use]; N = N[use]
    cols = []; add = lambda a: (cols.append(a), len(cols) - 1)[1]
    E = sb.edges_of(F); L = []; PL = []; S = []; EN = []
    add(V[:, 0].copy())                                        # 0: x, for the middle cut
    for c, w in lights + [(sole, 2.2)]:
        s, u = c.field(V, N); L.append((add(s), w * MM, add(u), 0.))
    for cs, seed, h, edge in plates:
        ss_ = [c.field(V, N) for c in cs]; inn = region(E, len(V), None, [q[0] for q in ss_], body.at(*seed), V); ids = []
        for (s, u) in ss_:
            m = (np.abs(s) > .002) & (np.abs(s) < .008); sg = 1 if (s[m & inn] > 0).mean() > .5 else -1; s = np.where(np.abs(s) < .5, s * sg, 1.); ids.append(add(s)); uu = add(u)
            if edge and len(ids) - 1 == edge[0]: L.append((ids[-1], edge[1] * MM, uu, -(edge[1] + 2.4) * MM))
        PL.append((ids, add(inn.astype(float)), h * MM)); log('plate', inn.sum())
    for c, side, h, *fd in laps:
        fd = fd[0] if fd else .016
        s, u = c.field(V, N, .030); near = np.abs(s) < .004; j = [c.kd.find(p)[1] for p in V[near][:400]]; up = (V[near][:400] - c.P[j])[:, 2]; sg = side * (1 if (up * s[near][:400]).sum() > 0 else -1)
        w = np.ones(len(u)) if c.closed else ss(0, fd, u) * ss(0, fd, c.L[-1] - u)
        S.append((add(np.where(np.abs(s) < .5, s * sg, 1.)), h, add(w)))
    for i, off, a, b in engrave:
        c = lights[i][0]; s, u = c.field(V, N, .022); u = u / c.L[-1]; w = np.minimum(ss(a, a + .05, u), 1 - ss(b - .05, b, u)); EN.append((add(np.where(np.abs(s) < .5, s, 1.)), off, add(w)))
    log('fields', time.time() - t0)
    k = len(cols); A = np.column_stack(cols + [N]); m = Mesh(V.copy(), F, A); m.sc[[q[0] for q in L] + [i for q in PL for i in q[0]] + [q[0] for q in S] + [q[0] for q in EN]] = True
    m.cut(0, 0., .02)
    for c, w, u, o in L:
        for q in (w, w + .45 * MM, w + 1.3 * MM, w + 2.3 * MM, w + 3.4 * MM): m.cut(c, o + q, .016); m.cut(c, o - q, .016)
        m.cut(c, o, .016)
    for ids, inn, h in PL:
        for i in ids:
            for q in (-2.0, -1.3, -.5, 0, .8, 1.8, 3.4, 4.4): m.cut(i, q * MM)
    for ids, inn, h in [PL[i] for i in CONTOUR]:
        for q in (-1.1, -.45, .45, 1.1): m.cut(ids[0], (11.5 + q) * MM, .018)
    for c, h, w in S:
        for q in (-2.0, -1.3, -.5, 0, .8, 2.2, 3.4): m.cut(c, q * MM)
    for c, off, w in EN:
        for q in (-1.1, -.45, .45, 1.1): m.cut(c, (off + q) * MM, .022)
    log('cuts', time.time() - t0, len(m.F), 'folds stopped', m.fixed)
    A = m.A; N = A[:, k:k + 3]; N = N / np.linalg.norm(N, axis=1, keepdims=True); H = np.zeros(len(A))
    for ids, inn, h in PL:
        base = (A[:, inn] > .5) * h; near = np.zeros(len(A), bool); hh = base
        for i in ids:
            s = A[:, i] / MM; n_ = np.abs(s) < 9; hh = np.where(n_, prof(s, [-1.3, -.5, 0, .8, 1.8, 3.4], [0, -1.0 * MM, -1.0 * MM, h * .62, h * .88, h]), hh)
        H += hh
    for i in CONTOUR: H -= prof(np.abs(A[:, PL[i][0][0]] / MM - 11.5), [.45, 1.1], [.9 * MM, 0])
    for c, h, w in S:
        s = A[:, c] / MM; h *= MM; t = np.clip(s / 29, 0, 1); H += np.clip(A[:, w], 0, 1) * np.where(np.abs(s) > 30, 0, np.where(s < 2.2, prof(s, [-1.3, -.5, 0, .8, 2.2], [0, -.9 * MM, -.9 * MM, h * .66, h * .97]), h * (1 - t) ** 2 * (1 + 2 * t)))
    for c, off, w in EN: H -= prof(np.abs(A[:, c] / MM - off), [.45, 1.1], [1.1 * MM, 0]) * np.clip(A[:, w], 0, 1)
    q = np.full(len(A), 1.); uu = np.zeros(len(A)); sd = np.zeros(len(A)); ww = np.ones(len(A))
    for c, w, u, o in L:
        d = np.abs(A[:, c] - o) - w; d = np.where(np.abs(A[:, c]) > .5, 1., d); b = d < q; q = np.where(b, d, q); uu = np.where(b, A[:, u], uu); sd = np.where(b, A[:, c] - o, sd); ww = np.where(b, w, ww)
    dome = np.sqrt(np.clip(1 - (sd / ww) ** 2, 0, 1)) * .9 * MM
    H += np.where(q <= 1e-7, -1.1 * MM + dome, prof(q / MM, [0, .45, 1.3, 2.3, 9], [-2.2 * MM, -2.2 * MM, .75 * MM, .75 * MM, 0]))
    X = m.V + N * H[:, None]; fq = q[m.F]; neb = (fq <= 1e-6).all(1)
    keep = (m.V[m.F][:, :, 0] >= -1e-7).all(1); F = m.F[keep]; neb = neb[keep]
    X[np.abs(m.V[:, 0]) < 1e-7, 0] = 0
    log('done', time.time() - t0, len(F), neb.sum())
    return X, F, neb, np.column_stack([uu, sd]), body

def collar(body):
    """Standing collar with a nebula rim, open at the throat. Half of it (0 to 180 degrees)."""
    th = np.linspace(0, 180, 73); nv = 14; cy = lambda z: np.interp(z, SP[:, 1], SP[:, 0])
    z0 = np.interp(th, [0, 30, 60, 90, 135, 180], [1.470, 1.486, 1.510, 1.521, 1.520, 1.514]); z1 = np.interp(th, [0, 8, 24, 45, 90, 135, 180], [1.488, 1.493, 1.526, 1.552, 1.574, 1.586, 1.588])
    for _ in range(6): z0[1:-1] = .25 * z0[2:] + .5 * z0[1:-1] + .25 * z0[:-2]; z1[1:-1] = .25 * z1[2:] + .5 * z1[1:-1] + .25 * z1[:-2]
    Z = np.linspace(0, 1, nv); R = np.zeros((73, nv))
    for i, a in enumerate(th):
        for j, v in enumerate(Z):
            z = z0[i] + (z1[i] - z0[i]) * v; p = body.at('t', a, min(z, 1.56)); R[i, j] = math.hypot(p[0], p[1] - cy(min(z, 1.56)))
    R = np.minimum(R, .066 + .010 * (1 - Z))
    for _ in range(14):
        Q = np.vstack([R[1], R, R[-2]]); R = .25 * Q[2:] + .5 * Q[1:-1] + .25 * Q[:-2]
        Q = np.column_stack([2 * R[:, 0] - R[:, 1], R, 2 * R[:, -1] - R[:, -2]]); R = .25 * Q[:, 2:] + .5 * Q[:, 1:-1] + .25 * Q[:, :-2]
    def P(i, v, off, dz=0):
        a = math.radians(th[i]); z = z0[i] + (z1[i] - z0[i]) * v; r = np.interp(v, Z, R[i]) + off * MM; return (r * math.sin(a), cy(z) - r * math.cos(a), z + dz * MM)
    flare = lambda v: 6.0 + 7.5 * v ** 1.6
    sec = [(0, .5, 0), (0, 3.5, 0), (0, 5.0, 1.0)] + [(v, flare(v), 1.0) for v in (.08, .16, .17, .18, .28, .4, .52, .64, .76, .88, .96)]
    sec[4] = (.16, flare(.16), 1.); sec[5] = (.172, flare(.17) - 1.3, 1.); sec[6] = (.19, flare(.19) - 1.3, 1.); sec.insert(7, (.20, flare(.2), 1.))
    f1 = flare(1)
    sec += [(1, f1 + .3, .6), (1, f1, 1.4), (1, f1 - .9, 1.5), (1, f1 - 1.2, .4), (1, f1 - 2.2, 1.2), (1, f1 - 3.6, 1.5), (1, f1 - 5.0, 1.2), (1, f1 - 6.0, .4), (1, f1 - 6.3, 1.5), (1, f1 - 7.2, 1.4), (1, f1 - 7.5, .6)]
    k = len(sec); neb0 = next(i for i, q in enumerate(sec) if q[1] == f1 - 1.2)
    sec += [(v, flare(v) - 7.5, .5) for v in (.85, .65, .45, .25)]
    V = np.array([P(i, *q) for i in range(73) for q in sec]); V[[0 * 1 + j for j in range(len(sec))], 0] = 0; V[72 * len(sec):, 0] = 0; F = []; nb = []; n = len(sec)
    for i in range(72):
        for j in range(n - 1):
            a, b, c, d = i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1; F += [(a, b, c), (a, c, d)]; nb += [neb0 <= j < neb0 + 4] * 2
    uv = np.array([(i * .0026, q[1] * MM) for i in range(73) for q in sec]); return V, np.array(F), np.array(nb), uv

def star(X, F, c=(0, 1.372), L=.050):
    """The starseed star on the back: nebula, with a chrome rim. Half of it."""
    bv = BVHTree.FromPolygons(X.tolist(), F.tolist()); tip = [1, .73, .81, .73, 1]; ang = np.radians([0, 45, 90, 135, 180]); pts = []
    for i in range(5):
        pts.append((ang[i], tip[i]))
        if i < 4: pts.append((ang[i] + math.pi / 8, .19))
    out = []
    for grow, hE, hC, neb in ((.0042, -1.0, 1.2, False), (0, .9, 4.2, True)):
        V, T = [], []; m = 14
        O = [np.array((math.sin(a), math.cos(a))) * (r * L + grow * (2.6 if r > .5 else 1.15)) for a, r in pts]
        for j in range(len(O) - 1):
            tipfirst = j % 2 == 0; b0 = len(V)
            for i in range(m + 1):
                f = i / m
                for e in range(2):
                    q = O[j + e] * f; ridge = (e == 0) == tipfirst; h = (hC * (1 - f) + (hE + (.9 if neb else 0)) * f) if ridge else hC * .8 * (1 - f) + hE * f
                    if not neb: h = hC if f < .999 and ridge else (hC if f < .8 else hE)
                    o = bv.ray_cast(Vector((max(q[0], 1e-5), .4, c[1] + q[1])), Vector((0, -1, 0))); V.append((q[0], o[0][1] + h * MM, c[1] + q[1]))
            for i in range(m): a, b, c_, d = b0 + 2 * i, b0 + 2 * i + 1, b0 + 2 * i + 3, b0 + 2 * i + 2; T += [(a, b, c_), (a, c_, d)] if i else [(a, c_, d)]
        V = np.array(V); V[np.abs(V[:, 0]) < 1e-6, 0] = 0; out.append((V, np.array(T), np.full(len(T), neb), V[:, [0, 2]].copy()))
    def weld(v, f, b, u):
        _, i, j = np.unique(np.round(v * 2e5), axis=0, return_index=True, return_inverse=True); f = j.ravel()[f]; ok = (f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2]); return v[i], f[ok][:, ::-1], b[ok], u[i]
    return [weld(*q) for q in out]

def join(parts):
    V, F, nb, uv, part = [], [], [], [], []; n = 0
    for k, (v, f, b, u) in enumerate(parts): V.append(v); F.append(f + n); nb.append(b); uv.append(u); n += len(v)
    return np.vstack(V), np.vstack(F), np.concatenate(nb), np.vstack(uv)

def hard(o, deg=24):
    """Crisp bevels and clean reflections: hard edges, and big faces decide the shading."""
    o.data.set_sharp_from_angle(angle=math.radians(deg)); m = o.modifiers.new('Shading', 'WEIGHTED_NORMAL'); m.keep_sharp = True; m.weight = 90; m.mode = 'FACE_AREA'

def finish(X, F, neb, uv):
    """Mirror, weld the middle, make the object."""
    n = len(X); mid = np.abs(X[:, 0]) < 1e-7; mp = np.arange(n) + n; mp[mid] = np.where(mid)[0]
    V = np.vstack([X, X * [-1, 1, 1]]); F2 = np.vstack([F, mp[F][:, ::-1]]); nb = np.concatenate([neb, neb]); uv = np.vstack([uv, uv])
    u = np.unique(F2); r = np.full(len(V), -1); r[u] = np.arange(len(u)); o = sb.to_mesh('SuitHigh', V[u], r[F2]); me = o.data
    me.materials.append(bpy.data.materials['M_Nebula']); me.materials.append(bpy.data.materials['M_Chrome']); me.polygons.foreach_set('material_index', np.where(nb, 0, 1).astype(np.int32))
    li = np.empty(len(me.loops), np.int32); me.loops.foreach_get('vertex_index', li); l = me.uv_layers.new(name='UVMap'); l.data.foreach_set('uv', (uv[u][li] * 5).ravel())
    import bmesh
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=.00002)
    gap = [e for e in bm.edges if e.is_boundary and max(v.co.z for v in e.verts) < 1.45]; bmesh.ops.holes_fill(bm, edges=gap, sides=12)      # never the neck or the collar
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3]); bm.to_mesh(me); bm.free()
    hard(o); return o
