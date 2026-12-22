"""Crafting material icons, painted with the tools in painted.py. Same use:
   python.exe crafting.py <out folder> <icon name> [preview sheet]      (Blender's Python, see painted.py)"""
from painted import *

# ---------------------------------------------------------------- shared tools
def wave(k, seed):
    """smooth random value around a circle (angle in), k bumps, seamless"""
    q = np.random.default_rng(seed).random(k)*2-1; q = np.append(q, q[0])
    def f(a): g = ((a+np.pi)/(2*np.pi) % 1)*k; i = np.clip(g.astype(int), 0, k-1); w = g-i; w = w*w*(3-2*w); return (q[i]*(1-w)+q[i+1]*w).astype(np.float32)
    return f
def grid(u0, u1, lu, lt):
    """sample grid dense enough for a surface about lu x lt big"""
    return np.meshgrid(np.linspace(u0, u1, max(int(lu*S*.85), 24), dtype=np.float32), np.linspace(0, 1, max(int(lt*S*.85), 24), dtype=np.float32), indexing="ij")
def spline(pts, n):
    p = np.asarray(pts, float); p = np.vstack([2*p[0]-p[1], p, 2*p[-1]-p[-2]]); x = np.linspace(0, len(p)-3-1e-6, n); i = x.astype(int); t = (x-i)[:, None]
    a, b, c, d = p[i], p[i+1], p[i+2], p[i+3]
    return .5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3)
def turned(P, ax, ang, at=(0, 0, 0)):
    c, s = np.cos(ang), np.sin(ang); x, y, z = P
    x, y, z = {"x": (x, y*c-z*s, y*s+z*c), "y": (x*c+z*s, y, z*c-x*s), "z": (x*c-y*s, x*s+y*c, z)}[ax]
    return x+at[0], y+at[1], z+at[2]
def tube(pts, rad, i, bump=lambda a, t: 0):
    """round stalk along 3D points; rad = list of radii along it"""
    c = spline(pts, 200); L = np.linalg.norm(np.diff(c, axis=0), axis=1).sum(); a, t = grid(-np.pi, np.pi, 6.3*max(rad), L)
    T = np.gradient(c, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True); B = np.cross(T, [.03, .05, 1.]); B /= np.linalg.norm(B, axis=1, keepdims=True); C = np.cross(B, T)
    s = np.linspace(0, 1, 200); f = lambda q: np.interp(t[0], s, q).astype(np.float32); R = np.interp(t, np.linspace(0, 1, len(rad)), rad)*(1+bump(a, t))
    return tuple(f(c[:, k])+R*(np.sin(a)*f(B[:, k])+np.cos(a)*f(C[:, k])) for k in range(3)), i, a, t, 0*a
def petal(az, L, W, e0, e1, cup, i, shape, ruffle=0, seed=0, ease=False):
    """one petal or leaf growing from the origin; e0..e1 = how steeply it rises (radians)"""
    u, t = grid(-1, 1, 2*W*1.3, L*(2 if ease else 1.2)); t = 1-(1-t)**2 if ease else t; e = e0+(e1-e0)*t; dt = np.gradient(t, axis=1)      # ease = more points at a blunt tip
    r, y = np.cumsum(np.cos(e)*dt, 1)*L, np.cumsum(np.sin(e)*dt, 1)*L; w = W*shape(t)
    d = cup*u*u*w+ruffle*t**2*wave(9, seed)(u*2.6+.6*t)+ruffle*.22*t**3*wave(26, seed+1)(u*2.8)
    r = r*(1+.05*wave(11, seed+2)(u*2.7)*(ruffle > 0)); x, z = r-np.sin(e)*d, u*w
    return turned((x, y+np.cos(e)*d, z), "y", az), i, u, t, d/max(W, .01)
def light(z, N, mask, shadow=.65, ao=.35):
    """soft key light from the top left, shadows that parts throw on each other, darker crevices"""
    zf = np.where(mask, z, z[mask].min()); sh = np.zeros((S, S), np.float32); dot = lambda *d: np.clip(N@unit(d), 0, 1)
    for s in (5, 10, 18, 30, 46): sh = np.maximum(sh, smooth(.012, .07, np.roll(zf, (int(s*px), int(s*.7*px)), (0, 1))-zf-s/512*.75))
    return .14+.80*dot(-.50, .66, .56)*(1-shadow*blur(sh, 3))+.12*dot(.75, -.1, .5)-ao*np.clip((blur(zf, 13)-zf)*5, 0, 1), dot(-.34, .52, .78)
