"""Paints item icons in the "digital painting" style: soft brushed facets, thin light edges, bright rim, colored glow.
   Run with Blender's Python (it has numpy):
   "C:/Program Files/Blender Foundation/Blender 5.2/5.2/python/bin/python.exe" painted.py <out folder> <icon name> [preview sheet]
   How: carve a real 3D chunk (planes + scooped fractures) -> light it -> repaint it with brush strokes -> edges, rim, glow."""
import numpy as np, zlib, struct, sys, os
S = int(os.environ.get("ICON_SIZE", 1536)); OUT = 512  # painted large, saved small (ICON_SIZE=1024 for quick drafts)
AURA = False                                          # bright rim + colored glow around every icon (off: user, 2026-12-22)
Y, X = np.mgrid[0:S, 0:S].astype(np.float32); X = (X+.5)/S*2-1; Y = 1-(Y+.5)/S*2    # -1..1, y up
px = S/1024                                           # sizes below are written for a 1024 canvas
hexc = lambda h: np.array([int(h[i:i+2], 16) for i in (1, 3, 5)], np.float32)/255
unit = lambda v: np.asarray(v, np.float32)/np.linalg.norm(v)
smooth = lambda a, b, x: (lambda t: t*t*(3-2*t))(np.clip((x-a)/(b-a), 0, 1))

def blur(a, s):
    s *= px; r = max(1, int(s*3)); k = np.exp(-.5*(np.arange(-r, r+1)/s)**2)
    n = S+2*r; f = np.fft.rfft(np.roll(np.pad(k/k.sum(), (0, n-len(k))), -r))
    def ax(b, i):
        w = [(0, 0)]*b.ndim; w[i] = (r, r); b = np.fft.rfft(np.pad(b, w), axis=i)
        b = np.fft.irfft(b*f.reshape([-1 if j == i else 1 for j in range(b.ndim)]), n, axis=i)
        return np.take(b, range(r, r+S), i).astype(np.float32)
    return ax(ax(a, 0), 1)
def noise(rng, cells, octaves=4):
    out = 0
    for o in range(octaves):
        c = cells*2**o; g = rng.random((c+2, c+2)).astype(np.float32)
        u, v = (X+1)/2*c, (Y+1)/2*c; i, j = u.astype(int), v.astype(int); a, b = u-i, v-j; a, b = a*a*(3-2*a), b*b*(3-2*b)
        out = out+((g[j, i]*(1-a)+g[j, i+1]*a)*(1-b)+(g[j+1, i]*(1-a)+g[j+1, i+1]*a)*b)/2**o
    return out/(2-2**(1-octaves))
def ramp(t, stops):
    p = [s[0] for s in stops]; c = np.array([hexc(s[1]) for s in stops])
    return np.stack([np.interp(t, p, c[:, i]) for i in range(3)], -1).astype(np.float32)
def carve(planes, scoops):
    """front surface of a solid: z, normal, facet id, mask. planes=(normal, distance), scoops=(center, radius)"""
    z = np.full((S, S), 9., np.float32); back = -z; ids = np.zeros((S, S), int); N = np.zeros((S, S, 3), np.float32); ok = np.ones((S, S), bool)
    for i, (n, d) in enumerate(planes):
        n = unit(n); h = d-n[0]*X-n[1]*Y
        if abs(n[2]) < 1e-3: ok &= h > 0; continue
        h = h/n[2]
        if n[2] > 0: m = h < z; z[m] = h[m]; ids[m] = i; N[m] = n
        else: back = np.maximum(back, h)
    for i, (c, r) in enumerate(scoops):
        q = r*r-(X-c[0])**2-(Y-c[1])**2; h = np.sqrt(np.maximum(q, 0)); m = (q > 0) & (z < c[2]+h) & (z > c[2]-h)
        z = np.where(m, c[2]-h, z); ids[m] = 100+i
        N[m] = (np.stack([c[0]-X, c[1]-Y, h], -1)/r)[m]
    return z, N, ids, ok & (z > back)
