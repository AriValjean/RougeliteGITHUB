"""Battle Mage melee hit 2: the Mage pack's AS_Combo_Attack_05_01_Seq with the LEFT foot stepping into the right-hand strike, without the freeze after it, and with root motion.

Run: blender -b --factory-startup --python SourceArt/Scripts/Animations/melee_step.py -- [export] [out=<folder>]
Reads the clip straight from its .uasset (the editor keeps the keys uncompressed) and Saved/SKM_Quinn.FBX. Uses the rig class in hammer_anim.py (same folder).
TIME maps seconds in the new clip to frames (60 fps) of the original. The original lunges with the right foot: the legs are mirrored, and the hips turn less so they fit a left-foot lunge
(HIPS, CHEST = how much of the original turn past straight ahead is kept). FOLLOW shortens the second step, where the right foot catches up. DRIVE pushes her body further over the front foot during the strike.
"""
import bpy, sys, os, math, struct
import numpy as np
from mathutils import Matrix, Vector
HERE = os.path.dirname(os.path.abspath(__file__))
exec(open(os.path.join(HERE, 'hammer_anim.py')).read().split('def report(')[0])
CLIP = 'Content/Animation_Packs/Mage/Animations/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_01_Seq.uasset'
NAME, FPS, LENGTH = 'AS_Battlemage_Melee_02', 60, 1.25
TIME = [(0, 2), (.27, 13), (.36, 20), (.42, 50), (.65, 72), (1.25, 110)]
HIPS, CHEST, DEPTH, FOLLOW, DRIVE = .32, .8, .88, .40, 1.3


def read_clip(path):
    """{bone: 9 lists: x y z, roll pitch yaw, scale x y z}, in the bone's parent space, Unreal axes."""
    d = open(path, 'rb').read(); I = lambda o: struct.unpack_from('<i', d, o)[0]
    names = None
    for s in range(0, 20000):
        L, p = [], s
        while True:
            n = I(p)
            if not 1 < n < 200 or d[p + 3 + n] != 0 or not all(32 <= c < 127 for c in d[p + 4:p + 3 + n]): break
            L.append(d[p + 4:p + 3 + n].decode()); p += 8 + n
        if len(L) > 100: names = L; break
    ch, o = [], p
    while o < len(d) - 16:
        n = I(o + 4)
        if I(o) == 4 and 0 <= n < 5000 and o + 16 + 4 * n < len(d) and I(o + 8 + 4 * n) == 28 and I(o + 12 + 4 * n) == n:
            q = o + 16 + 4 * n; v = [struct.unpack_from('<f', d, q + 28 * k)[0] for k in range(n)]; q += 28 * n
            ch.append(v or [struct.unpack_from('<f', d, q)[0]]); o = q + 16
        else: o += 1
    key = struct.pack('<ii', names.index('ParameterName'), 0); out, o = {}, d.find(key, p)
    while o >= 0: out[names[I(o + 25)].replace('_CONTROL', '')] = ch[9 * len(out):9 * len(out) + 9]; o = d.find(key, o + 8)
    assert len(ch) == 9 * len(out), (len(ch), len(out)); return out


def rotator(r, p, y):
    r, p, y = map(math.radians, (r, p, y)); cr, sr, cp, sp, cy, sy = math.cos(r), math.sin(r), math.cos(p), math.sin(p), math.cos(y), math.sin(y)
    return Matrix(((cp * cy, sr * sp * cy - cr * sy, -(cr * sp * cy + sr * sy)), (cp * sy, sr * sp * sy + cr * cy, cy * sr - cr * sp * sy), (sp, -sr * cp, cr * cp)))


F3 = Matrix.Diagonal((1, -1, 1))        # Unreal <-> Blender: mirror Y
MX = Matrix.Diagonal((-1, 1, 1))        # her left <-> her right
OTHER = dict(l='r', r='l')


def soft(a, keep):
    """Angles below 0 are scaled by keep, with a rounded corner."""
    return a - (1 - keep) * (a - math.sqrt(a * a + 36)) / 2