def shade(c, v, dark="#2b1626"):
    q = smooth(-.10, .74, v)[..., None]; return (c*.40+hexc(dark)*.32)*(1-q)+c*q
def spline_field(roots, k, bump=None):
    """blends tapered limbs into one smooth body. roots=[(2D points, radii, depth)] -> height, along (0..1), limb nr, mask"""
    tot = np.zeros((S, S), np.float64); best = np.full((S, S), -9., np.float32); T = np.zeros((S, S), np.float32); I = np.zeros((S, S), int); mask = np.zeros((S, S), bool)
    for i, (pts, rad, z0) in enumerate(roots):
        n = 34*len(pts); c = spline(pts, n); R = np.interp(np.linspace(0, 1, n), np.linspace(0, 1, len(rad)), rad); m = max(rad)+.02
        x0, x1 = [int(np.clip((v+1)/2*S, 0, S)) for v in (c[:, 0].min()-m, c[:, 0].max()+m)]; y0, y1 = [int(np.clip((1-v)/2*S, 0, S)) for v in (c[:, 1].max()+m, c[:, 1].min()-m)]
        w = (slice(y0, y1), slice(x0, x1)); x, y = X[w], Y[w]; q = np.full(x.shape, 9., np.float32); t = np.zeros(x.shape, np.float32); r = t.copy()
        for j in range(n-1):
            d = c[j+1]-c[j]; s = np.clip(((x-c[j, 0])*d[0]+(y-c[j, 1])*d[1])/(d@d+1e-9), 0, 1); rr = R[j]+(R[j+1]-R[j])*s
            e = np.hypot(x-c[j, 0]-d[0]*s, y-c[j, 1]-d[1]*s)/rr; u = e < q; q[u] = e[u]; t[u] = ((j+s)/(n-1))[u]; r[u] = rr[u]
        ok = q < 1; h = z0+r*np.sqrt(np.clip(1-q*q, 0, 1))
        if bump: h = h+bump(i, t, q, x, y)*np.sqrt(np.clip(1-q*q, 0, 1))*r
        tot[w] += np.where(ok, np.exp(k*h.astype(np.float64)), 0); mask[w] |= ok; u = ok & (h > best[w])
        for g, v in ((best, h), (T, t), (I, i)): g[w] = np.where(u, v, g[w])
    return np.where(mask, np.log(np.maximum(tot, 1e-30))/k, 0).astype(np.float32), T, I, mask
def slope(h, mask, k=1):
    """normals of a height picture"""
    w = blur(mask.astype(np.float32), 1.2); h = np.where(mask, blur(h*mask, 1.2)/np.maximum(w, .05), 0); gy, gx = np.gradient(h, 2/S)
    N = np.stack([-gx*k, gy*k, np.ones_like(h)], -1); return (N/np.linalg.norm(N, axis=-1, keepdims=True)).astype(np.float32)
def done(path, img, z, ids, mask, ang, rng, line="#fff0d2", power=.8, soft=.26, alpha=1):
    """brush pass, thin light edge lines, save"""
    img = strokes(np.clip(img, 0, 1), ids, mask, rng, 900, (14, 30), (4, 10), soft, .045, ang)
    zf = np.where(mask, z, -9); st = np.maximum(abs(np.roll(zf, 1, 0)-zf), abs(np.roll(zf, 1, 1)-zf)) > .04
    e = np.clip(blur((st & mask).astype(np.float32), 1.3)*1.3*px*2.2+edges(ids, 1.3), 0, 1)*mask; n = noise(rng, 9)
    img += (hexc(line)-img)*(e*(.30+.60*smooth(-.6, .5, Y-X*.7))*(.25+.9*smooth(.36, .62, n))*power).clip(0, 1)[..., None]
    return finish(np.clip(img, 0, 1), mask, "#ffeccb", "#d9984a", path, alpha)

