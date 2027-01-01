"""Poses for palm_anim.py: the Rogue swings her sword down across the front into the sheath on her right hip while the left hand drops the pistol into its thigh holster. Same keys as monk_palms.py.
notify = when both weapons leave the hands (Holster Weapon notify, Glide Time = glide: the sword's last turn into the hip spot would need a broken wrist, so it covers that by itself).
The left arm uses the Daredevil's pistol poses (same holster spot). Springs: see deadeye_holster.py."""
import deadeye_holster as D
import daredevil_holsters as P
from monk_palms import REST
SPRING = dict(chest=(.05, 4.6, .72), r=(.03, 6.4, .74), l=(.03, 6.4, .85), head=(.05, 4.5, .9))
left = lambda p: {k: v for k, v in p.items() if k[0] == 'l'}
READY = dict(left(P.PULL), syaw=-6, spit=4, srol=0, hyaw=2, hpit=3, raz=-34, rr=42, rh=110, rf=(-8, 14), rp=(82, 4), re=(-125, -50), rcurl=.95)
RAISE = dict(left(P.TURN), syaw=-14, spit=1, srol=-2, hyaw=4, hpit=2, raz=-46, rr=48, rh=126, rf=(-16, 34), rp=(66, 12), re=(-130, -35), rcurl=.95)
CROSS = dict(left(P.TURN), syaw=12, spit=8, srol=2, hyaw=-6, hpit=8, raz=-16, rr=52, rh=116, rf=(6, -14), rp=(20, -76), re=(-105, -15), rcurl=.95)
SWEEP = dict(left(P.ABOVE), syaw=2, spit=9, srol=-2, hyaw=-12, hpit=12, raz=-48, rr=49, rh=112, rf=(-14, -36), rp=(-62, -34), re=(-112, 14), rcurl=.95)
SEAT = dict(left(P.SEAT), syaw=-10, spit=6, srol=-6, hyaw=-16, hpit=13, raz=-86, rr=25, rh=106, rf=(-6, -34), rp=(-84, -8), re=(-118, 22), rcurl=.9)
LET = dict(left(P.RELAX), syaw=-4, spit=4, srol=-2, hyaw=-4, hpit=6, raz=-70, rr=29, rh=102, rf=(-14, -50), rp=(60, -20), re=(-135, -20), rcurl=.35)
KEYS = [(0, READY), (.13, RAISE), (.17, RAISE), (.27, CROSS), (.37, SWEEP), (.47, SEAT), (.55, SEAT), (.74, LET), (1.1, REST)]


def clip(keys, length, **k):
    old = D.SPRING; D.SPRING = SPRING
    try: return dict(length=length, keys=D.smooth(keys, length), **k)
    finally: D.SPRING = old
CLIPS = {'AS_Rogue_Holster': clip(KEYS, 1.1, notify=.48, glide=.12, sheet=(0, .16, .27, .37, .48, .6, .8))}
