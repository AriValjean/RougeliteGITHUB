"""Weapons: the Dark Knight's chain dart (SM_AstralChainDart), thrown by the Reaping Chain. From the user's reference (SourceArt/Weapons/References/AstralChainDart_Reference.png), without the rope and tassels.
Run: blender -b --factory-startup --python astral_chain_dart.py -- [export] [render] [out=<folder>]
Two materials like every weapon: M_Nebula (blade, star centers) and M_Chrome (the rest). Centimeters, blade toward +X, flat side toward Y, pivot where the blade meets the collar.
The chain itself is an effect that ends at the pivot, so it runs into the ring at the back."""
import bpy, bmesh, sys, os, math
from mathutils import Vector, Matrix
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
OUT = next((a[4:] for a in ARGS if a.startswith('out=')), os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Weapons'))
NAME = 'SM_AstralChainDart'
NEB, CHR = 0, 1
bpy.ops.wm.read_factory_settings(use_empty=True)
bm = bmesh.new()


def face(vs, mat, smooth=False):
    try: f = bm.faces.new(vs)
    except ValueError: return
    f.material_index = mat; f.smooth = smooth


def loft(rings, mat, close=True, smooth=False, caps=True):
    R = [[bm.verts.new(p) for p in r] for r in rings]; n = len(R[0])
    for a, b in zip(R, R[1:]):
        for i in range(n if close else n - 1): face((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]), mat, smooth)
    if caps: face(R[0][::-1], mat); face(R[-1], mat)


def lathe(prof, mat, n=40):
    loft([[Vector((x, r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n))) for i in range(n)] for x, r in prof], mat, smooth=True)


def tube(path, r, mat, n=10, up=Vector((0, 1, 0))):
    """Closed tube along a loop of points."""
    N = len(path); rings = []
    for i, p in enumerate(path):
        t = (path[(i + 1) % N] - path[i - 1]).normalized(); s = up if abs(t.dot(up)) < .1 else (up - t * up.dot(t)).normalized(); b = t.cross(s)
        rings.append([bm.verts.new(p + (s * math.cos(2 * math.pi * k / n) + b * math.sin(2 * math.pi * k / n)) * r) for k in range(n)])
    for i in range(N):
        a, c = rings[i], rings[(i + 1) % N]
        for k in range(n): face((a[k], a[(k + 1) % n], c[(k + 1) % n], c[k]), mat, True)


# ---------------------------------------------------------------- blade: a kite with a raised rim, a sunken window and a ridge down the middle
def curve(t0, t1, n, f): return [f(t0 + (t1 - t0) * i / n) for i in range(n + 1)]
TIP, WIDE, W, ROOT, RW = 37., 9.5, 7.6, -2., 2.7
def outline(s):
    """Half outline from the root to the tip, s = 1 outer edge, smaller = further in."""
    k = 1 - s; w = W - k * 9.; tip = TIP - k * 60; x1 = WIDE + k * 2; r0 = ROOT + k * 14; rw = max(.2, RW - k * 7)
    back = []
    for i in range(9):                                     # hollow curve from the collar out to the shoulder
        u = i / 8; back.append((r0 + (x1 - r0) * u, rw + (w - rw) * u ** 2.1))
    return back + [(x1 + (tip - x1) * u, w * (1 - u)) for u in (.2, .4, .6, .8, 1.)]
def half(o): return o
L = [(1., .0), (.87, 1.7), (.80, 1.95), (.745, 1.0), (.735, .75)]     # rim: edge, bevel, top of the rim, then down into the window
prof = [(outline(s), y) for s, y in L]
for sy in (1, -1):
    for sz in (1, -1):
        rows = [[bm.verts.new((x, sy * y, sz * z)) for x, z in o] for o, y in prof]
        o = prof[-1][0]; x0, x1 = o[0][0], o[-1][0]
        def ridge(x): u = (x - x0) / (x1 - x0); return .7 + 1.35 * math.sin(math.pi * min(1, u * 1.35 if u < .37 else .5 + (u - .37) / 1.26)) ** .8
        rows.append([bm.verts.new((x, sy * (ridge(x) if 0 < i < len(o) - 1 else .7), 0)) for i, (x, z) in enumerate(o)])
        for k, (a, b) in enumerate(zip(rows, rows[1:])):          # the step down into the window is a thin chrome frame
            for i in range(len(a) - 1):
                q = (a[i], a[i + 1], b[i + 1], b[i]); face(q if sy * sz > 0 else q[::-1], CHR if k == 2 else NEB)
        # close the root (inside the collar)
        q = [r[0] for r in rows]; face(q if sy * sz < 0 else q[::-1], NEB)
