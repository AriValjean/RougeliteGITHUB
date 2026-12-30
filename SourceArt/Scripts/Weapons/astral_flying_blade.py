"""Weapons: the Warrior's flying blade (SM_AstralFlyingBlade), three of them hover behind her shoulders. From the user's picture (2026-12-28): split blade with two eye-shaped openings, crescent guard with a star.
Run: blender -b --factory-startup --python SourceArt/Scripts/Weapons/astral_flying_blade.py -- out=<folder>     (needs shapely in Blender's Python: pip install shapely)
All shapes are half outlines (across, along) in the picture's pixels, 0 = the star, mirrored left and right; S = cm per pixel. Points along +X, flat side up (+Z), origin in the middle of its length.
Two materials like every weapon: M_Nebula (the picture's purple guard too: one nebula per weapon) and M_Chrome."""
import bpy, bmesh, math, os, sys
from mathutils import Vector
from shapely.geometry import Polygon
from shapely.ops import unary_union
NAME = 'SM_AstralFlyingBlade'; S = .085; MID = 235; NEB, CHR = 0, 1
OUT = [(37, 27), (58, 36), (68, 40), (82, 32), (100, 25), (118, 23), (140, 26), (165, 35), (182, 45), (184, 45), (210, 43.5), (240, 42), (270, 40), (300, 37), (330, 34.5), (360, 32), (400, 28.5), (440, 25), (480, 22), (520, 18.5), (560, 15), (600, 10), (640, 0)]
INN = [(37, 11), (80, 9), (95, 8), (130, 5.5), (158, 4.5), (166, 8), (180, 13.5), (200, 18), (215, 19), (232, 17), (250, 10.5), (262, 3.6), (282, 3.6), (292, 8), (305, 10), (317, 8), (331, 0), (640, 0)]
ARM = [(0, 16), (33, 13), (50, 12), (70, 12), (86, 15), (96, 21), (103, 31), (106, 16), (106, 2), (101, -11), (89, -27), (86, -17), (79, -10), (65, -8), (45, -8), (30, -12), (0, -14)]
HORN = [(0, 28), (20, 31), (33, 33), (46, 39), (54, 52), (55.5, 68), (50, 89), (60, 77), (67, 60), (69.5, 46), (68, 31), (60, 36), (52, 31), (47, 22), (45, 12), (0, 6)]
GEM = [(0, 94), (6, 77), (17, 58), (13, 49), (14, 30), (22, 8), (0, 0)]
TAIL = [(0, -96), (7, -76), (10, -66), (18, -70), (21.5, -63), (15, -58), (14, -47), (20, -36), (31, -27), (37, -19), (32, -8), (0, 0)]
SPIKE = [(27, -13), (40, -18), (59, -47), (31, -30), (24, -22)]
STAR = [(0, 56), (6.5, 9), (12, 15), (24, 24), (15, 10), (9.5, 6), (47, 1), (9.5, -5), (15, -10), (24, -23), (12, -15), (6.5, -9), (0, -70)]


bpy.ops.wm.read_factory_settings(use_empty=True); bm = bmesh.new(); at = lambda x, z, y: Vector(((z - MID) * S, x * S, y))
def look(T, z):
    for (a, u), (b, v) in zip(T, T[1:]):
        if z <= b: return u + (v - u) * (max(z, a) - a) / (b - a)
    return T[-1][1]
def quad(vs, mat, smooth=False):
    vs = [v for i, v in enumerate(vs) if v not in vs[:i]]
    if len(vs) > 2:
        try: f = bm.faces.new(vs); f.material_index = mat; f.smooth = smooth
        except ValueError: pass
# --- the blade: rings along it, each side by itself. Chrome along every edge, nebula between
zs = sorted({z for z, _ in OUT} | {z for z, _ in INN} | {37 + i * 7.2 for i in range(84)}); thick = lambda z: .7 + .45 * min(1, max(0, (z - 70) / 110)) if z < 330 else 1.15 - .85 * ((z - 330) / 310) ** 1.1
for side in (1, -1):
    for up in (1, -1):
        rings = []
        for z in zs:
            o, i, T = look(OUT, z), look(INN, z), thick(z); w = o - i; r = min(3.4, w * .3); cut = min(1, i / 5)
            pts = [(o, 0), (o - r, .52 * T), (o - w * .5, T * (.95 - .1 * cut)), (i + r * cut, T * (1 - .15 * cut)), (i, T * (1 - .55 * cut))]
            if z >= 640: v = bm.verts.new(at(0, z, 0)); rings.append(([v] * 5, i)); continue
            rings.append(([bm.verts.new(at(side * x, z, up * y)) for x, y in pts], i))
        for (a, i0), (b, i1) in zip(rings, rings[1:]):
            for k in range(4): quad([a[k], a[k + 1], b[k + 1], b[k]], CHR if k == 0 or (k == 3 and i0 + i1 > .5) else NEB)
            if i0 + i1 > .1:      # the wall of the openings
                p, q = [bm.verts.new(Vector((v.co.x, v.co.y, 0))) for v in (a[4], b[4])]; quad([a[4], b[4], q, p], CHR)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.002); bm.normal_update()
