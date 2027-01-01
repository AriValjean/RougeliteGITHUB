"""Poses for palm_anim.py: the Crossbowman sweeps both chakrams up and flicks them back over her shoulders; they glide onto her back by themselves. Same keys as monk_palms.py, given for the right arm, the left one mirrors it.
notify = when the rings leave the hands (Holster Weapon notify, Glide Time = GLIDE). Her hands can't reach the holsters (middle of the back), so the last part is the rings' own flight, like the throw that comes back.
Springs: see deadeye_holster.py."""
from monk_palms import REST, mirror
import deadeye_holster as D
GLIDE = .20


def both(l=None, **k):
    """The same pose for both arms, given for the right one. l = what the left arm does differently."""
    o = {}
    for a, v in k.items(): o.update({a: v} if a in ('syaw', 'spit', 'srol', 'hyaw', 'hpit') else {'r' + a: v, **mirror({'r' + a: v})})
    return o
HOLD = both(syaw=-4, spit=4, srol=0, hyaw=0, hpit=2, az=-46, r=40, h=106, f=(-10, 2), p=(88, 0), e=(-150, -50), curl=.95)
LOW = both(syaw=-3, spit=13, srol=0, hyaw=0, hpit=2, az=-86, r=48, h=101, f=(-62, -38), p=(40, -20), e=(-170, -10), curl=.95)
WIDE = both(syaw=2, spit=1, srol=0, hyaw=0, hpit=-2, az=-80, r=66, h=136, f=(-78, 14), p=(12, 0), e=(-150, -50), curl=.95)
HIGH = both(syaw=0, spit=-7, srol=0, hyaw=0, hpit=-5, az=-64, r=46, h=172, f=(-100, 62), p=(-10, 28), e=(-80, 5), curl=.95)
BACK = both(syaw=0, spit=-4, srol=0, hyaw=0, hpit=2, az=-98, r=25, h=161, f=(-172, 22), p=(-20, 66), e=(-48, 40), curl=.9)
LET = both(syaw=0, spit=5, srol=0, hyaw=0, hpit=7, az=-88, r=29, h=157, f=(-165, -12), p=(-40, 78), e=(-50, 35), curl=.2)
DOWN = both(syaw=0, spit=7, srol=0, hyaw=0, hpit=6, az=-58, r=40, h=118, f=(-30, -10), p=(70, -30), e=(-120, -40), curl=.3)
KEYS = [(0, HOLD), (.14, LOW), (.19, LOW), (.31, WIDE), (.42, HIGH), (.52, BACK), (.57, BACK), (.68, LET), (.88, DOWN), (1.25, REST)]
SPRING = dict(chest=(.06, 4.2, .66), r=(.03, 5.6, .72), l=(.012, 5.4, .72), head=(.05, 4.5, .9))      # the left arm trails a little


def keys():
    old = D.SPRING; D.SPRING = SPRING
    try: return D.smooth(KEYS, 1.25)
    finally: D.SPRING = old
CLIPS = {'AS_Crossbowman_Holster': dict(length=1.25, notify=.52, sheet=(0, .17, .3, .42, .52, .7, .9), keys=keys())}
