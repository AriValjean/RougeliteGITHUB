"""Poses for palm_anim.py. Per hand (l / r): az, r, h = where the wrist is (azimuth, distance from the body's middle, height), f = finger direction, p = palm direction,
e = elbow direction (each azimuth, elevation), curl = fingers (0 straight, 1 fist). s* = spine (yaw, pitch, roll), h* = head. release = when the shot leaves (Release Shot notify)."""
REST = dict(syaw=0, spit=3, srol=0, hyaw=0, hpit=2, laz=48, lr=30, lh=98, lf=(10, -50), lp=(-90, 0), le=(130, -35), lcurl=.3, raz=-48, rr=30, rh=98, rf=(-10, -50), rp=(90, 0), re=(-130, -35), rcurl=.3)


def mirror(p):
    o = {}
    for k, v in p.items():
        if k in ('syaw', 'srol', 'hyaw'): o[k] = -v
        elif k in ('spit', 'hpit'): o[k] = v
        else:
            k2 = {'l': 'r', 'r': 'l'}[k[0]] + k[1:]
            o[k2] = (-v[0], v[1]) if isinstance(v, tuple) else -v if k[1:] == 'az' else v
    return o


WIND = dict(syaw=58, spit=0, srol=-2, hyaw=6, hpit=2, laz=78, lr=31, lh=122, lf=(10, 55), lp=(5, -35), le=(165, -25), lcurl=.12, raz=8, rr=40, rh=112, rf=(35, 25), rp=(60, -50), re=(-100, -50), rcurl=.15)
OUT = dict(syaw=-34, spit=6, srol=3, hyaw=-4, hpit=2, laz=-1, lr=60, lh=139, lf=(0, 76), lp=(0, -14), le=(95, -60), lcurl=.06, raz=-62, rr=27, rh=101, rf=(0, 12), rp=(75, 40), re=(-165, -15), rcurl=.15)
# The palm stays out until .72, longer than the time between two shots (.67), so while shooting the next palm starts from here and the hands never drop to the hips.
# The first pose is already half wound up for the same reason: the montage's blend in carries the hands there from the last palm (or from idle).
LEFT = [(0, dict(WIND, syaw=34, laz=66, lr=33, lh=120)), (.08, WIND), (.15, OUT), (.19, dict(OUT, syaw=-38, lr=61)), (.72, dict(OUT, syaw=-33, lr=58, lh=138)), (1.05, REST)]
GATHER = dict(syaw=0, spit=-9, srol=0, hyaw=0, hpit=2, laz=42, lr=26, lh=150, lf=(15, 65), lp=(0, -20), le=(120, -45), lcurl=.12, raz=-42, rr=26, rh=150, rf=(-15, 65), rp=(0, -20), re=(-120, -45), rcurl=.12)
PUSH = dict(syaw=0, spit=15, srol=0, hyaw=0, hpit=2, laz=10, lr=60, lh=134, lf=(-22, 68), lp=(0, -14), le=(110, -50), lcurl=.05, raz=-10, rr=60, rh=134, rf=(22, 68), rp=(0, -14), re=(-110, -50), rcurl=.05)
CLIPS = {
    'AS_Monk_Palm_Left': dict(length=1.05, release=.15, sheet=(0, .15, .66, .9), keys=LEFT),
    'AS_Monk_Palm_Right': dict(length=1.05, release=.15, sheet=(0, .15, .66, .9), keys=[(t, mirror(p)) for t, p in LEFT]),
    'AS_Monk_Palm_Both': dict(length=.80, release=.18, sheet=(.1, .18, .4, .65), keys=[
        (0, dict(REST, spit=0, lh=112, rh=112)), (.10, GATHER), (.18, PUSH), (.22, dict(PUSH, spit=17)), (.46, dict(PUSH, spit=13, lr=57, rr=57)), (.80, REST)]),
}
