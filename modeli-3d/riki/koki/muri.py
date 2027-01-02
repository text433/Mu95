"""muri.py <Content> <out Content>: the stone walls of the houses of Lorencia (HouseWall01, 02, 04, House05).

The wall was one flat plane with a picture of stones.  Now every stone of that picture stands out of the
wall by itself, with worn edges and a dark joint round it, exactly where the picture has it, and the
boards under it are single boards.  The stones keep their own part of the picture: colours and the seams
between the pieces of a house stay the game's own.  jumts.py uses it for the round wall of House04.
"""
import os, sys
import numpy as np
from shapely.geometry import box
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import MAP, find
PX = 1 / 620.
# the stones of tile_wood01 (it is a wall of stone in spite of its name), in parts of 620; those at the edge of the picture go on in the next one
STONES = [(78, 0, 203, 78), (203, 0, 366, 78), (366, 0, 525, 78), (525, 0, 620, 82), (0, 0, 78, 141), (78, 80, 241, 387), (241, 81, 407, 267), (241, 267, 407, 385), (407, 82, 563, 265), (407, 265, 565, 576),
          (564, 82, 620, 267), (565, 267, 620, 514), (565, 514, 620, 620), (0, 141, 78, 388), (0, 388, 115, 620), (115, 390, 407, 576), (115, 576, 275, 620), (275, 576, 447, 620), (447, 576, 565, 620)]

# the two rough blocks of tile_01 and tile_03 (walls and gates of the graveyard); the lower one goes on over the side of the picture, so no stone is open at an edge
BLOCKS = [(4, 8, 612, 322), (302, 328, 912, 618)]


def convex(cell, S):
    """The cell in parts without inner corners (a window in the wall cuts some stones)."""
    if cell.geom_type == 'Polygon' and not cell.interiors and cell.convex_hull.area < cell.area * 1.005: return [cell]
    p = np.concatenate([np.array(r.coords) for c in getattr(cell, 'geoms', [cell]) if c.geom_type == 'Polygon' for r in (c.exterior, *c.interiors)] or [np.zeros((1, 2))]); out = []
    xs, ys = (sorted({round(float(v), 3) for v in p[:, a]}) for a in (0, 1)); eps = 1e-3
    for a, b in zip(xs, xs[1:]):
        part = cell.intersection(box(a - eps, ys[0] - 1, b + eps, ys[-1] + 1)) if b - a > 2 * eps else None
        if part is not None: out += [c for c in getattr(part, 'geoms', [part]) if c.geom_type == 'Polygon' and c.area > 1e-4]
    return out


def stones(roof, g, deep=3.4, joint=2.4, worn=1.5, table=STONES, dark=(.45, 388.5 * PX), flat=.55):
    """Every stone of the picture on the flat piece g, standing out by about `deep`."""
    S = g['shape']; u0, v0, u1, v1 = S.bounds; M, n = g['M'], g['n']; su, sv = np.linalg.norm(M[0]), np.linalg.norm(M[1]); count = 0
    for j in range(int(np.floor(v0)), int(np.ceil(v1))):
        for i in range(int(np.floor(u0)) - 1, int(np.ceil(u1))):
            for k, (x0, y0, x1, y1) in enumerate(table):
                edge = lambda a, b: joint if b not in (0, 620) or table is not STONES else 0        # no joint where the picture only ends
                cell = box(i + (x0 + edge(0, x0)) * PX, j + (y0 + edge(0, y0)) * PX, i + (x1 - edge(0, x1)) * PX, j + (y1 - edge(0, y1)) * PX).intersection(S)
                if cell.is_empty or cell.area < 1e-3: continue
                wrap = x0 == 0 or y0 == 0 or x1 == 620 or y1 == 620; seed = (i + 50) * 7919 + (j + 50) * 104729 + k; h = deep * (.8 if wrap else np.random.default_rng(seed).uniform(.55, 1.45)); less = worn * np.random.default_rng(seed + 1).uniform(.7, 1.3)
                for cell in convex(cell, S):
                    outer = np.array(cell.exterior.coords)[:-1]; on = lambda t: np.array([*t, 1]) @ M; c = outer.mean(0); inner = outer.copy()
                    for a in range(len(outer)):                # worn edges: the face of the stone is a little smaller, but not where the stone is cut by the end of the wall or of the picture
                        for axis, s, lo, hi in ((0, su, i + (x0 + edge(0, x0)) * PX, i + (x1 - edge(0, x1)) * PX), (1, sv, j + (y0 + edge(0, y0)) * PX, j + (y1 - edge(0, y1)) * PX)):
                            for at, way, real in ((lo, 1, (x0, y0)[axis] != 0), (hi, -1, (x1, y1)[axis] != 620)):
                                if real and abs(outer[a, axis] - at) < 1e-4: inner[a, axis] += way * less / s
                    top = np.array([on(t) for t in inner]) + n * h; low = np.array([on(t) for t in outer]); roof.face(top, [n] * len(top), inner, g['bone']); mid = low.mean(0)
                    for a in range(len(outer)):
                        b = (a + 1) % len(outer); out = np.cross(low[b] - low[a], n); out = out if out @ ((low[a] + low[b]) / 2 - mid) > 0 else -out
                        cut = np.abs(inner[[a, b]] - outer[[a, b]]).max() < 1e-6; back = [t + (c - t) / max(np.linalg.norm(c - t), 1e-6) * h * 4 / max(su, sv) if cut else t for t in outer[[b, a]]]       # the side where a stone is cut shows more stone, not a stretched line
                        roof.face(np.array([top[a], top[b], low[b], low[a]]), [detail.unit(detail.unit(out) + flat * n)] * 4, [inner[a], inner[b], *back], g['bone'])
                count += 1
    for k in g['faces']:                                    # the wall behind: all in the dark of a joint
        f = g['q'].f[k]; t = []
        for i in f[2]: g['q'].t.append(dark); t.append(len(g['q'].t) - 1)
        g['q'].f[k] = (f[0], f[1], tuple(t), *f[3:])
    return count


def wide(g):
    """Width and height of a flat piece in the space of the model."""
    b = g['shape'].bounds; return np.array([b[2] - b[0], b[3] - b[1]]) * [np.linalg.norm(g['M'][0]), np.linalg.norm(g['M'][1])]


def add(m, B):
    from jumts import Roof, groups
    rough = [g for n in ('tile_01', 'tile_03') for g in groups(m, B, n) if min(wide(g)) > 12]; done = sum(stones(Roof(g['q'], B), g, 2.6, 3., 2.4, BLOCKS, (.3, .532)) for g in rough)
    wall = [g for g in groups(m, B, 'tile_wood01') if min(wide(g)) > 24]        # not the narrow sides of windows
    return len(wall) + len(rough), done + sum(stones(Roof(g['q'], B), g) for g in wall)


def make(content, name):
    from jumts import Roof, groups, boards
    m = bmd.load(find(os.path.join(content, MAP), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]
    for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
    low = [g for g in groups(m, B, 'tile_wood02') if abs(g['n'][2]) < .3 and min(wide(g) / [np.linalg.norm(g['M'][0]), np.linalg.norm(g['M'][1])]) > .4]
    print(name, 'walls', add(m, B), 'boards', [boards(Roof(g['q'], B), g) for g in low]); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('HouseWall01', 'HouseWall02', 'HouseWall04', 'House05', 'StoneWall01', 'StoneWall02', 'StoneWall03', 'StoneWall05', 'StoneWall06'):
        m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
