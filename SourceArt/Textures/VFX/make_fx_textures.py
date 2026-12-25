"""Makes the four textures the weapon effects share. Run: python make_fx_textures.py <output folder>
T_FX_Wisp      tiles in both directions. R = soft nebula cloud, G = thin flowing filaments, B = star specks
T_FX_Star      R = starseed star, G = soft round glow, B = one curled nebula wisp puff
T_FX_TrailMask left = old end of the swing, right = the blade now, top = blade tip, bottom = hilt.
               R = body of the slash, G = bright cutting edge, B = speed streaks (tiles left to right)
T_FX_Spike     one spike of a hit burst, tip at the top, root at the bottom. R = white-hot core, G = colored body, B = soft halo
"""
import sys, math, numpy as np
from PIL import Image
out = sys.argv[1] if len(sys.argv) > 1 else '.'
rng = np.random.default_rng(8)
ss = lambda a, b, x: (lambda t: t*t*(3-2*t))(np.clip((x-a)/(b-a), 0, 1))
norm = lambda a: (a-a.min())/(a.max()-a.min())

def perlin(X, Y, px, py, seed):
    """Tiling gradient noise: X, Y in 0..1, px/py = whole number of cells."""
    g = np.random.default_rng(seed).uniform(0, 2*math.pi, (py, px))
    x, y = X*px, Y*py; xi, yi = np.floor(x).astype(int), np.floor(y).astype(int); fx, fy = x-xi, y-yi
    u, v = fx**3*(fx*(fx*6-15)+10), fy**3*(fy*(fy*6-15)+10)
    d = lambda i, j: np.cos(g[(yi+j)%py, (xi+i)%px])*(fx-i)+np.sin(g[(yi+j)%py, (xi+i)%px])*(fy-j)
    return (d(0,0)*(1-u)+d(1,0)*u)*(1-v)+(d(0,1)*(1-u)+d(1,1)*u)*v
def fbm(X, Y, p, seed, o=5, q=None):
    return sum(perlin(X, Y, p*2**i, (q or p)*2**i, seed+i)*0.5**i for i in range(o))
def shade(w, half, r):
    """Bright ridge down each point, blending into a smooth center."""
    k = .62+.38*np.clip(1-w/np.maximum(half, 1e-3), 0, 1)
    return k+(1-k)*ss(.17, .05, r)
def star(dx, dy, soft):
    """Starseed logo: 1.0 up/down, .81 sideways, .73 diagonal, notches .19. Returns fill 0..1 brighter on the ridges."""
    r, a = np.hypot(dx, dy)+1e-9, np.arctan2(dy, dx); best = np.zeros_like(r)
    pts = [(math.pi/2, 1), (-math.pi/2, 1), (0, .81), (math.pi, .81)]+[(math.pi/4+k*math.pi/2, .73) for k in range(4)]
    for ang, L in pts:
        t = np.abs((a-ang+math.pi) % (2*math.pi)-math.pi); u, w = r*np.cos(t), r*np.sin(t)
        nu, nw = .19*math.cos(math.pi/8), .19*math.sin(math.pi/8)
        half = np.where(u < nu, nw*np.clip(u, 0, None)/nu, nw*(L-u)/(L-nu))
        best = np.maximum(best, np.where((t < math.pi/8+.01) | (r < .02), np.where(u < nu, 1, ss(-soft, soft, half-w))*shade(w, half, r), 0))
    return best
def save(name, chans): Image.fromarray((np.clip(np.dstack(chans), 0, 1)*255+.5).astype(np.uint8)).save(f'{out}/{name}.png')

