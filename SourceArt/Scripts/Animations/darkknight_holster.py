"""Poses for palm_anim.py: the Dark Knight puts the scythe on his back with the right hand. Same keys as monk_palms.py; notify = when it snaps to the holster (Holster Weapon notify).
SEAT puts the hand exactly where the scythe sits in its holster, worked out from the sockets on SKM_Quinn: Darkknight_M2_Draw_Socket + Darkknight_M2_holster.
Move those and SEAT needs new numbers."""
from monk_palms import REST
LEFT = dict(REST, laz=46, lr=34, lh=104, lf=(5, -30), lp=(-90, -5), le=(130, -40), lcurl=.4)
READY = dict(REST, rcurl=.9)
UP = dict(LEFT, syaw=6, spit=0, hyaw=-4, raz=-62, rr=42, rh=130, rf=(-8, 2), rp=(88, -4), re=(-140, -30), rcurl=.9)
ROUND = dict(LEFT, syaw=-12, spit=4, hyaw=-2, hpit=3, raz=-112, rr=36, rh=134, rf=(30, 8), rp=(118, -14), re=(-120, 5), rcurl=.9)
OVER = dict(LEFT, syaw=-15, spit=5, hyaw=2, hpit=4, raz=-126, rr=33, rh=127, rf=(72, -20), rp=(160, -2), re=(-125, 10), rcurl=.9)
SEAT = dict(LEFT, syaw=-16, spit=7, hyaw=6, hpit=5, raz=-131.1, rr=29.9, rh=97.2, rf=(96.2, -20.9), rp=(-176.5, 7.1), re=(-140, 10), rcurl=.9)
LET = dict(LEFT, syaw=-8, spit=5, hpit=3, raz=-118, rr=33, rh=98, rf=(60, -60), rp=(140, -10), re=(-130, 0), rcurl=.35)
CLIPS = {'AS_Darkknight_Holster_Scythe': dict(length=1.10, notify=8 / 15, sheet=(0, .16, .28, .36, .42, .47, .52, .74), keys=[(0, READY), (.17, UP), (.31, ROUND), (.41, OVER), (.52, SEAT), (.58, SEAT), (.76, LET), (1.10, REST)])}
