"""Makes the pictures of the Paladin's Radiant Strike. Run: python make_fx_strike_textures.py <folder with T_FX_Wisp.png> <output folder>
T_FX_StrikeBolt  4 pictures side by side = the life of one bolt (2 full bolts, then loose pieces, then fewer pieces). One picture = 170 x 2000 cm, bottom = the ground.
                 R = the white bolt and the tiny stars, G = tight glow, B = nebula in the glow. The top fades out.
T_FX_StarSigil   The mark on the ground. R = thin ring (0.965 of the half width) and the starseed star, G = glow, B = nebula haze.
The channels hold brightness, not color: the materials color them with the weapon's FX Color. Look: the user's two reference pictures (2026-12-28), one thick-and-thin angular bolt."""
import sys, math, numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter as gf
IN = sys.argv[1] if len(sys.argv) > 1 else '.'; OUT = sys.argv[2] if len(sys.argv) > 2 else IN
W, H, S = 512, 6016, 2
O = H - 1024                       # the hand drawn part (around the enemy) is the bottom 1024
w = np.asarray(Image.open(IN + '/T_FX_Wisp.png').convert('RGB').resize((512, 512)), float) / 255
WN = np.clip((w[..., 0] * .65 + w[..., 1] * .75 - .12) * 1.5, 0, 1)


def poly(d, pts, wd):
    """a ribbon with sharp corners; every straight piece bows a little and gets thinner in the middle"""
    r = np.random.default_rng(int(pts[0][0] * 7 + pts[0][1])); P, V = [], []
    for i in range(len(pts) - 1):
        a, b = np.array(pts[i], float), np.array(pts[i + 1], float); n = np.array([-(b - a)[1], (b - a)[0]]); bow = r.uniform(.04, .10) * r.choice([-1, 1])
        for u in (0, .3, .6, .85): P.append(a + (b - a) * u + n * bow * 4 * u * (1 - u)); V.append((wd[i] * (1 - u) + wd[i + 1] * u) * (1 - .38 * math.sin(math.pi * u)))
    P.append(np.array(pts[-1], float)); V.append(wd[-1]); L, R = [], []
    for i, p in enumerate(P):
        t1, t2 = p - P[max(i - 1, 0)], P[min(i + 1, len(P) - 1)] - p
        t1 = t1 / np.hypot(*t1) if np.hypot(*t1) else t2 / np.hypot(*t2); t2 = t2 / np.hypot(*t2) if np.hypot(*t2) else t1
        n1 = np.array([-t1[1], t1[0]]); m = n1 + np.array([-t2[1], t2[0]]); m /= np.hypot(*m); k = min(1 / max(m @ n1, .35), 1.9)
        L.append(p + m * V[i] * k); R.append(p - m * V[i] * k)
    for i in range(len(P) - 1): d.polygon([tuple(x * S) for x in (L[i], L[i + 1], R[i + 1], R[i])], fill=255)


