"""The Crossbowman's chakrams: discus throws (AS_Crossbowman_Ranged_01 / _02, left click) and the close combo (AS_Crossbowman_Melee_01 to 04, right click).
Combo reference: Elden Ring's cirque moveset (user's clip, 2026-12-28): 1 chop from high right to low left, 2 both rings sweep back to the right, 3 chop from high left to low right, 4 a full spin into an overhead chop.
Throws: a discus throw. The hips turn first, the long arm follows, and the back leg swings through after the release (a discus thrower's "reverse"), which winds up the throw with the other arm.
Not stiff (user, 2026-12-28): the poses are only targets. Hips, chest, arms and wrists chase them one after another on springs (SPRING), so they overlap, whip and overshoot. Arms reach from the shoulders, stances are wide, and the hips sink until the longest leg is nearly straight."""
import math

FPS = 60
# how each part chases its pose: (head start in seconds, speed, bounce: 1 = none, lower = more overshoot)
SPRING = dict(hips=(.035, 6.5, .80), chest=(.022, 6.0, .68), arm=(.012, 6.2, .58), head=(.03, 5, .9), turn=(.02, 9, 1.0))
GROUP = {'pyaw': 'hips', 'ppit': 'hips', 'pz': 'hips', 'wx': 'hips', 'wy': 'hips', 'syaw': 'chest', 'spit': 'chest', 'srol': 'chest', 'hyaw': 'head', 'hpit': 'head', 'turn': 'turn'}
GROUP.update({s + k: 'arm' for s in 'lr' for k in ('az', 'el', 'ext', 'tw')})


def P(cy, pit, rol, hip, pz, R, L, wx=0, wy=0, turn=0, head=4):
    """chest yaw / lean / side lean, hip yaw, hips up; arms from the shoulder: (azimuth, elevation, how straight, palm turn); body over the floor; spin"""
    d = dict(syaw=cy - hip, spit=pit * .75, srol=rol, pyaw=hip, ppit=pit * .3, pz=pz, hyaw=0, hpit=head, wx=wx, wy=wy, turn=turn)
    for s, (az, el, ext, tw) in (('r', R), ('l', L)): d.update({s + 'az': az, s + 'el': el, s + 'ext': ext, s + 'tw': tw})
    return d
def ease(p, q, t): return {k: p[k] + (q[k] - p[k]) * t for k in p}
def flip(p):
    o = dict(p)
    for k in ('syaw', 'srol', 'pyaw', 'wx', 'turn'): o[k] = -p[k]
    for k in ('az', 'el', 'ext', 'tw'):
        for a, b in ('lr', 'rl'): o[a + k] = -p[b + k] if k == 'az' else p[b + k]
    return o
def go(p, **k): return dict(p, **k)
STAND = P(-10, 7, 0, -6, -9, (-58, -48, .80, 0), (58, -48, .80, 0))

# ---------------------------------------------------------------- throws. Left foot in front for the right arm, then the right leg swings through
COCK = P(-74, 10, -10, -34, -16, (-168, -22, .97, 0), (-8, 8, .93, 0), wx=-6, wy=-20)
DEEP = P(-92, 16, -15, -40, -24, (-190, -30, .98, 0), (-24, 14, .95, 0), wx=-9, wy=-27)
SWEEP = P(-34, 12, -6, 12, -20, (-112, -18, .985, 15), (55, 6, .95, 0), wx=0, wy=4)
REL = P(26, 10, 8, 30, -12, (-14, 12, .985, 25), (112, -6, .95, 0), wx=5, wy=17)
FOLLOW = P(78, 22, 14, 44, -18, (62, 16, .95, 30), (150, -12, .96, 0), wx=5, wy=12)
RELEASE = .27
THROW_R = [(0, ease(COCK, DEEP, .55)), (.10, DEEP), (.19, SWEEP), (.26, REL), (.34, FOLLOW), (.62, flip(COCK)), (.80, ease(flip(COCK), flip(DEEP), .55)), (1.02, flip(COCK)), (1.45, STAND)]
THROW_L = [(t, flip(p)) for t, p in THROW_R[:-1]] + [(1.45, STAND)]
THROW_FEET = dict(l=(20, 44, 6), r=(-24, -48, -52))
THROW_STEPS = dict(r=[(.31, .53, -20, 44, -6, 13)], l=[(.45, .64, 24, -48, 52, 7)])
def mirror(d): return {b: [(t0, t1, -x, y, -a, h) for t0, t1, x, y, a, h in d[a_]] if isinstance(d[a_], list) else (-d[a_][0], d[a_][1], -d[a_][2]) for a_, b in ('lr', 'rl')}
THROWS = [dict(name='AS_Crossbowman_Ranged_01', length=1.45, hand=.80, keys=THROW_R, feet=THROW_FEET, steps=THROW_STEPS),
          dict(name='AS_Crossbowman_Ranged_02', length=1.45, hand=.80, keys=THROW_L, feet=mirror(THROW_FEET), steps=mirror(THROW_STEPS))]

