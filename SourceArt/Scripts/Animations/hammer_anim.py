"""Keyframed melee attacks for the player skeleton (SKM_Quinn), solved with IK so hands stay on the hammer and feet stay planted.

Run: blender -b --factory-startup --python SourceArt/Scripts/Animations/hammer_anim.py -- <clip|all> [sheet] [export] [out=<folder>]
Needs Saved/SKM_Quinn.FBX and Saved/SM_Hammer_001_02.FBX (Content Browser: Asset Actions > Export).
The poses live in paladin_hammer.py. Units: cm in character space, fwd = where the character faces, left = +, up = +.
"""
import bpy, sys, os, math, importlib
import numpy as np
from mathutils import Matrix, Vector, Quaternion
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
FPS = 30
GRIP = 13.0          # where the right palm sits along the handle (Paladin_M2_Draw socket: -10, 3, -13)
LGRIP = -12.0        # left palm, further down the handle
HEAD = 47.0          # middle of the hammer head
DEFAULTS = dict(px=0, py=0, pz=0, pyaw=0, ppit=0, prol=0, syaw=0, spit=0, srol=0, haz=-35, hr=38, hh=108, roll=0,
                lg=0, laz=40, lr=36, lh=108, hyaw=0, hpit=0,
                lfx=11, lfy=0, lfz=0, lfyaw=8, lfp=0, rfx=-11, rfy=0, rfz=0, rfyaw=-12, rfp=0)
VEC = dict(d=(-20, 50), n=(-90, 0), rp=(-125, -55), lp=(125, -55))     # directions as (azimuth, elevation)


def cs(az, el):
    a, e = math.radians(az), math.radians(el)
    return Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)))


def pchip(ts, vs, t):
    ts, vs = np.array(ts, float), np.array(vs, float)
    if len(ts) == 1 or t <= ts[0]: return vs[0]
    if t >= ts[-1]: return vs[-1]
    h, dl = np.diff(ts), np.diff(vs) / np.diff(ts); m = np.zeros(len(ts))
    for i in range(1, len(ts) - 1):
        if dl[i - 1] * dl[i] > 0:
            a, b = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]; m[i] = (a + b) / (a / dl[i - 1] + b / dl[i])
    i = int(np.searchsorted(ts, t) - 1); s = (t - ts[i]) / h[i]
    return ((2*s**3 - 3*s**2 + 1) * vs[i] + (s**3 - 2*s**2 + s) * h[i] * m[i] + (3*s**2 - 2*s**3) * vs[i+1] + (s**3 - s**2) * h[i] * m[i+1])


def channels(keys):
    ch = {}
    for t, p in keys:
        for k, v in p.items():
            assert k in DEFAULTS or k in VEC, k
            ch.setdefault(k, []).append((t, v))
    def at(t):
        o = dict(DEFAULTS)
        for k, d in VEC.items():
            pts = ch.get(k, [(0, d)]); vv = [cs(*v) for _, v in pts]
            o[k] = Vector([pchip([q for q, _ in pts], [v[i] for v in vv], t) for i in range(3)]).normalized()
        for k, pts in ch.items():
            if k in DEFAULTS: o[k] = pchip([q for q, _ in pts], [v for _, v in pts], t)
        return o
    return at


RZ = lambda a: Matrix.Rotation(math.radians(a), 3, 'Z')     # + = turn left
RX = lambda a: Matrix.Rotation(math.radians(a), 3, 'X')     # + = lean forward (faces -Y)
RY = lambda a: Matrix.Rotation(math.radians(a), 3, 'Y')     # + = lean left


def frame(x, up):
    """Rotation with first axis x and third axis as close to up as possible."""
    x = x.normalized(); z = (up - x * up.dot(x)).normalized(); y = z.cross(x)
    return Matrix((x, y, z)).transposed()


