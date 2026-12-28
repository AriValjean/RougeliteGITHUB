"""Poses for palm_anim.py: the Daredevil's dual pistols, Right and Left take turns. References: Risk of Rain 2's Commando (one gun at a time, the arm that fires kicks up into an L) and Paragon's TwinBlast (elbows out, both guns jump, the chest leans back with every shot).
Same keys as monk_palms.py, but every part has its own timing, so the kick travels through the body: wrist first, then the arm, then shoulder and chest, then the head. Everything sinks a little past its aim and floats back.
Each clip starts in the pose the other one has reached when the next shot comes (SHOT later), so the arms never stop between two shots. They stay out until .85, longer than the time between shots."""
from monk_palms import REST, mirror
SHOT = 1 / 3
AIM = dict(syaw=0, spit=7, srol=0, hyaw=0, hpit=2, laz=19, lr=53, lh=140, lf=(-3, 1), lp=(-88, -4), le=(112, -34), lcurl=.85, raz=-19, rr=53, rh=140, rf=(3, 1), rp=(88, -4), re=(-112, -34), rcurl=.85)
# channel: (time, value) after the start pose. The shot leaves at .05: up in two frames, then a slower way back. Both guns jump, the one that fires jumps much higher
MOVE = dict(
    rf=[(.05, (3, 1)), (.067, (1, 34)), (.092, (-5, 80)), (.135, (-4, 74)), (.20, (0, 44)), (.27, (3, 8)), (.325, (4, -7)), (.42, (3, 4)), (.55, (3, 1))],
    rr=[(.05, 53), (.083, 37), (.125, 33), (.20, 42), (.285, 54), (.34, 56), (.46, 52.5), (.58, 53)],
    rh=[(.05, 140), (.083, 155), (.125, 162), (.20, 154), (.285, 139), (.34, 135.5), (.46, 140.5), (.58, 140)],
    raz=[(.05, -19), (.10, -31), (.15, -32), (.28, -20), (.36, -17.5), (.52, -19)],
    re=[(.05, (-112, -34)), (.13, (-106, -14)), (.32, (-114, -42)), (.50, (-112, -34))],
    syaw=[(.05, 2), (.11, -17), (.17, -14), (.31, 1), (.38, 2.5), (.56, 0)],
    spit=[(.05, 8), (.105, -8), (.16, -7), (.29, 7), (.36, 9.5), (.55, 7)],
    srol=[(.05, 0), (.12, -5), (.30, 1.5), (.50, 0)],
    hyaw=[(.055, 0), (.14, -4), (.33, 1), (.52, 0)],
    hpit=[(.06, 2), (.12, -5), (.19, -2), (.31, 4), (.48, 2)],
    lr=[(.055, 53), (.10, 46), (.18, 50), (.29, 55), (.44, 53)],
    lh=[(.055, 140), (.10, 148), (.18, 145), (.29, 138), (.44, 140)],
    lf=[(.055, (-3, 1)), (.10, (-3, 26)), (.17, (-3, 15)), (.28, (-3, -3)), (.42, (-3, 1))],
    laz=[(.055, 19), (.11, 16), (.28, 20), (.46, 19)],
    le=[(.055, (112, -34)), (.13, (107, -24)), (.36, (112, -34))])
# lowering the guns afterwards: chest first, hands last
DOWN = dict(syaw=(.80, 1.10), spit=(.80, 1.10), srol=(.80, 1.10), hyaw=(.80, 1.10), hpit=(.80, 1.10), le=(.82, 1.12), re=(.82, 1.12))


def pose(ch, t):
    """The keyed values at one moment (straight lines between keys, close enough for a start pose)."""
    o = {}
    for k, pts in ch.items():
        for (a, x), (b, y) in zip(pts, pts[1:]):
            if a <= t <= b: w = (t - a) / (b - a); o[k] = tuple(i + (j - i) * w for i, j in zip(x, y)) if isinstance(x, tuple) else x + (y - x) * w
    return o


def right():
    start = dict(AIM)
    for _ in range(4):
        ch = {k: [(0, start[k])] + MOVE.get(k, []) for k in AIM}
        for k in ch:
            a, b = DOWN.get(k, (.86, 1.15)); end = AIM[k] if k.endswith('curl') else REST[k]
            ch[k] += [(a, AIM[k]), (b, end)] + ([(1.15, end)] if b < 1.15 else [])
        start = mirror(pose(ch, SHOT))
    return [(t, {k: v}) for k, pts in ch.items() for t, v in pts]


RIGHT = right()
CLIPS = {
    'AS_Daredevil_Pistol_Right': dict(length=1.15, release=.05, sheet=(.04, .10, .16, .24, .34), keys=RIGHT),
    'AS_Daredevil_Pistol_Left': dict(length=1.15, release=.05, sheet=(.04, .10, .16, .24, .34), keys=[(t, mirror(p)) for t, p in RIGHT]),
}
