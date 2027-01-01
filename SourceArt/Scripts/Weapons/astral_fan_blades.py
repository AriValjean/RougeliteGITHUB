"""Weapons: the three blades the Deadeye's war fan throws (SM_AstralFanBlades). Each looks like one rib of the fan: a slim nebula leaf in a chrome frame with a chrome spine.
Run: blender -b --factory-startup --python SourceArt/Scripts/Weapons/astral_fan_blades.py -- out=<folder>     (saves .blend and .fbx)
Centimeters, flies along +X, up +Z, origin in the middle blade. Two materials like every weapon: M_Nebula and M_Chrome."""
import bpy, bmesh, math, os, sys
from mathutils import Vector, Matrix
NAME = 'SM_AstralFanBlades'; NEB, CHR = 0, 1
OUTLINE = [(-14, .5), (-10, 2.2), (-4, 3.5), (3, 3.9), (10, 3.2), (16, 1.9), (20, .9), (24, 0)]      # half the leaf: (along, half width)
bpy.ops.wm.read_factory_settings(use_empty=True); bm = bmesh.new()


def face(vs, mat):
    f = bm.faces.new(vs); f.material_index = mat; f.smooth = mat == CHR
def curve(pts, n=6):
    out = []; P = [pts[0]] + pts + [pts[-1]]
    for i in range(1, len(P) - 2):
        a, b, c, d = P[i - 1:i + 3]
        for k in range(n): t = k / n; out.append(tuple(.5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t ** 3) for j in (0, 1)))
    return out + [pts[-1]]
def rod(path, radius, M, n=8, flat=1.):
    rings = []; N = len(path)
    for i, p in enumerate(path):
        t = (path[min(i + 1, N - 1)] - path[max(i - 1, 0)]).normalized(); z = Vector((0, 0, 1)); w = t.cross(z).normalized(); r = radius(i / (N - 1))
        rings.append([bm.verts.new(M @ (p + w * math.cos(2 * math.pi * k / n) * r + z * math.sin(2 * math.pi * k / n) * r * flat)) for k in range(n)])
    for a, b in zip(rings, rings[1:]):
        for k in range(n): face((a[k], b[k], b[(k + 1) % n], a[(k + 1) % n]), CHR)
    face(rings[0], CHR); face(rings[-1][::-1], CHR)
def blade(M):
    C = curve(OUTLINE); T = .55
    for up in (1, -1):      # the leaf: a thin roof on both sides, sharp at the edge
        mid = [bm.verts.new(M @ Vector((x, 0, up * T * min(1, w / 1.6)))) for x, w in C]
        for side in (1, -1):
            edge = [bm.verts.new(M @ Vector((x, side * w, 0))) for x, w in C]
            for i in range(len(C) - 1):
                q = [mid[i], edge[i], edge[i + 1], mid[i + 1]] if C[i + 1][1] > 0 else [mid[i], edge[i], mid[i + 1]]
                face(q if up * side < 0 else q[::-1], NEB)
    for side in (1, -1): rod([Vector((x, side * w, 0)) for x, w in C], lambda u: .10 + .26 * math.sin(math.pi * min(1, u * 1.05)) ** .6, M, 8, .8)
    rod([Vector((x, 0, 0)) for x in (-19, -16, -12, -4, 6, 14, 20, 27)], lambda u: [.25, .8, .62, .5, .46, .5, .55, .04][min(7, round(u * 7))], M, 10, 1.25)
    for x, r in ((-13.2, 1.05), (-16.4, .95)): rod([Vector((x - .45, 0, 0)), Vector((x - .2, 0, 0)), Vector((x + .2, 0, 0)), Vector((x + .45, 0, 0))], lambda u, r=r: r * (.75 if u in (0, 1) else 1), M, 12)


for a, back in ((0, 0), (11, -5), (-11, -5)): blade(Matrix.Rotation(math.radians(a), 4, 'Z') @ Matrix.Translation(Vector((back, 0, 0))) if not a else Matrix.Translation(Vector((-26, 0, 0))) @ Matrix.Rotation(math.radians(a), 4, 'Z') @ Matrix.Translation(Vector((24, 0, 0))))
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.0005); me = bpy.data.meshes.new(NAME); bm.normal_update(); bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
uv = bm.loops.layers.uv.new('UVMap')
for f in bm.faces:
    for l in f.loops: l[uv].uv = (l.vert.co.x / 60 + .5, l.vert.co.y / 60 + .5)
bm.to_mesh(me); o = bpy.data.objects.new(NAME, me); bpy.context.scene.collection.objects.link(o)
for n in ('M_Nebula', 'M_Chrome'): me.materials.append(bpy.data.materials.new(n))
print('BLADES', len(me.polygons), 'faces', [round(x, 1) for x in o.dimensions])
out = next((a[4:] for a in sys.argv if a.startswith('out=')), None)
if out:
    sc = bpy.context.scene; sc.unit_settings.system = 'METRIC'; sc.unit_settings.scale_length = .01
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, NAME + '.blend')); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=os.path.join(out, NAME + '.fbx'), use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', bake_anim=False)