class Rig:
    def __init__(self, arm):
        self.arm = arm; B = arm.data.bones
        self.names = [b.name for b in B]; self.par = {b.name: b.parent.name if b.parent else None for b in B}
        self.P0 = {b.name: b.matrix_local.translation.copy() for b in B}
        self.R0 = {b.name: b.matrix_local.to_3x3().normalized() for b in B}

    def solve(self, c, info):
        R, P, done = {}, {}, set()          # R = turn away from the rest pose, P = bone position
        P0, par = self.P0, self.par
        def put(b, rot=None, pos=None):
            p = par[b]
            P[b] = pos if pos is not None else (P[p] + R[p] @ (P0[b] - P0[p]) if p else P0[b].copy())
            R[b] = rot if rot is not None else (R[p].copy() if p else Matrix.Identity(3)); done.add(b)
        pel = RZ(c['pyaw']) @ RX(c['ppit']) @ RY(c['prol'])
        put('pelvis', pel, P0['pelvis'] + Vector((c['px'], -c['py'], c['pz'])))
        acc = 0
        for i, w in enumerate((.1, .15, .25, .25, .25)):
            acc += w; put('spine_0%d' % (i + 1), RZ(c['pyaw'] + c['syaw'] * acc) @ RX(c['ppit'] + c['spit'] * acc) @ RY(c['prol'] + c['srol'] * acc))
        chest = R['spine_05']; look = (RZ(c['hyaw']) @ RX(c['hpit'])).to_quaternion()
        for b, w in (('neck_01', .35), ('neck_02', .65), ('head', 1)):
            put(b, chest.to_quaternion().slerp(look, w).to_matrix())
        org = Vector((c['px'], -c['py'], 0))
        def cyl(az, r, h): return org + Vector((math.sin(math.radians(az)) * r, -math.cos(math.radians(az)) * r, h))
        hz = c['d']; palm = cyl(c['haz'], c['hr'], c['hh'])

        def arm(s, palm, hz, pole, free=None):
            """Two-bone IK; hz = hand's thumb-side axis along the handle. Returns after setting the arm bones."""
            sg = 1 if s == 'r' else -1
            u, l, h, cl = 'upperarm_' + s, 'lowerarm_' + s, 'hand_' + s, 'clavicle_' + s
            off = Vector((-10, -3, 0)) * sg; key = pole = (chest @ pole).normalized()
            put(cl); want = palm - P['spine_05'] - R['spine_05'] @ (P0[u] - P0['spine_05']); rest = R[cl] @ (P0[l] - P0[u])
            q = rest.rotation_difference(want); put(cl, Quaternion().slerp(q, .22).to_matrix() @ R[cl])
            put(u); S = P[u]; a = (P0[l] - P0[u]).length; b = (P0[h] - P0[l]).length
            back = (S - palm).normalized(); elbow = S
            u0, l0 = P0[l] - P0[u], P0[h] - P0[l]; n0 = u0.cross(l0).normalized(); g = 1 if s == 'r' else c['lg']
            hx = c['n'].cross(hz).normalized(); X, Z = hx * sg, hz * sg          # n = axis the swing turns around, so the striking face leads
            Gm = Matrix((X, Z.cross(X), Z)).transposed().to_quaternion(); W = palm - Gm @ off
            r0 = (P0[h] - P0[u]).normalized(); e0 = (P0[l] - P0[u]); e0 = (e0 - r0 * e0.dot(r0)).normalized()
            for _ in range(14):
                v = W - S; dist = v.length; dd = min(dist, (a + b) * .995); v.normalize(); W2 = S + v * dd
                if s == 'l':      # free arm: carry the relaxed elbow direction along with the arm, so it can never flip over
                    loc = chest.transposed() @ v; fre = chest @ (r0.rotation_difference(loc) @ e0); k1 = (key - v * key.dot(v)).normalized()
                    an = math.atan2(fre.cross(k1).dot(v), fre.dot(k1)); pole = Quaternion(v, an * g) @ fre
                ca = (a*a + dd*dd - b*b) / (2*a*dd); pv = (pole - v * pole.dot(v)).normalized()
                elbow = S + v * a * ca + pv * a * math.sqrt(max(0, 1 - ca*ca)); n = (elbow - S).cross(W2 - elbow).normalized()
                low = frame(W2 - elbow, n) @ frame(l0, n0).transposed()
                Hm = (low @ self.R0[h]).to_quaternion().slerp(Gm, g).to_matrix()   # free hand = straight wrist, gripping hand = on the handle
                W = W * .4 + (palm - Hm @ off) * .6
            info['short_' + s] = max(0, dist - dd); info['wrist_' + s] = 90 - math.degrees(math.acos(max(-1, min(1, hz.dot((W2 - elbow).normalized())))))
            if g < .98: info['wrist_' + s] = 0
            put(u, frame(elbow - S, n) @ frame(u0, n0).transposed()); put(l, frame(W2 - elbow, n) @ frame(l0, n0).transposed(), elbow)
            put(h, Hm @ self.R0[h].transposed(), W2)
            # spread the hand's twist along the forearm, and take the shoulder's twist out near the shoulder
            def twist(base, tip, bone, src, ref):
                ax = (P0[tip] - P0[base]).normalized(); dq = (R[ref].transposed() @ R[src]).to_quaternion()
                an = 2 * math.atan2(Vector((dq.x, dq.y, dq.z)).dot(ax), dq.w); an = (an + math.pi) % (2*math.pi) - math.pi
                return ax, an, (P0[bone] - P0[base]).dot(ax) / (P0[tip] - P0[base]).length
            for i in '12':
                t = 'lowerarm_twist_0%s_%s' % (i, s); ax, an, f = twist(l, h, t, h, l); put(t); R[t] = R[l] @ Quaternion(ax, an * f).to_matrix()
                info['twist_' + s] = math.degrees(an)
                t = 'upperarm_twist_0%s_%s' % (i, s); ax, an, f = twist(u, l, t, u, cl); put(t); R[t] = R[u] @ Quaternion(ax, -an * (1 - f) * .8).to_matrix()
            return Hm
        Hr = arm('r', palm, hz, c['rp'])
        # the hammer follows the hand exactly, as the socket does in game
        hq = R['hand_r'] @ self.R0['hand_r']; info['ham'] = Matrix.Translation(P['hand_r'] + hq @ Vector((-10, -3, -13))) @ hq.to_4x4()
        g = c['lg']; onh = info['ham'] @ Vector((0, 0, LGRIP)); fr = cyl(c['laz'], c['lr'], c['lh'])
        pl = onh * g + fr * (1 - g)
        arm('l', pl, hz, c['lp'])
        info['lgap'] = (P['hand_l'] + R['hand_l'] @ self.R0['hand_l'] @ Vector((10, 3, 0)) - onh).length if g > .98 else 0
        for s in 'rl':
            grip = 1 if s == 'r' else .35 + .65 * g
            for f, (a1, a2, a3) in dict(index=(50, 72, 40), middle=(58, 76, 45), ring=(62, 78, 45), pinky=(66, 76, 45), thumb=(12, 28, 40)).items():
                m = f + '_metacarpal_' + s
                if m in self.par: put(m)
                axis = self.R0['hand_' + s].col[2]
                if f == 'thumb': axis = (self.R0['hand_' + s] @ Vector((.55 if s == 'r' else -.55, 0, 1))).normalized()
                tot = 0
                for i, an in enumerate((a1, a2, a3)):
                    tot += an * grip; b = '%s_0%d_%s' % (f, i + 1, s); put(b); R[b] = R['hand_' + s] @ Quaternion(axis, math.radians(tot)).to_matrix()
        for s in 'rl':
            th, ca_, fo, ba = ('%s_%s' % (x, s) for x in ('thigh', 'calf', 'foot', 'ball'))
            put(th); S = P[th]; yaw, lift, z = c[s + 'fyaw'], c[s + 'fp'], c[s + 'fz']
            Fr = RZ(yaw) @ RX(lift); b0 = P0[ba]; ankle = P0[fo]
            ball = Vector((c[s + 'fx'], -c[s + 'fy'] + (b0 - ankle).y, b0.z + z)); W = ball + Fr @ (ankle - b0)   # heel lifts around the ball
            a = (P0[ca_] - P0[th]).length; b = (P0[fo] - P0[ca_]).length; v = W - S; dist = v.length; dd = min(dist, (a + b) * .998); v.normalize()
            info['leg_' + s] = dist - dd; fw = (RZ(yaw * .8 + c['pyaw'] * .2) @ Vector((0, -1, 0))); pv = (fw - v * fw.dot(v)).normalized()
            co = (a*a + dd*dd - b*b) / (2*a*dd); knee = S + v * a * co + pv * a * math.sqrt(max(0, 1 - co*co)); W2 = S + v * dd
            lat = Vector((1, 0, 0)); n = v.cross(pv).normalized() * (-1 if v.cross(pv).dot(RZ(yaw) @ lat) < 0 else 1)
            put(th, frame(knee - S, n) @ frame(P0[ca_] - P0[th], lat).transposed()); put(ca_, frame(W2 - knee, n) @ frame(P0[fo] - P0[ca_], lat).transposed(), knee)
            put(fo, Fr, W2); put(ba, RZ(yaw)); info['ball_' + s] = P[ba].copy()
        for b in self.names:
            if b in done: continue
            src = {'ik_foot_l': 'foot_l', 'ik_foot_r': 'foot_r', 'ik_hand_gun': 'hand_r', 'ik_hand_r': 'hand_r', 'ik_hand_l': 'hand_l'}.get(b)
            if src: put(b, R[src].copy(), P[src].copy())
            else: put(b)
        return R, P

    def apply(self, R, P, fr=None):
        G = {b: Matrix.Translation(P[b]) @ (R[b] @ self.R0[b]).to_4x4() for b in self.names}
        L0 = {b: self.arm.data.bones[b].matrix_local for b in self.names}
        for b in self.names:
            p = self.par[b]; pb = self.arm.pose.bones[b]
            m = (L0[p].inverted() @ L0[b]).inverted() @ G[p].inverted() @ G[b] if p else L0[b].inverted() @ G[b]
            loc, q, _ = m.decompose(); prev = getattr(self, 'q', {}).get(b)
            if prev and prev.dot(q) < 0: q.negate()
            self.__dict__.setdefault('q', {})[b] = q.copy(); pb.rotation_mode = 'QUATERNION'; pb.location = loc; pb.rotation_quaternion = q
            if fr is not None: pb.keyframe_insert('location', frame=fr); pb.keyframe_insert('rotation_quaternion', frame=fr)