for f in bm.faces:      # face outward by hand: the halves meet at the ridge, where Blender's own recalculation turns some inside out
    c = f.calc_center_median(); flat = abs(f.normal.z) > .02
    if (f.normal.z * c.z < 0) if flat else (f.normal.y * c.y > 0): f.normal_flip()
blade = set(bm.faces)
# --- the guard: flat shapes with rounded edges
full = lambda H: Polygon(H + [(-x, z) for x, z in H[::-1] if x]).buffer(0)
both = lambda H: unary_union([Polygon(H).buffer(0), Polygon([(-x, z) for x, z in H]).buffer(0)])
parts = [full(GEM), full(TAIL), full(ARM), full(HORN)]; fill = Polygon([(-11, 37), (-5, 150), (0, 157), (5, 150), (11, 37)]); panels, over = [], None
for p in parts:
    q = p.buffer(-4.3, join_style=2)
    if over is not None: q = q.difference(over)
    panels.append(q); over = p if over is None else over.union(p)
panels = unary_union([q.buffer(-.4).buffer(.4) for q in panels]); frame = unary_union(parts + [both(SPIKE)]).difference(panels)
def plate(shape, half, mat, bevel):
    cu = bpy.data.curves.new('c', 'CURVE'); cu.dimensions = '2D'; cu.fill_mode = 'BOTH'; cu.extrude = half - bevel; cu.bevel_depth = bevel; cu.bevel_resolution = 1; cu.offset = -bevel
    for g in getattr(shape, 'geoms', [shape]):
        if g.area < 6: continue
        for ring in [g.exterior] + list(g.interiors):
            c = list(ring.simplify(.25).coords)[:-1]; s = cu.splines.new('POLY'); s.points.add(len(c) - 1); s.use_cyclic_u = True
            for pt, (x, z) in zip(s.points, c): pt.co = ((z - MID) * S, x * S, 0, 1)
    ob = bpy.data.objects.new('c', cu); bpy.context.scene.collection.objects.link(ob); bpy.context.view_layer.update(); me = ob.to_mesh(); old = set(bm.faces); bm.from_mesh(me)
    for f in set(bm.faces) - old: f.material_index = mat; f.smooth = False
    bpy.data.objects.remove(ob)
plate(frame, .68, CHR, .2); plate(panels, .5, NEB, .06); plate(fill, .35, NEB, .05)
# --- the star, both sides: a sharp ridge along every point
ring = STAR + [(-x, z) for x, z in STAR[-2:0:-1]]
star = []; low = []
for up in (1, -1):
    c = bm.verts.new(at(0, 0, up * 1.75)); vs = [bm.verts.new(at(x, z, up * .8)) for x, z in ring]; low.append(vs)
    for a, b in zip(vs, vs[1:] + vs[:1]): star.append(bm.faces.new([c, a, b]))
for k in range(len(ring)): n = (k + 1) % len(ring); star.append(bm.faces.new([low[0][k], low[0][n], low[1][n], low[1][k]]))
for f in star: f.material_index = CHR; f.smooth = False
me = bpy.data.meshes.new(NAME); bmesh.ops.recalc_face_normals(bm, faces=[f for f in bm.faces if f not in blade]); bm.normal_update()
print('INSIDE OUT', sum(f.normal.z * f.calc_center_median().z < -1e-4 for f in blade))
uv = bm.loops.layers.uv.verify()
for f in bm.faces:
    for l in f.loops: l[uv].uv = (l.vert.co.x / 60 + .5, l.vert.co.y / 60 + .5)
bm.to_mesh(me); o = bpy.data.objects.new(NAME, me); bpy.context.scene.collection.objects.link(o)
for n in ('M_Nebula', 'M_Chrome'): me.materials.append(bpy.data.materials.new(n))
print('BLADE', sum(len(p.vertices) - 2 for p in me.polygons), 'triangles', [round(x, 1) for x in o.dimensions])
out = next((a[4:] for a in sys.argv if a.startswith('out=')), None)
if out:
    sc = bpy.context.scene; sc.unit_settings.system = 'METRIC'; sc.unit_settings.scale_length = .01
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, NAME + '.blend')); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=os.path.join(out, NAME + '.fbx'), use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', bake_anim=False)