# ---------------------------------------------------------------- ginseng root
def ginseng(path):
    rng = np.random.default_rng(4); fit = lambda ls: [(np.asarray(p)*.95-(0, .005), [q*.95 for q in r], z) for p, r, z in ls]
    limbs = [([(.10, .60), (.07, .42), (.00, .20), (-.04, -.02), (-.10, -.24)], [.105, .175, .185, .160, .120], 0),        # taproot
             ([(-.09, -.16), (-.17, -.38), (-.12, -.58), (-.24, -.76), (-.36, -.86)], [.125, .100, .066, .036, .008], .02),  # main fork
             ([(.00, -.04), (.13, -.24), (.17, -.44), (.33, -.58), (.36, -.80)], [.105, .078, .054, .030, .006], -.02),
             ([(-.12, .10), (-.24, -.04), (-.30, -.20), (-.46, -.32), (-.62, -.34)], [.050, .034, .024, .013, .004], .03),    # thin side roots
             ([(.12, .30), (.26, .22), (.38, .24), (.50, .14), (.64, .12)], [.044, .029, .019, .011, .004], .02),
             ([(.10, .60), (.13, .69), (.08, .76), (.12, .83), (.09, .88)], [.062, .046, .054, .038, .043], .03)]            # neck with old stem scars
    limbs.append(([(-.05, -.18), (-.01, -.40), (.04, -.56), (-.02, -.74), (.05, -.90)], [.110, .084, .056, .030, .006], .05))     # middle fork
    for i, t0, side in ((1, .55, -1), (1, .72, 1), (1, .85, -1), (2, .50, 1), (2, .70, -1), (2, .86, 1), (3, .55, -1), (3, .75, 1), (4, .5, 1), (4, .75, -1), (0, .62, -1), (1, .35, -1), (3, .35, -1), (0, .50, 1), (2, .30, 1), (4, .35, 1), (6, .55, 1), (6, .75, -1), (0, .30, -1)):
        c = spline(limbs[i][0], 100); p = c[int(t0*99)]; d = c[min(int(t0*99)+4, 99)]-c[int(t0*99)-4]; d = d/np.linalg.norm(d); q = np.array([-d[1], d[0]])*side; L = rng.uniform(.11, .20)
        limbs.append(([p, p+(d*.4+q*.6)*L*.5, p+(d*.8+q*.5)*L+rng.normal(0, .02, 2), p+(d*1.3+q*.35)*L*1.3+rng.normal(0, .03, 2)], [.020, .012, .007, .003], .0))
    n5, n12, n40 = noise(rng, 5), noise(rng, 14, 3), noise(rng, 44, 3); rings = np.random.default_rng(2).random(4000)
    size = [1.3, 1.2, 1.2, .9, .9, .5, 1.2]+[.2]*30
    def crease(i, t, x, y, f): g = np.clip((t*size[i]+i*2.7+.030*np.sin(x*22+i)+.035*n5[yx(x, y)])*f, 0, 3998); return np.interp(g, np.arange(4000), rings)
    yx = lambda x, y: (np.clip(((1-y)/2*S).astype(int), 0, S-1), np.clip(((x+1)/2*S).astype(int), 0, S-1))
    h, T, I, mask = spline_field(fit(limbs), 55, lambda i, t, q, x, y: -.16*smooth(.66, .95, crease(i, t, x, y, 34))-.05*crease(i, t, x, y, 90))
    N = slope(h+.010*(n12-.5)+.004*(n40-.5), mask, .85); v, sp = light(h, N, mask)
    cr = np.zeros((S, S), np.float32)
    for i in range(7): m = (I == i) & mask; cr[m] = smooth(.66, .95, crease(i, T[m], X[m], Y[m], 34))
    c = ramp(n5*.6+n12*.4, [(.25, "#c08a4c"), (.45, "#d9ab6a"), (.6, "#e8c68a"), (.8, "#f3dcae")])
    c = c+(hexc("#8a5427")-c)*np.clip(cr*.50+(I == 5)*.35+(I > 6)*.12+smooth(.65, 1, T)*(I < 7)*(I > 0)*(I != 5)*.20, 0, .8)[..., None]
    img = shade(c, v+.12, "#3a1d14"); img += (hexc("#fff3d6")-img)*(smooth(.86, 1, sp)*.28)[..., None]
    return done(path, img, h, np.ones((S, S), int)*mask, mask, np.full((S, S), .2, np.float32), rng, power=.7)

