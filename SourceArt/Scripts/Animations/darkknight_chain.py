"""Poses for palm_anim.py: the Dark Knight's Reaping Chain, thrown with the left hand (the scythe stays in the right). Reference: Devil May Cry, the arm comes over the top, the body follows into a deep lunge,
then he drops low and back to yank. legs=1 = full-body stance: standing still he lunges, while moving only the upper body is used.
Throw: release = the chain leaves. The arm stays out while it flies; no catch = he straightens up. Yank: pull = the enemy starts to move (Pull Delay on the projectile)."""
SCY = dict(raz=-70, rr=40, rh=92, rf=(-35, -40), rp=(70, -10), re=(-140, -20), rcurl=.9)
ST = dict(SCY, legs=1, px=0, lcurl=.9)
FEET0 = dict(lfz=0, rfz=0, lfp=0, rfp=0, lfx=13, lfy=-10, lfyaw=20, rfx=-13, rfy=8, rfyaw=-14)
LUNGE = dict(lfz=0, rfz=0, rfp=0, lfx=17, lfy=-42, lfyaw=34, lfp=26, rfx=-15, rfy=46, rfyaw=-4)
START = dict(ST, **FEET0, pz=-9, py=-4, ppit=0, pyaw=12, syaw=26, spit=-2, srol=0, hyaw=0, hpit=2, laz=75, lr=34, lh=146, lf=(75, 72), lp=(0, 0), le=(110, -50))
WIND = dict(ST, **dict(FEET0, rfz=9, rfp=20, rfy=14), pz=-12, py=-10, ppit=-3, pyaw=20, syaw=42, spit=-12, srol=-5, hyaw=0, hpit=2, laz=120, lr=26, lh=180, lf=(160, 35), lp=(20, 55), le=(80, 35))
OUT = dict(ST, **dict(LUNGE, raz=-105, rr=46, rh=98, rf=(-95, -30), rp=(20, -25), re=(-170, 0), lcurl=.45), pz=-29, py=17, ppit=9, pyaw=-14, syaw=-40, spit=17, srol=4, hyaw=0, hpit=2, laz=1, lr=73, lh=146, lf=(-4, 8), lp=(-80, -50), le=(100, -45))
HOLD = dict(OUT, pz=-31, py=19, spit=18, lr=74)
END = dict(ST, **FEET0, pz=-5, py=0, ppit=0, pyaw=4, syaw=6, spit=4, srol=0, hyaw=0, hpit=2, laz=44, lr=32, lh=104, lf=(12, -25), lp=(-85, 0), le=(130, -35), lcurl=.5)
TAUT = dict(HOLD, pz=-33, py=20, spit=20, lcurl=1, lr=70, lh=142, lf=(-2, 2), lp=(-85, -40))
YANK = dict(ST, lfx=17, lfy=-42, lfyaw=48, lfp=0, rfx=-15, rfy=46, rfyaw=-4, rfp=0, pz=-37, py=-26, ppit=-13, pyaw=28, syaw=38, spit=-12, srol=-6, hyaw=0, hpit=4, laz=112, lr=33, lh=112, lf=(0, -8), lp=(-95, -10), le=(165, 10), lcurl=1,
            raz=-62, rr=50, rh=104, rf=(-40, -28), rp=(65, -15), re=(-130, -10))
SET = dict(YANK, pz=-34, py=-21, spit=-6, syaw=34, lh=110)
CLIPS = {
    'AS_Darkknight_Ranged_01': dict(length=1.0, release=.25, sheet=(0, .12, .19, .25, .45, .8), keys=[(0, START), (.13, WIND), (.25, OUT), (.30, HOLD), (.58, dict(HOLD, pz=-29, spit=16)), (1.0, END)]),
    'AS_Darkknight_Ranged_01_Pull': dict(length=.85, pull=.13, sheet=(0, .1, .17, .24, .4, .65), keys=[(0, HOLD), (.10, TAUT), (.24, YANK), (.42, SET), (.85, END)]),
}
