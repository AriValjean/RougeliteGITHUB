"""Chrome suit, step 1: a clean, skin-tight base surface made from SKM_Quinn. Run inside Blender (chrome_suit.py uses it)."""
import bpy, bmesh, numpy as np, time
from mathutils import Vector
from mathutils.bvhtree import BVHTree

def arrays(me):
    me.calc_loop_triangles()
    V = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', V)
    F = np.empty(len(me.loop_triangles) * 3, np.int64); me.loop_triangles.foreach_get('vertices', F)
    return V.reshape(-1, 3), F.reshape(-1, 3)

def edges_of(F):
    e = np.sort(np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]), 1)
    return np.unique(e, axis=0)

def smoother(E, n):
    a, b = E[:, 0], E[:, 1]
    deg = np.bincount(a, minlength=n) + np.bincount(b, minlength=n); deg = np.maximum(deg, 1)
    def step(X):
        X = X.reshape(n, -1); R = np.empty_like(X)
        for c in range(X.shape[1]):
            R[:, c] = (np.bincount(a, X[b, c], n) + np.bincount(b, X[a, c], n)) / deg
        return R
    def run(X, it, lam=.6):
        Y = X.reshape(n, -1).copy()
        for _ in range(it): Y += lam * (step(Y) - Y)
        return Y
    return run

def normals(V, F):
    fn = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]])
    N = np.stack([sum(np.bincount(F[:, k], fn[:, c], len(V)) for k in range(3)) for c in range(3)], 1)
    return N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)

def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)

def twice(run, X, it, rounds=2):
    Y = run(X, it)
    for _ in range(rounds): Y = Y + run(X - Y, it)
    return Y

def source_bvh():
    src = bpy.data.objects['SKM_Quinn_LOD0']; m = src.matrix_world
    return BVHTree.FromPolygons([m @ v.co for v in src.data.vertices], [p.vertices[:] for p in src.data.polygons])

def build_base():
    V, F = arrays(bpy.data.objects['Base'].data); n = len(V)
    run = smoother(edges_of(F), n)
    x = np.abs(V[:, 0]); z = V[:, 2]
    # hands keep their shape; everything else loses the mannequin grooves
    wrist = np.array([.455, -.144, 1.054]); ax = np.array([.131, -.162, -.158]); ax /= np.linalg.norm(ax)
    along = (np.stack([x, V[:, 1], z], 1) - wrist) @ ax
    hand = ss(-.035, .02, along) * (x > .36)
    foot = 1 - ss(.10, .17, z)
    light = twice(run, V, 6, 1); mid = twice(run, V, 60, 1); heavy = twice(run, V, 260, 1)
    S = heavy * (1 - foot)[:, None] + mid * foot[:, None]
    S = S * (1 - hand)[:, None] + light * hand[:, None]
    S = run(S, 2, .5)
    want = .0042 * (1 - hand) + .0016 * hand
    bvh = source_bvh()
    for _ in range(3):      # never let Quinn's own skin poke through
        N = normals(S, F); sd = np.empty(n)
        for i in range(n):
            p = Vector(S[i]); h, nn, _, d = bvh.find_nearest(p)
            sd[i] = d if (p - h).dot(nn) >= 0 else -d
        push = np.maximum(0, want - sd); push = np.minimum(push, .02)
        b1 = run(push, 25)[:, 0]; b2 = run(push, 220)[:, 0] * 1.5; push = np.maximum(b1 * hand + np.maximum(b2, b1 * .9) * (1 - hand), 0)
        S = S + N * push[:, None]
    fine = run(S, 60, .5)
    S = S * hand[:, None] + fine * (1 - hand)[:, None]
    return S, F, hand

def to_mesh(name, V, F, smooth=True):
    me = bpy.data.meshes.new(name); me.from_pydata(V.tolist(), [], F.tolist()); me.update()
    if smooth: me.polygons.foreach_set('use_smooth', np.ones(len(me.polygons), bool))
    o = bpy.data.objects.get(name)
    if o: bpy.data.objects.remove(o, do_unlink=True)
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); return o