def strokes(img, ids, mask, rng, n, L, W, alpha, jitter, angle):
    """repaint img with bristly brush strokes; a stroke never leaves the facet it starts in"""
    src = blur(img*mask[..., None], 3)/np.maximum(blur(mask.astype(np.float32), 3), .05)[..., None]; out = img.copy()
    ys, xs = np.nonzero(mask)
    for k in rng.integers(0, len(ys), n):
        cy, cx = ys[k], xs[k]; l, w = rng.uniform(*L)*px, rng.uniform(*W)*px; a = (angle[cy, cx] if isinstance(angle, np.ndarray) else angle(ids[cy, cx]))+rng.normal(0, .22); r = int(l+w)+1
        y0, y1, x0, x1 = max(cy-r, 0), min(cy+r, S), max(cx-r, 0), min(cx+r, S); yy, xx = np.mgrid[y0:y1, x0:x1]; dx, dy = xx-cx, yy-cy
        u = dx*np.cos(a)+dy*np.sin(a); v = -dx*np.sin(a)+dy*np.cos(a)+(u/l)**2*w*rng.uniform(-.8, .8)
        br = rng.uniform(.45, 1, 14)[np.clip(((v/w+1)*7).astype(int), 0, 13)]
        m = smooth(1, .72, np.abs(v)/w)*smooth(1, .55, np.abs(u)/l)*br*(ids[y0:y1, x0:x1] == ids[cy, cx])*mask[y0:y1, x0:x1]*alpha
        c = src[cy, cx]*(1+rng.normal(0, jitter))+rng.normal(0, jitter*.10, 3)
        out[y0:y1, x0:x1] += (c-out[y0:y1, x0:x1])*m[..., None]
    return np.clip(out, 0, 1)
def edges(ids, w):
    e = np.zeros((S, S), np.float32)
    for ax in (0, 1): e = np.maximum(e, (np.roll(ids, 1, ax) != ids).astype(np.float32))
    return np.clip(blur(e, w)*w*px*2.2, 0, 1)
def finish(img, mask, rim, glow, path, alpha=1):
    m = blur(mask.astype(np.float32), 1); a = m*alpha; rgb = img*a[..., None]
    if AURA:
        inner = blur(mask.astype(np.float32), 5)
        img = img+(hexc(glow)-img)*(smooth(1, .5, blur(mask.astype(np.float32), 13))*.55*m)[..., None]      # light bleeding in from the rim
        img = img+(hexc(rim)-img)*(smooth(.86, .66, inner)*m)[..., None]
        outer = np.clip(smooth(.02, .30, blur(mask.astype(np.float32), 5)), 0, 1)                             # rim also sits just outside
        g = np.clip(blur(mask.astype(np.float32), 11)*.85+blur(mask.astype(np.float32), 30)*.55, 0, 1)*.80
        a = g; rgb = np.broadcast_to(hexc(glow), img.shape)*a[..., None]
        for c, k in ((np.broadcast_to(hexc(rim), img.shape), outer), (img, m)): rgb = rgb*(1-k[..., None])+c*k[..., None]; a = a*(1-k)+k
    f = S//OUT; rgb = rgb.reshape(OUT, f, OUT, f, 3).mean((1, 3)); a = a.reshape(OUT, f, OUT, f).mean((1, 3))
    full = np.concatenate([rgb/np.maximum(a, 1e-4)[..., None], a[..., None]], -1); full[a < .004] = 0
    save(path+".png", full); return full
def save(path, im):
    im = (np.clip(im, 0, 1)*255+.5).astype(np.uint8); h, w, c = im.shape
    ch = lambda t, d: struct.pack(">I", len(d))+t+d+struct.pack(">I", zlib.crc32(t+d))
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n"+ch(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6 if c == 4 else 2, 0, 0, 0))
        + ch(b"IDAT", zlib.compress(b"".join(b"\0"+r.tobytes() for r in im), 9))+ch(b"IEND", b""))

