"""Weapons: the Deadeye's Astral Shotgun (SM_AstralShotgun), traced from the user's picture (SourceArt/Weapons/References/AstralShotgun_Reference.png). Green nebula (user, 2026-12-28).
Run inside Blender: exec(open(path).read(), {'ARGS': [...]})     ARGS: 'export' = save .blend and .fbx in the folder OUT, 'stock=chrome' = all-chrome stock (the user chose nebula under chrome wraps)
Two materials like every weapon: M_Nebula and M_Chrome. Centimeters, barrel along +X, up +Z, pivot in the middle of the grip.
Points are pixels of the picture turned level (barrel flat): X() and Z() turn them into cm. S = cm per pixel: the gun is 100 cm long."""
import bpy, bmesh, math, os
from mathutils import Vector, Matrix
ARGS = globals().get('ARGS', [])
NAME = 'SM_AstralShotgun'; S = 100 / 1347
NEB, CHR, WOOD = 0, 1, 2
def X(px): return (px - 445) * S
def Z(py): return (385 - py) * S
for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
for d in (bpy.data.meshes, bpy.data.materials): [d.remove(m) for m in list(d) if not m.users]
bm = bmesh.new()


def face(vs, mat, smooth=True):
    try: f = bm.faces.new(vs)
    except ValueError: return
    f.material_index = mat; f.smooth = smooth
def loft(rings, mat, caps=True, closed=False):
    R = [[bm.verts.new(p) for p in r] for r in rings]; n = len(R[0])
    for a, b in list(zip(R, R[1:])) + ([(R[-1], R[0])] if closed else []):
        for i in range(n): face((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]), mat)
    if caps and not closed: face(R[0][::-1], mat); face(R[-1], mat)
def interp(keys, x):
    """smooth curve through (x, value) keys"""
    if x <= keys[0][0]: return keys[0][1]
    if x >= keys[-1][0]: return keys[-1][1]
    i = next(k for k in range(len(keys) - 1) if keys[k + 1][0] >= x); (x0, y0), (x1, y1) = keys[i], keys[i + 1]
    def slope(k):
        if k == 0 or k == len(keys) - 1: return 0 if 0 else (keys[min(k + 1, len(keys) - 1)][1] - keys[max(k - 1, 0)][1]) / (keys[min(k + 1, len(keys) - 1)][0] - keys[max(k - 1, 0)][0])
        return (keys[k + 1][1] - keys[k - 1][1]) / (keys[k + 1][0] - keys[k - 1][0])
    h = x1 - x0; t = (x - x0) / h; m0, m1 = slope(i) * h, slope(i + 1) * h
    return (2 * t ** 3 - 3 * t * t + 1) * y0 + (t ** 3 - 2 * t * t + t) * m0 + (3 * t * t - 2 * t ** 3) * y1 + (t ** 3 - t * t) * m1
def oval(a, e): c, s = math.cos(a), math.sin(a); return math.copysign(abs(c) ** (2 / e), c), math.copysign(abs(s) ** (2 / e), s)
def lathe(cy, prof, mat, n=32, sy=1., sz=1.):
    """round part around the line at picture height cy; prof = (px, radius in px)"""
    loft([[Vector((X(x), r * S * sy * math.cos(2 * math.pi * i / n), Z(cy) + r * S * sz * math.sin(2 * math.pi * i / n))) for i in range(n)] for x, r in prof], mat)
def plate(pts, y0, y1, mat, both=True):
    """a flat outline (picture points) standing out from y0 to y1 cm, on both sides"""
    P = [Vector((X(x), 0, Z(y))) for x, y in pts]
    for sy in ((1, -1) if both else (0,)):
        a, b = (y0 * sy, y1 * sy) if both else (y0, y1); lo = [bm.verts.new((p.x, a, p.z)) for p in P]; hi = [bm.verts.new((p.x, b, p.z)) for p in P]; n = len(P)
        for i in range(n): face((lo[i], lo[(i + 1) % n], hi[(i + 1) % n], hi[i]), mat, False)
        face(hi, mat, False); face(lo, mat, False)
