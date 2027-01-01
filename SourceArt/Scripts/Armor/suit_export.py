"""Chrome suit, last step: the game mesh. Fewer triangles, shading kept from the detailed one, skinned like Quinn's own skin, FBX for Unreal."""
import bpy, numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
import suit_base as sb

def activate(o):
    bpy.ops.object.select_all(action='DESELECT'); o.hide_set(False); o.select_set(True); bpy.context.view_layer.objects.active = o

def game_mesh(name='SKM_ChromeSuit', tris=150000):
    hi = bpy.data.objects['SuitHigh']; old = bpy.data.objects.get(name)
    if old: bpy.data.objects.remove(old, do_unlink=True)
    me = hi.data.copy(); me.name = name; o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); activate(o)
    # halves are decimated as one, mirrored on X, so both sides stay the same
    d = o.modifiers.new('Decimate', 'DECIMATE'); d.ratio = tris / len(me.polygons); d.use_symmetry = True; d.symmetry_axis = 'X'; d.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier='Decimate')
    o.data.set_sharp_from_angle(angle=np.radians(30)); w = o.modifiers.new('Shading', 'WEIGHTED_NORMAL'); w.keep_sharp = True; w.weight = 90; bpy.ops.object.modifier_apply(modifier='Shading')
    return o

def skin(o):
    src = bpy.data.objects['SKM_Quinn_LOD0']; arm = bpy.data.objects['root']; sm = src.data; sm.calc_loop_triangles(); M = src.matrix_world
    P = [M @ v.co for v in sm.vertices]; T = [t.vertices[:] for t in sm.loop_triangles]; bv = BVHTree.FromPolygons(P, T); G = len(src.vertex_groups)
    W = np.zeros((len(P), G), np.float32)
    for v in sm.vertices:
        for g in v.groups: W[v.index, g.group] = g.weight
    V, F = sb.arrays(o.data); n = len(V); X = np.zeros((n, G), np.float32)
    PA = np.array([p[:] for p in P])
    for i in range(n):
        h, _, t, _ = bv.find_nearest(Vector(V[i])); a, b, c = T[t]; A, B, C = PA[a], PA[b], PA[c]; h = np.array(h)
        v0, v1, v2 = B - A, C - A, h - A; d00, d01, d11, d20, d21 = v0 @ v0, v0 @ v1, v1 @ v1, v2 @ v0, v2 @ v1; q = d00 * d11 - d01 * d01
        if abs(q) < 1e-20: X[i] = W[a]; continue
        y = (d11 * d20 - d01 * d21) / q; z = (d00 * d21 - d01 * d20) / q; X[i] = W[a] * max(1 - y - z, 0) + W[b] * max(y, 0) + W[c] * max(z, 0)
    E = sb.edges_of(F); hand = [g.index for g in src.vertex_groups if any(k in g.name for k in ('thumb', 'index', 'middle', 'ring', 'pinky', 'hand'))]
    Y = sb.smoother(E, n)(X, 6, .5); hw = X[:, hand].sum(1)[:, None]; X = X * hw + Y * (1 - hw)      # softer joints, exact fingers
    k = 8; cut = np.sort(X, 1)[:, -k][:, None]; X = np.where((X >= cut) & (X > .004), X, 0); X /= X.sum(1, keepdims=True)
    o.vertex_groups.clear()
    for g in src.vertex_groups:
        vg = o.vertex_groups.new(name=g.name); col = X[:, g.index]
        for i in np.where(col > 0)[0]: vg.add([int(i)], float(col[i]), 'REPLACE')
    for m in list(o.modifiers): o.modifiers.remove(m)
    mw = o.matrix_world.copy(); o.parent = arm; o.matrix_world = mw; a = o.modifiers.new('Armature', 'ARMATURE'); a.object = arm
    return o

def chrome_uv(o):
    """Chrome has no pattern, it only needs clean UVs: projected from the front, 20 cm per tile. Nebula keeps its along-the-line UVs."""
    me = o.data; uv = me.uv_layers[0].data
    for p in me.polygons:
        if p.material_index == 1:
            side = abs(p.normal.x) > abs(p.normal.y)
            for l in p.loop_indices: c = me.vertices[me.loops[l].vertex_index].co; uv[l].uv = ((c.y if side else c.x) * 5, c.z * 5)

def poke(o):
    """How many points of Quinn's covered skin stick out of the suit, in the current pose, and by how much (mm)."""
    dg = bpy.context.evaluated_depsgraph_get(); q = bpy.data.objects['SKM_Quinn_LOD0']; qe = q.evaluated_get(dg); oe = o.evaluated_get(dg); qm = qe.to_mesh(); om = oe.to_mesh()
    bv = BVHTree.FromPolygons([oe.matrix_world @ v.co for v in om.vertices], [p.vertices[:] for p in om.polygons]); rest = q.data.vertices; M = q.matrix_world; bad = []; n = 0
    for i in range(0, len(rest), 2):
        if (M @ rest[i].co).z > 1.47: continue
        n += 1; p = qe.matrix_world @ qm.vertices[i].co; h, nn, _, d = bv.find_nearest(p)
        if (p - h).dot(nn) > .0003: bad.append((round(d * 1000, 1), [round(c, 3) for c in M @ rest[i].co]))
    qe.to_mesh_clear(); oe.to_mesh_clear(); bad.sort(reverse=True); return n, len(bad), bad[:12]

def fbx(o, path):
    bpy.ops.object.select_all(action='DESELECT')
    for n in ('SKM_Quinn', 'root', o.name): x = bpy.data.objects[n]; x.hide_set(False); x.select_set(True)
    bpy.context.view_layer.objects.active = bpy.data.objects['root']
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'EMPTY', 'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', use_tspace=False, use_armature_deform_only=False, path_mode='STRIP')