# ---------------------------------------------------------------- leather
def leather(path):
    """a tanned hide with one leg folded over, showing the pale suede side"""
    rng = np.random.default_rng(6)
    P = [(-.12, .84), (.14, .82), (.23, .65), (.42, .62), (.66, .80), (.80, .66), (.63, .42), (.57, .14), (.58, -.16), (.68, -.42), (.88, -.64), (.72, -.82), (.46, -.66), (.24, -.61), (.09, -.80), (-.06, -.82),
         (-.16, -.63), (-.42, -.66), (-.66, -.86), (-.82, -.72), (-.67, -.44), (-.57, -.12), (-.59, .18), (-.65, .43), (-.84, .62), (-.70, .80), (-.42, .63), (-.24, .67)]
    P = np.array(P)*(.96, .98); a = np.radians(-10); P = P @ np.array([[np.cos(a), np.sin(a)], [-np.sin(a), np.cos(a)]])*.98
    Q = spline(np.vstack([P, P[:1]]), 200); wob = np.random.default_rng(1).normal(0, .006, Q.shape); wob = sum(np.roll(wob, k, 0) for k in range(-3, 4))/3; wob[-1] = wob[0]; Q = Q+wob
    f = 2; x, y = X[::f, ::f], Y[::f, ::f]; d = np.full(x.shape, 9., np.float32); ins = np.zeros(x.shape, bool)
    for p, q in zip(Q[:-1], Q[1:]):
        e = q-p; t = np.clip(((x-p[0])*e[0]+(y-p[1])*e[1])/(e@e+1e-9), 0, 1); d = np.minimum(d, np.hypot(x-p[0]-e[0]*t, y-p[1]-e[1]*t))
        if p[1] != q[1]: ins ^= ((p[1] > y) != (q[1] > y)) & (x < (q[0]-p[0])*(y-p[1])/(q[1]-p[1])+p[0])
    d = np.where(ins, d, -d).astype(np.float32); d = blur(np.repeat(np.repeat(d, f, 0), f, 1), 1.5)         # signed distance: inside > 0
    n = unit((.80, -.60)); off = .60; s = X*n[0]+Y*n[1]-off                                                  # fold line; s > 0 gets folded back
    rx, ry = X-2*s*n[0], Y-2*s*n[1]; iy, ix = np.clip(((1-ry)/2*S).astype(int), 0, S-1), np.clip(((rx+1)/2*S).astype(int), 0, S-1)
    flap = (d[iy, ix] > 0) & (s <= 0) & (abs(rx) < 1) & (abs(ry) < 1); body = (d > 0) & (s <= 0) & ~flap
    n3, n6, g1, g2 = noise(rng, 3, 3), noise(rng, 6, 3), noise(rng, 60, 2), noise(rng, 130, 1)
    df = d[iy, ix]; bulge = .075*np.sqrt(np.clip(1-((np.clip(-s, 0, .09)-.045)/.045)**2, 0, 1))
    h = .16*n3+.07*n6+.030*smooth(0, .05, d)+.05*smooth(.22, -.04, d)*(n6-.3)
    h = np.where(flap, h*.6+.13+.025*smooth(0, .04, df)+bulge*.5, h)
    side = np.zeros((S, S), bool)                                                                            # thickness of the hide
    for k in range(1, int(11*px)+1): side |= np.roll(body | flap, (k, k//3), (0, 1))
    side &= ~(body | flap); mask = body | flap | side; ids = np.where(flap, 2, np.where(body, 1, 3))*mask
    N = slope(np.where(side, 0, h)+(.0050*(g1-.5)+.0020*(g2-.5))*body, body | flap, 1.1); v, sp = light(np.where(side, -.05, h), N, mask, .75)
    c = ramp(n3*.5+n6*.5+.10*(g1-.5), [(.25, "#6b3214"), (.42, "#8a4620"), (.58, "#a65c2c"), (.78, "#c07a40")])
    c = c*(1-.28*smooth(.10, 0, d)*body)[..., None]                                                          # darker, worn rim
    c = np.where(flap[..., None], ramp(n6*.6+g1*.4, [(.3, "#b98a5a"), (.5, "#d3a874"), (.7, "#e4c292")]), c)
    img = shade(c, v+.14, "#2a1218"); img += (hexc("#ffd9a8")-img)*(smooth(.86, 1.0, sp)*.12*body)[..., None]
    img = np.where(side[..., None], ramp(g1*.5+.25+.2*(Y+.3), [(0, "#5a3018"), (.5, "#a87648"), (1, "#d9ac78")]), img)
    # a few creases and scars, as on a real hide
    for _ in range(9):
        p = rng.uniform(-.45, .45, 2); a = rng.uniform(0, 3.1); L = rng.uniform(.08, .22); u = (X-p[0])*np.cos(a)+(Y-p[1])*np.sin(a); w = -(X-p[0])*np.sin(a)+(Y-p[1])*np.cos(a)+.12*(n6-.5)
        img *= 1-(.30*np.exp(-(w/.005)**2)*smooth(L, L*.4, abs(u))*body)[..., None]
    return done(path, img, np.where(side, 0, h), ids, mask, np.full((S, S), .9, np.float32), rng, "#ffdcae", .75)

# ---------------------------------------------------------------- spirit essence
def spirit(path):
    """a wandering wisp: a soft core with strands of light curling up from it"""
    rng = np.random.default_rng(12); strands = [([(.0, -.50), (.0, -.38), (.0, -.28)], [.30, .37, .30], 0),
                                                    ([(.12, -.30), (.13, -.04), (.08, .16)], [.20, .24, .14], -.06)]      # fills the gap between strands
    for pts, rad in (([(-.26, -.42), (-.40, -.10), (-.22, .22), (-.30, .50), (-.12, .74)], [.12, .15, .13, .07, .006]),
                     ([(.24, -.44), (.40, -.16), (.30, .14), (.12, .40), (.22, .70), (.10, .93)], [.12, .16, .17, .13, .07, .005]),
                     ([(.02, -.30), (-.10, .02), (.04, .28), (-.04, .52), (.06, .70)], [.22, .20, .15, .08, .006]),
                     ([(.30, -.40), (.50, -.20), (.52, .06), (.42, .24), (.50, .40)], [.10, .09, .07, .04, .004]),
                     ([(-.28, -.46), (-.50, -.30), (-.56, -.06), (-.46, .10), (-.54, .28)], [.10, .09, .065, .035, .004]),
                     ([(.10, -.72), (-.14, -.78), (-.36, -.68), (-.50, -.52), (-.62, -.50)], [.07, .10, .09, .05, .004])): strands.append((pts, rad, rng.uniform(-.03, .06)))
    for x, y, r in ((-.33, .66, .030), (.36, .62, .038), (.30, .82, .018), (-.60, .44, .020)): strands.append(([(x, y-r*.5), (x+.01, y), (x+.03, y+r*2)], [r, r*.8, .003], 0))
    h, T, I, mask = spline_field(strands, 26); N = slope(h, mask, .8); nz = N[..., 2]
    w1, w2 = noise(rng, 4, 3)-.5, noise(rng, 9, 3)-.5; R = np.hypot(X+.02, (Y+.36)*1.05); an = np.arctan2(Y+.36, X+.02)
    core = np.exp(-(R/.30)**2); veil = np.sin(an*2-9*np.log(R+.10)+5*w1)*smooth(.62, .20, R)                 # slow swirl round the core
    flow = np.sin(X*15+7*np.sin(Y*3.2+1)+9*w1+4*w2)*smooth(-.30, .10, Y)                                     # strands drawn upward
    v = .10+.42*nz**1.6+.46*core+.13*veil+.12*flow+.16*w2-.12*smooth(.1, .95, Y)
    img = ramp(v, [(0, "#1c3f86"), (.18, "#2a6fb4"), (.36, "#3fa9cc"), (.54, "#7fdcd8"), (.72, "#c4f5e6"), (.88, "#f2fff6"), (1, "#ffffff")])
    img += (hexc("#8d7be0")-img)*(smooth(.75, .25, nz)*.45*smooth(-.2, .5, w1+X*.5+.2))[..., None]           # violet in the thin edges
    fade = np.clip(.52+.55*nz+.5*core, 0, 1)*(1-.35*smooth(.35, .95, Y))
    return done(path, img, h, mask.astype(int), mask, np.arctan2(-np.ones((S, S)), .35*np.cos(Y*3.2+1)).astype(np.float32), rng, "#e6fffa", .5, .22, blur(np.where(mask, fade, 0), 2)+.0)

# ---------------------------------------------------------------- dyes
def dye(stops, seed, dark):
    """a heap of ground pigment in a small wooden bowl"""
    def draw(path):
        rng = np.random.default_rng(seed); parts = []; a, t = grid(-np.pi, np.pi, 4.2, .9); sa, ca = np.sin(a), np.cos(a); wob = 1+.012*wave(6, seed)(a)
        q = t; r = np.interp(q, [0, .12, .16, .30, .55, .80, .93, .97, 1], [.0, .27, .29, .40, .54, .62, .645, .640, .60]); y = np.interp(q, [0, .12, .16, .30, .55, .80, .93, .97, 1], [-.40, -.40, -.38, -.33, -.20, -.03, .055, .075, .06])
        r, y = [np.apply_along_axis(lambda c: np.convolve(np.pad(c, 20, "edge"), np.ones(41)/41, "valid"), 0, k[0])[None]+0*a for k in (r, y)]
        parts.append(((r*wob*sa, y, r*wob*ca), 1, a, t, 0*a))
        a, t = grid(-np.pi, np.pi, 4.2, .8); sa, ca = np.sin(a), np.cos(a); r = .608*t; X3, Z3 = r*sa, r*ca; lump = 0*a; rg = np.random.default_rng(seed+5)
        for f, k in ((5, .020), (9, .012), (17, .007), (34, .0045), (60, .003)):
            for _ in range(5): d = rg.uniform(0, 6.3); lump = lump+k*.6*np.sin(f*(X3*np.cos(d)+Z3*np.sin(d))+rg.uniform(0, 6.3))
        y = .035+.36*(1-t**1.35)*(1+.10*wave(5, seed+1)(a)*t)+lump*smooth(1, .85, t)-.05*np.exp(-((X3-.16)**2+(Z3-.30)**2)/.012)
        parts.append(((X3+.02*(1-t), y, Z3), 2, X3, Z3, lump))
        for k in range(11):                                                                                 # crumbs that fell beside the bowl
            b, l = rng.uniform(-1.3, 1.3), rng.uniform(.42, .60); R = .007+.021*rng.random()**2; c = (l*np.sin(b)*1.05, -.40+R*.6, l*np.cos(b)*.9)
            a, t = grid(-np.pi, np.pi, .28, .14); f = np.pi*t; w = 1+.45*wave(6, seed+k)(a+2*t)
            parts.append(((c[0]+R*w*np.sin(f)*np.sin(a), c[1]+R*.8*np.cos(f), c[2]+R*w*np.sin(f)*np.cos(a)), 3, 0*a+c[0], t, 0*a))
        z, N, ids, A, B, H, ang = render3d(parts, (0, 30, -3), fit=1.72); mask = ids > 0; bowl = ids == 1
        n5, n12, n60, n120 = noise(rng, 5), noise(rng, 13), noise(rng, 70, 2), noise(rng, 150, 1)
        N = N+np.stack([(n60-.5)*.5+(n120-.5)*.35, (n12-.5)*.4, 0*X], -1)*(~bowl)[..., None]; N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-4)
        v, sp = light(z, N, mask)
        c = ramp(.5+(n12-.5)*.5+(n60-.5)*.5+(n120-.5)*.25+H*3, stops); img = shade(c, v+.10, dark); img += (np.clip(c*1.25+.12, 0, 1)-img)*(smooth(.70, 1, v)*.6)[..., None]
        grain = np.sin(B*95+5*wave(9, 3)(A)+7*(n5-.5))*.5+np.sin(B*230+9*(n5-.5))*.25                         # turned wood
        w = ramp(.5+.28*grain+.5*(n12-.5), [(0, "#4a2814"), (.35, "#6d3f20"), (.6, "#8f5a30"), (1, "#b98048")]); w = w*(1+.25*smooth(.86, .95, B))[..., None]
        dust = smooth(.80, .98, B+(n12-.5)*.28)*smooth(.42, .62, n60*.5+n12*.5)*.75; w = w+(c-w)*dust[..., None]    # pigment dusted over the rim
        wi = shade(w, v+.10, "#22121c"); wi += (hexc("#ffdcae")-wi)*(smooth(.90, 1, sp)*.30)[..., None]
        return done(path, np.where(bowl[..., None], wi, img), z, ids, mask, ang, rng, "#ffe6c4", .7, .16)
    return draw

# ---------------------------------------------------------------- flowers
def poppy(path):
    rng = np.random.default_rng(9); parts = []; at = (.10, .36, .10); tilt = lambda P: turned(turned(P, "x", np.radians(52)), "z", np.radians(9), at)
    fan = lambda t: np.clip(t, 0, 1)**.62*np.sqrt(np.clip(1-t**7, 0, 1))
    for k, (az, L, W, e0, e1, i) in enumerate(((.5, .62, .46, .15, .30, 20), (2.55, .60, .47, .15, .35, 21), (4.65, .60, .46, .15, .25, 22), (1.55, .52, .40, .45, .75, 23), (3.55, .53, .41, .45, .70, 24), (5.65, .50, .40, .45, .62, 25))):
        P, *r = petal(az, L, W, e0, e1, .35, i, fan, .070, 30+7*k, True); parts.append((tilt(P), *r))
    # seed pod and stamens
    a, t = grid(-np.pi, np.pi, .8, .3); f = t*2.2; parts.append((tilt((.088*np.sin(f)*np.sin(a), .10+.075*np.cos(f)+.006*np.cos(a*10)*smooth(.0, .5, t), .088*np.sin(f)*np.cos(a))), 3, a, t, 0*a))
    for k in range(64):
        b, l, hh = rng.uniform(0, 6.3), rng.uniform(.13, .22), rng.uniform(.09, .17); e = np.array([l*np.sin(b), hh, l*np.cos(b)])
        P, *r = tube([(.05*np.sin(b), .03, .05*np.cos(b)), e*(.6, .8, .6), e], [.0045, .0045, .0045], 4); parts.append((tilt(P), *r))
        P, *r = tube([e-(0, .004, 0), e+(.010*np.cos(b), .004, -.010*np.sin(b)), e+(.02*np.cos(b), .004, -.02*np.sin(b))], [.006, .013, .006], 5); parts.append((tilt(P), *r))
    hair = lambda a, t: .04*wave(9, 2)(a)
    parts.append(tube([(.08, .30, .0), (.05, .05, -.12), (-.04, -.35, -.10), (-.02, -.95, -.05)], [.026, .024, .027, .032], 6, hair))
    parts.append(tube([(-.035, -.42, -.09), (-.20, -.20, .0), (-.38, -.02, .02), (-.50, -.02, .04), (-.53, -.12, .05)], [.017, .015, .014, .014, .015], 6, hair))
    a, t = grid(-np.pi, np.pi, .55, .35); f = 3.14159*np.clip(t, .001, .999); parts.append((turned((.078*np.sin(f)**.85*np.sin(a)*(1+.05*np.cos(2*a)), .125*np.cos(f), .078*np.sin(f)**.85*np.cos(a)), "z", -.25, (-.54, -.23, .06)), 7, a, t, 0*a))
    # jagged leaves
    jag = lambda t: np.sin(3.14159*np.clip(t, .001, .999)**.8)**.8*(.50+.50*abs(np.sin(t*np.pi*5.5))**.7)+.03*(1-t)
    for flip, L, W, y0, rz, i in ((1, .62, .17, -.62, .50, 30), (-1, .56, .16, -.74, .42, 31)):
        P, *r = petal(0, L, W, .1, -.35, .25, i, jag); x, y, z = turned(turned(P, "x", 1.05), "z", rz); parts.append(((flip*x-.025, y+y0, z-.02), *r))
    z, N, ids, A, T, H, ang = render3d(parts, (0, 0, 0), fit=1.74); mask = ids > 0; pet, leaf = (ids >= 20) & (ids < 30), ids >= 30
    n5, n12, n40 = noise(rng, 5), noise(rng, 13), noise(rng, 45, 2); v, sp = light(z, N, mask)
    vein = wave(170, 4)(A*1.6+ids*.7)*.6+wave(70, 5)(A*1.6+ids)*.4
    c = ramp(T+.10*vein+(n5-.5)*.25, [(0, "#8e0f16"), (.35, "#bf1a1c"), (.65, "#dc3324"), (.95, "#f0593a")]); c = c*(1+.14*vein+.10*(n40-.5))[..., None]
    c = c+(hexc("#25101e")-c)*(smooth(.40, .26, T+.05*vein+.05*abs(A))*.92)[..., None]
    img = shade(c, v+.16, "#3d0a24"); img += (hexc("#ffb49a")-img)*(smooth(.80, 1.1, v)*.16*(.6+.5*vein))[..., None].clip(0, 1)
    g = ramp(.5+(n12-.5)*.8+.25*np.where(leaf, -abs(A), 0), [(.1, "#35571f"), (.4, "#517a2e"), (.7, "#7a9c45"), (1, "#a5bd66")])
    g = g+(hexc("#c3d48c")-g)*(leaf*np.exp(-(A/.07)**2)*.6)[..., None]; g = np.where((ids == 7)[..., None], g*(1-.25*(abs(np.sin(A*1.0)) < .05))[..., None], g)
    img = np.where(((ids == 6) | (ids == 7) | leaf)[..., None], shade(g, v+.14, "#14222c"), img)
    rays = np.cos(A*10)*.5+.5; img = np.where((ids == 3)[..., None], shade(ramp(.35+.5*rays*smooth(0, .3, T)-.3*(T > .75), [(0, "#4c5a2a"), (.5, "#8d9b4c"), (1, "#d6d492")]), v+.2), img)
    img = np.where((ids == 4)[..., None], shade(0*img+hexc("#3a2036"), v+.2), img); img = np.where((ids == 5)[..., None], shade(0*img+hexc("#5a4058"), v+.25), img)
    return done(path, img, z, ids, mask, ang, rng, "#ffe0cc", .7, .22)

def lotus(path):
    rng = np.random.default_rng(10); parts = []; tip = lambda t: 1.55*np.clip(t, 0, 1)**.55*np.clip(1-t, 0, 1)**.55*(1+.35*t)
    n = 20
    for ring, (cnt, L, W, e0, e1, cup) in enumerate(((9, .80, .150, .02, .42, .55), (9, .77, .150, .30, .72, .65), (8, .68, .135, .62, 1.05, .75), (7, .54, .110, .95, 1.32, .8))):
        for k in range(cnt):
            j = rng.normal(0, 1, 4); P, *r = petal((k+.5*(ring % 2))*2*np.pi/cnt+.05*j[0]+.17, L*(1+.04*j[1]), W*(1+.05*j[2]), e0+.05*j[3], e1+.06*j[1], cup, n, tip); n += 1; parts.append((P, *r))
    for k in range(70):                                                                                      # golden stamens
        b, l, hh = rng.uniform(0, 6.3), rng.uniform(.02, .19), rng.uniform(.26, .36); e = np.array([l*np.sin(b), hh-l*.3, l*np.cos(b)])
        parts.append(tube([(.5*e[0], .15, .5*e[2]), (.9*e[0], .21, .9*e[2]), e, e*(.86, 1.10, .86)], [.013, .013, .015, .006], 3))
    z, N, ids, A, T, H, ang = render3d(parts, (8, 40, -4), fit=1.76); mask = ids > 0; pet = ids >= 20; ring = np.digitize(ids, (29, 38, 46))
    n5, n12, n40 = noise(rng, 5), noise(rng, 13), noise(rng, 45, 2); v, sp = light(z, N, mask, .5, .30)
    vein = wave(60, 4)(A*1.4+ids*.9)*.6+wave(150, 5)(A*1.4+ids)*.4
    c = ramp(T*.95+.07*vein+(n5-.5)*.20+.05*(1-ring), [(0, "#f2efd8"), (.18, "#d9e0f2"), (.42, "#9fb0ee"), (.68, "#6a7ae0"), (.95, "#4a48bc")])
    c = c*(1+.10*vein+.06*(n40-.5))[..., None]; c = c+(hexc("#e9ecff")-c)*(np.exp(-(A/.05)**2)*.22*smooth(1, .6, T))[..., None]
    img = shade(c, v+.18, "#241a5c"); img += (hexc("#f4f2ff")-img)*(smooth(.74, 1.02, v)*.38)[..., None]
    y = shade(ramp(T+(n12-.5)*.3, [(0, "#a8641c"), (.4, "#e09a2a"), (.75, "#f8c94a"), (1, "#fff0a6")]), v+.22, "#5a2a1c")
    return done(path, np.where(pet[..., None], img, y), z, ids, mask, ang, rng, "#f1efff", .8, .20)

ICONS = {"GinsengRoot": ginseng, "Leather": leather, "SpiritEssence": spirit, "RedPoppy": poppy, "BlueLotus": lotus,
         "Dye_Red": dye([(0, "#6e0f1c"), (.35, "#a81c26"), (.65, "#cc3630"), (1, "#e8644e")], 21, "#24102c"),
         "Dye_Blue": dye([(0, "#141f5e"), (.35, "#24399a"), (.65, "#3a5cc4"), (1, "#6c92e6")], 22, "#150f34"),
         "Dye_Yellow": dye([(0, "#a8620c"), (.35, "#dc921a"), (.65, "#f3b92e"), (1, "#ffe077")], 23, "#7a3408")}
if __name__ == "__main__": main(ICONS)