def after(y, start, keep):
    return y if y < start else start + (y - start) * keep


def main():
    args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    out = next((a[4:] for a in args if a.startswith('out=')), os.path.join(ROOT, 'Saved', 'AnimPreview')); os.makedirs(out, exist_ok=True)
    clip = read_clip(os.path.join(ROOT, CLIP)); last = max(len(c) for v in clip.values() for c in v) - 1
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, 'Saved', 'SKM_Quinn.FBX')); arm = bpy.data.objects['root']
    for o in list(bpy.data.objects):
        if 'LOD1' in o.name or 'LOD2' in o.name: bpy.data.objects.remove(o)
    body = bpy.data.objects['SKM_Quinn_LOD0']; rig = Rig(arm); P0, R0, par = rig.P0, rig.R0, rig.par
    val = lambda c, f: c[0] if len(c) == 1 else c[int(f)] + (c[min(int(f) + 1, last)] - c[int(f)]) * (f - int(f))
    def local(b, f):          # rotation between two frames as a quaternion blend, so angles can wrap
        i = int(f); a, z = (rotator(*[v[0] if len(v) == 1 else v[min(k, last)] for v in clip[b][3:6]]).to_quaternion() for k in (i, i + 1))
        if a.dot(z) < 0: z.negate()
        return a.slerp(z, f - i).to_matrix(), Vector([val(v, f) for v in clip[b][:3]])
    leg = lambda s: (P0['calf_' + s] - P0['thigh_' + s]).length + (P0['foot_' + s] - P0['calf_' + s]).length
    size = leg('l') / sum(math.hypot(*[v[0] for v in clip[b][:3]]) for b in ('calf_l', 'foot_l')); print('  her legs / the clip\'s legs %.4f' % size)
    ts, fs = zip(*TIME); n = round(LENGTH * FPS); frames, start = [], None; stat = dict(short=0)
    for k in range(n + 1):
        f = min(pchip(ts, fs, k / FPS), last); src = {}
        def world(b):         # the original pose, Unreal component space
            if b not in src:
                r, p = local(b, f); q = par.get(b) or ('root' if b == 'pelvis' else None)
                if b == 'root': src[b] = (r, p)
                else: R, P = world(q or 'root'); src[b] = (R @ r, P + R @ p)
            return src[b]
        y = world('root')[1].y; root = (min(y, 46.5) * DRIVE + max(0, y - 46.5) * .19) * size
        if start is None: start = root
        turn = lambda l, r: math.degrees(math.atan2(*(world(l)[1] - world(r)[1]).yx))          # 0 = straight ahead, - = right side forward
        h, c = turn('thigh_l', 'thigh_r'), turn('upperarm_l', 'upperarm_r'); dh, dc = soft(h, HIPS) - h, soft(c, CHEST) - c
        extra = dict(pelvis=dh, neck_01=dc * .6, neck_02=dc * .3, head=0); extra.update({'spine_0%d' % (i + 1): dh + (dc - dh) * w for i, w in enumerate((.15, .35, .6, .85, 1))})
        def bend(b):          # added turn around the vertical axis, handed down to the arms and fingers
            while b not in extra: b = par[b]
            return extra[b]
        R, P, top = {}, {}, clip['pelvis'][2][0]
        for b in rig.names:
            p = par[b]
            if b in clip and (p is None or p in R):
                side = b[-1] if b[:-2].rstrip('_0123456789').split('_')[0] in ('thigh', 'calf', 'foot', 'ball') and b[-2] == '_' else None
                if side: m = b[:-1] + OTHER[side]; R[b] = MX @ F3 @ world(m)[0] @ F3 @ R0[m].transposed() @ MX        # legs: mirrored
                elif b.startswith('ik_') or b in ('interaction', 'center_of_mass'): R[b] = F3 @ world(b)[0] @ F3 @ R0[b].transposed()
                else: R[b] = RZ(-bend(b)) @ F3 @ world(b)[0] @ F3 @ R0[b].transposed()
            else: R[b] = R[p].copy() if p else Matrix.Identity(3)
            if b == 'pelvis':
                w = world(b)[1] - world('root')[1]; P[b] = Vector((w.x, -w.y, top - (top - w.z) * DEPTH)) * size
            else: P[b] = P[p] + R[p] @ (P0[b] - P0[p]) if p else P0[b].copy()
        for s in 'lr':        # feet: where the original's other foot is
            th, ca, fo, ba = ('%s_%s' % (x, s) for x in ('thigh', 'calf', 'foot', 'ball'))
            w = world('foot_' + OTHER[s])[1]; y = w.y if s == 'l' else after(w.y, 15.5, FOLLOW)
            W = Vector((-w.x, -y, w.z)) * size + Vector((0, root, 0)); S = P[th]
            a, b = (P0[ca] - P0[th]).length, (P0[fo] - P0[ca]).length; v = W - S; dd = min(v.length, (a + b) * .998); stat['short'] = max(stat['short'], v.length - dd); v.normalize()
            old = P[ca] - S; pv = (old - v * old.dot(v)).normalized(); co = (a * a + dd * dd - b * b) / (2 * a * dd); knee = S + v * a * co + pv * a * math.sqrt(max(0, 1 - co * co)); T = S + v * dd
            # turn thigh and calf from where they were to where they need to be, keeping their own twist and the knee's hinge
            hinge0 = old.cross(P[fo] - P[ca]).normalized(); hinge1 = (knee - S).cross(T - knee).normalized()
            q1 = frame(knee - S, hinge1) @ frame(old, hinge0).transposed(); q2 = frame(T - knee, hinge1) @ frame(P[fo] - P[ca], hinge0).transposed()
            keep = R[fo].copy(), R[ba].copy()
            for t in rig.names:
                if t == th or t.startswith('thigh_twist') and t.endswith('_' + s): R[t] = q1 @ R[t]
                if t == ca or t.startswith('calf_twist') and t.endswith('_' + s): R[t] = q2 @ R[t]
            P[ca], P[fo] = knee, T; R[fo], R[ba] = keep; P[ba] = T + R[fo] @ (P0[ba] - P0[fo])
            for t in rig.names:
                if 'twist' in t and par[t] in (th, ca): P[t] = P[par[t]] + R[par[t]] @ (P0[t] - P0[par[t]])
        for b, t in dict(ik_foot_l='foot_l', ik_foot_r='foot_r', ik_hand_gun='hand_r', ik_hand_r='hand_r', ik_hand_l='hand_l').items():
            if b in rig.names: R[b], P[b] = R[t].copy(), P[t].copy()
        frames.append((R, P, root - start))
    print('  leg reach missing %.2f cm' % stat['short'])
    for k in range(0, n + 1, 6): R, P, r = frames[k]; print('  %.2f s root %5.1f  left foot %5.1f (h %4.1f)  right foot %5.1f (h %4.1f)  right hand %4.0f %4.0f' % (k / FPS, r, r - P['foot_l'].y, P['foot_l'].z, r - P['foot_r'].y, P['foot_r'].z, r - P['hand_r'].y, P['hand_r'].x))
    arm.animation_data_clear(); act = bpy.data.actions.new(NAME); arm.animation_data_create().action = act; rig.q = {}; u = arm.scale[1]
    for k, (R, P, r) in enumerate(frames):
        rig.apply(R, P, fr=k); arm.location = (0, -r * u, 0); arm.keyframe_insert('location', frame=k)
    sc = bpy.context.scene; sc.frame_start, sc.frame_end = 0, n; sc.render.fps, sc.render.fps_base = FPS, 1
    if 'export' in args:
        for o in bpy.data.objects: o.select_set(o in (arm, body))
        bpy.ops.export_scene.fbx(filepath=os.path.join(out, NAME + '.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=True,
            bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z')
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, NAME + '.blend'), compress=True)
    return rig, arm, body, frames


if __name__ == '__main__': RES = main()