def render3d(parts, turn, two_sided=(), fit=1.66):
    """draws 3D grids of points: parts=[((x, y, z), id, a, b, h)], turn=(yaw, pitch, roll) in degrees.
    Returns per pixel: depth, normal, id (+10 for the back of two_sided parts), a, b, h, brush direction"""
    yaw, pit, rol = np.radians(turn); cy, sy, cp, sp, cr, sr = np.cos(yaw), np.sin(yaw), np.cos(pit), np.sin(pit), np.cos(rol), np.sin(rol)
    M = np.array([[cr, -sr, 0], [sr, cr, 0], [0, 0, 1]]) @ np.array([[1, 0, 0], [0, cp, -sp], [0, sp, cp]]) @ np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]])
    pts = np.concatenate([(np.stack([c[::9, ::9] for c in P], -1) @ M.T).reshape(-1, 3) for P, *_ in parts])
    lo, hi = pts[:, :2].min(0), pts[:, :2].max(0); k = fit/max(hi-lo); mid = (lo+hi)/2
    out = [np.full(S*S, -9, np.float32), np.zeros((S*S, 3), np.float32), np.zeros(S*S, int)]+[np.zeros(S*S, np.float32) for _ in range(4)]
    for P, i, a, b, h in parts:
        P = (np.stack(P, -1) @ M.T).astype(np.float32); N = np.cross(np.gradient(P, axis=0), np.gradient(P, axis=1))
        N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-12); D = np.gradient(P, axis=1); D = np.arctan2(-D[..., 1], D[..., 0])
        f = N[..., 2] < 0; N[f] *= -1; I = np.where(f, i+10, i) if i in two_sided else np.full(f.shape, i)
        ix = np.round(((P[..., 0]-mid[0])*k+1)/2*S).astype(int); iy = np.round((1-(P[..., 1]-mid[1])*k)/2*S).astype(int)
        idx = (np.clip(iy, 0, S-1)*S+np.clip(ix, 0, S-1)).ravel(); d = P[..., 2].ravel()
        near = np.nonzero(d > out[0][idx])[0]; near = near[np.argsort(d[near])]
        for g, v in zip(out, (P[..., 2], N, I, a, b, h, D)): g[idx[near]] = np.broadcast_to(v, f.shape+v.shape[2:]).reshape((-1,)+v.shape[2:])[near]
    return [g.reshape((S, S)+g.shape[1:]) for g in out]