def report(name, rows, strike):
    bad = []; g = lambda k: np.array([r[k] for r in rows])
    print('== %s: %d frames, %.2f s' % (name, len(rows), (len(rows) - 1) / FPS))
    for k, lim in (('short_r', 1), ('short_l', 2), ('lgap', 2), ('leg_r', .5), ('leg_l', .5), ('wrist_r', 55), ('wrist_l', 60), ('twist_r', 140), ('twist_l', 125)):
        v = np.abs(g(k)); i = int(v.argmax()); print('  %-8s max %6.1f at %.2f s%s' % (k, v[i], i / FPS, '   <-- over %s' % lim if v[i] > lim else ''))
    for k in ('wrist_r', 'twist_r', 'wrist_l', 'twist_l'): print('  ' + k, [round(x) for x in g(k)][::2])
    tip = np.array([r['ham'] @ Vector((0, 0, HEAD)) for r in rows]); sp = np.linalg.norm(np.diff(tip, axis=0), axis=1) * FPS / 100
    i = int(sp.argmax()); print('  head speed peak %.1f m/s at %.2f s (hit window %s)' % (sp[i], (i + .5) / FPS, strike)); print('  speed m/s', [round(float(x), 1) for x in sp])
    ax = np.array([(r['ham'].to_3x3() @ Vector((1, 0, 0))) for r in rows]); a, b = int(strike[0] * FPS), int(strike[1] * FPS)
    dv = np.diff(tip, axis=0)[a:b]; dv /= np.linalg.norm(dv, axis=1)[:, None]; print('  face-on (1 = striking face leads)', [round(float(abs(x)), 2) for x in (dv * ax[a:b]).sum(1)])
    low = [min((r['ham'] @ Vector((x, y, z))).z for x in (-19, 19) for y in (-8, 8) for z in (36, 57)) for r in rows]
    print('  hammer lowest point %.1f cm at %.2f s' % (min(low), low.index(min(low)) / FPS))
    near = [min((r['ham'] @ Vector((x, y, z)) - r[c]).length - rad for x in (-15, 0, 15) for y in (-6, 6) for z in (38, 47, 55) for c, rad in (('cHead', 11), ('cChest', 15), ('cPel', 15))) for r in rows]
    print('  hammer head to body, closest %.1f cm at %.2f s' % (min(near), near.index(min(near)) / FPS))
    def leg(r):
        best = 99
        for z in (-33, -24, -14, -4):
            q = r['ham'] @ Vector((0, 0, z))
            for A, B, rad in r['legs']:
                t = max(0, min(1, (q - A).dot(B - A) / (B - A).length_squared)); best = min(best, (q - A - (B - A) * t).length - rad)
        return best
    lg = [leg(r) for r in rows]; print('  handle to legs/hips, closest %.1f cm at %.2f s; below 2 cm:' % (min(lg), lg.index(min(lg)) / FPS), [round(i / FPS, 2) for i, v in enumerate(lg) if v < 2])
    turn = lambda x, y: 2 * math.acos(min(1, abs(x.dot(y))))
    jerk = [max(turn(rows[i]['q'][b], rows[i + 1]['q'][b]) for b in rows[i]['q']) for i in range(len(rows) - 1)]
    k = int(np.argmax(jerk)); w = max(rows[k]['q'], key=lambda b: turn(rows[k]['q'][b], rows[k + 1]['q'][b]))
    print('  biggest one-frame joint turn %.0f deg (%s) at %.2f s' % (math.degrees(jerk[k]), w, k / FPS))


