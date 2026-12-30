"""Poses for palm_anim.py: the Deadeye flicks her war fan shut and slides it onto her right thigh. Same keys as monk_palms.py.
fold = when the fan snaps shut in her hand (Fold Weapon notify), notify = when it goes onto the thigh (Holster Weapon notify).
SEAT puts the hand where the closed fan sits on the thigh, worked out from the sockets on SKM_Quinn: Deadeye_Fan_Draw + Deadeye_Fan_Thigh. Move those and SEAT needs new numbers.
Not stiff: the poses are only targets. Chest, arms and head chase them on springs, one after another, like the fan attacks (see crossbowman_chakrams.py)."""
import math
from monk_palms import REST
SPRING = dict(chest=(.05, 4.6, .74), r=(.03, 6.6, .70), l=(.02, 3.4, .72), head=(.05, 4.5, .9))      # head start in seconds, speed, bounce
LEFT = dict(REST)
HOLD = dict(LEFT, syaw=-4, spit=3, raz=-20, rr=38, rh=116, rf=(4, 22), rp=(92, -6), re=(-125, -55), rcurl=.95)
COCK = dict(LEFT, syaw=10, spit=1, srol=2, hyaw=2, hpit=3, raz=2, rr=40, rh=128, rf=(48, 50), rp=(128, -26), re=(-105, -40), rcurl=.95, laz=58, lr=33, lh=101)
FLICK = dict(LEFT, syaw=-14, spit=7, srol=-3, hyaw=-4, hpit=6, raz=-36, rr=50, rh=119, rf=(-46, -16), rp=(40, -72), re=(-125, -35), rcurl=.98, laz=62, lr=36, lh=104)
SWING = dict(LEFT, syaw=-20, spit=5, srol=-5, hyaw=-12, hpit=10, raz=-58, rr=44, rh=112, rf=(-60, -34), rp=(150, -44), re=(-168, -5), rcurl=.95, laz=54, lr=34, lh=103)
ABOVE = dict(LEFT, syaw=-14, spit=5, srol=-5, hyaw=-18, hpit=16, raz=-80, rr=27, rh=110, rf=(-84, -52), rp=(174, -4), re=(-176, 0), rcurl=.95)
SEAT = dict(LEFT, syaw=-9, spit=6, srol=-6, hyaw=-14, hpit=16, raz=-81.8, rr=19.7, rh=97.1, rf=(-94.9, -50.8), rp=(180, 4), re=(-178, -20), rcurl=.95)
LET = dict(LEFT, syaw=-4, spit=4, srol=-2, hyaw=-4, hpit=6, raz=-66, rr=28, rh=99, rf=(-50, -52), rp=(140, -14), re=(-150, -30), rcurl=.35)
KEYS = [(0, HOLD), (.13, COCK), (.17, COCK), (.27, FLICK), (.31, FLICK), (.42, SWING), (.53, ABOVE), (.62, SEAT), (.70, SEAT), (.86, LET), (1.2, REST)]


def vec(az, el): a, e = math.radians(az), math.radians(el); return [math.cos(e) * math.sin(a), -math.cos(e) * math.cos(a), math.sin(e)]
def smooth(keys, length, fps=60, sub=6):
    """The keys, chased by springs: one pose per frame."""
    from bisect import bisect_right
    ks = sorted({k for _, p in keys for k in p}); T = [t for t, _ in keys]; dirs = [k for k in ks if k[1:] in ('f', 'p', 'e')]
    flat = [{**{k: p[k] for k in ks if k not in dirs}, **{(k, i): v for k in dirs for i, v in enumerate(vec(*p[k]))}} for _, p in keys]
    def grp(k): n = k if isinstance(k, str) else k[0]; return 'head' if n[0] == 'h' else 'chest' if n[0] == 's' else n[0]
    def at(k, t):
        i = max(0, min(len(T) - 2, bisect_right(T, t) - 1)); u = max(0, min(1, (t - T[i]) / (T[i + 1] - T[i]))); return flat[i][k] + (flat[i + 1][k] - flat[i][k]) * u * u * (3 - 2 * u)
    S = {k: [flat[0][k], 0.] for k in flat[0]}; out = []; dt = 1 / fps / sub
    for f in range(round(length * fps) + 1):
        p = {k: S[k][0] for k in S if isinstance(k, str)}
        for k in dirs:
            v = [S[(k, i)][0] for i in range(3)]; n = math.sqrt(sum(a * a for a in v)); v = [a / n for a in v]; p[k] = (math.degrees(math.atan2(v[0], -v[1])), math.degrees(math.asin(max(-1, min(1, v[2])))))
        out.append((f / fps, p))
        for j in range(sub):
            t = f / fps + j * dt
            for k, s in S.items():
                lead, q, z = SPRING[grp(k)]; w = 2 * math.pi * q; g = at(k, t + lead); gv = (at(k, t + lead + .004) - at(k, t + lead - .004)) / .008; s[1] += (w * w * (g - s[0]) + 2 * z * w * (gv * .7 - s[1])) * dt; s[0] += s[1] * dt
    return out


CLIPS = {'AS_Deadeye_Holster': dict(length=1.2, fold=.25, notify=.63, sheet=(0, .15, .26, .42, .54, .64, .85), keys=smooth(KEYS, 1.2))}