def spline(pts, n=5):
    out = []; P = [pts[0]] + list(pts) + [pts[-1]]
    for i in range(1, len(P) - 2):
        a, b, c, d = P[i - 1:i + 3]
        for k in range(n):
            t = k / n; out.append(tuple(.5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t ** 3) for j in range(len(b))))
    return out + [tuple(pts[-1])]
def rod(path, r, mat, n=6, flat=1., out=None):
    """tube through 3D points; r = radius (number or function of 0..1), flat = thickness toward the outside compared to the width"""
    P = [Vector(p) for p in path]; rings = []; N = len(P)
    for i, p in enumerate(P):
        t = (P[min(i + 1, N - 1)] - P[max(i - 1, 0)]).normalized(); o = Vector(out(p)) if out else Vector((0, 1 if p.y >= 0 else -1, 0))
        o = (o - t * o.dot(t)); o = o.normalized() if o.length > 1e-4 else t.orthogonal().normalized(); w = t.cross(o); q = r(i / (N - 1)) if callable(r) else r
        rings.append([p + w * math.cos(2 * math.pi * k / n) * q + o * math.sin(2 * math.pi * k / n) * q * flat for k in range(n)])
    loft(rings, mat)
def both(fn, pts, r, mat=CHR, **k):
    """the same ornament on both sides; fn turns a picture point into a point on the right side's surface"""
    for sy in (1, -1): rod([(p := fn(*q), Vector((p.x, p.y * sy, p.z)))[1] for q in spline(pts)], r, mat, **k)
TAPER = lambda r, a=.15, b=.15: (lambda t: r * min(1, .3 + t / a, .3 + (1 - t) / b))
def swirl(cx, cy, r0, r1, a0, turns, n=18):
    return [(cx + (r0 + (r1 - r0) * t) * math.cos(a0 + turns * 2 * math.pi * t), cy + (r0 + (r1 - r0) * t) * math.sin(a0 + turns * 2 * math.pi * t)) for t in (i / n for i in range(n + 1))]


# ================================================================ stock: one long shape from the butt to the receiver
TOP = [(148, 312), (250, 310), (340, 312), (385, 317), (412, 330), (440, 334), (465, 324), (495, 304), (530, 288), (575, 273), (640, 260), (660, 257)]
BOT = [(148, 488), (200, 473), (260, 452), (330, 429), (365, 412), (400, 398), (440, 394), (480, 392), (520, 381), (570, 377), (660, 377)]
WID = [(148, 2.45), (260, 2.35), (350, 2.05), (420, 1.75), (470, 1.75), (540, 2.05), (600, 2.2), (660, 2.2)]
def stock(px, a, off=0.):
    zt, zb = Z(interp(TOP, px)), Z(interp(BOT, px)); c, s = oval(a, 2.35); w = interp(WID, px)
    w *= 1 - .16 * max(0, s)                                                   # the top is a little narrower, like a real stock
    return Vector((X(px), (w + off) * c, (zt + zb) / 2 + ((zt - zb) / 2 + off) * s))
def stock_side(px, py, off=.12):
    """a picture point on the side of the stock"""
    zt, zb = Z(interp(TOP, px)), Z(interp(BOT, px)); s = max(-.995, min(.995, (Z(py) - (zt + zb) / 2) / ((zt - zb) / 2)))
    y = interp(WID, px) * (1 - abs(s) ** 2.35) ** (1 / 2.35) * (1 - .16 * max(0, s)); return Vector((X(px), y + off, Z(py)))
N = 32; loft([[stock(px, 2 * math.pi * i / N) for i in range(N)] for px in [148 + 512 * k / 48 for k in range(49)]], WOOD)
def wrap(surf, top, bottom, width, h=.2, mat=CHR, n=30, ends=4):
    """one turn of leather: leans from `top` to `bottom` (picture x), stands h cm out, soft edges"""
    rings = []
    for i in range(n):
        a = 2 * math.pi * i / n; m = (top + bottom) / 2 + (top - bottom) / 2 * math.sin(a); row = [surf(m - width / 2, a, -.12)]
        for j in range(ends + 1): u = j / ends * 2 - 1; row.append(surf(m + width / 2 * u, a, h * (1 - abs(u) ** 5)))
        rings.append(row + [surf(m + width / 2, a, -.12)])
    loft(rings, mat, closed=True)