# ---------------------------------------------------------------- obsidian ore
def obsidian(path):
    global X, Y
    rng = np.random.default_rng(11); X0, Y0 = X, Y
    w1, w2 = noise(rng, 5, 3)-.5, noise(rng, 5, 3)-.5; X, Y = X0+w1*.075, Y0+w2*.075      # hand-drawn wobble, no ruler lines
    planes = [((-.42, .30, .85), .47), ((.34, .36, .87), .50), ((-.20, -.30, .93), .44), ((.30, -.26, .92), .46), ((-.06, .10, .99), .475), ((-.84, .06, .54), .56),
              ((.84, .02, .54), .57), ((-.58, -.58, .58), .60), ((.42, -.72, .55), .62), ((-.50, .74, .44), .62), ((.52, .74, .42), .64),
              # silhouette: a tall broken shard
              ((-.80, .60, 0), .655), ((.60, .80, 0), .740), ((.95, .32, 0), .640), ((.93, -.37, 0), .655), ((.42, -.91, 0), .765),
              ((-.40, -.92, 0), .760), ((-.90, -.44, 0), .665), ((-.99, .10, 0), .640), ((0, 0, -1), .04)]
    # shell-shaped chips: the way volcanic glass really breaks. The last ones bite through the outline
    scoops = [((.74, .20, .60), .56), ((-.66, -.56, .52), .50), ((.40, -.86, .46), .40),
              ((.66, .56, .10), .22), ((-.84, .16, .12), .24), ((-.12, -1.0, .10), .27), ((9, 9, 0), .22), ((.86, -.34, .06), .22)]
    hit = {100: (.92, .20), 101: (-.86, -.70), 102: (.50, -1.0), 103: (.74, .66), 104: (-.94, .18), 105: (-.12, -1.1), 106: (-.46, .90), 107: (.96, -.36)}
    z, N, ids, mask = carve(planes, scoops)
    # ripples running out from where each chip was struck
    rip = np.zeros((S, S), np.float32); wob = noise(rng, 6, 3)
    for i, h in hit.items():
        d = np.hypot(X-h[0], Y-h[1])+.06*wob; k = ids == i
        rip[k] = (np.sin(d*52+2.5*np.sin(d*8))*smooth(1.1, .25, d))[k]
        N[k] += (np.stack([X-h[0], Y-h[1], 0*X], -1)/np.maximum(d, .05)[..., None]*rip[..., None]*.05)[k]
    N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-4)
    # each facet fades from a light side to a dark side, like a painter would block it in
    fade = np.zeros((S, S), np.float32)
    for i in np.unique(ids[mask]):
        k = (ids == i) & mask; a = rng.uniform(1.6, 2.9) if i % 2 else rng.uniform(.2, 1.2); q = X[k]*np.cos(a)+Y[k]*np.sin(a)
        lo, hi = np.percentile(q, (3, 97)); fade[k] = (q-lo)/max(hi-lo, 1e-3)-.5
    n1, n2 = noise(rng, 4), noise(rng, 9)
    key = np.clip(N@unit((-.62, .66, .42)), 0, 1); bounce = np.clip(N@unit((.75, -.60, .25)), 0, 1)
    v = .05+.66*key**1.9+fade*(.18+.44*key)+(n1-.5)*.32
    img = ramp(v, [(0, "#06040d"), (.14, "#0f0920"), (.30, "#1f1145"), (.48, "#3f2489"), (.66, "#6d47cc"), (.84, "#a585f5"), (1.02, "#e6dbff")])
    img += hexc("#b03cc8")*(bounce**2.0*.80*(.35+n2)*(.6-fade*.8))[..., None].clip(0, 1)
    img += hexc("#2b62d8")*(np.clip(N@unit((-.85, -.25, .45)), 0, 1)**5*.42*(.6+fade))[..., None].clip(0, 1)
    # depth inside the glass: drifting violet smoke
    smoke = smooth(.50, .72, noise(rng, 4, 5))*smooth(.60, .1, np.hypot(X-.05, Y+.15))
    img += hexc("#7a35e0")*(smoke*.40)[..., None]
    ang = lambda i: (i*2.399) % 3.14
    img = strokes(img, ids, mask, rng, 700, (40, 80), (22, 40), .45, .10, ang)
    img = strokes(img, ids, mask, rng, 1500, (18, 40), (9, 18), .40, .08, ang)
    # chipped edges: thin, light, uneven
    e = edges(ids, 1.6)*mask; soft = edges(ids, 8)*mask; lit = .30+.70*smooth(-.6, .5, Y-X*.7)
    img += hexc("#7d4cf0")*(soft*.34*lit)[..., None]
    img += (hexc("#eee4ff")-img)*(e*lit*(.25+1.3*smooth(.36, .62, n2))).clip(0, 1)[..., None]
    # a few specks caught in the glass, in loose clusters
    for cx, cy, c in ((.10, -.18, 11), (-.30, -.42, 7), (.36, .22, 6)):
        for _ in range(c):
            x, y, r = rng.normal(cx, .09), rng.normal(cy, .09), .0025+.007*rng.random()**3; d = np.hypot(X-x, Y-y)
            img += hexc("#d9b8ff")*((smooth(r, r*.5, d)*.75+np.exp(-(d/(r*3))**2)*.22)*mask)[..., None]
    X, Y = X0, Y0
    return finish(np.clip(img, 0, 1), mask, "#d9bcff", "#8f3df2", path)

