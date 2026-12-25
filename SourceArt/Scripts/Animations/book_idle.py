"""Battle Mage book idle: left palm up under the floating book, right hand relaxed and ready to cast. 8 s loop, two breaths.

Run: blender -b --factory-startup --python SourceArt/Scripts/Animations/book_idle.py -- [sheet] [export] [out=<folder>]
Uses the IK solver in hammer_anim.py (same folder) and Saved/SKM_Quinn.FBX. Prints the Battlemage_Book_Open socket that fits the pose.
Directions are (azimuth, elevation): 0 = the way she faces, + = her left, + = up.
"""
import bpy, sys, os, math
import numpy as np
from mathutils import Matrix, Vector, Quaternion
HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'hammer_anim.py')).read().split('def report(')[0]
# both hands get their own direction here; nothing is gripped
for a, b in (("hx = c['n'].cross(hz)", "hx = c['n' if s == 'r' else 'ln'].cross(hz)"),
             ("arm('l', pl, hz, c['lp'])", "arm('l', fr, c['ld'], c['lp'])"),
             ("tot += an * grip", "tot += c['curl'](s, f, i)")):
    assert src.count(a) == 1, a
    src = src.replace(a, b)
exec(src)
ROOT = next((a[5:] for a in sys.argv if a.startswith('root=')), ROOT)
LENGTH = 8.0
LA, LRAD, LH = 62, 50, 112          # left palm: direction, distance, height
LF, LE = 40, 12                    # left fingers point here
LN, LT = -50, 58                   # left palm faces here
LP = (160, -66)                    # left elbow
TAU = 2 * math.pi


def hand(fingers, face):
    """fingers = where the fingers point, face = palm normal (left hand) / back of the hand (right hand)."""
    f = cs(*fingers).normalized(); n = cs(*face); n = (n - f * n.dot(f)).normalized()
    return n, n.cross(f)          # n axis, thumb direction


def pose(t):
    b = lambda ph=0: math.sin(TAU * (t / 4 - ph))         # breath, 4 s
    s = lambda ph=0: math.sin(TAU * (t / 8 - ph))         # weight shift, 8 s
    c = dict(DEFAULTS)
    c.update(px=.7 * s(), py=.3 * s(.25), pz=-3.4 + .35 * b(.02), pyaw=-9 + .8 * s(.1), ppit=1.5 + .3 * b(), prol=.8 * s(.03),
             syaw=5 + 1.0 * s(.2), spit=1.0 - 1.5 * b(), srol=-1.2 * s(.06), hyaw=9 + 1.6 * s(.3), hpit=7 + .9 * b(.2),
             lfx=20, lfy=9, lfyaw=20, rfx=-19, rfy=-8, rfyaw=-30,
             haz=-44 + .8 * s(.15), hr=39, hh=109 + .7 * b(.12), laz=LA + .7 * s(.12), lr=LRAD, lh=LH + 1.0 * b(.10), lg=1)
    c['ln'], c['ld'] = hand((LF, LE + 1.5 * b(.16)), (LN, LT))
    c['n'], c['d'] = hand((-2, 22 + 2.0 * b(.2)), (-120, 40))
    c['lp'], c['rp'] = cs(*LP), cs(-128, -50)
    order = dict(index=0, middle=1, ring=2, pinky=3, thumb=0)
    def curl(side, f, i):
        w = 2.5 * math.sin(TAU * (t / 8 - .09 * order[f] - .06 * i))
        if side == 'l': base = dict(index=(6, 12, 8), middle=(9, 15, 10), ring=(13, 18, 12), pinky=(15, 20, 14), thumb=(-6, 4, 8))[f]
        else: base = dict(index=(8, 16, 10), middle=(18, 26, 16), ring=(26, 34, 20), pinky=(28, 36, 22), thumb=(-2, 8, 12))[f]
        return base[i] + w
    c['curl'] = curl
    return c


def main():
    args = sys.argv[sys.argv.index('--') + 1:]; name = 'AS_Battlemage_Book_Idle'
    out = next((a[4:] for a in args if a.startswith('out=')), os.path.join(ROOT, 'Saved', 'AnimPreview')); os.makedirs(out, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, 'Saved', 'SKM_Quinn.FBX')); arm = bpy.data.objects['root']
    for o in list(bpy.data.objects):
        if 'LOD1' in o.name or 'LOD2' in o.name: bpy.data.objects.remove(o)
    body = bpy.data.objects['SKM_Quinn_LOD0']; rig = Rig(arm); n = round(LENGTH * FPS); poses, rows = [], []
    for k in range(n + 1):
        info = {}; poses.append(rig.solve(pose((k % n) / FPS), info)); rows.append(info)
    for k in ('short_r', 'short_l', 'leg_r', 'leg_l', 'wrist_r', 'wrist_l', 'twist_r', 'twist_l'):
        v = [abs(r[k]) for r in rows]; print('  %-8s max %6.2f' % (k, max(v)))
    q = lambda R, b: (R[b] @ rig.R0[b]).to_quaternion()
    print('  biggest one-frame turn %.2f deg' % max(math.degrees(2 * math.acos(min(1, abs(q(poses[i][0], b).dot(q(poses[i + 1][0], b)))))) for i in range(n) for b in ('head', 'hand_l', 'hand_r', 'spine_05', 'lowerarm_l', 'thigh_l')))
    # the open book: upright over the palm, pages toward her and the camera behind her
    R, P = poses[0]; H = Matrix.Translation(P['hand_l']) @ (R['hand_l'] @ rig.R0['hand_l']).to_4x4()
    palm = H @ Vector((10, 3, 0)); Bk = book(palm, P['head'])
    F = Matrix.Diagonal((1, -1, 1, 1)); S = F @ (H.inverted() @ Bk) @ F; r = S.to_3x3()
    print('SOCKET Battlemage_Book_Open hand_l loc', [round(v, 3) for v in S.translation], 'rot pitch/yaw/roll', [round(math.degrees(v), 3) for v in (math.asin(max(-1, min(1, r[2][0]))), math.atan2(r[1][0], r[0][0]), math.atan2(-r[2][1], r[2][2]))])
    if 'sheet' in args: return rig, arm, body, poses, H.inverted() @ Bk, out
    if 'export' in args:
        arm.animation_data_clear(); act = bpy.data.actions.new(name); arm.animation_data_create().action = act; rig.q = {}
        for k, p in enumerate(poses): rig.apply(*p, fr=k)
        sc = bpy.context.scene; sc.frame_start, sc.frame_end = 0, n; sc.render.fps, sc.render.fps_base = FPS, 1
        for o in bpy.data.objects: o.select_set(o is arm or (o is body and 'mesh' in args))
        bpy.ops.export_scene.fbx(filepath=os.path.join(out, name + '.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=True,
            bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z')
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out, name + '.blend'), compress=True)


def book(palm, head):
    """Book frame: -Y = the side with the pages, Z = up. Above and a little past the palm, turned to her, leaning back 15 degrees."""
    c = palm + Vector((3, -5, 24)); to = head - c; to.z = 0; to = (to.normalized() * .3 + Vector((0, .7, 0))).normalized()
    y = -(to * math.cos(math.radians(15)) + Vector((0, 0, math.sin(math.radians(15))))); z = Vector((0, 0, 1)); z = (z - y * z.dot(y)).normalized(); x = y.cross(z)
    return Matrix(((x.x, y.x, z.x, c.x), (x.y, y.y, z.y, c.y), (x.z, y.z, z.z, c.z), (0, 0, 0, 1)))


if __name__ == '__main__': RES = main()