for t, b, w in ((178, 172, 24), (206, 186, 30), (232, 226, 24), (262, 240, 30), (290, 283, 26), (318, 296, 26), (341, 338, 17)): wrap(stock, t, b, w)
# butt plate
def butt(px, a, off=0.): p = stock(max(px, 148), a, off); return p
rings = []
for x0, x1, o in ((112, 103, -.55), (109, 100, -.1), (110, 101, .2), (150, 146, .24), (154, 150, .12), (155, 151, -.2)):
    r = []
    for i in range(N):
        a = 2 * math.pi * i / N; p = stock(148, a, o); s = (oval(a, 2.35)[1] + 1) / 2; p.x = X(x1 + (x0 - x1) * s); p.z += (Z(497) - Z(488)) * (1 - s); r.append(p)
    rings.append(r)
loft(rings, CHR)
both(stock_side, [(158, 328), (162, 354), (181, 380), (163, 412), (158, 456)], TAPER(.27), flat=.8); both(stock_side, [(158, 352), (163, 367), (171, 380), (163, 394), (158, 412)], TAPER(.17), flat=.8)
for sy in (1, -1):                                                              # small four-pointed knot
    c = stock_side(162, 380, .16); pts = [Vector((c.x + math.cos(math.pi * i / 4) * (.95 if i % 2 == 0 else .32), sy * (c.y + .08), c.z + math.sin(math.pi * i / 4) * (.95 if i % 2 == 0 else .32))) for i in range(8)]
    lo = [bm.verts.new(p) for p in pts]; t = bm.verts.new((c.x, sy * (c.y + .5), c.z)); [face((lo[i], lo[(i + 1) % 8], t), CHR, False) for i in range(8)]
# comb leaf, wrist trims
both(stock_side, [(322, 334), (336, 321), (352, 314), (372, 315)], TAPER(.2, .3, .3), flat=.8); both(stock_side, [(322, 334), (342, 330), (358, 322), (372, 315)], TAPER(.16, .3, .3), flat=.8)
both(stock_side, [(517, 297), (497, 325), (474, 350)], TAPER(.24, .1, .1), flat=.8); both(stock_side, [(474, 350), (490, 361), (512, 377)], TAPER(.24, .1, .1), flat=.8)
both(stock_side, [(502, 306), (484, 332), (464, 352)], TAPER(.12, .1, .1), flat=.8)
# sling ring under the stock
c = Vector((X(200), 0, Z(486))); rod([c + Vector((math.cos(a) * .55, 0, math.sin(a) * .55)) for a in [2 * math.pi * i / 24 for i in range(25)]], .15, CHR, 8, out=lambda p: (0, 1, 0)); lathe(474, [(195, 4), (195.5, 6), (204.5, 6), (205, 4)], CHR, 16)
# ================================================================ pistol grip
A0, A1 = Vector((X(468), 0, Z(345))), Vector((X(396), 0, Z(446)))
AX = (A1 - A0).normalized(); SIDE = Vector((-AX.z, 0, AX.x)) * -1           # SIDE points forward
if SIDE.x < 0: SIDE = -SIDE
GF = [(0, 2.6), (.35, 2.55), (.7, 2.75), (1, 3.1)]; GW = [(0, 1.55), (.4, 1.72), (1, 1.95)]
def grip(t, a, off=0.): c, s = oval(a, 2.3); return A0 + (A1 - A0) * t + SIDE * (interp(GF, t) + off) * s + Vector((0, (interp(GW, t) + off) * c, 0))
loft([[grip(t, 2 * math.pi * i / N) for i in range(N)] for t in [.24 + .76 * k / 10 for k in range(11)]], WOOD)
def gw(px, a, off=0.): return grip(px / 100, a, off)
for t, b, w in ((57, 50, 12), (64, 68, 13), (79, 73, 12)): wrap(gw, t, b, w, .17)
def cap(rows): loft([[grip(t, 2 * math.pi * i / N, o) for i in range(N)] for t, o in rows], CHR)
cap(((.86, -.1), (.86, .16), (.88, .28), (.93, .28), (.95, .2), (1.02, .24), (1.07, .16), (1.09, -.12)))
def grip_side(u, v, off=.1): c = max(-.99, min(.99, u)); return A0 + (A1 - A0) * v + SIDE * interp(GF, v) * c + Vector((0, interp(GW, v) * (1 - abs(c) ** 2.3) ** (1 / 2.3) + off, 0))
both(grip_side, [(-.8, .86), (-.25, .80), (0, .66), (.25, .80), (.8, .86)], TAPER(.2), flat=.8)
# ================================================================ receiver
BODY = [(598, 271), (655, 259), (688, 250), (717, 245), (717, 306), (796, 310), (814, 317), (825, 332), (825, 372), (818, 379), (640, 379), (590, 378), (575, 345)]
IN = [(606, 277), (658, 265), (690, 256), (711, 251), (711, 312), (793, 316), (810, 322), (819, 335), (819, 370), (815, 373), (640, 373), (594, 372), (582, 345)]
loft([[Vector((X(x), y, Z(q))) for x, q in P] for y, P in ((-2.4, IN), (-1.95, BODY), (1.95, BODY), (2.4, IN))], CHR)

