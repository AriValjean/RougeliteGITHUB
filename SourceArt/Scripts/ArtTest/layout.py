"""Where everything stands in the art test scene (Blender meters: x forward along the path, y left).
write() saves Saved/ArtTest/layout.json in Unreal units for the editor build."""
import json, math, os
import numpy as np
import art_kit as K

R, C, T = "SM_Forest_Rock_", "SM_Forest_Cliff_", "SM_Forest_Tree_"
#   mesh, x, y, yaw, scale, sink
PLACE = [
    ("SM_Forest_GiantRibs_A", 5, .9, 4, 1.0, 0),
    # cliffs: both sides, then the far end left and right of the path
    (C + "A", -22, 27, 8, 1.15, .8), (C + "B", -8, 29, -6, 1.25, .8), (C + "A", 7, 28, -4, 1.3, 1), (C + "B", 21, 27, 6, 1.3, .8), (C + "A", 33, 23, -30, 1.35, 1),
    (C + "B", -26, -26, 172, 1.2, .8), (C + "A", -11, -28, 186, 1.1, .8), (C + "B", 5, -27, 178, 1.35, .8), (C + "A", 20, -28, 184, 1.35, 1), (C + "B", 33, -22, 212, 1.4, .8),
    (C + "A", 41, 14, -72, 1.3, 1), (C + "A", 42, -13, -104, 1.25, 1), (C + "B", -40, 17, 84, 1.3, .8), (C + "B", -41, -15, 98, 1.3, .8),
    # trees
    (T + "A", -9, 11.5, 40, 1.15, .1), (T + "B", -13.5, -8.5, 160, 1.1, .1), (T + "A", 17, -10.5, 250, 1.2, .1), (T + "B", 17.5, 10.5, 80, 1.25, .1), (T + "A", 25, 13.5, 10, 1.1, .1),
    (T + "B", 28, -10, 300, 1.2, .1), (T + "B", -20, 15, 200, 1.1, .1), (T + "A", -26, -14, 90, 1.15, .1), (T + "A", 1, 17, 130, 1.1, .1), (T + "B", 5, -16, 20, 1.3, .1), (T + "A", 35, 7.5, 210, 1.0, .1),
    (T + "B", -5, -18, 75, 1.1, .1), (T + "A", 11, 20, 300, 1.05, .1), (T + "B", -30, 8, 45, 1.2, .1),
    # rocks: big ones frame the path, small ones lie around them
    (R + "B", -15, 5.2, 20, 1.15, .25), (R + "C", -13.4, 4.2, 100, 1.0, .1), (R + "A", -7.5, -7.2, 200, 1.1, .25), (R + "C", -9.6, -6.0, 10, .9, .1), (R + "A", 16.5, 6.6, 60, 1.25, .3), (R + "C", 14.8, 5.6, 0, 1.0, .1),
    (R + "B", 21.5, -5.0, 310, 1.2, .3), (R + "A", 23, -7.4, 100, 1.0, .25), (R + "C", 19.8, -3.6, 220, .9, .1), (R + "B", 29.5, 4.5, 150, 1.3, .3), (R + "A", -23, -5.6, 330, 1.2, .3), (R + "C", -21, -4.6, 60, 1.1, .1),
    (R + "A", 0, 11.2, 280, 1.4, .3), (R + "B", 10, -12, 70, 1.3, .3), (R + "C", 7, -7.6, 140, 1.3, .1), (R + "C", -3.2, 6.9, 30, .8, .1), (R + "A", -16, 14, 15, 1.5, .3),
]


def items():
    for m, x, y, yaw, s, sink in PLACE:
        yield m, x, y, float(K.height(np.array([float(x)]), np.array([float(y)]))[0]) - sink * (2.6 if "Cliff" in m else 1), yaw, s


def write():
    out = [dict(mesh=m, x=x * 100, y=-y * 100, z=z * 100, yaw=-yaw, s=s) for m, x, y, z, yaw, s in items()]
    h = lambda x, y: float(K.height(np.array([float(x)]), np.array([float(y)]))[0])
    marks = {n: [x * 100, -y * 100, h(x, y) * 100] for n, x, y in (("start", -31, float(K.path_y(np.array([-31.]))[0])), ("char_a", -12, -.9), ("char_b", -12, 1.4), ("enemy", -9.6, .3), ("chest", -10.6, 2.9))}
    p = os.path.join(K.ROOT, "Saved", "ArtTest"); os.makedirs(p, exist_ok=True)
    json.dump(dict(place=out, marks=marks), open(os.path.join(p, "layout.json"), "w")); return len(out), marks
