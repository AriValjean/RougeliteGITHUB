"""Poses for palm_anim.py: the Paladin puts the warhammer on her back with the right hand. Same keys as monk_palms.py; notify = when it snaps to the holster (Holster Weapon notify).
The hammer goes up over her right shoulder, then its head drops behind her back to the left hip while the hand keeps the handle at the shoulder. SEAT puts the hand where the hammer sits in its holster,
worked out from the sockets on SKM_Quinn: Paladin_M2_Draw + Paladin_M2_Holster_2H. Move those and SEAT needs new numbers."""
from monk_palms import REST
LEFT = dict(REST, laz=46, lr=34, lh=104, lf=(5, -30), lp=(-90, -5), le=(130, -40), lcurl=.4)
READY = dict(REST, rcurl=.92)
HEAVE = dict(LEFT, syaw=10, spit=8, hyaw=-5, raz=-44, rr=36, rh=96, rf=(-4, -25), rp=(90, 0), re=(-130, -40), rcurl=.92)
LIFT = dict(LEFT, syaw=0, spit=-3, hyaw=-2, raz=-50, rr=36, rh=146, rf=(0, 22), rp=(90, 0), re=(-105, -40), rcurl=.92)
OVER = dict(LEFT, syaw=-10, spit=-4, srol=2, hpit=3, raz=-82, rr=30, rh=171, rf=(20, 80), rp=(90, -4), re=(-85, 0), rcurl=.92)
BEHIND = dict(LEFT, syaw=-14, spit=2, srol=4, hyaw=2, hpit=5, raz=-122, rr=34, rh=168, rf=(80, 50), rp=(38, -22), re=(-95, 20), rcurl=.92)
SEAT = dict(LEFT, syaw=-14, spit=6, srol=5, hyaw=5, hpit=5, raz=-140.2, rr=33.7, rh=159, rf=(75.2, 20), rp=(-13.7, -3), re=(-100, 30), rcurl=.92)
SINK = dict(SEAT, spit=11, syaw=-11, hpit=3, rh=155, rcurl=.7)      # the weight settles on her back
LET = dict(LEFT, syaw=-5, spit=4, hpit=2, raz=-78, rr=42, rh=132, rf=(25, 40), rp=(60, 0), re=(-110, -25), rcurl=.35)
CLIPS = {'AS_Paladin_Holster_Hammer': dict(length=1.2, notify=35 / 60, sheet=(0, .12, .25, .37, .43, .49, .54, .60, .66, .85), keys=[(0, READY), (.12, HEAVE), (.25, LIFT), (.37, OVER), (.48, BEHIND), (.57, SEAT), (.60, SEAT), (.68, SINK), (.88, LET), (1.2, REST)])}
