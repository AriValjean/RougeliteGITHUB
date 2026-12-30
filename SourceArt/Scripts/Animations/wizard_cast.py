"""Poses for palm_anim.py (run with legs=1): the Wizard's spells: staff shots (AS_Wizard_Ranged_01 and _Ranged_02, left click) and star crescents (AS_Wizard_Melee_01 to 03, right click). Same keys as monk_palms.py. Reference: Elden Ring's sorcery casting (user's clip, 2026-12-28).
Big arcs that take turns: Right = from his right, up over the shoulder, down across the front, ends upright on his left. Left = loops over the head, sweeps left to right, ends upright on his right.
Each shot starts in the pose the other one ends in, so holding the button is one flowing loop (two shots a loop, 0.8 s each). release = when the bolt leaves the orb, as it passes the front.
staff() gives the right hand's directions from where the orb points (azimuth, elevation) and roughly where the forearm points: the staff always follows hand_r."""
import math
from mathutils import Vector


def vec(az, el): a, e = math.radians(az), math.radians(el); return Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)))
def ang(v): return math.degrees(math.atan2(v.x, -v.y)), math.degrees(math.asin(max(-1, min(1, v.z))))
def staff(orb, arm): a, w = vec(*orb), vec(*arm); f = (w - a * w.dot(a)).normalized(); return dict(rf=ang(f), rp=ang(a.cross(f)), rcurl=.92)


FEET = dict(legs=1, lfx=14, lfy=14, lfyaw=6, rfx=-15, rfy=-14, rfyaw=-38)
def P(yaw, pit, rol, hip, px, py, pz, hand, orb, arm, el, left):
    """chest yaw / lean / side lean, hip yaw, hips left / forward / up, hand (azimuth, distance, height), orb direction, forearm direction, elbow direction, left hand (azimuth, distance, height)"""
    return dict(FEET, syaw=yaw - hip, spit=pit, srol=rol, pyaw=hip, px=px, py=py, pz=pz, hyaw=0, hpit=2, raz=hand[0], rr=hand[1], rh=hand[2], **staff(orb, arm), re=el,
                laz=left[0], lr=left[1], lh=left[2], lf=(left[0] - 20, -55), lp=(left[0] - 110, 0), le=(170, -30), lcurl=.3)


#           chest        hips              hand            orb         forearm     elbow        left hand
# On his right the hand stays closer in than in the reference: the game camera looks over that shoulder, and an outstretched staff would stand on the crosshair.
HOLD_R = P(-26, 0, -3,  -12, -4, -2, -5, (-50, 47, 128), (60, 79),  (-52, 5),  (-125, -45), (74, 36, 98))
A1     = P(-36, -5, -4, -18, -6, -4, -6, (-50, 44, 150), (50, 58),  (-50, 25), (-125, -40), (66, 38, 104))
A2     = P(-16, -7, 0,  -8, -4, -2, -4,  (-36, 38, 170), (-150, 70), (-30, 45), (-105, -20), (72, 38, 104))
A_REL  = P(20, 9, 3,     8, 2, 5, -8,    (-20, 60, 142), (14, 40),  (-14, -20), (-110, -30), (100, 38, 98))
A_LOW  = P(46, 11, 5,   18, 5, 6, -10,   (20, 58, 122),  (84, 14),  (26, -20), (-70, -45),  (125, 36, 94))
HOLD_L = P(56, 3, 4,    22, 5, 4, -7,    (42, 56, 132),  (120, 77), (44, 0),   (-40, -60),  (130, 34, 96))
B1     = P(62, -4, 3,   24, 6, 2, -6,    (40, 46, 154),  (-70, 60), (40, 35),  (-50, -45),  (128, 34, 98))
B2     = P(50, 4, 3,    20, 5, 4, -8,    (28, 46, 142),  (100, 38), (30, 5),   (-60, -35),  (122, 36, 98))
B_REL  = P(10, 8, 0,     4, 1, 6, -8,    (-24, 60, 138), (8, 42),   (-18, -15), (-110, -30), (92, 38, 100))
B_LOW  = P(-22, 6, -4, -10, -3, 2, -8,   (-42, 56, 124), (-75, 48), (-44, -10), (-125, -45), (74, 40, 104))
IDLE   = P(-6, 3, 0,    -4, 0, 0, -3,    (-72, 40, 98),  (4, 16),   (-14, -40), (-160, -20), (62, 30, 96))


