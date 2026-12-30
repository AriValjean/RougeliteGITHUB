"""Posed upper-body animations for the player skeleton (SKM_Quinn): shots and put-aways. One file per set of poses, picked with poses=:
  monk_palms (default)    the Monk's palm shots. Reference: Risk of Rain 2's Seeker
  daredevil_pistols       the Daredevil's pistol shots, left and right. Reference: Risk of Rain 2's Commando
  daredevil_holsters      the Daredevil's two put-aways
  paladin_holster         the Paladin's hammer put-away
  paladin_radiant         the Paladin's Radiant Strike cast, left hand
  darkknight_chain        the Dark Knight's chain throw and yank, with legs (legs=1)

Run: blender -b --factory-startup --python SourceArt/Scripts/Animations/palm_anim.py -- <clip|all> [poses=<file>] [sheet] [export] [out=<folder>]
Needs Saved/SKM_Quinn.FBX (Content Browser: Asset Actions > Export). Uses the rig class in hammer_anim.py (same folder). What the pose keys mean is explained in monk_palms.py.
Only spine_01 and up is used in game (UpperBody slot), so the legs here just stand still. Units: cm and degrees, she faces forward = 0, left = +, up = +.
"""
import bpy, sys, os, math, importlib
import numpy as np
from mathutils import Matrix, Vector, Quaternion
HERE = os.path.dirname(os.path.abspath(__file__))
exec(open(os.path.join(HERE, 'hammer_anim.py')).read().split('def report(')[0])
FPS = 60
NUM = dict(syaw=0, spit=0, srol=0, hyaw=0, hpit=0, pz=-3, pyaw=0)
# Only used with legs=1 (a full-body stance): hips forward / tilt, and per foot where it stands (x left, y forward, z up, yaw, p = heel lift). The hands then move with the hips.
NUM.update(legs=0, py=0, px=0, ppit=0, lfx=11, lfy=0, lfz=0, lfyaw=8, lfp=0, rfx=-11, rfy=0, rfz=0, rfyaw=-12, rfp=0)
# ext > 0: the arm reaches from the shoulder in direction (az, el), ext of its full length, instead of to a spot around the hips.
# auto=1: the hands follow the forearms with a straight wrist, tw = turned palm (+ = palm up), wb = wrist bent. turn = whole body turned left (a spin), wx / wy = body moved over the floor; the feet don't move with these.
NUM.update(lel=0, rel=0, lext=0, rext=0, auto=0, turn=0, wx=0, wy=0, ltw=0, rtw=0, lwb=0, rwb=0)
for s in 'lr': NUM.update({s + 'az': 0, s + 'r': 40, s + 'h': 110, s + 'curl': .2})
DIR = [s + k for s in 'lr' for k in ('f', 'p', 'e')]      # each hand: finger direction, palm direction, elbow direction


def poses_at(keys):
    ch = {}
    for t, p in keys:
        for k, v in p.items():
            assert k in NUM or k in DIR, k
            ch.setdefault(k, []).append((t, v))
    def at(t):
        o = dict(NUM)
        for k, pts in ch.items():
            ts = [q for q, _ in pts]
            if k in NUM: o[k] = pchip(ts, [v for _, v in pts], t)
            else: vv = [cs(*v) for _, v in pts]; o[k] = Vector([pchip(ts, [v[i] for v in vv], t) for i in range(3)]).normalized()
        return o
    return at


def legs(rig, c, R, P, put, info):
    P0 = rig.P0
    if c['turn'] or c['wx'] or c['wy']:
        T = RZ(c['turn']); mid = Vector((0, P0['pelvis'].y, 0)); go = Vector((c['wx'], -c['wy'], 0))
        for b in P: P[b] = T @ (P[b] - mid) + mid + go; R[b] = T @ R[b]
    for s in 'rl':
        th, ca, fo, ba = ('%s_%s' % (x, s) for x in ('thigh', 'calf', 'foot', 'ball')); put(th); S = P[th]; yaw = c[s + 'fyaw']
        Fr = RZ(yaw) @ RX(c[s + 'fp']); off = P0[ba] - P0[fo]; W = Vector((c[s + 'fx'], -c[s + 'fy'] + off.y, P0[ba].z + c[s + 'fz'])) - Fr @ off      # the heel lifts around the ball
        a, b = (P0[ca] - P0[th]).length, (P0[fo] - P0[ca]).length; v = W - S; dist = v.length; dd = min(dist, (a + b) * .998); v.normalize(); info['leg_' + s] = dist - dd
        fw = RZ(yaw * .8 + (c['pyaw'] + c['turn']) * .2) @ Vector((0, -1, .15)); pv = (fw - v * fw.dot(v)).normalized(); co = (a*a + dd*dd - b*b) / (2*a*dd)
        K = S + v * a * co + pv * a * math.sqrt(max(0, 1 - co*co)); W = S + v * dd; lat = Vector((1, 0, 0)); n = pv.cross(v).normalized()
        put(th, frame(K - S, n) @ frame(P0[ca] - P0[th], lat).transposed()); put(ca, frame(W - K, n) @ frame(P0[fo] - P0[ca], lat).transposed(), K); put(fo, Fr, W); put(ba, RZ(yaw))


