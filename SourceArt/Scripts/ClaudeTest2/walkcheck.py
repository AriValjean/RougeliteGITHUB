"""Walk test on a 0.5 m grid: which places can be reached on foot from the player start (slope <= 30 deg)."""
import numpy as np
from collections import deque
import layout as L
s = 0.5; lin = np.arange(-L.HALF, L.HALF + 1e-6, s); n = len(lin)
X, Y = np.meshgrid(lin, lin)
H = L.height(X, Y); P = L.sd_playable(X, Y) < -0.4
lim = s * np.tan(np.radians(30))
idx = lambda x, y: (int(round((y + L.HALF) / s)), int(round((x + L.HALF) / s)))
seen = np.zeros(H.shape, bool); q = deque([idx(-40, 0)]); seen[q[0]] = True
while q:
    j, i = q.popleft()
    for dj, di in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        a, b = j + dj, i + di
        if 0 <= a < n and 0 <= b < n and not seen[a, b] and P[a, b] and abs(H[a, b] - H[j, i]) <= lim:
            seen[a, b] = True; q.append((a, b))
for name, (x, y) in {"A top": (-18, -24), "B top": (20, -24), "stream at bridge": (8, 20.4), "stream west": (-5, 25),
                     "pool": (-12, 38), "pocket": (13, 33), "door A": (30.5, 2), "door B": (4, -30),
                     "portal A": (54, 8), "portal B": (30, -43), "terrace": (-38, 0)}.items():
    print("%-18s %s" % (name, "reached" if seen[idx(x, y)] else "NOT REACHED"))
print("playable cells reached: %.1f%%" % (100 * seen.sum() / P.sum()))
# drops: biggest height difference across 2 m inside the playable area
d = np.maximum(np.abs(H[4:, :] - H[:-4, :]).max(), np.abs(H[:, 4:] - H[:, :-4]).max())
print("largest rise within 2 m inside: %.2f m" % max(np.abs(H[4:, :] - H[:-4, :])[P[4:, :] & P[:-4, :]].max(),
                                                    np.abs(H[:, 4:] - H[:, :-4])[P[:, 4:] & P[:, :-4]].max()))
fl = P & (H > -1.0) & (H < 1.5)
gy, gx = np.gradient(H, s); sl = np.degrees(np.arctan(np.hypot(gx, gy)))
core = fl & (np.abs(X) ** 4 + np.abs(Y) ** 4 < 26 ** 4)
print("main floor slope: 95%% of it under %.1f deg" % np.percentile(sl[core & (sl < 30)], 95))