def ease(p, q, t):
    """a little of the way from p to q: the hold drifts instead of freezing"""
    return {k: (ang((vec(*p[k]) * (1 - t) + vec(*q[k]) * t).normalized()) if isinstance(p[k], tuple) else p[k] + (q[k] - p[k]) * t) for k in p}


RELEASE = .25
def lean(hold, nxt, t): return ease(hold, nxt, t)      # the end of a hold already drifts into the next arc, so the loop starts early like in the reference
def shot(start, up, top, rel, low, hold, nxt): return [(0, lean(start, up, .30)), (.09, up), (.18, top), (RELEASE, rel), (.32, low), (.45, hold), (.62, lean(hold, nxt, .06)), (.80, lean(hold, nxt, .30)), (.98, hold), (1.5, IDLE)]


# --- right click: star crescents. The staff cuts across the front and the crescent leaves with it: 1 slants down to his left, 2 comes back up to his right, 3 winds up over his head and drops with his whole weight.
C1_UP  = P(-40, -4, -5, -20, -7, -5, -7, (-46, 46, 160), (-125, 48), (-45, 30), (-125, -30), (50, 44, 112))
C1_REL = P(16, 10, 4,    8, 2, 7, -11,   (-14, 62, 136), (10, 18),   (-10, -20), (-110, -30), (95, 40, 100))
C1_END = P(50, 12, 7,   22, 7, 8, -13,   (30, 58, 106),  (95, -12),  (34, -35), (-60, -45),  (130, 40, 98))
C2_UP  = P(60, 6, 6,    28, 7, 4, -12,   (44, 50, 112),  (130, 6),   (44, -25), (-45, -45),  (134, 36, 96))
C2_REL = P(12, 6, 0,     6, 1, 7, -10,   (-16, 62, 132), (6, 26),    (-12, -12), (-112, -28), (90, 40, 102))
C2_END = P(-30, 2, -5, -16, -4, 3, -7,   (-52, 58, 146), (-85, 40),  (-52, 10), (-130, -45), (64, 42, 108))
C3_TOP = P(-22, -14, -3, -10, -4, -8, -3, (-26, 34, 190), (175, 48), (-20, 60), (-95, 0),    (30, 46, 128))
C3_REL = P(10, 18, 1,    4, 0, 14, -17,  (-16, 64, 122), (4, 16),    (-10, -30), (-112, -30), (80, 46, 92))
C3_END = P(16, 23, 2,    6, 0, 15, -20,  (-14, 60, 102), (6, 2),     (-8, -42), (-115, -30), (88, 46, 86))
C1 = [(0, ease(HOLD_R, C1_UP, .4)), (.15, C1_UP), (.18, ease(C1_UP, C1_REL, .1)), (.25, C1_REL), (.31, C1_END), (.48, ease(C1_END, C2_UP, .3)), (.62, ease(C1_END, C2_UP, .5)), (1.0, IDLE)]
C2 = [(0, ease(C1_END, C2_UP, .5)), (.12, C2_UP), (.15, ease(C2_UP, C2_REL, .1)), (.22, C2_REL), (.28, C2_END), (.46, ease(C2_END, C3_TOP, .12)), (.60, ease(C2_END, C3_TOP, .25)), (1.0, IDLE)]
C3 = [(0, ease(C2_END, C3_TOP, .25)), (.20, C3_TOP), (.32, ease(C3_TOP, C3_REL, .04)), (.40, C3_REL), (.45, C3_END), (.75, ease(C3_END, IDLE, .06)), (1.35, IDLE)]

CLIPS = {'AS_Wizard_Ranged_01': dict(length=1.5, release=RELEASE, sheet=(0, .09, .18, .25, .32, .45), keys=shot(HOLD_R, A1, A2, A_REL, A_LOW, HOLD_L, B1)),
         'AS_Wizard_Ranged_02': dict(length=1.5, release=RELEASE, sheet=(0, .09, .18, .25, .32, .45), keys=shot(HOLD_L, B1, B2, B_REL, B_LOW, HOLD_R, A1)),
         'AS_Wizard_Melee_01': dict(length=1.0, release=.25, sheet=(0, .15, .25, .31, .48), keys=C1),
         'AS_Wizard_Melee_02': dict(length=1.0, release=.22, sheet=(0, .12, .22, .28, .46), keys=C2),
         'AS_Wizard_Melee_03': dict(length=1.35, release=.40, sheet=(0, .2, .32, .4, .45, .75), keys=C3)}
