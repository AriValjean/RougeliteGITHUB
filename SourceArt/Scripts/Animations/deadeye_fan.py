"""The Deadeye's war fan: blade shots (AS_Deadeye_Ranged_01 / _02, left click) and the close combo (AS_Deadeye_Melee_01 to 04, right click). Same engine as the chakrams. The fan is SM_AstralWarFan_NoHandle (user), held at the star; on the last attack it doubles in size (Weapon Size bar in notifies.json).
Combo reference: a war fan moveset (user's clip, 2026-12-28): 1 sweep across, 2 backhand, 3 spin with the fan held high into a slam, 4 rises, one huge sweep across and back.
Palm turn (last arm number): 0 = the fan stands upright and cuts sideways, -80 = palm down, so it cuts downward."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from crossbowman_chakrams import P, ease, go

STAND = P(-14, 6, 0, -8, -9, (-52, -42, .82, 0), (60, -46, .78, 0))
def idle(y, turn=0): return go(STAND, wy=y, turn=turn)

# ---------------------------------------------------------------- shots. The fan is drawn back, then whips open toward the target; the blades leave as it passes the front
IN_L = P(58, 6, 8, 26, -16, (98, 8, .66, 0), (154, -24, .95, 0), wx=5, wy=-16)          # fan at the left shoulder
IN_L2 = P(76, 11, 12, 32, -23, (118, 4, .62, 0), (170, -28, .96, 0), wx=7, wy=-24)
BACK_R = P(-16, 9, -5, -12, -13, (-22, 10, .985, 0), (92, -18, .95, 0), wx=-3, wy=15)
BACK_F = P(-52, 10, -10, -26, -16, (-108, 4, .97, 0), (48, -10, .94, 0), wx=-5, wy=10)
OUT_R = P(-66, 4, -10, -30, -15, (-146, -40, .95, 0), (4, 6, .94, 0), wx=-6, wy=-15)     # fan far back on her right
OUT_R2 = P(-84, 8, -14, -36, -22, (-170, -44, .97, 0), (-12, 12, .95, 0), wx=-8, wy=-24)
FORE_R = P(20, 9, 6, 16, -13, (-8, 10, .985, 0), (104, -10, .95, 0), wx=3, wy=16)
FORE_F = P(62, 12, 11, 30, -17, (74, 4, .90, 0), (140, -12, .95, 0), wx=5, wy=10)
RELEASE = .29
SHOT_B = [(0, ease(IN_L, IN_L2, .5)), (.13, IN_L2), (.20, ease(IN_L2, BACK_R, .1)), (.28, BACK_R), (.37, BACK_F), (.70, OUT_R), (1.0, ease(OUT_R, OUT_R2, .55)), (1.2, OUT_R), (1.7, STAND)]
SHOT_F = [(0, ease(OUT_R, OUT_R2, .5)), (.13, OUT_R2), (.20, ease(OUT_R2, FORE_R, .1)), (.28, FORE_R), (.37, FORE_F), (.70, IN_L), (1.0, ease(IN_L, IN_L2, .55)), (1.2, IN_L), (1.7, STAND)]
FEET_B, FEET_F = dict(l=(23, -46, 50), r=(-20, 42, -8)), dict(l=(20, 44, 6), r=(-24, -48, -50))
SHOTS = [dict(name='AS_Deadeye_Ranged_01', length=1.7, hand=1.0, keys=SHOT_B, feet=FEET_B, steps=dict(l=[(.42, .64, 20, 44, 6, 12)], r=[(.56, .76, -24, -48, -50, 7)])),
         dict(name='AS_Deadeye_Ranged_02', length=1.7, hand=1.0, keys=SHOT_F, feet=FEET_F, steps=dict(r=[(.42, .64, -20, 42, -8, 12)], l=[(.56, .76, 23, -46, 50, 7)]))]

# ---------------------------------------------------------------- close combo
W1 = P(-72, -2, -12, -32, -14, (-158, 24, .90, 0), (14, 4, .94, 0), wx=-6, wy=-10)
C1 = P(4, 18, 5, 14, -26, (-14, 8, .985, 0), (96, -10, .95, 0), wx=0, wy=44)
E1 = P(76, 26, 14, 36, -34, (100, -4, .84, 0), (156, 4, .96, 0), wx=6, wy=60)
W2 = P(92, 28, 15, 42, -36, (124, -8, .76, 0), (172, 6, .96, 0), wx=7, wy=2)
C2 = P(4, 16, 0, 4, -26, (-6, 2, .985, 0), (72, -12, .96, 0), wx=0, wy=34)
E2 = P(-78, 0, -12, -34, -20, (-146, 22, .985, 0), (-20, -6, .95, 0), wx=-6, wy=50)
W3 = P(-92, 8, -13, -40, -26, (-162, 14, .97, 0), (-36, -6, .95, 0), wx=-7, wy=2)
S3A = P(-24, 8, -5, -10, -20, (-84, 34, .95, 0), (70, -10, .97, 0), wx=-8, wy=48, turn=-120)
S3B = P(-16, -2, -4, -10, -14, (-60, 66, .93, -30), (84, 2, .97, 0), wx=2, wy=84, turn=-245)
T3 = P(-34, -20, -7, -16, -10, (-66, 74, .90, -70), (34, 18, .95, 0), wx=0, wy=94, turn=-350)
C3 = P(4, 34, 2, 6, -32, (-10, 14, .985, -80), (92, -4, .96, 0), wx=0, wy=112, turn=-360)
E3 = P(30, 58, 8, 20, -45, (10, -44, .985, -80), (146, 22, .97, 0), wx=2, wy=122, turn=-360, head=-8)
W4 = P(26, 50, 8, 18, -42, (16, -40, .97, -70), (140, 14, .97, 0), wx=2, wy=18, head=-6)
G4 = P(-58, -22, -12, -26, -3, (-120, 66, .93, -30), (36, 26, .97, 0), wx=-4, wy=6)
C4 = P(2, 26, 6, 10, -32, (-14, 10, .985, 0), (98, -6, .96, 0), wx=0, wy=60)
E4 = P(82, 44, 15, 40, -44, (92, -19, .98, 0), (162, 14, .97, 0), wx=7, wy=78, head=-6)
C5 = P(4, 18, 0, 4, -34, (-8, 0, .985, 0), (66, -14, .97, 0), wx=0, wy=80)
E5 = P(-80, -6, -14, -36, -30, (-138, 32, .985, 0), (-26, -10, .97, 0), wx=-8, wy=80)

MELEE = [
 dict(name='AS_Deadeye_Melee_01', length=1.15, hand=.46, root=[(0, 0), (.08, 1), (.33, 56), (.44, 60)], keys=[(0, STAND), (.14, W1), (.20, ease(W1, C1, .05)), (.28, C1), (.35, E1), (.49, ease(E1, go(W2, wy=62), .8)), (1.15, idle(60))],
      steps=dict(l=[(.07, .27, 22, 102, 6, 15), (.74, .92, 13, 68, 6, 8)], r=[(.26, .40, -26, 0, -58, 6), (.86, 1.04, -14, 46, -35, 8)])),
 dict(name='AS_Deadeye_Melee_02', length=1.1, hand=.43, root=[(0, 0), (.05, 1), (.27, 48), (.36, 52)], keys=[(.10, W2), (.14, ease(W2, C2, .05)), (.21, C2), (.28, E2), (.46, ease(E2, go(W3, wy=54), .75)), (1.1, idle(52))],
      steps=dict(r=[(.04, .21, -26, 88, -4, 14), (.84, 1.02, -14, 38, -35, 8)], l=[(.18, .32, 26, -8, 58, 6), (.68, .86, 13, 60, 6, 8)])),
 dict(name='AS_Deadeye_Melee_03', length=1.6, hand=.84, root=[(0, 0), (.10, 1), (.64, 100), (.75, 104)], keys=[(.07, W3), (.11, ease(W3, S3A, .05)), (.25, S3A), (.37, S3B), (.50, T3), (.57, ease(T3, C3, .05)), (.64, C3), (.71, E3), (.87, ease(E3, go(W4, wy=122, turn=-360), .6)), (1.6, idle(104, -360))],
      steps=dict(l=[(.08, .27, 12, 92, -190, 13, 8), (.31, .47, 12, 92, -318, 0), (.54, .69, 26, 58, -304, 7), (1.20, 1.38, 13, 112, -354, 8)], r=[(.09, .26, -26, 36, -140, 0), (.28, .49, -20, 152, -366, 14, 62), (1.06, 1.24, -14, 90, -395, 8)])),
 dict(name='AS_Deadeye_Melee_04', length=1.85, hand=None, root=[(0, 0), (.22, 2), (.46, 56), (.58, 62)], keys=[(.06, W4), (.26, G4), (.33, ease(G4, C4, .05)), (.42, C4), (.49, E4), (.62, ease(E4, C5, .04)), (.70, C5), (.78, E5), (1.12, ease(E5, idle(66), .06)), (1.85, idle(66))],
      steps=dict(l=[(.20, .41, 24, 108, 6, 18), (1.26, 1.44, 13, 74, 6, 8)], r=[(.40, .54, -30, -6, -60, 6), (1.46, 1.64, -14, 52, -35, 8)]))]


if __name__ == '__main__':      # Run: blender -b --factory-startup --python SourceArt/Scripts/Animations/deadeye_fan.py -- [out=<folder>]
    from crossbowman_chakrams import export_all
    export_all('Deadeye', MELEE, SHOTS)