def star(d, x, y, R, s=S):
    d.polygon([((x + (r := R * ({0: 1, 1: .73, 2: .81, 3: .73}[(k // 2) % 4] if k % 2 == 0 else .2)) * math.sin(k * math.pi / 8)) * s, (y - r * math.cos(k * math.pi / 8)) * s) for k in range(16)], fill=255)


def layer(draw):
    im = Image.new('L', (W * S, H * S)); draw(ImageDraw.Draw(im)); return np.asarray(im.resize((W, H), Image.LANCZOS), float) / 255


M = [(262, 40), (236, 130), (248, 212), (330, 262), (300, 372), (196, 470), (222, 560), (286, 600), (280, 716), (330, 800), (300, 884), (262, 1016)]
MW = [0, 5, 8, 13, 10, 15, 12, 10, 8, 8, 6, 0]
M2 = [(258, 40), (276, 120), (240, 220), (318, 280), (306, 380), (188, 452), (214, 556), (292, 612), (268, 724), (322, 812), (308, 880), (262, 1016)]
B1 = [([(330, 262), (372, 330), (352, 372), (384, 440)], [7, 4, 3, 0]), ([(196, 470), (150, 520), (168, 576), (120, 640)], [7, 4, 3, 0]), ([(286, 600), (350, 660), (338, 700)], [6, 3, 0]), ([(236, 130), (290, 176), (284, 232)], [4, 3, 0]), ([(280, 716), (222, 780), (236, 820), (196, 870)], [5, 3, 3, 0])]
B2 = [([(318, 280), (390, 300), (376, 350), (410, 392)], [7, 4, 3, 0]), ([(188, 452), (146, 470), (196, 640), (258, 730)], [6, 4, 3, 0]), ([(268, 724), (206, 770), (214, 850)], [5, 4, 0]), ([(306, 380), (352, 430), (340, 480)], [5, 3, 0])]
C = [([(262, 60), (244, 150), (256, 206)], [0, 5, 0]), ([(322, 276), (302, 372), (236, 432)], [0, 7, 0]), ([(196, 480), (222, 560), (276, 596)], [0, 8, 0]), ([(284, 650), (280, 716), (318, 780)], [0, 5, 0]), ([(316, 840), (300, 890), (262, 1000)], [0, 5, 0]), ([(380, 420), (360, 460), (386, 500)], [0, 4, 0]), ([(140, 560), (170, 600), (146, 650)], [0, 4, 0]), ([(210, 800), (226, 850), (196, 890)], [0, 4, 0])]
up = lambda l: [([(x, y + O) for x, y in p], v) for p, v in l]


def sky(seed, x):
    """the long part above the enemy"""
    r = np.random.default_rng(seed); P, y, side = [], O + 20, 1
    while y > 70: y -= r.uniform(95, 190); side = -side if r.random() < .8 else side; x = np.clip(256 + side * r.uniform(25, 105), 130, 385); P.append((float(x), float(y)))
    P = P[::-1]; P[0] = (P[0][0], 0.); n = len(P); v = [11 * (.55 + .45 * i / n) * r.uniform(.75, 1.2) for i in range(n)]; br = []
    for i in range(2, n - 1, 3):
        s = 1 if P[i][0] > 256 else -1; a = P[i]; br.append(([a, (a[0] + s * r.uniform(35, 60), a[1] + r.uniform(50, 90)), (a[0] + s * r.uniform(15, 40), a[1] + r.uniform(110, 150)), (a[0] + s * r.uniform(50, 85), a[1] + r.uniform(170, 240))], [v[i] * .5, 3.5, 3, 0]))
    return P, v, br


def full(seed, m, mw, b): P, v, br = sky(seed, m[1][0]); return [(P + [(x, y + O) for x, y in m[1:]], v + mw[1:])] + br + up(b)


F = [full(3, M, [x * 1.25 for x in MW], B1), full(8, M2, MW, B2)]
P = F[0][0][0]
high = [([P[i], ((P[i][0] + P[i + 1][0]) / 2 + 9, (P[i][1] + P[i + 1][1]) / 2), (P[i + 1][0] * .8 + P[i][0] * .2, P[i + 1][1] * .8 + P[i][1] * .2)], [0, 6, 0]) for i in range(1, len(P) - 1) if i % 3 and P[i + 1][1] < O]
r = np.random.default_rng(2); stars = [(int(r.choice([r.integers(90, 170), r.integers(350, 420)])), int(y), int(r.integers(11, 17))) for y in np.linspace(150, O + 860, 26)]
half = lambda l: [(p, [x * .6 for x in v]) for p, v in l]
sheet = []
for strokes, g in ((F[0], 1), (F[1], .9), (up(C) + high, .55), (half(up(C)[1::2] + high[::2]), .4)):
    m = layer(lambda d: [poly(d, *s) for s in strokes]); st = layer(lambda d: [star(d, *s) for s in stars])
    halo = np.clip(gf(m, 8) * 2, 0, 1); far = np.clip(gf(m, 26) * 3.4, 0, 1)
    edge = np.clip(np.minimum(np.arange(W), W - 1 - np.arange(W)) / 40, 0, 1)[None] * np.clip((np.arange(H) - 20) / 1300, 0, 1)[:, None]
    px = np.dstack([np.maximum(np.clip(gf(m, 1.2) * 1.25 - .12, 0, 1), st), halo * g, far * np.tile(WN, (H // 512 + 1, 1))[:H] * g]) * edge[..., None]
    sheet.append(np.asarray(Image.fromarray((np.clip(px, 0, 1) * 255).astype('uint8')).resize((256, 4096), Image.LANCZOS)))
Image.fromarray(np.hstack(sheet)).save(OUT + '/T_FX_StrikeBolt.png')

N = 1024; y, x = (np.mgrid[0:N, 0:N] + .5 - N / 2) / (N / 2); q = np.hypot(x, y)
im = Image.new('L', (N * 2, N * 2)); star(ImageDraw.Draw(im), 512, 512, 190, 2); s = np.asarray(im.resize((N, N), Image.LANCZOS), float) / 255
n = np.tile(WN, (2, 2)); ring = np.exp(-((q - .965) / .006) ** 2)
glow = np.maximum(np.exp(-((q - .965) / .022) ** 2) * .5, gf(s, 14) * .9); haze = np.exp(-(np.clip(.965 - q, 0, 9) / .10) ** 2) * (q < .965) * n * .6 + s * n
Image.fromarray((np.clip(np.dstack([np.maximum(ring, s * .8), glow * (q < .999), haze]), 0, 1) * 255).astype('uint8')).save(OUT + '/T_FX_StarSigil.png')