# --- wisp
N = 1024; Y, X = np.mgrid[0:N, 0:N]/N
wx, wy = fbm(X, Y, 3, 10, 4), fbm(X, Y, 3, 20, 4)
A, B = (X+.16*wx) % 1, (Y+.16*wy) % 1
w2x, w2y = fbm(A, B, 4, 30, 4), fbm(A, B, 4, 40, 4)
C, D = (A+.10*w2x) % 1, (B+.10*w2y) % 1
cloud = ss(.28, .85, norm(fbm(C, D, 3, 50, 6)))
fil = np.zeros_like(X)
for i, (p, a) in enumerate(((3, 1), (6, .6), (12, .3))): fil += a*(1-np.clip(np.abs(perlin(C, D, p, p, 70+i))*3.2, 0, 1))**3.2
fil = np.clip(fil/1.35, 0, 1)*(.25+.75*ss(.2, .6, norm(fbm(A, B, 2, 90, 3))))
specks = np.zeros_like(X)
for i in range(90):
    cx, cy, s = rng.random(), rng.random(), rng.choice([5, 7, 9, 14, 22], p=[.4, .27, .18, .1, .05])/N
    dx, dy = (X-cx+.5) % 1-.5, (Y-cy+.5) % 1-.5; m = (np.abs(dx) < s*1.6) & (np.abs(dy) < s*1.6)
    sp = np.zeros_like(X); sp[m] = np.clip(star(dx[m]/s, dy[m]/s, .06)+np.exp(-(np.hypot(dx[m], dy[m])/s*3.2)**2), 0, 1)
    specks = np.maximum(specks, sp*rng.uniform(.55, 1))
save('T_FX_Wisp', (cloud, fil, specks))

# --- star (drawn large, then scaled down for clean edges)
M = 2048; Y, X = np.mgrid[0:M, 0:M]; x, y = (X+.5)/M*2-1, 1-(Y+.5)/M*2; r = np.hypot(x, y)
S = star(x/.94, y/.94, .006); glow = np.clip(np.exp(-(r*2.6)**2)*.75+np.exp(-(r*7)**2)*.5, 0, 1)*ss(1, .75, r)
ang = np.arctan2(y, x); u, v = x*.5+.5, y*.5+.5
q = 1.9*np.exp(-r*1.4); xr, yr = (x*np.cos(q)-y*np.sin(q))*.5+.5, (x*np.sin(q)+y*np.cos(q))*.5+.5
n = norm(fbm((xr+.05*fbm(xr % 1, yr % 1, 3, 5, 3)) % 1, yr % 1, 3, 15, 5))
puff = ss(.30, .80, n)*ss(.95, .15, r+.35*(n-.5))
puff += .5*(1-np.clip(np.abs(perlin(xr % 1, yr % 1, 4, 4, 33))*4, 0, 1))**3*ss(.85, .2, r)
half = lambda a: np.asarray(Image.fromarray(np.clip(a, 0, 1).astype(np.float32)).resize((512, 512), Image.LANCZOS))
save('T_FX_Star', [half(a) for a in (S, glow, puff)])

# --- trail mask
W, H = 1024, 512; Y, X = np.mgrid[0:H, 0:W]; u, v = (X+.5)/W, (Y+.5)/H        # v 0 = tip
taper = .10+.90*u**.75                                                        # thin at the old end, full blade now
d = v/taper
st = norm(sum(perlin(X/W, Y/H, 2, 24*2**i, 200+i)*.6**i for i in range(3)))      # long streaks along the swing
body = ss(1.0, .25, d+.45*(st-.5))*(.45+.55*st)
edge = np.exp(-((d-.035)/(.018+.028*u))**2)*ss(0, .25, u)
top = ss(0, .012, v)
save('T_FX_TrailMask', (body*top*ss(0, .3, u), edge*top, ss(.45, .9, st)))

# --- spike (one needle, the hit burst is made of many)
W, H = 128, 512; Y, X = np.mgrid[0:H*2, 0:W*2]; x, a = np.abs((X+.5)/W-1), 1-(Y+.5)/(H*2)      # x 0 = middle, a 0 = root, 1 = tip
prof = np.clip(a/.10, 0, 1)**.6*np.clip((.97-a)/.87, 0, 1)**.8                               # widest near the root, long thin tip
core = ss(1.0, .35, x/np.maximum(.17*prof, 1e-4))*ss(.97, .80, a)
body = ss(1.0, .25, x/np.maximum(.42*prof, 1e-4))
halo = np.clip(1-x/np.maximum(.97*prof**.6, 1e-4), 0, 1)**1.8*ss(0, .06, a)*ss(1, .85, a)
small = lambda q: np.asarray(Image.fromarray(np.clip(q, 0, 1).astype(np.float32)).resize((W, H), Image.LANCZOS))
save('T_FX_Spike', [small(q) for q in (core, body, halo)])
