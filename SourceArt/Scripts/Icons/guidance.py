"""Compass and exit symbols: simple one-color shapes (white on transparent, colored in Unreal), plus the red hit arrow.
They must read at 24 pixels and from 30 m away, so: few big shapes, wide gaps. NOT the painted style of the item icons.
   python.exe guidance.py <out folder>      (Blender's Python has numpy)
Writes T_Guide_*.png (256 x 256) and _sheet.png, a preview at 256, 64, 32 and 24 pixels."""
import os, struct, sys, zlib
import numpy as np

N, SS = 256, 4                                   # picture size, supersampling
Y, X = np.meshgrid((np.arange(N*SS)+.5)/SS, (np.arange(N*SS)+.5)/SS, indexing="ij")

# ---------------------------------------------------------------- shapes (pixels, y down)
def poly(*p):
    """filled polygon (even-odd)"""
    inside = np.zeros_like(X, bool)
    for (x0, y0), (x1, y1) in zip(p, p[1:]+p[:1]):
        if y0 != y1: inside ^= ((y0 > Y) != (y1 > Y)) & (X < (x1-x0)*(Y-y0)/(y1-y0)+x0)
    return inside
def disc(x, y, r, ry=None): return ((X-x)/r)**2+((Y-y)/(ry or r))**2 <= 1
def bar(x0, y0, x1, y1, w):
    """thick line with round ends"""
    d = np.array([x1-x0, y1-y0], float); t = np.clip(((X-x0)*d[0]+(Y-y0)*d[1])/(d@d), 0, 1)
    return np.hypot(X-x0-t*d[0], Y-y0-t*d[1]) <= w/2
def curve(pts, w0, w1):
    """tapering stroke through a quadratic curve (3 points)"""
    a, b, c = np.array(pts, float); m = np.zeros_like(X, bool)
    for t in np.linspace(0, 1, 60):
        p = (1-t)**2*a+2*t*(1-t)*b+t*t*c; m |= disc(p[0], p[1], (w0+(w1-w0)*t)/2)
    return m
def rot(p, deg, c=(128, 128)):
    a = np.radians(deg); return [(c[0]+(x-c[0])*np.cos(a)-(y-c[1])*np.sin(a), c[1]+(x-c[0])*np.sin(a)+(y-c[1])*np.cos(a)) for x, y in p]
def grow(m, r):
    """the shape, r pixels fatter all around"""
    out, k = m.copy(), int(r*SS)
    for a in np.linspace(0, 2*np.pi, 48, endpoint=False): out |= np.roll(m, (int(round(k*np.sin(a))), int(round(k*np.cos(a)))), (0, 1))
    for s in (.33, .66):
        for a in np.linspace(0, 2*np.pi, 24, endpoint=False): out |= np.roll(m, (int(round(k*s*np.sin(a))), int(round(k*s*np.cos(a)))), (0, 1))
    return out

# ---------------------------------------------------------------- symbols
def sword(deg):
    P = lambda *p: poly(*rot(list(p), deg))
    L = lambda x0, y0, x1, y1, w: bar(*rot([(x0, y0)], deg)[0], *rot([(x1, y1)], deg)[0], w)
    return P((128, -8), (143, 14), (143, 176), (113, 176), (113, 14)) | L(92, 184, 164, 184, 17) | L(128, 184, 128, 232, 17) | L(128, 240, 128, 241, 27)
def combat():
    top, under = sword(45), sword(-45); return top | under & ~grow(top, 8)
def shop():
    body = disc(128, 164, 82, 74) & (Y > 98); neck = poly((92, 74), (164, 74), (186, 22), (152, 36), (128, 20), (104, 36), (70, 22))
    coin = disc(128, 166, 38) & ~disc(128, 166, 25) | bar(128, 156, 128, 176, 11)
    return body & ~coin | bar(88, 86, 168, 86, 13) | neck
def skull(dy=0, s=1.):
    q = lambda x, y: (128+(x-128)*s, 128+dy+(y-128)*s)
    head = disc(*q(128, 118), 70*s, 64*s) | poly(q(88, 150), q(168, 150), q(162, 212), q(94, 212))
    eyes = disc(*q(101, 128), 19*s, 21*s) | disc(*q(155, 128), 19*s, 21*s); nose = poly(q(128, 148), q(139, 170), q(117, 170))
    teeth = bar(*q(116, 192), *q(116, 220), 8*s) | bar(*q(140, 192), *q(140, 220), 8*s)
    return head & ~eyes & ~nose & ~teeth
def elite():
    s = skull(22, .92); horns = curve([(76, 104), (12, 96), (26, 14)], 44, 5) | curve([(180, 104), (244, 96), (230, 14)], 44, 5)
    return s | horns & ~grow(s, 7)
def boss():
    crown = poly((52, 92), (40, 14), (86, 50), (128, 4), (170, 50), (216, 14), (204, 92)); return skull(44, .88) & (Y > 103) | crown