# ---------------------------------------------------------------- close combo. y = forward from where each attack starts
TOP1 = P(-68, -16, -14, -30, -12, (-128, 52, .80, 0), (28, 6, .93, 0), wx=-6, wy=-8)
CUT1 = P(6, 24, 6, 14, -28, (-18, 14, .985, 10), (95, -10, .95, 0), wx=0, wy=46)
END1 = P(74, 50, 14, 36, -40, (66, -34, .98, 10), (152, 12, .96, 0), wx=6, wy=62, head=-6)
COIL2 = P(88, 50, 15, 42, -42, (84, -36, .95, 10), (170, 14, .96, 0), wx=7, wy=6, head=-6)
CUT2 = P(4, 20, 0, 4, -28, (-14, -10, .985, 0), (66, -14, .96, 0), wx=0, wy=32)
END2 = P(-84, -2, -12, -36, -18, (-150, 18, .97, 0), (-34, -2, .96, 0), wx=-7, wy=48)
TOP3 = P(66, -16, 14, 28, -12, (-30, 4, .94, 0), (126, 52, .80, 0), wx=6, wy=6)
CUT3 = P(-6, 24, -6, -14, -28, (-96, -10, .95, 0), (18, 14, .985, 10), wx=0, wy=52)
END3 = P(-74, 50, -14, -36, -40, (-152, 12, .96, 0), (-66, -34, .98, 10), wx=-6, wy=66, head=-6)
COIL4 = P(-90, 44, -14, -42, -40, (-172, 6, .96, 0), (-84, -30, .95, 10), wx=-7, wy=2, head=-4)
SPIN_A = P(-34, 18, 8, 6, -30, (-104, -8, .985, 0), (72, -8, .985, 0), wx=-10, wy=20, turn=95)
SPIN_B = P(-22, 12, 8, 6, -24, (-108, 2, .985, 0), (80, 0, .985, 0), wx=-9, wy=30, turn=230)
TOP4 = P(-62, -24, -10, -26, -8, (-122, 60, .78, 0), (30, 22, .95, 0), wx=-5, wy=36, turn=350)
CUT4 = P(4, 34, 4, 10, -32, (-14, 12, .985, 10), (100, 0, .96, 0), wx=0, wy=74, turn=360)
END4 = P(46, 62, 10, 26, -46, (6, -46, .985, 10), (150, 24, .97, 0), wx=3, wy=88, turn=360, head=-8)
def idle(y, turn=0): return go(STAND, wy=y, turn=turn)

