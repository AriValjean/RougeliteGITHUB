"""Poses for palm_anim.py: the Warrior sends her three flying blades with her free left hand (left click). The greataxe stays low in her right hand.
Same keys as monk_palms.py; notify = the blade shoots off (Release Shot). Three gestures in a row, and each starts where the last one ended: Sweep (right blade), Thrust (left blade), Chop from above (middle blade): the order of Spots on the Hover Weapons component.
Springs: see deadeye_holster.py."""
import deadeye_holster as D
from monk_palms import REST
AXE = dict(raz=-62, rr=36, rh=90, rf=(168, -76), rp=(80, -4), re=(-150, -30), rcurl=.95)      # head low and forward, out of the aim
BASE = dict(REST, **AXE)
SPRING = dict(chest=(.05, 4.6, .70), l=(.02, 6.6, .68), r=(.0, 3.2, .70), head=(.05, 4.5, .9))
arm = lambda **k: {'l' + a: b for a, b in k.items()}
P = lambda yaw, pit, rol, hy, hp, axe=(0, 0, 0), **k: dict(BASE, syaw=yaw, spit=pit, srol=rol, hyaw=hy, hpit=hp, **{**dict(raz=-62 + axe[0], rr=36 + axe[1], rh=90 + axe[2]), **arm(**k)})
READY = P(-6, 4, 0, 0, 2, az=36, r=40, h=112, f=(4, 18), p=(-70, -40), e=(125, -50), curl=.35)
# 1: cocked at the right shoulder, thrown out to the left
CROSS = P(-22, 8, -2, -12, 6, (4, -3, 2), az=-26, r=35, h=132, f=(-60, 8), p=(20, -66), e=(108, 0), curl=.4)
SWEEP = P(8, 5, 3, -3, 2, (-6, 2, 0), az=4, r=63, h=141, f=(4, 12), p=(-60, 34), e=(110, -40), curl=.08)
WIDE = P(24, 2, 5, -4, 1, (-14, 5, 3), az=60, r=62, h=145, f=(62, 16), p=(-30, 40), e=(145, -40), curl=.15)
# 2: from out there back to the shoulder, then the open palm straight ahead
WIDE2 = P(17, 3, 4, -3, 1, (-9, 3, 1), az=66, r=56, h=132, f=(66, -4), p=(-28, 20), e=(145, -40), curl=.25)
COIL = P(26, 0, 4, -6, 1, (-14, 4, 2), az=80, r=40, h=140, f=(28, 54), p=(10, -36), e=(160, -28), curl=.4)
THRUST = P(-18, 10, -4, 2, 4, (8, -4, -2), az=4, r=68, h=139, f=(-6, 50), p=(4, -36), e=(105, -50), curl=.05)
DROP = P(-20, 8, -3, 0, 5, (6, -3, -1), az=-6, r=58, h=126, f=(-22, 0), p=(-10, -70), e=(105, -45), curl=.25)
# 3: up over the head, then the whole arm comes down and points
HIGH = P(12, -9, 6, 0, -3, (-10, 4, 5), az=40, r=30, h=186, f=(70, 78), p=(-10, 10), e=(105, 12), curl=.2)
CHOP = P(-12, 15, -4, 2, 5, (8, -4, -4), az=2, r=69, h=136, f=(0, -4), p=(-8, -80), e=(110, -40), curl=.05)
LOW = P(-18, 19, -5, 2, 7, (10, -5, -6), az=-12, r=58, h=108, f=(-14, -26), p=(-20, -60), e=(112, -40), curl=.2)


def clip(keys, length, **k):
    old = D.SPRING; D.SPRING = SPRING
    try: return dict(length=length, keys=D.smooth(keys, length), **k)
    finally: D.SPRING = old
CLIPS = {
    'AS_Warrior_Ranged_01': clip([(0, CROSS), (.10, CROSS), (.19, SWEEP), (.27, WIDE), (.34, WIDE), (.58, WIDE2), (1.0, READY), (1.45, BASE)], 1.45, notify=.20, sheet=(0, .1, .16, .2, .3, .5, .9)),
    'AS_Warrior_Ranged_02': clip([(0, COIL), (.10, COIL), (.21, THRUST), (.34, THRUST), (.52, DROP), (1.0, READY), (1.45, BASE)], 1.45, notify=.20, sheet=(0, .1, .16, .2, .3, .5, .9)),
    'AS_Warrior_Ranged_03': clip([(0, DROP), (.12, HIGH), (.18, HIGH), (.29, CHOP), (.38, LOW), (.58, LOW), (1.05, READY), (1.5, BASE)], 1.5, notify=.27, sheet=(0, .12, .2, .27, .35, .5, .9)),
}