# ---------------------------------------------------------------- collar
lathe([(-14.6, 1.5), (-14.3, 2.0), (-13.2, 2.1), (-12.9, 2.75), (-12.1, 2.95), (-11.3, 2.75), (-11.0, 2.2), (-8.6, 2.35), (-7.4, 2.7), (-7.1, 3.3), (-6.2, 3.55), (-5.3, 3.3), (-5.0, 2.9), (-3.2, 3.1), (-1.2, 3.35), (-.6, 3.0), (-.9, 1.6)], CHR)
# crown: four pointed leaves that hold the blade, two on the flats, two along the edges
def leaf(ang, length, w, lift):
    A = Matrix.Rotation(ang, 3, 'X'); rows = []; M = 14
    for j in range(M + 1):
        u = j / M; x = -4.2 + (length + 4.2) * u; hw = max(.03, w * (.62 + .38 * math.sin(min(1, u / .42) * math.pi / 2)) * (1 - max(0, (u - .42) / .58) ** 1.35)); r = 3.1 + lift * math.sin(u * 2.4) - 1.0 * max(0, u - .45) ** 1.5
        rows.append([A @ Vector((x, r - 1., -hw * .9)), A @ Vector((x, r - .1, -hw)), A @ Vector((x, r + .7 * (1 - .75 * u), 0)), A @ Vector((x, r - .1, hw)), A @ Vector((x, r - 1., hw * .9))])
    loft(rows, CHR)
for a, l, w, h in ((0, 8.6, 2.5, .25), (math.pi, 8.6, 2.5, .25), (math.pi / 2, 6.4, 1.25, 1.5), (-math.pi / 2, 6.4, 1.25, 1.5)): leaf(a, l, w, h)
# ---------------------------------------------------------------- the starseed star on both flats: chrome, with a smaller nebula star in the middle (as in the reference)
LEN = [1., .73, .81, .73] * 2                              # along the weapon, diagonal, across, diagonal
def star(cx, y, R, h, mat, sy):
    pts = []
    for i in range(16):
        a = math.pi * i / 8; r = R * (LEN[(i // 2) % 8] if i % 2 == 0 else .30); pts.append(Vector((cx + math.cos(a) * r, sy * y, math.sin(a) * r)))
    base = [bm.verts.new(p) for p in pts]; low = [bm.verts.new(p - Vector((0, sy * .9, 0))) for p in pts]; top = bm.verts.new((cx, sy * (y + h), 0))
    for i in range(16):
        j = (i + 1) % 16
        for q in ((base[i], base[j], top), (base[j], base[i], low[i], low[j])): face(q if sy < 0 else q[::-1], mat)
    face(low if sy > 0 else low[::-1], mat)
for sy in (1, -1):
    star(-4.4, 3.75, 6.6, 1.5, CHR, sy); star(-4.4, 4.55, 3.5, 1.25, NEB, sy)
# ---------------------------------------------------------------- ring and the first two links of the chain
lathe([(-16.6, .5), (-16.4, .95), (-15.2, 1.0), (-14.4, 1.3)], CHR, 20)
ring = Vector((-18.6, 0, 0)); tube([ring + Vector((math.cos(a) * 2.6, 0, math.sin(a) * 2.6)) for a in [2 * math.pi * i / 40 for i in range(40)]], .52, CHR, 12)
def link(cx, vertical):
    L2, R2 = 1.35, 1.15; pts = []
    for i in range(13): a = -math.pi / 2 + math.pi * i / 12; pts.append((L2 + math.cos(a) * R2, math.sin(a) * R2))
    for i in range(13): a = math.pi / 2 + math.pi * i / 12; pts.append((-L2 + math.cos(a) * R2, math.sin(a) * R2))
    tube([Vector((cx + x, 0 if vertical else z, z if vertical else 0)) for x, z in pts], .42, CHR, 10, Vector((0, 1, 0)) if vertical else Vector((0, 0, 1)))
link(-22.6, False); link(-26.4, True)

bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.004); bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=.004); bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
me = bpy.data.meshes.new(NAME); bm.to_mesh(me); ob = bpy.data.objects.new(NAME, me); bpy.context.scene.collection.objects.link(ob)
for n in ('M_Nebula', 'M_Chrome'): me.materials.append(bpy.data.materials.new(n))
bpy.context.view_layer.objects.active = ob; ob.select_set(True)
for p in me.polygons: p.use_smooth = True
me.set_sharp_from_angle(angle=math.radians(24))
b = ob.modifiers.new('b', 'BEVEL'); b.width = .09; b.segments = 2; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(28); b.harden_normals = True
t = ob.modifiers.new('t', 'TRIANGULATE'); t.keep_custom_normals = True
bpy.ops.object.modifier_apply(modifier='b'); bpy.ops.object.modifier_apply(modifier='t')
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=.004); bpy.ops.object.mode_set(mode='OBJECT')
# needle-thin triangles give Unreal's "nearly zero tangents" warning: merge their short edge, or flip the long one
def needles(b):
    b.faces.ensure_lookup_table(); return [f for f in b.faces if min(l.calc_angle() for l in f.loops) < .012]
