"""Paladin hammer combo: 1 = right-to-left swing, 2 = backhand return, 3 = two-handed overhead slam.
Channels (see hammer_anim.py): p* pelvis, s* spine, h* hand on the hammer (azimuth, radius, height), d handle direction (azimuth, elevation), n axis the swing turns around,
lg = left hand on the handle, la/lr/lh = left hand when free, h(yaw|pit) head, lf*/rf* feet, rp/lp elbow directions."""
GUARD = dict(px=0, py=0, pz=-7, pyaw=-22, ppit=4, prol=0, syaw=-10, spit=8, srol=0, haz=-32, hr=42, hh=108, d=(-5, 66), n=(-90, 0), lg=0, laz=28, lr=34, lh=112, hyaw=0, hpit=2,
             lfx=14, lfy=16, lfz=0, lfyaw=5, lfp=0, rfx=-15, rfy=-18, rfz=0, rfyaw=-38, rfp=0, rp=(-125, -55), lp=(125, -55))
def G(**k): return dict(GUARD, **k)

SWING_END = dict(px=3, py=9, pz=-11, pyaw=30, ppit=6, syaw=34, spit=10, srol=0, haz=58, hr=44, hh=126, d=(178, 52), n=(-10, 38), rp=(-50, -15), lg=0, laz=100, lr=40, lh=108, hyaw=8, hpit=4,
                 lfx=13, lfy=26, lfyaw=8, rfx=-15, rfy=-18, rfyaw=-8, rfp=28)
BACK_END = dict(px=-3, py=6, pz=-8, pyaw=-34, ppit=3, syaw=-34, spit=0, srol=0, haz=-72, hr=42, hh=146, d=(-172, 48), n=(-85, -8), lg=0, laz=50, lr=42, lh=116, hyaw=-5, hpit=2,
                lfx=13, lfy=26, lfyaw=8, rfx=-15, rfy=-18, rfyaw=-42, rfp=0, rp=(-125, -55))