def solve(rig, c, info):
    P0, R0, par = rig.P0, rig.R0, rig.par; R, P = {}, {}
    def put(b, rot=None, pos=None):
        p = par[b]
        P[b] = pos if pos is not None else (P[p] + R[p] @ (P0[b] - P0[p]) if p else P0[b].copy()); R[b] = rot if rot is not None else (R[p].copy() if p else Matrix.Identity(3))
    org = Vector((c['px'], -c['py'], c['pz'] + 3)) * c['legs']; PEL = RZ(c['pyaw']) @ RX(c['ppit'] * c['legs'])
    put('pelvis', PEL, P0['pelvis'] + (org - Vector((0, 0, 3)) if c['legs'] else Vector((0, 0, c['pz']))))
    acc = 0
    for i, w in enumerate((.12, .18, .25, .25, .2)):
        acc += w; put('spine_0%d' % (i + 1), RZ(c['pyaw'] + c['syaw'] * acc) @ RX(c['ppit'] * c['legs'] + c['spit'] * acc) @ RY(c['srol'] * acc))
    chest = R['spine_05']; look = (RZ(c['hyaw']) @ RX(c['hpit'])).to_quaternion()
    for b, w in (('neck_01', .35), ('neck_02', .7), ('head', 1)): put(b, chest.to_quaternion().slerp(look, w).to_matrix())
    for s in 'lr':
        sg = 1 if s == 'l' else -1; u, l, h, cl = ('%s_%s' % (x, s) for x in ('upperarm', 'lowerarm', 'hand', 'clavicle'))
        f = c[s + 'f']; p = c[s + 'p']; p = (p - f * p.dot(f)).normalized()
        H = Matrix((f * sg, p * sg, f.cross(p))).transposed(); a = math.radians(c[s + 'az'])
        W = Vector((math.sin(a) * c[s + 'r'], -math.cos(a) * c[s + 'r'], c[s + 'h'])) + org
        put(cl); want = W - P['spine_05'] - chest @ (P0[u] - P0['spine_05']); rest = R[cl] @ (P0[h] - P0[u])
        put(cl, Quaternion().slerp(rest.rotation_difference(want), .16).to_matrix() @ R[cl]); put(u); S = P[u]
        A, B = (P0[l] - P0[u]).length, (P0[h] - P0[l]).length
        if c[s + 'ext']: W = S + cs(c[s + 'az'], c[s + 'el']) * (A + B) * min(.985, c[s + 'ext'])
        v = W - S; dd = min(v.length, (A + B) * .985); info['short_' + s] = v.length - dd; v.normalize()
        pole = c[s + 'e']; pv = (pole - v * pole.dot(v)).normalized(); ca = (A*A + dd*dd - B*B) / (2*A*dd); W = S + v * dd
        E = S + v * A * ca + pv * A * math.sqrt(max(0, 1 - ca*ca)); u0, l0 = P0[l] - P0[u], P0[h] - P0[l]
        n0 = u0.cross(l0).normalized(); n = (E - S).cross(W - E).normalized()
        put(u, frame(E - S, n) @ frame(u0, n0).transposed()); put(l, frame(W - E, n) @ frame(l0, n0).transposed(), E); put(h, H @ R0[h].transposed(), W)
        if c['auto']: R[h] = R[l] @ Quaternion(l0.normalized(), math.radians(c[s + 'tw']) * sg).to_matrix() @ Quaternion(R0[h].col[2], math.radians(c[s + 'wb'])).to_matrix(); f = R[l] @ l0
        info['wrist_' + s] = math.degrees((W - E).angle(f))
        def twist(base, tip, bone, src, ref):
            ax = (P0[tip] - P0[base]).normalized(); dq = (R[ref].transposed() @ R[src]).to_quaternion(); an = 2 * math.atan2(Vector((dq.x, dq.y, dq.z)).dot(ax), dq.w)
            return ax, (an + math.pi) % (2*math.pi) - math.pi, (P0[bone] - P0[base]).dot(ax) / (P0[tip] - P0[base]).length
        for i in '12':
            t = 'lowerarm_twist_0%s_%s' % (i, s); ax, an, k = twist(l, h, t, h, l); put(t); R[t] = R[l] @ Quaternion(ax, an * k).to_matrix(); info['twist_' + s] = math.degrees(an)
            t = 'upperarm_twist_0%s_%s' % (i, s); ax, an, k = twist(u, l, t, u, cl); put(t); R[t] = R[u] @ Quaternion(ax, -an * (1 - k) * .8).to_matrix()
        for fi, (a1, a2, a3) in dict(index=(45, 65, 40), middle=(52, 70, 45), ring=(58, 72, 45), pinky=(62, 70, 45), thumb=(8, 22, 35)).items():
            m = '%s_metacarpal_%s' % (fi, s)
            if m in par: put(m)
            axis = R0[h].col[2] if fi != 'thumb' else (R0[h] @ Vector((-.55 * sg, 0, 1))).normalized(); tot = 0
            for i, an in enumerate((a1, a2, a3)): tot += an * c[s + 'curl']; b = '%s_0%d_%s' % (fi, i + 1, s); put(b); R[b] = R[h] @ Quaternion(axis, math.radians(tot)).to_matrix()
    if c['legs']: legs(rig, c, R, P, put, info)
    for b in rig.names:
        if b in R: continue
        src = {'ik_foot_l': 'foot_l', 'ik_foot_r': 'foot_r', 'ik_hand_gun': 'hand_r', 'ik_hand_r': 'hand_r', 'ik_hand_l': 'hand_l'}.get(b)
        put(b, R[src].copy(), P[src].copy()) if src else put(b)
    return R, P