bm = bmesh.new(); bm.from_mesh(me)
for _ in range(12):
    N_ = needles(bm)
    if not N_: break
    es = {min(f.edges, key=lambda e: e.calc_length()) for f in N_}; es = [e for e in es if e.calc_length() < .13]
    if es: bmesh.ops.collapse(bm, edges=es, uvs=True)
    N_ = needles(bm); fl = {max(f.edges, key=lambda e: e.calc_length()) for f in N_}
    fl = [e for e in fl if len(e.link_faces) == 2 and e.link_faces[0].material_index == e.link_faces[1].material_index]
    if fl: bmesh.ops.rotate_edges(bm, edges=fl)
    bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=.002); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
bmesh.ops.delete(bm, geom=[e for e in bm.edges if not e.link_faces], context='EDGES'); bmesh.ops.delete(bm, geom=[q for q in bm.verts if not q.link_faces], context='VERTS')
print('== needles left', len(needles(bm))); bm.to_mesh(me)
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=.004); bpy.ops.object.mode_set(mode='OBJECT')      # unwrap again: squashed UVs give the same warning
for p in me.polygons: p.use_smooth = True
wn = ob.modifiers.new('w', 'WEIGHTED_NORMAL'); wn.weight = 100; wn.thresh = .01; bpy.ops.object.modifier_apply(modifier='w')      # big faces stay flat and crisp, only the bevels round off
v = [p.co for p in me.vertices]; print('== %s: %d triangles, x %.1f to %.1f, width %.1f, thickness %.1f cm' % (NAME, len(me.polygons), min(p.x for p in v), max(p.x for p in v), max(p.z for p in v) * 2, max(p.y for p in v) * 2))
small = [p for p in me.polygons if p.area < 1e-4]; print('== tiny triangles', len(small), 'loose edges', sum(1 for e in me.edges if e.is_loose))
for n, x in (('HiltSocket', -16.), ('BladeTipSocket', TIP), ('Muzzle', TIP)):
    e = bpy.data.objects.new('SOCKET_' + n, None); e.location = (x, 0, 0); e.parent = ob; bpy.context.scene.collection.objects.link(e)

if 'export' in ARGS:
    sc = bpy.context.scene; sc.unit_settings.system = 'METRIC'; sc.unit_settings.scale_length = .01
    for o in bpy.data.objects: o.select_set(True)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, NAME + '.blend'))
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, NAME + '.fbx'), use_selection=True, object_types={'MESH', 'EMPTY'}, axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False, bake_anim=False)