# steps per foot: (lifts, lands, x, y, yaw, height). Between steps the foot is locked to the floor. root = how far the character moves (time, cm). hand = when the next attack takes over.
MELEE = [
 dict(name='AS_Crossbowman_Melee_01', length=1.15, hand=.45, root=[(0, 0), (.08, 1), (.33, 58), (.44, 62)], keys=[(0, STAND), (.14, TOP1), (.20, ease(TOP1, CUT1, .05)), (.28, CUT1), (.35, END1), (.48, ease(END1, go(COIL2, wy=68), .8)), (1.15, idle(62))],
      steps=dict(l=[(.07, .27, 22, 104, 6, 16), (.74, .92, 13, 70, 6, 8)], r=[(.26, .40, -26, 2, -58, 6), (.86, 1.04, -14, 48, -35, 8)])),
 dict(name='AS_Crossbowman_Melee_02', length=1.1, hand=.40, root=[(0, 0), (.05, 1), (.27, 48), (.36, 52)], keys=[(.10, COIL2), (.14, ease(COIL2, CUT2, .05)), (.21, CUT2), (.28, END2), (.44, go(ease(END2, go(TOP3, wy=58), .22), wy=51)), (1.1, idle(52))],
      steps=dict(r=[(.04, .21, -26, 88, -4, 14), (.84, 1.02, -14, 38, -35, 8)], l=[(.18, .32, 26, -8, 58, 6), (.68, .86, 13, 60, 6, 8)])),
 dict(name='AS_Crossbowman_Melee_03', length=1.15, hand=.49, root=[(0, 0), (.10, 2), (.36, 58), (.47, 62)], keys=[(.18, TOP3), (.24, ease(TOP3, CUT3, .05)), (.32, CUT3), (.39, END3), (.52, ease(END3, go(COIL4, wy=64), .8)), (1.15, idle(62))],
      steps=dict(r=[(.10, .31, -22, 104, -6, 17), (.78, .96, -14, 48, -35, 8)], l=[(.29, .43, 26, 2, 58, 6), (.90, 1.08, 13, 70, 6, 8)])),
 dict(name='AS_Crossbowman_Melee_04', length=1.7, hand=None, root=[(0, 0), (.15, 1), (.66, 74), (.76, 78)], keys=[(.12, COIL4), (.16, ease(COIL4, SPIN_A, .05)), (.29, SPIN_A), (.39, SPIN_B), (.52, TOP4), (.59, ease(TOP4, CUT4, .05)), (.66, CUT4), (.73, END4), (1.05, ease(END4, idle(78, 360), .08)), (1.7, idle(78, 360))],
      steps=dict(l=[(.17, .47, 20, 122, 368, 14), (1.16, 1.34, 13, 86, 366, 8)], r=[(.55, .71, -26, 22, 306, 8), (1.36, 1.54, -14, 64, 325, 8)]), spin=(.17, .47))]
FEET0 = dict(l=(13, 8, 6), r=(-14, -14, -35))


def smooth(u): u = max(0, min(1, u)); return u * u * (3 - 2 * u)
def foot(start, steps, t):
    """where a foot is at time t: (x, y, yaw, height, heel lift)"""
    x, y, a = start
    for t0, t1, x1, y1, a1, h, *side in steps:       # side (optional) = swings out this many cm to her left on the way
        if t >= t1: x, y, a = x1, y1, a1
        elif t > t0:
            u = (t - t0) / (t1 - t0); e = smooth(u) * .6 + u * .4
            return x + (x1 - x) * e + (side[0] * math.sin(math.pi * e) if side else 0), y + (y1 - y) * e, a + (a1 - a) * e, h * (4 * u * (1 - u)) ** .8, 34 * math.sin(math.pi * u) * (1 - u)
        else: break
    return x, y, a, 0, 0