PL = [(528, 327), (548, 306), (572, 291), (600, 283), (640, 284), (700, 296), (742, 304), (768, 341), (745, 366), (690, 370), (610, 369), (568, 358), (544, 344)]
def grow(pts, k): c = (sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)); return [(c[0] + (x - c[0]) * (1 - k / abs(x - c[0]) if abs(x - c[0]) > 2 * k else 1), c[1] + (y - c[1]) * (1 - k * .8 / abs(y - c[1]) if abs(y - c[1]) > 2 * k else 1)) for x, y in pts]
plate(PL, 1.2, 2.6, CHR)
for sy in (1, -1):                                                              # raised rim along the plate
    L = [Vector((X(x), sy * 2.6, Z(y))) for x, y in grow(PL, 5)]; dense = []
    for a, b in zip(L, L[1:] + L[:1]): dense += [a.lerp(b, k / 3) for k in range(3)]
    rod(dense + [dense[0]], .13, CHR, 6)
def flat(px, py): return Vector((X(px), 2.62, Z(py)))
for cx, cy, r, a, t in ((735, 340, 11, .4, 1.4), (712, 347, 9, 3.4, -1.3), (716, 326, 7, 2.2, 1.2), (690, 338, 7, .2, -1.2), (569, 318, 6, 2.6, 1.2), (578, 340, 7, 4.0, -1.2), (592, 303, 6, 1.0, 1.2)): both(flat, swirl(cx, cy, r, 1.2, a, t), TAPER(.1, .2, .3), n=6, flat=.7)
both(flat, [(757, 341), (742, 330), (722, 336), (704, 330), (684, 345), (672, 350)], TAPER(.11, .2, .3), n=6, flat=.7); both(flat, [(545, 327), (560, 326), (574, 331), (588, 322)], TAPER(.1, .2, .3), n=6, flat=.7)
def button(px, py, r, y0, h, mat=CHR, n=18):
    for sy in (1, -1): loft([[Vector((X(px) + math.cos(2 * math.pi * i / n) * r * k, sy * (y0 + h * q), Z(py) + math.sin(2 * math.pi * i / n) * r * k)) for i in range(n)] for k, q in ((1, -.5), (1.05, 0), (1.05, .3), (.8, .45), (.72, .3), (.62, .3), (.5, .75), (.2, 1))], mat)
