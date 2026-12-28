"""Poses for palm_anim.py: the Paladin's Radiant Strike cast (AS_Paladin_Radiant_Strike). Same keys as monk_palms.py; release = when the strike starts (Release Shot notify, Off Hand).
The LEFT hand goes to the sky as the warning circle appears, then the fist comes down as the lightning hits: Strike Delay on the weapon (0.25 s) after the release. Change that delay and HIT must follow.
The hammer trails behind her right side: held up or on the shoulder it covers the crosshair."""
from monk_palms import REST
RELEASE = .10
HIT = RELEASE + .25
HAMMER = dict(raz=-84, rr=38, rh=94, rf=(-4, -52), rp=(-72, 12), re=(-120, 0), rcurl=.92)
# The first pose is already half raised, so casting again and again keeps flowing
HALF = dict(REST, **HAMMER); HALF.update(syaw=-8, spit=-1, hpit=0, laz=48, lr=36, lh=150, lf=(10, 70), lp=(0, 20), le=(110, -40), lcurl=.2)
UP = dict(HALF, syaw=-14, spit=-7, hpit=-4, laz=40, lr=32, lh=189, lf=(0, 82), lp=(-10, 8), le=(100, -10), lcurl=.05)
DOWN = dict(HALF, syaw=20, spit=10, hpit=2, laz=6, lr=54, lh=118, lf=(0, -12), lp=(-20, -75), le=(120, -45), lcurl=.95)
HOLD = dict(DOWN, syaw=17, spit=7, lh=115)
EASE = dict(DOWN, syaw=8, spit=4, laz=24, lr=44, lh=116, lcurl=.6)
CLIPS = {'AS_Paladin_Radiant_Strike': dict(length=1.3, release=RELEASE, sheet=(0, .05, RELEASE, .2, .28, HIT, .5, .8, 1.05, 1.3),
         keys=[(0, HALF), (RELEASE, UP), (RELEASE + .05, dict(UP, spit=-8)), (HIT - .02, DOWN), (HIT + .10, HOLD), (.80, EASE), (1.3, dict(REST, rcurl=.92))])}
