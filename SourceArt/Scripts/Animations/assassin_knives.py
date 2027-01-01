"""The Assassin's throwing knives (AS_Assassin_Ranged_01 / _02, left click): overhand throws, one hand after the other, daggers in their thigh holsters.
Poses measured from Kallari's knife throw (Paragon pack, Ability_MarkedForDeath_Cast): hand cocked behind the head with the chest turned away, chest whips around first, the arm comes over the top, release at head height, the body folds over it.
Changed: the pack takes 0.33 s to the release and 1 s in all, here 0.22 and 0.8. And while one hand follows through, the other swings down past the hip (takes the next knife), back and up behind the head, so every throw winds up the next one.
Arm height goes over the top: 130 = behind the head, 90 = straight up, 30 = in front above the head; the wind-up is the same circle further down (0 > -90 at the hip > -229 = 131). Same engine as the chakrams."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from crossbowman_chakrams import P, ease, flip, go, mirror

STAND = P(-10, 7, 0, -6, -9, (-58, -52, .84, 0), (58, -52, .84, 0))
COCK = P(-52, 5, -7, -28, -11, (-14, 133, .80, 0), (-16, 2, .88, 0), wx=-4, wy=-14)
DEEP = P(-64, -3, -10, -32, -13, (-18, 146, .84, 0), (-14, 8, .92, 0), wx=-6, wy=-20)
TOP = P(-8, 8, -2, 4, -12, (-12, 96, .84, 0), (34, -10, .72, 0), wx=0, wy=2)
REL = P(28, 24, 6, 20, -14, (-8, 30, .985, 0), (58, -44, .62, 0), wx=4, wy=17)
DOWN = P(46, 40, 10, 28, -24, (14, -50, .985, 0), (62, -86, .74, 0), wx=5, wy=20, head=-4)
DRAW = P(52, 26, 9, 30, -18, (22, -34, .95, 0), (40, -150, .86, 0), wx=5, wy=6)
NEXT = go(flip(COCK), lel=133 - 360)
RELEASE = .22
THROW_R = [(0, ease(COCK, DEEP, .5)), (.08, DEEP), (.15, TOP), (.215, REL), (.29, DOWN), (.42, DRAW), (.62, NEXT), (.80, ease(NEXT, go(flip(DEEP), lel=146 - 360), .5)), (1.0, NEXT), (1.5, go(STAND, lel=-60))]
THROW_L = [(t, flip(p)) for t, p in THROW_R[:-1]] + [(1.5, go(STAND, rel=-60))]
FEET = dict(l=(18, 38, 6), r=(-22, -42, -46))
STEPS = dict(r=[(.27, .50, -18, 38, -6, 13)], l=[(.42, .62, 22, -42, 46, 7)])
swap = lambda d: dict(l=d['r'], r=d['l'])
ELBOW = dict(r=[(0, 5), (.12, 25), (.2, 0), (.3, -45), (1.5, -55)], l=[(0, -40), (.45, -30), (.65, 5), (1.0, 5), (1.5, -55)])
CURL = dict(r=[(0, .75), (.19, .7), (.25, .12), (.42, .2), (.8, .35), (1.5, .3)], l=[(0, .35), (.30, .3), (.40, .75), (1.0, .75), (1.5, .4)])
THROWS = [dict(name='AS_Assassin_Ranged_01', length=1.5, hand=.80, keys=THROW_R, feet=FEET, steps=STEPS, elbow=ELBOW, curl=CURL, flick=-.022),
          dict(name='AS_Assassin_Ranged_02', length=1.5, hand=.80, keys=THROW_L, feet=mirror(FEET), steps=mirror(STEPS), elbow=swap(ELBOW), curl=swap(CURL), flick=-.022)]


if __name__ == '__main__':      # Run: blender -b --factory-startup --python SourceArt/Scripts/Animations/assassin_knives.py -- [out=<folder>]
    from crossbowman_chakrams import export_all
    export_all('Assassin', [], THROWS)