def stage():
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 10; sc.cycles.use_denoising = True; sc.view_settings.view_transform = 'Standard'
    sc.world = bpy.data.worlds.new('w'); sc.world.use_nodes = True; sc.world.node_tree.nodes['Background'].inputs[0].default_value = (.16, .19, .25, 1); sc.world.node_tree.nodes['Background'].inputs[1].default_value = .8
    l = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN')); l.data.energy = 3.2; l.data.angle = .2; l.rotation_euler = (.7, .35, 2.6); sc.collection.objects.link(l)
    m = bpy.data.materials.new('body'); m.use_nodes = True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.75, .78, .84, 1); return m


def sheet(rig, name, poses, times, out):
    sc = bpy.context.scene; W, H = 300, 400; sc.render.resolution_x, sc.render.resolution_y = W, H
    cam = bpy.data.objects.get('cam')
    if not cam: cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); cam.data.type = 'ORTHO'; cam.data.ortho_scale = 2.0
    sc.camera = cam; views = [Vector((-1.6, 4, .9)), Vector((-4.5, -.3, .3)), Vector((2.2, -4, .6))]; big = np.ones((H * 3, W * len(times), 4), np.float32); tmp = os.path.join(out, '_f.png')
    for i, t in enumerate(times):
        rig.apply(*poses[min(len(poses) - 1, round(t * FPS))]); bpy.context.view_layer.update()
        for v, d in enumerate(views):
            cam.location = Vector((0, -.15, .98)) + d; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); sc.render.filepath = tmp; bpy.ops.render.render(write_still=True)
            im = bpy.data.images.load(tmp); px = np.empty(W * H * 4, np.float32); im.pixels.foreach_get(px); bpy.data.images.remove(im); y = H * (2 - v); big[y:y + H, i * W:(i + 1) * W] = px.reshape(H, W, 4)
    big[:, ::W, :3] = 0; big[..., 3] = 1; im = bpy.data.images.new('s', big.shape[1], big.shape[0]); im.pixels.foreach_set(big.ravel()); im.filepath_raw = os.path.join(out, name + '.png'); im.file_format = 'PNG'; im.save(); os.remove(tmp)


def export(rig, arm, body, name, poses, out):
    arm.animation_data_clear(); act = bpy.data.actions.new(name); arm.animation_data_create().action = act; rig.q = {}
    for k, p in enumerate(poses): rig.apply(*p, fr=k)
    sc = bpy.context.scene; sc.frame_start, sc.frame_end = 0, len(poses) - 1; sc.render.fps, sc.render.fps_base = FPS, 1
    for o in bpy.data.objects: o.select_set(o in (arm, body))
    bpy.ops.export_scene.fbx(filepath=os.path.join(out, name + '.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=True,
        bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z')


def main():
    args = sys.argv[sys.argv.index('--') + 1:]; sys.path.insert(0, HERE); data = importlib.import_module(next((a[6:] for a in args if a.startswith('poses=')), 'monk_palms'))
    out = next((a[4:] for a in args if a.startswith('out=')), os.path.join(ROOT, 'Saved', 'AnimPreview')); os.makedirs(out, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, 'Saved', 'SKM_Quinn.FBX')); arm = bpy.data.objects['root']
    for o in list(bpy.data.objects):
        if 'LOD1' in o.name or 'LOD2' in o.name: bpy.data.objects.remove(o)
    body = bpy.data.objects['SKM_Quinn_LOD0']; rig = Rig(arm)
    if 'sheet' in args:
        m = stage()
        for i in range(len(body.data.materials)): body.data.materials[i] = m
    for name, clip in data.CLIPS.items():
        if args[0] not in ('all', name): continue
        at = poses_at(clip['keys']); rows, poses = [], []
        for k in range(round(clip['length'] * FPS) + 1): info = {}; poses.append(solve(rig, at(k / FPS), info)); rows.append(info)
        print('==', name, len(poses), 'frames')
        for k in rows[0]: print('  %-8s' % k, [round(r[k]) for r in rows][::3])
        if 'sheet' in args: arm.animation_data_clear(); sheet(rig, name, poses, clip['sheet'], out)
        if 'export' in args: export(rig, arm, body, name, poses, out)


if __name__ == '__main__': main()