def play(clips, poses_at, pchip, solve, rig, legs, chain=True):
    """Every clip as a list of (R, P, root forward cm). A clip starts with the pose AND the speed of the one before at its hand-over. Returns [(clip, frames)]."""
    out = []; feet = dict(FEET0); state = None; first = None; SUB = 4
    for c in clips:
        feet = dict(c['feet']) if 'feet' in c else feet; keys = list(c['keys'])
        if first: keys.insert(0, (0, first)) if keys[0][0] > 0 else None
        ch = {k: ([t for t, _ in keys], [p[k] for _, p in keys]) for k in STAND}; N = round(c['length'] * FPS) + 1
        if state is None or 'feet' in c and not chain: state = {k: [v[1][0], 0.] for k, v in ch.items()}
        for k in ('rel', 'lel'): state[k][0] += round((ch[k][1][0] - state[k][0]) / 360) * 360      # an overhand arm goes all the way around: same direction, one turn less
        S = {k: list(v) for k, v in state.items()}; tr = []; root = c.get('root', [(0, 0)]); keep = None
        for i in range(N):
            tr.append({k: tuple(v) for k, v in S.items()})
            for j in range(SUB):
                t = (i + j / SUB) / FPS; dt = 1 / FPS / SUB
                for k, (ts, vs) in ch.items():
                    lead, f, z = SPRING[GROUP[k]]; w = 2 * math.pi * f; x, v = S[k]; h = .004
                    g = pchip(ts, vs, t + lead); gv = (pchip(ts, vs, t + lead + h) - pchip(ts, vs, t + lead - h)) / (2 * h)     # chase the pose and most of its speed: quick, with a little overshoot
                    a = w * w * (g - x) + 2 * z * w * (gv * .55 - v); v += a * dt; S[k] = [x + v * dt, v]
        def feet_at(t, p):
            F = {s: foot(feet[s], c['steps'][s], t) for s in 'lr'}
            if 'spin' in c:       # the right foot stays and turns, the left one swings around it
                a, b = c['spin']; rx, ry, ra = feet['r']; u = smooth((t - a) / (b - a)) * .5 + max(0, min(1, (t - a) / (b - a))) * .5
                if t < c['steps']['r'][0][0]: F['r'] = (rx, ry, ra + (348 - ra) * u, 0, 20 * math.sin(math.pi * u))
                if a < t < b:
                    sx, sy, sa = feet['l']; _, _, ex, ey, ea, h = c['steps']['l'][0]; A0, A1 = math.atan2(sx - rx, sy - ry), math.atan2(ex - rx, ey - ry) + 2 * math.pi; r0, r1 = math.hypot(sx - rx, sy - ry), math.hypot(ex - rx, ey - ry)
                    A = A0 + (A1 - A0) * u; rr = r0 + (r1 - r0) * u - 22 * math.sin(math.pi * u); F['l'] = (rx + math.sin(A) * rr, ry + math.cos(A) * rr, sa + (ea - sa) * u, h * math.sin(math.pi * u) ** .6, 14 * math.sin(math.pi * u))
            return F
        PP = []
        for i in range(N):
            t = i / FPS; p = {k: v[0] for k, v in tr[i].items()}; p.update(auto=1, legs=1, lf=None, rf=None)
            for s, sg in (('l', 1), ('r', -1)):
                va, ve = tr[i][s + 'az'][1], tr[i][s + 'el'][1]; p[s + 'wb'] = max(-34, min(34, -.030 * va)); p[s + 'curl'] = .95      # the wrist trails behind the arm and flicks through at the end
                p[s + 'ext'] = max(.6, min(.985, p[s + 'ext'])); e = math.radians(p['pyaw'] + p['syaw'] + sg * 75); p[s + 'e'] = (math.degrees(e), pchip(*zip(*c['elbow'][s]), t) if 'elbow' in c else -55)
                if 'curl' in c: p[s + 'curl'] = pchip(*zip(*c['curl'][s]), t)      # optional per hand: elbow height (degrees) and how closed the fingers are
                if 'flick' in c: p[s + 'wb'] = max(-38, min(38, c['flick'] * ve))      # overhand: the wrist follows the arm's up and down
                p[s + 'f'], p[s + 'p'] = (0, 0), (0, -90)
            for s, v in feet_at(t, p).items(): p[s + 'fx'], p[s + 'fy'], p[s + 'fyaw'], p[s + 'fz'], p[s + 'fp'] = v
            PP.append(p)
        drop, lift = legs(PP)
        fr = []; info = {}; worst = {}
        for i, p in enumerate(PP):
            p['pz'] += drop[i]
            for s in 'lr': p[s + 'fp'] = max(p[s + 'fp'], lift[s][i])
            q = poses_at([(0, {k: v for k, v in p.items()})])(0); info = {}; R, Q = solve(rig, q, info); fr.append((R, Q, pchip([a for a, _ in root], [b for _, b in root], i / FPS)))
            for a, b in info.items():
                if abs(b) > abs(worst.get(a, (0, 0))[0]): worst[a] = (round(b), i)
        print('==', c['name'], len(fr), worst, 'lowest hips %.0f' % min(p['pz'] for p in PP)); out.append((c, fr))
        if c['hand']:
            H = round(c['hand'] * FPS); D = fr[H][2]; state = {k: list(v) for k, v in tr[H].items()}; state['wy'][0] -= D; full = round(state['turn'][0] / 360) * 360; state['turn'][0] -= full; first = {k: v[0] for k, v in state.items()}
            feet = {s: (lambda f: (f[0], f[1] - D, f[2] - full))(foot(feet[s], c['steps'][s], c['hand'])) for s in 'lr'}
    return out