if 'render' in ARGS:
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.samples = 48; sc.cycles.use_denoising = True; sc.view_settings.view_transform = 'AgX'
    def nodes(m): m.use_nodes = True; return m.node_tree
    nt = nodes(me.materials[1]); p = nt.nodes['Principled BSDF']; p.inputs['Base Color'].default_value = (.72, .73, .78, 1); p.inputs['Metallic'].default_value = 1; p.inputs['Roughness'].default_value = .16
    nt = nodes(me.materials[0]); p = nt.nodes['Principled BSDF']; N = nt.nodes.new; tc = N('ShaderNodeTexCoord'); no = N('ShaderNodeTexNoise'); no.inputs['Scale'].default_value = .16; no.inputs['Detail'].default_value = 9; no.inputs['Distortion'].default_value = 1.6
    cr = N('ShaderNodeValToRGB'); E = cr.color_ramp.elements; E[0].position = .34; E[0].color = (.012, .003, .035, 1); E[1].position = .74; E[1].color = (.62, .3, 1., 1)
    for q, c in ((.48, (.07, .012, .2, 1)), (.6, (.24, .05, .62, 1))): e = E.new(q); e.color = c
    vo = N('ShaderNodeTexVoronoi'); vo.inputs['Scale'].default_value = .55; st = N('ShaderNodeValToRGB'); st.color_ramp.elements[0].color = (1, .9, 1, 1); st.color_ramp.elements[0].position = .03; st.color_ramp.elements[1].position = .09; st.color_ramp.elements[1].color = (0, 0, 0, 1)
    ad = N('ShaderNodeMix'); ad.data_type = 'RGBA'; ad.blend_type = 'ADD'; ad.inputs[0].default_value = 1
    K = nt.links.new; K(tc.outputs['Object'], no.inputs['Vector']); K(tc.outputs['Object'], vo.inputs['Vector']); K(no.outputs['Fac'], cr.inputs[0]); K(vo.outputs['Distance'], st.inputs[0]); K(cr.outputs[0], ad.inputs[6]); K(st.outputs[0], ad.inputs[7]); K(ad.outputs[2], p.inputs['Base Color']); K(ad.outputs[2], p.inputs['Emission Color'])
    p.inputs['Emission Strength'].default_value = .4; p.inputs['Roughness'].default_value = .2; p.inputs['Coat Weight'].default_value = .5
    w = sc.world = bpy.data.worlds.new('w'); w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.035, .035, .06, 1)
    def area(loc, size, en, col):
        l = bpy.data.objects.new('l', bpy.data.lights.new('l', 'AREA')); l.data.size = size; l.data.energy = en; l.data.color = col; l.location = loc; l.rotation_euler = (Vector((5, 0, 0)) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(l)
    area((-30, -70, 60), 40, 90000, (1, .97, 1)); area((20, -80, -60), 40, 40000, (.9, .85, 1)); area((60, -50, -30), 30, 30000, (.8, .6, 1)); area((10, 60, 50), 60, 60000, (.7, .6, 1)); area((-60, -30, -40), 30, 25000, (.9, .9, 1))
    cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.type = 'ORTHO'; cam.data.clip_end = 1000
    for i, (d, sc_, wd, ht, to) in enumerate((((0, -100, 0), 72, 1500, 520, (4, 0, 0)), ((45, -75, 45), 62, 900, 620, (4, 0, 0)), ((-70, -55, 40), 52, 900, 620, (-2, 0, 0)), ((0, 0, 100), 72, 1500, 300, (4, 0, 0)))):
        cam.location = Vector(to) + Vector(d); cam.rotation_euler = (-Vector(d)).to_track_quat('-Z', 'Y').to_euler() if i != 3 else (0, 0, 0); cam.data.ortho_scale = sc_
        sc.render.resolution_x, sc.render.resolution_y = wd, ht; sc.render.filepath = os.path.join(OUT, 'r%d.png' % i); bpy.ops.render.render(write_still=True)