def sheet(rig, ham, name, rows, poses, times, out):
    sc = bpy.context.scene; W, H = 330, 360; sc.render.engine = 'BLENDER_WORKBENCH'; sc.render.resolution_x, sc.render.resolution_y = W, H
    sh = sc.display.shading; sh.light = 'STUDIO'; sh.color_type = 'OBJECT'; sh.show_cavity = True; sh.show_shadows = True; sh.background_type = 'VIEWPORT'; sh.background_color = (.55, .62, .68); sc.display.render_aa = '5'
    sc.view_settings.view_transform = 'Standard'
    cam = bpy.data.objects.get('cam')
    if not cam: cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); cam.data.type = 'ORTHO'; cam.data.ortho_scale = 2.35
    sc.camera = cam; views = [Vector((-3.2, -4.2, 1.2)), Vector((4.5, -.6, .5))]; big = np.ones((H * len(views) * 2, W * 6, 4), np.float32); tmp = os.path.join(out, '_f.png')
    for i, t in enumerate(times):
        k = min(len(rows) - 1, round(t * FPS)); rig.apply(*poses[k]); ham.matrix_world = rig.arm.matrix_world @ rows[k]['ham']; bpy.context.view_layer.update()
        for v, d in enumerate(views):
            cam.location = Vector((0, -.15, 1.05)) + d; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); sc.render.filepath = tmp; bpy.ops.render.render(write_still=True)
            im = bpy.data.images.load(tmp); px = np.empty(W * H * 4, np.float32); im.pixels.foreach_get(px); bpy.data.images.remove(im)
            y = H * (3 - v - 2 * (i // 6)); x = i % 6; big[y:y + H, x * W:(x + 1) * W] = px.reshape(H, W, 4)
    big[:, ::W, :3] = 0; big[..., 3] = 1; im = bpy.data.images.new('s', big.shape[1], big.shape[0]); im.pixels.foreach_set(big.ravel()); im.filepath_raw = os.path.join(out, name + '.png'); im.file_format = 'PNG'; im.save(); os.remove(tmp)


def main():
    args = sys.argv[sys.argv.index('--') + 1:]; data = importlib.import_module('paladin_hammer')
    out = next((a[4:] for a in args if a.startswith('out=')), os.path.join(ROOT, 'Saved', 'AnimPreview')); os.makedirs(out, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.render.fps = FPS
    bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, 'Saved', 'SKM_Quinn.FBX')); arm = bpy.data.objects['root']
    bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, 'Saved', 'SM_Hammer_001_02.FBX'))
    for o in list(bpy.data.objects):
        if 'LOD1' in o.name or 'LOD2' in o.name or o.name.startswith('UCX'): bpy.data.objects.remove(o)
    body = bpy.data.objects['SKM_Quinn_LOD0']; body.color = (.62, .66, .74, 1); ham = bpy.data.objects['SM_Hammer_001_02_LOD0']; ham.parent = None; ham.color = (.95, .62, .2, 1)
    me = bpy.data.meshes.new('floor'); me.from_pydata([(-3, -3, 0), (3, -3, 0), (3, 3, 0), (-3, 3, 0)], [], [(0, 1, 2, 3)]); fl = bpy.data.objects.new('floor', me); bpy.context.scene.collection.objects.link(fl); fl.color = (.8, .82, .78, 1)
    rig = Rig(arm)
    for name, clip in data.CLIPS.items():
        if args[0] not in ('all', name): continue
        at = channels(clip['keys']); n = round(clip['length'] * FPS); rows, poses = [], []
        for k in range(n + 1):
            info = {}; R, P = rig.solve(at(k / FPS), info); poses.append((R, P))
            info['cHead'] = P['head'] + R['head'] @ Vector((0, -2, 9)); info['cChest'] = P['spine_04'].copy(); info['cPel'] = P['pelvis'].copy()
            info['legs'] = [(P['thigh_' + x].copy(), P['calf_' + x].copy(), 9) for x in 'lr'] + [(P['calf_' + x].copy(), P['foot_' + x].copy(), 6) for x in 'lr'] + [(P['pelvis'].copy(), P['spine_03'].copy(), 13)]
            G = {b: (R[b] @ rig.R0[b]).to_quaternion() for b in rig.names}
            info['q'] = {b: G[rig.par[b]].inverted() @ G[b] if rig.par[b] else G[b] for b in rig.names if 'twist' not in b and not b.startswith('ik_')}; rows.append(info)
        report(name, rows, clip['hit'])
        if 'sheet' in args: sheet(rig, ham, name, rows, poses, clip['sheet'], out)
        if 'export' in args: export(rig, arm, body, name, poses, out)


def export(rig, arm, body, name, poses, out):
    arm.animation_data_clear(); act = bpy.data.actions.new(name); arm.animation_data_create().action = act; rig.q = {}
    for k, p in enumerate(poses): rig.apply(*p, fr=k)
    sc = bpy.context.scene; sc.frame_start, sc.frame_end = 0, len(poses) - 1; sc.render.fps, sc.render.fps_base = FPS, 1      # the FBX importer resets fps
    for o in bpy.data.objects: o.select_set(o in (arm, body))
    bpy.ops.export_scene.fbx(filepath=os.path.join(out, name + '.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=True,
        bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z')


main()