# ------------------------------------------------------------------------ silk
def silk(path):
    """a roll of silk with its loose end flowing out: one 3D sheet, seen from the upper left"""
    rng = np.random.default_rng(5); R, W, yc = .29, 1.18, .42; n = int(S*1.5)
    surf = []; add = lambda *q: surf.append(q)
    u, t = np.meshgrid(np.linspace(-.5, .5, n, dtype=np.float32), np.linspace(0, 1, n, dtype=np.float32), indexing="ij")
    # loose end: leaves the BACK of the roll, falls behind it, then sweeps forward underneath
    b = [(1-t)**3, 3*t*(1-t)**2, 3*t*t*(1-t), t**3]; k = lambda *c: sum(x*y for x, y in zip(b, c))
    f = 2*np.pi*(2.7*u+.30*np.sin(2.6*t+.4)+.10*np.sin(7*u)); amp = .080*smooth(0, .55, t)*(1-.75*smooth(.36, .5, abs(u)))
    h = np.sin(f)+.28*np.sin(2*f+1.1)+.18*np.sin(3.3*f+2+2*t)
    y, z = k(0, -.62, -.88, -.92), k(-R, -R-.02, -R+.22, R+.52+0*t)
    ty, tz = np.gradient(y, axis=1), np.gradient(z, axis=1); q = np.hypot(ty, tz)
    x = u*W*(1-.10*np.sin(np.pi*t)+.20*t*t)+.17*np.sin(2.7*t)*t
    add((x, yc+y+amp*h*tz/q, z-amp*h*ty/q+.05*t*np.sin(5*u+1)), 3, u, t, h)
    # the roll itself, slightly uneven, and its wound end
    a = t*2*np.pi; rr = R+.006*np.sin(9*u+2*np.sin(a))+.004*np.sin(23*u+a*2)
    add((u*W, yc+rr*np.sin(a), rr*np.cos(a)), 1, u, t, 0*u)
    for side in (-.5, .5):
        rad = (u+.5)*R; add((0*u+side*W, yc+rad*np.sin(a), rad*np.cos(a)), 2, rad/R, t, 0*u)
    z, N, ids, a, b, h, ang = render3d(surf, (-30, 30, 7), two_sided=(3,)); mask = ids > 0
    # light: soft key from the top left; silk shows a wide glow plus a tight bright sheen on every fold
    n1, n2 = noise(rng, 4), noise(rng, 9); dot = lambda *d: np.clip(N@unit(d), 0, 1)
    tail, roll, cap, back = ids == 3, ids == 1, ids == 2, ids == 13
    v = .24+.50*dot(-.50, .70, .50)**1.4+.42*dot(-.34, .52, .78)**14+(n1-.5)*.14
    front = (roll | cap).astype(np.float32); d = int(38*px)                                  # shadow the roll throws on the cloth behind it
    shade = np.clip(blur(np.roll(front, (d, d//3), (0, 1)), 15)*1.3, 0, 1)
    v += tail*(.085*h*smooth(0, .4, b)-.50*shade); v -= back*(.20+.3*shade)                 # deep folds, shadow under the roll, underside
    v -= roll*.30*smooth(.95, .55, dot(-.34, .52, .78))                                     # keeps the sheen a clear band on the roll
    turns = np.sin((a*7.5-b)*2*np.pi)
    v = np.where(cap, .34+.10*turns+.20*(Y-X*.3)-.30*smooth(.16, .10, a), v)
    img = ramp(v, [(0, "#6f7798"), (.16, "#a2aac8"), (.32, "#c6cbe0"), (.48, "#dcdfee"), (.64, "#ebecf6"), (.80, "#f9f8fc"), (1.0, "#ffffff")])
    img += hexc("#8fb0ff")*(dot(.80, -.25, .45)**3*.10)[..., None]                          # cool light from the right
    img += hexc("#ffd9a8")*(dot(-.2, -.85, .45)**3*.10)[..., None]                          # warm light from the ground
    # woven gold border near the hem
    trim = (tail | back)*smooth(.845, .850, b)*smooth(.945, .940, b)
    gold = ramp(v+.06, [(0, "#7a4a22"), (.25, "#b87a2c"), (.45, "#e0a43c"), (.65, "#f8c659"), (.85, "#fff0a8"), (1.0, "#fffbe6")])
    img += (gold-img)*trim[..., None]
    reg = ids*2+(trim > .5)
    img = strokes(np.clip(img, 0, 1), reg, mask, rng, 700, (24, 44), (8, 15), .22, .035, ang)
    img = strokes(img, reg, mask, rng, 900, (14, 28), (5, 9), .20, .035, ang)
    # thin light edges: outlines of parts, folds in front of folds, borders of the gold band
    zf = np.where(mask, z, -9); step = np.maximum(abs(np.roll(zf, 1, 0)-zf), abs(np.roll(zf, 1, 1)-zf)) > .035
    e = np.clip(blur((step & mask).astype(np.float32), 1.5)*1.5*px*2.2+edges(ids, 1.5), 0, 1)*mask; lit = .45+.55*smooth(-.6, .5, Y-X*.7)
    img += (hexc("#ffffff")-img)*(e*lit*(.35+.9*smooth(.36, .62, n2))).clip(0, 1)[..., None]
    img += (hexc("#8a3a2c")-img)*(edges(trim > .5, 1.2)*mask*.75)[..., None]
    return finish(np.clip(img, 0, 1), mask, "#ffffff", "#9dbcf5", path)

# --------------------------------------------------------- psychedelic mushroom
def mushroom(path):
    """a natural Psilocybe cubensis: caramel cap, dark gills, slim pale stem with a torn ring and blue bruising"""
    rng = np.random.default_rng(8); parts = []
    def wave(k, seed):                                   # smooth random value around the circle (k bumps), seamless
        q = np.random.default_rng(seed).random(k)*2-1; q = np.append(q, q[0])
        def f(a): g = (a+np.pi)/(2*np.pi)*k; i = np.clip(g.astype(int), 0, k-1); w = g-i; w = w*w*(3-2*w); return (q[i]*(1-w)+q[i+1]*w).astype(np.float32)
        return f
    a, t = np.meshgrid(np.linspace(-np.pi, np.pi, int(S*2.8), dtype=np.float32), np.linspace(0, 1, S, dtype=np.float32), indexing="ij"); sa, ca, o = np.sin(a), np.cos(a), 0*a
    big, mid, tiny = wave(7, 1)(a), wave(17, 2)(a), wave(60, 3)(a)
    wr, wy = 1+.045*big+.016*mid+.006*tiny, .030*wave(6, 4)(a)+.012*mid                                 # uneven, slightly nibbled rim
    f = t*np.radians(104); lump = 1+.030*np.sin(2*a+3*t)*t+.02*wave(9, 5)(a)*t
    lean = lambda x, y: y+.13*x                                                                         # the cap sits a little crooked
    rr = .56*np.sin(f)**.95*(1+(wr-1)*t**3)*lump; yy = .33*np.cos(f)+.055*np.exp(-(t/.20)**2)+wy*t**4
    parts.append(((rr*sa, lean(rr*sa, yy), rr*ca), 1, a, t, o))
    R1, Y1 = .56*np.sin(np.radians(104))**.95*wr*(1+.030*np.sin(2*a+3)+.02*wave(9, 5)(a)), .33*np.cos(np.radians(104))+wy
    g = np.sin(a*64+2.2*wave(40, 6)(a)); r2 = R1+(.05-R1)*t; y2 = Y1+(.12-Y1)*np.sin(t*np.pi/2)**.8*.9+.007*g*smooth(0, .15, t)
    parts.append(((r2*sa, lean(r2*sa, y2), r2*ca), 2, a, t, g))
    L = 1.18; bend = lambda q: (.13*np.sin(q*2.9)-.05*q*q, .03*np.sin(q*4))                              # long stem with a lazy curve
    def tube(q, rad, y, i, h):
        bx, bz = bend(q); parts.append(((bx+rad*sa, y, bz+rad*ca), i, a, q, h))
    q = 1-(1-t)**1.25; end = np.clip((1-q)/.07, 0, 1); fib = wave(46, 7)(a)
    tube(q, (.066+.012*np.sin(q*7)*q+.040*smooth(.60, .95, q))*(1+.035*fib+.05*wave(5, 8)(a+q*1.5))*np.sqrt(end*(2-end)), .08-L*q, 3, fib)
    q = .27+(.085+.035*wave(8, 9)(a)+.012*tiny)*t                                                       # torn ring, hanging close to the stem
    tube(q, .064+.075*t**.8*(1+.30*wave(9, 10)(a)), .08-L*q, 4, wave(30, 11)(a))
    z, N, ids, A, T, H, ang = render3d(parts, (0, -11, -4), fit=1.70); mask = ids > 0; cap, gill, stem, ring = (ids == i for i in (1, 2, 3, 4))
    n1, n2, n3 = noise(rng, 4), noise(rng, 9), noise(rng, 26, 3); dot = lambda *d: np.clip(N@unit(d), 0, 1)
    v = .08+.72*dot(-.50, .66, .56)**1.1+(n1-.5)*.16
    def shade(c, v, dark="#2b1626"):                     # natural light: color sinks into a warm dark, no neon
        q = smooth(-.10, .72, v)[..., None]; return (c*.42+hexc(dark)*.30)*(1-q)+c*q
    # cap: dark caramel middle, golden body, pale buff margin, faint fibers and mottling
    fibre = wave(150, 12)(A)*.5+wave(61, 13)(A)*.5; k = np.clip(T+(n1-.5)*.22+fibre*.035, 0, 1)
    c = ramp(k, [(0, "#8a4312"), (.20, "#a85c1c"), (.45, "#c98434"), (.70, "#dda857"), (.88, "#ecca8c"), (1, "#f5e3bd")])
    c *= (1+.16*(n3-.5)+.10*(n2-.5)+.05*fibre*smooth(.3, .9, T))[..., None]
    img = shade(c, v+.12); img += (hexc("#fff3d8")-img)*(smooth(.80, 1.0, dot(-.34, .56, .75))*(.30+.25*n2))[..., None]      # satin sheen, soft
    # gills: purple-brown from the spores, thin uneven blades
    gv = .42+.24*H-.22*smooth(.35, 1, T)+.16*smooth(.12, 0, T)+(n2-.5)*.25-.12*smooth(-.1, .5, X)
    img = np.where(gill[..., None], ramp(gv, [(0, "#1f1520"), (.25, "#3f2c38"), (.5, "#6d5254"), (.75, "#a08478"), (1, "#cdb59c")]), img)
    # stem and ring
    c = np.broadcast_to(hexc("#f3e8d2"), img.shape)*(1+.10*H*stem+.10*(n3-.5))[..., None]
    c = c+(hexc("#c9a66e")-c)*(np.clip(smooth(.80, 1.0, T)*.75+(n1-.5)*.35, 0, 1)*stem)[..., None]            # earthy foot
    spores = np.clip(smooth(.22, .55, n2+.10*H)*.90, 0, 1); c = c+(hexc("#4a3144")-c)*(ring*spores)[..., None]
    # blue bruising: blotchy, soaked into the flesh, strongest on the lower stem and under the ring
    m = noise(rng, 8, 5); where = np.zeros((S, S), np.float32)
    for a0, t0, wa, wt, o_ in ((.45, .78, .75, .120, 1), (-.45, .64, .45, .070, .9), (.60, .50, .55, .085, 1), (-.50, .90, .60, .050, .8), (-.20, .42, .45, .045, .9)):
        where = np.maximum(where, o_*np.exp(-((A-a0)/wa)**2-((T-t0)/wt)**2))
    grain = wave(90, 14)(A+.25*np.sin(T*9))*.5+(n3-.5)*1.1                                            # soaks along the fibers
    br = np.clip(smooth(.30, 1.25, where*.85+(m-.5)*1.3+.18*grain+.18)*1.05, 0, .85)*smooth(.04, .55, where)*stem+smooth(.60, .74, m)*.40*ring
    nick = np.exp(-(((A+.62)/.30)**2+((T-.98)/.10)**2))+.8*np.exp(-(((A-.85)/.20)**2+((T-1)/.07)**2)); br = br+smooth(.25, 1.0, nick*(.35+1.2*m))*.75*cap
    blue = ramp(br, [(0, "#9cc3bd"), (.45, "#4f97a6"), (.8, "#2a6688"), (1, "#1f4a70")])
    c = c+(blue-c)*(np.clip(br*1.25, 0, .92))[..., None]
    img = np.where((stem | ring)[..., None], shade(c, v+.16, "#2a2440"), img)
    img = np.where((cap & (br > 0))[..., None], img+(shade(blue, v+.2)-img)*np.clip(br, 0, .8)[..., None], img)
    # shadows the cap and ring throw on the stem
    for who, d, o_ in ((cap | gill, 40, .62), (ring, 16, .45)): img *= 1-(o_*np.clip(blur(np.roll((who).astype(np.float32), int(d*px), 0), 12)*1.2, 0, 1)*(stem | (ring & (d > 20))))[..., None]
    reg = ids; img = strokes(np.clip(img, 0, 1), reg, mask & ~gill, rng, 900, (16, 34), (5, 11), .28, .05, ang)
    e = edges(ids, 1.3)*mask; lt = .30+.60*smooth(-.6, .5, Y-X*.7); un = .25+.9*smooth(.36, .62, n2)
    img += (hexc("#fff0d2")-img)*(e*lt*un*.85).clip(0, 1)[..., None]
    return finish(np.clip(img, 0, 1), mask, "#ffeccb", "#d9984a", path)

ICONS = {"ObsidianOre": obsidian, "Silk": silk, "PsychedelicMushroom": mushroom}
def main(ICONS):                                       # <script> <out folder> <icon name> [preview sheet.png]
    out, name = sys.argv[1:3]; os.makedirs(out, exist_ok=True)
    im = ICONS[name](os.path.join(out, "T_Icon_"+name))
    if len(sys.argv) > 3:                              # preview sheet: dark, grey, and real UI sizes
        sh = np.zeros((OUT, OUT*2+160, 3), np.float32)+hexc("#1e2838"); sh[:, OUT:OUT*2] = hexc("#d2d2d2")
        def put(i, y, x): h = i.shape[0]; sh[y:y+h, x:x+h] = sh[y:y+h, x:x+h]*(1-i[..., 3:])+i[..., :3]*i[..., 3:]
        def small(f): p = im.copy(); p[..., :3] *= p[..., 3:]; p = p.reshape(OUT//f, f, OUT//f, f, 4).mean((1, 3)); p[..., :3] /= np.maximum(p[..., 3:], 1e-4); return p
        put(im, 0, 0); put(im, 0, OUT); put(small(4), 40, OUT*2+16); put(small(8), 210, OUT*2+48); put(small(16), 320, OUT*2+64); save(sys.argv[3], sh)
if __name__ == "__main__": main(ICONS)
