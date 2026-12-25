"""Makes the three small 3D shapes of the hit effects as .obj files (cm). Run: python make_fx_meshes.py <output folder>
SM_FX_Spike  crystal needle along +X, 100 cm long, root at 0. V = 0 at the root, 1 at the tip
SM_FX_Ring   shockwave ring, 100 cm across, flat along X (X points through the hole). V = 0 inner edge, 1 outer edge
SM_FX_Shard  small uneven crystal chip, about 10 cm. V is always 1
Every face has its own flat normal, so the facets catch the light like the weapon crystals."""
import sys, math, random
import numpy as np
out = sys.argv[1] if len(sys.argv) > 1 else '.'
def write(name, faces, center=None):
    """faces: lists of (point, uv). Normals point away from the middle line / center."""
    v, t, n, f = [], [], [], []
    for face in faces:
        p = [np.array(q[0], float) for q in face]; nor = np.cross(p[1]-p[0], p[2]-p[0])
        if np.linalg.norm(nor) < 1e-9: continue
        nor /= np.linalg.norm(nor); mid = sum(p)/len(p); away = mid-(center(mid) if center else 0)
        if nor@away < 0: face = face[::-1]; nor = -nor
        n.append(nor); ids = []
        for q, uv in face: v.append(q); t.append(uv); ids.append(len(v))
        f.append('f '+' '.join(f'{i}/{i}/{len(n)}' for i in ids))
    with open(f'{out}/{name}.obj', 'w') as h:
        h.write('\n'.join([f'o {name}']+['v %.4f %.4f %.4f' % tuple(q) for q in v]+['vt %.4f %.4f' % tuple(q) for q in t]+['vn %.4f %.4f %.4f' % tuple(q) for q in n]+f)+'\n')
    print(name, len(f), 'faces')
# --- needle: 5 sides, thickest near the root, a slight twist
S = 5; prof = [(0, 0), (.13, 5), (.45, 3.2), (1, 0)]
ring = lambda k, i: (prof[k][0]*100, prof[k][1]*math.cos(2*math.pi*i/S+k*.25), prof[k][1]*math.sin(2*math.pi*i/S+k*.25))
faces = []
for k in range(3):
    for i in range(S):
        a, b, c, d = [(ring(kk, ii), (ii/S, prof[kk][0])) for kk, ii in ((k, i), (k+1, i), (k+1, i+1), (k, i+1))]
        faces += [[a, b, c]] if k == 0 else ([[a, b, d]] if k == 2 else [[a, b, c], [a, c, d]])
write('SM_FX_Spike', faces, lambda m: np.array([m[0], 0, 0]))
# --- shockwave ring: thin blade at the outer edge, soft slope inside
N = 48; cs = [(41, 0, 0), (47.5, 1.3, .6), (50, 0, 1), (47.5, -1.3, .6)]
pt = lambda i, j: ((cs[j%4][1], cs[j%4][0]*math.cos(2*math.pi*i/N), cs[j%4][0]*math.sin(2*math.pi*i/N)), (i/N*4, cs[j%4][2]))
faces = [[pt(i, j), pt(i+1, j), pt(i+1, j+1), pt(i, j+1)] for i in range(N) for j in range(4)]
write('SM_FX_Ring', faces, lambda m: np.array([0, m[1], m[2]])/max(math.hypot(m[1], m[2]), 1e-6)*45)
# --- chip: stretched, uneven double pyramid
random.seed(4); belt = [(random.uniform(-1.2, 1.2), 2.6*random.uniform(.6, 1.2)*math.cos(a), 2.6*random.uniform(.6, 1.2)*math.sin(a)) for a in (0, 1.3, 2.4, 3.9, 5.1)]
tips = [(6.5, .6, .3), (-4, -.5, .4)]
write('SM_FX_Shard', [[(t, (.5, 1)), (belt[i], (.5, 1)), (belt[(i+1) % 5], (.5, 1))] for t in tips for i in range(5)])