def encounter(): return poly((104, 22), (152, 22), (142, 162), (114, 162)) | disc(128, 206, 25)
def next_stage():
    peaks = poly((4, 226), (98, 34), (150, 140), (172, 96), (252, 226)); snow = poly((98, 34), (124, 88), (108, 78), (96, 98), (84, 80), (72, 88))
    ridge = grow(snow, 5) & ~snow & (Y > 72)
    path = curve([(122, 236), (176, 196), (120, 176)], 34, 20) | curve([(120, 176), (84, 160), (112, 138)], 20, 9)
    return peaks & ~ridge & ~path
def camp():
    flame = disc(128, 126, 54, 54) | curve([(100, 104), (100, 60), (134, 8)], 56, 3) | curve([(158, 112), (176, 84), (164, 46)], 44, 3) | poly((90, 100), (118, 50), (160, 84), (166, 110))
    inner = disc(128, 146, 25, 27) | poly((104, 138), (130, 84), (152, 138)); a, b = bar(44, 236, 212, 192, 24), bar(44, 192, 212, 236, 24)
    return flame & ~inner & ~grow(a | b, 8) | a | b & ~grow(a, 7)
def cave():
    rock = poly((4, 232), (22, 120), (62, 84), (84, 34), (134, 14), (168, 46), (206, 66), (232, 132), (252, 232))
    mouth = disc(128, 150, 58, 62) & (Y < 151) | poly((70, 150), (186, 150), (194, 234), (62, 234))
    teeth = poly((80, 84), (108, 84), (96, 134)) | poly((112, 80), (144, 80), (128, 152)) | poly((150, 84), (176, 84), (162, 126))
    return rock & ~mouth | teeth & mouth
def chest():
    lid = (disc(128, 108, 104, 76) & (Y < 108)); box = poly((24, 122), (232, 122), (232, 218), (24, 218)); lock = poly((106, 98), (150, 98), (150, 150), (106, 150))
    return (lid | box) & ~grow(lock, 9) | lock & ~disc(128, 122, 9) & ~bar(128, 124, 128, 136, 7)
def arrow():
    """points up; broad so it can't be taken for a cursor"""
    return poly((128, 40), (236, 168), (190, 190), (128, 118), (66, 190), (20, 168))

# ---------------------------------------------------------------- output
def alpha(m): return m.reshape(N, SS, N, SS).mean((1, 3))
def png(path, rgba):
    h, w = rgba.shape[:2]; raw = b"".join(b"\0"+r.tobytes() for r in np.round(np.clip(rgba, 0, 1)*255).astype(np.uint8))
    chunk = lambda t, d: struct.pack(">I", len(d))+t+d+struct.pack(">I", zlib.crc32(t+d))
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))+chunk(b"IDAT", zlib.compress(raw, 9))+chunk(b"IEND", b""))
def tinted(a, rgb): return np.dstack([np.full_like(a, c) for c in rgb]+[a])
def small(img, n):
    """premultiplied box shrink to n pixels, close enough to what the GPU does"""
    i = np.minimum((np.arange(N)*n)//N, n-1); p = img.copy(); p[..., :3] *= p[..., 3:]; out = np.zeros((n, n, 4)); np.add.at(out, (i[:, None], i[None, :]), p); c = np.bincount(i, minlength=n); out /= (c[:, None]*c[None, :])[..., None]
    out[..., :3] /= np.maximum(out[..., 3:], 1e-6); return out

if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    cyan, gold = (10/255, 1, 235/255), (1, 200/255, 61/255); made = []
    for name, f, tint in (("Combat", combat, cyan), ("Shop", shop, cyan), ("Elite", elite, cyan), ("Boss", boss, cyan), ("Encounter", encounter, cyan), ("NextStage", next_stage, cyan), ("Camp", camp, cyan), ("Cave", cave, cyan), ("Chest", chest, gold)):
        a = alpha(f()); png(f"{out}/T_Guide_{name}.png", tinted(a, (1, 1, 1))); made.append(tinted(a, tint))
    a = arrow(); edge, core = alpha(grow(a, 11)), alpha(a); red = np.array([1, .16, .12]); dark = np.array([.12, .0, .0])
    img = np.dstack([dark[None, None]*(1-core[..., None])+red[None, None]*core[..., None], edge]); png(f"{out}/T_Guide_HitArrow.png", img); made.append(img)
    sheet = np.zeros((N+80, (N+16)*len(made), 4)); sheet[..., 3] = 1; sheet[..., :3] = (.24, .33, .2)      # forest green behind them
    for k, m in enumerate(made):
        x = k*(N+16)+8
        for n, ox, oy in ((N, 0, 0), (64, 0, N+8), (32, 80, N+16), (24, 130, N+20)):
            s = m if n == N else small(m, n); spot = sheet[oy:oy+n, x+ox:x+ox+n]; spot[..., :3] = spot[..., :3]*(1-s[..., 3:])+s[..., :3]*s[..., 3:]
    png(f"{out}/_sheet.png", sheet)