CLIPS = {
 'AS_Paladin_Hammer_Attack_01': dict(length=1.2, hit=(.36, .54), sheet=(0, .13, .27, .37, .4, .43, .47, .5, .57, .7, .9, 1.2), keys=[
    (0, G()),
    (.27, dict(px=-4, py=-7, pz=-14, pyaw=-46, ppit=2, syaw=-40, spit=4, haz=-84, hr=40, hh=128, d=(-172, 40), n=(-90, -35), laz=-20, lr=38, lh=124, hyaw=0, hpit=2, lfy=16, lfz=0, lfp=0, rfyaw=-42, rfp=0)),
    (.34, dict(px=-1, py=0, pyaw=-26, syaw=-38, haz=-80, hr=44, hh=123, d=(-150, 22), n=(-90, -65), lfz=5, lfy=22)),
    (.40, dict(py=8, pz=-15, pyaw=8, syaw=-8, spit=9, haz=-40, hr=52, hh=116, d=(-88, 4), n=(-90, -65), rp=(-120, -70), laz=30, lfz=0, lfy=26, rfp=10)),
    (.47, dict(px=2, py=11, pyaw=26, syaw=20, haz=14, hr=55, hh=112, d=(-30, 0), n=(-90, -65), laz=75, lr=42, lh=112)),
    (.54, dict(pyaw=33, syaw=36, spit=12, haz=46, hr=50, hh=114, d=(24, 14), n=(-85, -45), laz=95, rp=(-110, -50))),
    (.68, dict(SWING_END)),
    (.82, dict(SWING_END, pyaw=27, syaw=29, hh=122)),
    (.98, dict(haz=20, hr=50, hh=119, d=(70, 76), n=(-60, 25))),
    (1.2, G())]),
 'AS_Paladin_Hammer_Attack_02': dict(length=1.2, hit=(.30, .48), sheet=(0, .13, .23, .3, .33, .37, .4, .43, .5, .67, .9, 1.2), keys=[
    (0, G(**SWING_END)),
    (.22, dict(px=4, py=2, pz=-15, pyaw=32, ppit=7, syaw=32, spit=12, haz=62, hr=44, hh=124, d=(-176, 42), n=(-20, 55), rp=(-50, -10), laz=105, lr=38, lh=100, hyaw=6, rfp=30, lfy=26, lfz=0, rfyaw=-8, rfy=-18)),
    (.29, dict(pyaw=22, syaw=30, haz=60, hr=46, hh=119, d=(166, 20), n=(-60, 72), rfp=22)),
    (.35, dict(px=0, py=8, pz=-13, pyaw=-4, syaw=12, haz=34, hr=51, hh=115, d=(108, 6), n=(-90, 80), laz=100, lr=42, rfp=8, rfyaw=-25)),
    (.42, dict(pyaw=-24, syaw=-14, spit=6, haz=-20, hr=55, hh=119, d=(36, 8), n=(-90, 76), rp=(-100, -35), laz=95, lr=46, lh=112, rfp=0, rfyaw=-38)),
    (.49, dict(px=-3, pyaw=-34, syaw=-30, spit=2, haz=-56, hr=50, hh=132, d=(25, 50), n=(-90, 45), laz=75)),
    (.56, dict(d=(90, 80), n=(-88, 15), haz=-66, hh=140, rp=(-125, -55))),
    (.64, dict(BACK_END)),
    (.78, dict(BACK_END, pyaw=-31, syaw=-30, hh=144)),
    (1.2, G(lfy=16))]),
 'AS_Paladin_Hammer_Attack_03': dict(length=1.6, hit=(.52, .66), sheet=(0, .17, .3, .43, .53, .57, .6, .63, .67, .87, 1.2, 1.6), keys=[
    (0, G(**BACK_END)),
    (.20, dict(px=0, py=-2, pz=-13, pyaw=-24, ppit=4, syaw=-16, spit=0, haz=-34, hr=38, hh=163, d=(178, 52), n=(-90, 0), lg=.7, laz=0, lr=34, lh=138, hyaw=0, hpit=0)),
    (.38, dict(px=0, py=-7, pz=-5, pyaw=-10, ppit=-8, syaw=-4, spit=-14, haz=-5, hr=28, hh=174, d=(180, 42), lg=1, hyaw=0, hpit=-4, lfy=26, lfz=0, lfp=8, rfyaw=-32, rfp=14, rp=(-80, -40), lp=(70, -30))),
    (.48, dict(px=0, py=-8, pz=-4, pyaw=-10, ppit=-9, syaw=-4, spit=-15, haz=-5, hr=28, hh=174, d=(180, 35), lg=1, hpit=-2, lfz=8, lfy=32, lfp=0, rfp=18)),
    (.56, dict(py=4, pz=-12, ppit=8, spit=2, haz=-4, hr=42, hh=166, d=(0, 82), rp=(-100, -50), hpit=8, lfz=3, lfy=38, rfp=26)),
    (.61, dict(py=12, pz=-25, ppit=22, spit=24, haz=-3, hr=62, hh=108, d=(0, 30), hpit=16, lfz=0, lfy=40, rfp=38)),
    (.65, dict(py=16, pz=-36, pyaw=-4, ppit=30, syaw=0, spit=36, haz=-3, hr=58, hh=37, d=(0, -20), hpit=22, rfp=44, rp=(-105, -50), lp=(110, -40), lfx=19, rfx=-17)),
    (.72, dict(py=16, pz=-38, ppit=31, spit=39, hh=36, d=(0, -20))),
    (.92, dict(py=15, pz=-36, ppit=30, spit=36, haz=-3, hr=58, hh=38, d=(0, -18), lg=1, hpit=14, lfy=40, rfp=42)),
    (1.18, dict(py=8, pz=-18, pyaw=-12, ppit=14, syaw=-6, spit=18, haz=-14, hr=48, hh=90, d=(0, 50), lg=.4, laz=15, lr=38, lh=100, hpit=6, lfy=28, lfz=4, lfx=17, rfp=20)),
    (1.6, G())]),
}