button(787, 348, .78, 2.35, .42); button(550, 328, .3, 2.6, .2); button(806, 367, .3, 2.35, .2)
plate([(772, 330), (800, 330), (812, 342), (812, 356), (800, 367), (772, 367), (776, 348)], 2.2, 2.45, CHR)
# the starseed star: chrome, with a nebula star inside (as in the picture)
LEN = [.81, .73, 1., .73] * 2
def star(px, py, R, y, h, mat, inner):
    for sy in (1, -1):
        P = [Vector((X(px) + math.cos(math.pi * i / 8) * (q := R * (LEN[(i // 2) % 8] if i % 2 == 0 else inner)), sy * y, Z(py) + math.sin(math.pi * i / 8) * q)) for i in range(16)]
        b = [bm.verts.new(p) for p in P]; l = [bm.verts.new(p - Vector((0, sy * .5, 0))) for p in P]; t = bm.verts.new((X(px), sy * (y + h), Z(py)))
        for i in range(16): face((b[i], b[(i + 1) % 16], t), mat, False); face((b[i], b[(i + 1) % 16], l[(i + 1) % 16], l[i]), mat, False)
star(632, 319, 4.1, 2.78, .62, CHR, .22); star(632, 319, 3.0, 2.98, .85, NEB, .2)
# breech, lever, tang
lathe(277, [(664, 6), (670, 16), (680, 23), (692, 27), (704, 28), (711, 28), (712, 31), (719, 31), (720, 27), (722, 24)], CHR)
rod([(X(a), 0, Z(b)) for a, b in spline([(664, 262), (640, 258), (618, 262), (600, 266), (586, 263)])], lambda t: .55 - .2 * math.sin(math.pi * t), CHR, 12, 1.2)
loft([[Vector((X(580) + 1.0 * q * math.cos(a), .75 * math.sin(p_), Z(259) + .85 * q * math.sin(a))) for a in [2 * math.pi * i / 20 for i in range(20)]] for p_, q in [(-math.pi / 2 + math.pi * k / 10, max(.05, math.cos(-math.pi / 2 + math.pi * k / 10))) for k in range(11)]], CHR)
rod([(X(a), 0, Z(b)) for a, b in spline([(556, 277), (540, 282), (526, 288), (514, 297)])], TAPER(.55, .2, .3), CHR, 12, 1.2)
# trigger and guard
G = lambda pts: [(X(a), 0, Z(b)) for a, b in spline(pts, 10)]; SIDEWAYS = dict(n=12, flat=2.0)
rod(G([(512, 380), (560, 381), (620, 381), (690, 379)]), .3, CHR, **dict(n=12, flat=3.2)); rod(G([(663, 380), (656, 398), (640, 417), (615, 429), (588, 430), (565, 424)]), .27, CHR, **SIDEWAYS)
rod(G([(535, 380), (549, 392), (557, 408), (565, 424)]), .27, CHR, **SIDEWAYS); rod(G([(568, 424), (553, 427), (544, 434), (541, 446)]), TAPER(.3, .1, .5), CHR, **SIDEWAYS)
rod(G([(578, 378), (573, 392), (577, 405), (588, 417)]), TAPER(.33, .05, .5), CHR, **dict(n=12, flat=1.5))
# ================================================================ barrels: nebula tubes with a real bore
UP, LOW, R1, R2 = 280, 348, 25., 22.
def barrel(cy, x0, x1, r): lathe(cy, [(x0, r * .6), (x0, r), (x1 - 3, r), (x1, r - 2.5), (x1, r * .72), (x1 - 2, r * .66), (x1 - 70, r * .62), (x1 - 70, 1)], NEB, 40)
barrel(UP, 716, 1447, R1); barrel(LOW, 815, 1440, R2)
def ring(cy, rows, **k): lathe(cy, rows, CHR, 40, **k)
BASE = -92      # user, 2026-12-28: the ring and its flower sit at the base, where the barrel leaves the receiver (the picture has them further forward)
ring(UP, [(x + BASE, q) for x, q in ((812, 24), (812, 29), (814, 31), (818, 31), (820, 29), (828, 29), (830, 31), (833, 31), (835, 29), (835, 24))])
ring(UP, [(1404, 24), (1404, 28), (1406, 29.5), (1424, 29.5), (1427, 28), (1430, 27), (1430, 24)]); ring(LOW, [(1386, 21), (1386, 25), (1388, 26.5), (1414, 26.5), (1418, 25), (1420, 21)])
ring(LOW, [(822, 21), (822, 27), (825, 28), (830, 27), (832, 24), (832, 21)])
# top rib with scallops, front sight
def bar(x0, x1, y0, y1, w, mat=CHR): plate([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], -w, w, mat, both=False)
bar(718, 1436, 241, 249, .7); bar(718, 768, 247, 257, .42); bar(1370, 1430, 247, 256, .42)
for k in range(-1, 7): c = 878 + k * 76; plate([(c - 26, 248), (c - 15, 251), (c - 6, 257), (c + 6, 257), (c + 15, 251), (c + 26, 248)], -.4, .4, CHR, both=False)
plate([(1376, 243), (1398, 238), (1410, 227), (1428, 227), (1431, 243)], -.32, .32, CHR, both=False)
# cage: rails and filigree that hug the upper barrel
def hug(px, py, R=R1 + 1.6): d = max(-R * .985, min(R * .985, py - UP)); return Vector((X(px), math.sqrt(R * R - d * d) * S, Z(py)))
def around(p): return (0, p.y, p.z - Z(UP))
def fil(pts, r, **k): both(hug, pts, r, out=around, **dict(dict(n=6, flat=.8), **k))
fil([(905 + BASE, 285), (1000, 286), (1150, 286), (1330, 285)], .42, n=8, flat=.75)
for sgn in (1, -1):                                                             # both ends open like a flower into the collars
    f = lambda P, m, o: [(m(x), 285 + (y - 285) * (1 if sgn > 0 else -1) * o) for x, y in P]
    for m, r in ((lambda x: x + BASE, 1), (lambda x: 834 + (1406 - x), 1.06)):
        fil(f([(912, 285), (893, 280), (872, 268), (852, 262), (834, 262)], m, r), TAPER(.38, .12, .02)); fil(f([(900, 283), (880, 277), (862, 277), (852, 284)], m, r), TAPER(.22))
        fil(f([(872, 268), (858, 272), (848, 270), (843, 264), (848, 259), (856, 261)], m, r), TAPER(.2)); fil(f([(836, 283), (848, 277), (858, 281), (850, 287)], m, r), TAPER(.18))
# bracket that ties both barrels together at the front
plate([(1392, 300), (1428, 300), (1424, 318), (1418, 334), (1390, 334), (1384, 320)], -.6, .6, CHR, both=False)
fr = lambda px, py: Vector((X(px), 1.55 - .010 * (py - 316) ** 2 * .12, Z(py)))
both(fr, [(1368, 296), (1384, 308), (1392, 324), (1391, 340)], TAPER(.2, .15, .1), flat=.8); both(fr, [(1424, 298), (1412, 312), (1410, 326), (1416, 340)], TAPER(.2, .15, .1), flat=.8); both(fr, swirl(1402, 318, 8, 1.5, 1.5, 1.2), TAPER(.12), flat=.8)
# lug under the upper barrel, forend
bar(822, 940, 311, 322, .75)
def fore(px, a, off=0.): c, s = oval(a, 2.4); return Vector((X(px), (36 * S + off) * c, Z(351) + (38 * S + off) * s))
loft([[fore(px, 2 * math.pi * i / N) for i in range(N)] for px in range(938, 1191, 9)], WOOD)
for k in range(8): m = 968 + k * 28.5; wrap(fore, m + (9 if k % 2 else 3), m - (9 if k % 3 else 14), 25, .18)
def fcap(rows, shift): loft([[fore(px + (shift * oval(2 * math.pi * i / N, 2.4)[1] if j > 1 else 0), 2 * math.pi * i / N, o) for i in range(N)] for j, (px, o) in enumerate(rows)], CHR)
fcap(((921, -.7), (924, .1), (928, .26), (940, .26), (946, .34), (951, .3), (953, -.1)), 9); fcap(((1203, -.7), (1201, .1), (1197, .28), (1184, .28), (1181, .36), (1176, .32), (1174, -.1)), 0)

# ================================================================ finish: normals, bevels, triangles, UVs
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.003); bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=.003); bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
wood = CHR if 'stock=chrome' in ARGS else NEB      # user chose the nebula stock, 2026-12-28
for f in bm.faces:
    if f.material_index == WOOD: f.material_index = wood
me = bpy.data.meshes.new(NAME); bm.to_mesh(me); bm.free(); ob = bpy.data.objects.new(NAME, me); bpy.context.scene.collection.objects.link(ob)
for n in ('M_Nebula', 'M_Chrome'): me.materials.append(bpy.data.materials.get(n) or bpy.data.materials.new(n))
for o in bpy.context.selected_objects: o.select_set(False)
bpy.context.view_layer.objects.active = ob; ob.select_set(True)
bm = bmesh.new(); bm.from_mesh(me); lay = bm.edges.layers.float.new('bevel_weight_edge')
for e in bm.edges:
    if len(e.link_faces) == 2 and not any(f.smooth for f in e.link_faces) and e.calc_face_angle(0) > math.radians(34) and e.calc_length() > .12: e[lay] = 1
bm.to_mesh(me); bm.free(); me.set_sharp_from_angle(angle=math.radians(32))
b = ob.modifiers.new('b', 'BEVEL'); b.width = .07; b.segments = 2; b.limit_method = 'WEIGHT'; b.use_clamp_overlap = True; b.harden_normals = False
t = ob.modifiers.new('t', 'TRIANGULATE'); bpy.ops.object.modifier_apply(modifier='b'); bpy.ops.object.modifier_apply(modifier='t')
def needles(b): b.faces.ensure_lookup_table(); return [f for f in b.faces if min(l.calc_angle() for l in f.loops) < .012]
bm = bmesh.new(); bm.from_mesh(me)
for _ in range(10):
    q = needles(bm)
    if not q: break
    es = [e for e in {min(f.edges, key=lambda e: e.calc_length()) for f in q} if e.calc_length() < .1]
    if es: bmesh.ops.collapse(bm, edges=es, uvs=True)
    fl = [e for e in {max(f.edges, key=lambda e: e.calc_length()) for f in needles(bm)} if len(e.link_faces) == 2 and e.link_faces[0].material_index == e.link_faces[1].material_index]
    if fl: bmesh.ops.rotate_edges(bm, edges=fl)
    bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=.002); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
bmesh.ops.delete(bm, geom=[e for e in bm.edges if not e.link_faces], context='EDGES'); bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
LEFT = len(needles(bm)); bm.to_mesh(me); bm.free()
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=.002); bpy.ops.object.mode_set(mode='OBJECT')
for p in me.polygons: p.use_smooth = True
me.set_sharp_from_angle(angle=math.radians(40)); wn = ob.modifiers.new('w', 'WEIGHTED_NORMAL'); wn.keep_sharp = True; wn.weight = 60; bpy.ops.object.modifier_apply(modifier='w')
uv = me.uv_layers[0].data; dens = []                                           # same pattern size as the pistol: .021 of the texture per cm
for p in list(me.polygons)[::40]:
    a, b_, c = (uv[l].uv for l in p.loop_indices); s = abs((b_ - a).cross(c - a)) / 2
    if p.area > 1e-4: dens.append((s / p.area) ** .5)
dens.sort(); k = .021 / dens[len(dens) // 2]
for l in uv: l.uv = l.uv * k
e = bpy.data.objects.new('SOCKET_Muzzle', None); e.location = (X(1447) + 1, 0, Z(UP)); e.parent = ob; bpy.context.scene.collection.objects.link(e)
sc = bpy.context.scene; sc.unit_settings.system = 'METRIC'; sc.unit_settings.scale_length = .01
v = [q.co for q in me.vertices]; INFO = dict(verts=len(me.vertices), tris=len(me.polygons), nebula=sum(p.material_index == 0 for p in me.polygons), x=[round(min(q.x for q in v), 1), round(max(q.x for q in v), 1)], y=round(max(q.y for q in v) * 2, 1), z=[round(min(q.z for q in v), 1), round(max(q.z for q in v), 1)], needles=LEFT, uv=round(k, 3))
if 'export' in ARGS:
    OUT = globals()['OUT']
    for o in bpy.data.objects: o.select_set(o == ob or o.parent == ob)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, NAME + '.blend'), copy=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, NAME + '.fbx'), use_selection=True, object_types={'MESH', 'EMPTY'}, axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False, bake_anim=False)