def leg_fit(rig, gauss):
    """Sinks the hips until the longest leg is just about straight, and lifts the heel of a leg that is still too far away."""
    P0 = rig.P0; L = (P0['calf_l'] - P0['thigh_l']).length + (P0['foot_l'] - P0['calf_l']).length; hz = P0['thigh_l'].z; fz = P0['foot_l'].z; hx = abs(P0['thigh_l'].x); oy = P0['pelvis'].y
    def fit(PP):
        need = []; lift = {s: [] for s in 'lr'}
        for p in PP:
            a = math.radians(p['pyaw'] + p['turn']); n = 0
            for s, sg in (('l', 1), ('r', -1)):
                x = p['wx'] + sg * hx * math.cos(a); y = p['wy'] + sg * hx * math.sin(a) * -1; d = math.hypot(p[s + 'fx'] - x, p[s + 'fy'] - y - (P0['foot_l'].y - oy) * 0); h = hz + p['pz'] - fz - p[s + 'fz']
                m = L * .975; want = math.sqrt(max(0, m * m - min(d, m * .93) ** 2)); n = min(n, want - h)
            need.append(n)
        import numpy as np
        g = gauss(np.array(need), 2.5); drop = np.minimum(g, 0) if len(g) else g
        for i, p in enumerate(PP):
            a = math.radians(p['pyaw'] + p['turn'])
            for s, sg in (('l', 1), ('r', -1)):
                x = p['wx'] + sg * hx * math.cos(a); y = p['wy'] - sg * hx * math.sin(a); d = math.hypot(p[s + 'fx'] - x, p[s + 'fy'] - y); h = hz + p['pz'] + drop[i] - fz - p[s + 'fz']; back = p['wy'] - p[s + 'fy']
                over = math.hypot(d, h) - L * .97; lift[s].append(max(0, min(48, over * 4.5)) if back > 0 else 0)
        for s in 'lr': lift[s] = gauss(np.array(lift[s]), 1.5)
        return drop, lift
    return fit


def export_all(folder, combo, shots):
    """Run: blender -b --factory-startup --python SourceArt/Scripts/Animations/crossbowman_chakrams.py -- [out=<folder>]     Writes a combo (with root motion) and two shots that take turns. Also used by deadeye_fan.py."""
    import bpy, sys, os
    here = os.path.dirname(os.path.abspath(__file__)); g = {'__name__': 'palm_anim', '__file__': os.path.join(here, 'palm_anim.py')}
    exec(compile(open(g['__file__']).read(), g['__file__'], 'exec'), g); import numpy as np; from mathutils import Vector
    out = next((a[4:] for a in sys.argv if a.startswith('out=')), os.path.join(g['ROOT'], 'SourceArt', 'Animations', folder)); os.makedirs(out, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=os.path.join(g['ROOT'], 'Saved', 'SKM_Quinn.FBX')); arm = bpy.data.objects['root']
    for o in list(bpy.data.objects):
        if 'LOD1' in o.name or 'LOD2' in o.name: bpy.data.objects.remove(o)
    body = bpy.data.objects['SKM_Quinn_LOD0']; rig = g['Rig'](arm); u = arm.scale[1]; sc = bpy.context.scene; sc.render.fps, sc.render.fps_base = FPS, 1
    def gauss(a, sigma):
        r = int(4 * sigma + .5); k = np.exp(-.5 * (np.arange(-r, r + 1) / sigma) ** 2); return np.convolve(np.pad(a, r, mode='edge'), k / k.sum(), 'valid')
    # the first throw of the export starts wound up; Right, Left, Right again, so both clips start with the other one's speed
    clips = play(combo, g['poses_at'], g['pchip'], g['solve'], rig, leg_fit(rig, gauss)) + play([shots[0], shots[1], shots[0]], g['poses_at'], g['pchip'], g['solve'], rig, leg_fit(rig, gauss))[1:]
    for c, frames in clips:
        name = c['name']; arm.animation_data_clear(); arm.animation_data_create().action = bpy.data.actions.new(name); rig.q = {}
        for k, (R, Q, y) in enumerate(frames):
            Q = {b: v if b == 'root' or b.startswith('ik_') and not b.startswith(('ik_foot_', 'ik_hand_')) else v + Vector((0, y, 0)) for b, v in Q.items()}
            for b in ('ik_foot_root', 'ik_hand_root'):
                if b in Q: Q[b] = rig.P0[b].copy()
            rig.apply(R, Q, fr=k); arm.location = (0, -y * u, 0); arm.keyframe_insert('location', frame=k)
        sc.frame_start, sc.frame_end = 0, len(frames) - 1
        for o in bpy.data.objects: o.select_set(o in (arm, body))
        bpy.ops.export_scene.fbx(filepath=os.path.join(out, name + '.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=True,
            bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z')
        print('exported', name, len(frames), 'frames, moves %.0f cm' % frames[-1][2])


if __name__ == '__main__': export_all('Crossbowman', MELEE, THROWS)
