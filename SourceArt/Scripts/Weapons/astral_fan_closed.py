"""Weapons: the Deadeye's war fan folded shut (SM_AstralWarFan_Closed), shown while it is holstered. Made from the parts of SM_AstralWarFan_NoHandle.blend.
Run: blender -b --factory-startup --python SourceArt/Scripts/Weapons/astral_fan_closed.py -- [src=<SM_AstralWarFan_NoHandle.blend>] [out=<folder>]
Ribs turned upright and pressed thin, the two guards outside them, the silk as pleats in between, the star on both sides. Same origin (middle of the star), points along +Z.
Centimeters. Two materials like every weapon: M_Nebula and M_Chrome."""
import bpy, bmesh, math, os, sys
from mathutils import Matrix, Vector
NAME = 'SM_AstralWarFan_Closed'
HERE = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(HERE, '..', '..', 'Weapons')
arg = lambda k, d: next((a[len(k) + 1:] for a in sys.argv if a.startswith(k + '=')), d)
CORE = 1.15        # half thickness of the folded silk and ribs
GUARD = .62        # how much of its thickness a guard keeps
# outline of a guard, (height, left, right): out of the circle into a thick neck, no collar (user: "make the thin portion leading up to the circle thicker"); from 30 cm up it is the open fan's guard
OUTLINE = [(5, -3.7, 3.7), (6, -3.3, 3.3), (7.5, -2.95, 2.95), (9.5, -2.6, 2.6), (12, -2.4, 2.4), (15, -2.25, 2.25), (18, -2.12, 2.15), (21, -2.0, 2.08), (24, -1.85, 2.03), (27, -1.65, 2.04), (30, -1.47, 2.16),
    (31.5, -1.46, 2.42), (33, -1.7, 2.85), (34.5, -2.15, 3.45), (35, -2.2, 3.4), (36, -1.76, 3.03), (37, -1.32, 2.7), (38, -1.08, 2.34), (39, -1.11, 1.94), (40, -1.2, 1.52), (41.5, -1.11, .79), (43, -.81, -.05), (44, -.62, -.58)]


bpy.ops.wm.open_mainfile(filepath=arg('src', os.path.join(ART, 'SM_AstralWarFan_NoHandle.blend')))
O = bpy.data.objects; full = O['SM_AstralWarFan_NoHandle']; mats = [s.material for s in full.material_slots]; assert len(mats) == 2
bm = bmesh.new(); bm.from_mesh(full.data); uvn = bm.loops.layers.uv.active.name
# split into loose parts and move each one
bm.verts.ensure_lookup_table(); seen = set(); parts = []
for v in bm.verts:
    if v in seen: continue
    st = [v]; seen.add(v); c = []
    while st:
        a = st.pop(); c.append(a)
        for e in a.link_edges:
            b = e.other_vert(a)
            if b not in seen: seen.add(b); st.append(b)
    parts.append(c)
rot = lambda a: Matrix.Rotation(math.radians(a), 4, 'Y'); G = CORE + 1.19 * GUARD - .05; dead = []
for c in parts:
    cen = sum((v.co for v in c), Vector()) / len(c); r = math.hypot(cen.x, cen.z); a = math.degrees(math.atan2(cen.x, cen.z)); n = len(c)
    if n > 1500: dead += c; continue                                  # the open silk
    if r < 1:                                                         # hub, disc, star
        s = 1.32 if max(abs(v.co.y) for v in c) > 2 else 1.75
        for v in c: v.co.y *= s
    elif n == 10:                                                     # little pins on the hub
        for v in c: v.co.y *= 1.7
    elif abs(a) > 70:                                                 # guard with its gems
        side = 1 if a > 0 else -1; base = 77.6 * side
        for v in c: v.co = rot(-base) @ v.co; v.co.y = v.co.y * .95 + side * G      # guard and its little star
        if n > 1000 or r < 25: dead += c                              # the guard is made new below, the collar's little frame goes
    else:                                                             # ribs, spread through the thickness
        k = round((a + 63) / 14)
        for v in c: v.co = rot(-(k * 14 - 63)) @ v.co; v.co.y = v.co.y * .11 + (k - 4.5) / 4.5 * (CORE - .1); v.co.x *= 1 + 2.1 * min(1, max(0, (17 - v.co.z) / 3))
bmesh.ops.delete(bm, geom=dead, context='VERTS')
# the guards: a flat bar with wide bevels, 12 points around
for side in (1, -1):
    rs = []; m = side      # the two guards mirror each other, like on the open fan
    for z, l, r in OUTLINE:
        c, w = (l + r) / 2, (r - l) / 2; t = 1.07 * GUARD * min(1, .35 + w / 1.4)
        rs.append([bm.verts.new((m * (c + x * w), side * G + y * t, z)) for x, y in ((1, 0), (.94, .38), (.62, .9), (0, 1), (-.62, .9), (-.94, .38), (-1, 0), (-.94, -.38), (-.62, -.9), (0, -1), (.62, -.9), (.94, -.38))])
    F_ = [f for a, b in zip(rs, rs[1:]) for f in [bm.faces.new((a[i], a[(i + 1) % 12], b[(i + 1) % 12], b[i])) for i in range(12)]] + [bm.faces.new(rs[0]), bm.faces.new(rs[-1])]
    for f in F_: f.material_index = 1; f.smooth = False
    bmesh.ops.recalc_face_normals(bm, faces=F_)
# the folded silk: a block with a zigzag along both edges
uv = bm.loops.layers.uv.active; F = 11; Z = [(15.5, 1.7), (18.5, 2.3), (21, 2.6), (27, 2.75), (33, 2.8), (37, 2.7), (39, 2.35), (39.9, 1.9)]
def ring(z, w):
    R = []
    for s in (1, -1):
        L = [(s * (w if i % 2 == 0 else w - .42), -CORE + 2 * CORE * i / (2 * F)) for i in range(2 * F + 1)]; R += L if s > 0 else L[::-1]
    return [bm.verts.new((x, y, z)) for x, y in R]
rs = [ring(*q) for q in Z]
def quad(vs):
    f = bm.faces.new(vs); f.material_index = 0; f.smooth = False
    for l in f.loops: l[uv].uv = ((l.vert.co.x + l.vert.co.y * 2.2) / 60 + .5, l.vert.co.z / 60)
new = []
for a, b in zip(rs, rs[1:]):
    for i in range(len(a)): j = (i + 1) % len(a); quad((a[i], a[j], b[j], b[i]))
H = 2 * F + 1
for R, top in ((rs[0], False), (rs[-1], True)):
    for i in range(H - 1):
        q = (R[i], R[i + 1], R[2 * H - 2 - i], R[2 * H - 1 - i]); quad(q if top else q[::-1])
bm.normal_update(); me = bpy.data.meshes.new(NAME); 
silk = [f for f in bm.faces if any(v in set(sum(rs, [])) for v in f.verts)]; bmesh.ops.recalc_face_normals(bm, faces=silk)
bm.to_mesh(me)
for m in mats: me.materials.append(m)
for o in list(O): bpy.data.objects.remove(o)
o = O.new(NAME, me); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.update()
print('CLOSED', sum(len(p.vertices) - 2 for p in me.polygons), 'triangles', [round(x, 1) for x in o.dimensions], [m.name for m in mats])
out = arg('out', None)
if out:
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, NAME + '.blend')); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=os.path.join(out, NAME + '.fbx'), use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', bake_anim=False)
