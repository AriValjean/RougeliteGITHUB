"""Poses for palm_anim.py: the Daredevil's two put-aways (pistols to the hips, greatsword over the right shoulder). Same keys as monk_palms.py; notify = when the weapon snaps to its holster (Holster Weapon notify).
SEAT and BACK put the hand exactly where the weapon sits in its holster, worked out from the sockets on SKM_Quinn / SK_Mannequin: Daredevil_M1_Draw_R + Daredevil_M1_Holster_R, and Daredevil_M2_Draw + Daredevil_Sword_Holster
(the sword's holster turned half a turn around the blade, or the wrist would have to bend backwards). Move those sockets and these two poses need new numbers.
The first pose already has the hands on their way in: the montage's blend in carries them there from aiming or from idle."""
from monk_palms import REST, mirror


def both(**k):
    """The same pose for both hands, given for the right one."""
    o = {}
    for a, v in k.items(): o.update({a: v} if a in ('syaw', 'spit', 'srol', 'hyaw', 'hpit') else {'r' + a: v, **mirror({'r' + a: v})})
    return o


PULL = both(spit=3, hpit=3, az=-22, r=36, h=121, f=(4, 2), p=(90, 0), e=(-150, -50), curl=.85)
TURN = both(spit=4, hpit=8, az=-56, r=31, h=122, f=(-8, -50), p=(95, 0), e=(-155, -5), curl=.85)
ABOVE = both(spit=4, hpit=10, az=-80, r=24, h=124, f=(-20, -80), p=(98, -2), e=(-160, 5), curl=.85)
SEAT = both(spit=3, hpit=8, az=-83.3, r=22, h=115.6, f=(-116.5, -87.3), p=(101.6, -2), e=(-160, 0), curl=.85)
RELAX = both(spit=3, hpit=4, az=-72, r=29, h=108, f=(-15, -65), p=(92, 0), e=(-140, -20), curl=.4)

LEFT = dict(REST, laz=50, lr=31, lh=106, lf=(-5, -15), lp=(-90, -10), le=(130, -40), lcurl=.4)
GUARD = dict(LEFT, syaw=8, spit=3, raz=-24, rr=34, rh=116, rf=(75, 5), rp=(165, -20), re=(-110, -65), rcurl=.9)
LIFT = dict(LEFT, syaw=-6, spit=0, hyaw=4, raz=-48, rr=36, rh=160, rf=(75, 30), rp=(172, -55), re=(-80, -35), rcurl=.9)
OVER = dict(LEFT, syaw=-14, spit=2, hyaw=8, hpit=8, raz=-95, rr=25, rh=181, rf=(88, 30), rp=(20, -50), re=(-65, 25), rcurl=.9)
BACK = dict(LEFT, syaw=-14, spit=5, hyaw=8, hpit=10, raz=-141.5, rr=29.0, rh=155.3, rf=(81.0, 34.7), rp=(-8.4, -0.8), re=(-60, 30), rcurl=.9)
LET = dict(LEFT, syaw=-8, spit=3, raz=-85, rr=32, rh=158, rf=(40, 60), rp=(20, -10), re=(-75, -10), rcurl=.3)

CLIPS = {
    'AS_Daredevil_Holster_Pistols': dict(length=.90, notify=.35, sheet=(0, .13, .25, .34, .55), keys=[(0, PULL), (.13, TURN), (.25, ABOVE), (.34, SEAT), (.42, SEAT), (.60, RELAX), (.90, REST)]),
    'AS_Daredevil_Holster_Greatsword': dict(length=1.10, notify=8 / 15, sheet=(0, .2, .36, .52, .72), keys=[(0, GUARD), (.2, LIFT), (.36, OVER), (.52, BACK), (.60, BACK), (.76, LET), (1.10, REST)]),
}
