"""Poses for palm_anim.py: the Battle Mage's own casts and the book's put-away. Same keys as monk_palms.py; notify = when the bolt leaves the right hand (Release Shot) or the book goes to the hip (Holster Weapon), fold = when the book snaps shut (Fold Weapon).
The left hand carries the open book (palm up, the pose of AS_Battlemage_Book_Idle). The casts take turns: Fling starts at the page and throws outward, Push winds up on the right and ends back at the page, so each one starts where the other ended.
Springs: see deadeye_holster.py."""
import deadeye_holster as D
from monk_palms import REST
BOOK = dict(REST, laz=60, lr=48, lh=112, lf=(40, 12), lp=(-50, 58), le=(160, -66), lcurl=.15)
SPRING = dict(chest=(.05, 5.0, .70), r=(.02, 7.0, .70), l=(.0, 3.6, .75), head=(.05, 4.5, .9))
PAGE = dict(BOOK, syaw=17, spit=8, srol=2, hyaw=14, hpit=10, raz=26, rr=43, rh=124, rf=(52, -14), rp=(-10, -70), re=(-108, 5), rcurl=.35, laz=62, lr=44, lh=112)
FLING = dict(BOOK, syaw=-14, spit=5, srol=-3, hyaw=3, hpit=2, raz=-10, rr=62, rh=139, rf=(-8, 10), rp=(60, 34), re=(-110, -45), rcurl=.12, laz=66, lr=40, lh=113)
OUT = dict(BOOK, syaw=-22, spit=3, srol=-4, hyaw=5, hpit=2, raz=-58, rr=54, rh=142, rf=(-66, 14), rp=(28, 40), re=(-140, -45), rcurl=.2, laz=68, lr=40, lh=112)
COIL = dict(BOOK, syaw=-24, spit=1, srol=-3, hyaw=6, hpit=2, raz=-76, rr=38, rh=138, rf=(-30, 52), rp=(-10, -36), re=(-160, -30), rcurl=.35, laz=54, lr=52, lh=114)
PUSH = dict(BOOK, syaw=16, spit=9, srol=3, hyaw=-2, hpit=4, raz=-6, rr=65, rh=138, rf=(8, 66), rp=(-4, -20), re=(-105, -50), rcurl=.08, laz=78, lr=38, lh=110)
AFTER = dict(BOOK, syaw=14, spit=7, srol=2, hyaw=4, hpit=5, raz=12, rr=56, rh=128, rf=(34, 6), rp=(20, -66), re=(-105, -45), rcurl=.3, laz=70, lr=42, lh=111)
READY = dict(BOOK, syaw=4, spit=4, raz=-34, rr=40, rh=112, rf=(-4, 18), rp=(70, -40), re=(-125, -50), rcurl=.35)
LIFT = dict(BOOK, syaw=-5, spit=1, hyaw=12, hpit=6, laz=46, lr=50, lh=124, lf=(26, 26), lp=(-70, 50), le=(150, -60), raz=-46, rr=31, rh=100)
SNAP = dict(BOOK, syaw=8, spit=6, srol=2, hyaw=14, hpit=10, laz=52, lr=48, lh=110, lf=(50, -4), lp=(-60, 26), le=(140, -45), lcurl=.75, raz=-48, rr=30, rh=99)
DROP = dict(BOOK, syaw=13, spit=6, srol=5, hyaw=16, hpit=12, laz=84, lr=42, lh=92, lf=(70, -40), lp=(-70, 10), le=(150, -30), lcurl=.6, raz=-50, rr=30, rh=98)
HIP = dict(BOOK, syaw=13, spit=6, srol=6, hyaw=14, hpit=12, laz=96, lr=31, lh=88, lf=(60, -62), lp=(-88, 0), le=(172, -25), lcurl=.45, raz=-50, rr=30, rh=98)
LET = dict(REST, syaw=4, spit=4, laz=66, lr=31, lh=95, lf=(20, -55), lcurl=.3)


def clip(keys, length, **k):
    old = D.SPRING; D.SPRING = SPRING
    try: return dict(length=length, keys=D.smooth(keys, length), **k)
    finally: D.SPRING = old
CLIPS = {
    'AS_Battlemage_Ranged_01': clip([(0, PAGE), (.10, PAGE), (.18, FLING), (.245, OUT), (.48, OUT), (.95, READY), (1.4, BOOK)], 1.4, notify=.20, sheet=(0, .1, .16, .2, .3, .5, .9)),
    'AS_Battlemage_Ranged_02': clip([(0, COIL), (.10, COIL), (.21, PUSH), (.32, PUSH), (.50, AFTER), (.95, READY), (1.4, BOOK)], 1.4, notify=.20, sheet=(0, .1, .16, .2, .3, .5, .9)),
    'AS_Battlemage_Holster': clip([(0, BOOK), (.14, LIFT), (.18, LIFT), (.28, SNAP), (.32, SNAP), (.44, DROP), (.54, HIP), (.62, HIP), (.82, LET), (1.15, REST)], 1.15, fold=.25, notify=.46, glide=.16, sheet=(0, .16, .25, .4, .5, .7)),
}
