"""Makes SM_FX_ChainLink.obj: one chain link for NS_Astral_Chain, 14.4 cm long along X, flat in XY, smooth. Run: python make_chain_link.py <output folder>
Low detail on purpose: up to 200 of them are on screen. Distance between links: 10.3 cm (PITCH in make_fx_chain.py)."""
import sys, math
L, R, r, ARC, SIDES = 3.6, 2.6, .98, 5, 6
P = [(L+math.cos(a)*R, math.sin(a)*R) for a in (-math.pi/2+math.pi*i/ARC for i in range(ARC+1))]
P += [(-x, -y) for x, y in P]
n = len(P); v, vn, vt, f = [], [], [], []
for i, (x, y) in enumerate(P):
    (x0, y0), (x1, y1) = P[i-1], P[(i+1) % n]; d = math.hypot(x1-x0, y1-y0); sx, sy = (y1-y0)/d, -(x1-x0)/d
    for q in range(SIDES):
        c, s = math.cos(2*math.pi*q/SIDES), math.sin(2*math.pi*q/SIDES)
        v.append((x+sx*c*r, y+sy*c*r, s*r)); vn.append((sx*c, sy*c, s))
for i in range(n+1):
    for q in range(SIDES+1): vt.append((i/n*4, q/SIDES))
for i in range(n):
    for q in range(SIDES):
        k = [(i, q), (i+1, q), (i+1, q+1), (i, q+1)]
        f.append('f '+' '.join('%d/%d/%d' % ((a % n)*SIDES+b % SIDES+1, a*(SIDES+1)+b+1, (a % n)*SIDES+b % SIDES+1) for a, b in k))
with open((sys.argv[1] if len(sys.argv) > 1 else '.')+'/SM_FX_ChainLink.obj', 'w') as h:
    h.write('\n'.join(['o SM_FX_ChainLink']+['v %.4f %.4f %.4f' % q for q in v]+['vt %.4f %.4f' % q for q in vt]+['vn %.4f %.4f %.4f' % q for q in vn]+f)+'\n')
print(len(f)*2, 'triangles')
