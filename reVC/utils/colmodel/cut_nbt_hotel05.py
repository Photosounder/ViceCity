# Cut the open rooftop level of nbt_hotel05 (North Beach hotel) into its collision model
# usage: cut_nbt_hotel05.py <nbeachbt.col> <nbt_hotel05.dff> <out.col>
# The visual model has an open top floor between the roof (z 79.821) and the canopy underside
# (z 88.699) with 6 square pillars; the original collision is one prism up to z 90.432 that fills it.
# This splits the 13 tower walls at both levels (new corners on the original wall edges), adds the
# floor and the canopy underside with the lid's triangulation, and adds the pillars as prisms.
# Every step asserts the shape it expects, so it stops if the input differs. Example of a recipe for
# other models: see README.md.
import sys, os, copy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import colfmt, meshes, geom

if len(sys.argv) != 4:
    raise SystemExit('usage: cut_nbt_hotel05.py <nbeachbt.col> <nbt_hotel05.dff> <out.col>')
col_path, dff_path, out_path = sys.argv[1:4]

def game_normal(P, a, b, c):
    # Same as ColTrianglePlane_Set: (c-a) x (b-a)
    return geom.game_normal(np.array(P[a]), P[b], P[c])

orig = meshes.load_col(col_path, 'nbt_hotel05')
m = copy.deepcopy(orig)
g, clump = meshes.pick_geometry(dff_path)

# Visual levels of the open rooftop floor: roof slab top and canopy underside
zs = sorted(set(v[2] for v in g.verts if v[2] > 70))
assert len(zs) == 4, zs
Z_FLOOR, Z_CEIL = zs[1], zs[2]
assert abs(Z_FLOOR - 79.821) < 0.01 and abs(Z_CEIL - 88.699) < 0.01
print('floor z %.6f ceiling z %.6f' % (Z_FLOOR, Z_CEIL))

# The collision tower: 13 top vertices at its lid height and their bottom partners
P = [tuple(v) for v in m.verts]
ztop = max(v[2] for v in P)
tops = [i for i, v in enumerate(P) if abs(v[2] - ztop) < 1e-4]
assert len(tops) == 13, len(tops)
walls = []
lid = []
for j, (a, b, c, s) in enumerate(m.tris):
    ids = (a, b, c)
    nt = sum(1 for i in ids if i in tops)
    if nt == 3:
        lid.append(j)
    elif nt > 0:
        walls.append(j)
assert len(walls) == 26 and len(lid) == 11, (len(walls), len(lid))
# Pair each top corner with the bottom corner of its wall edge (the nearest one it shares an edge with)
linked = {t: set() for t in tops}
for j in walls:
    a, b, c, s = m.tris[j]
    for x in (a, b, c):
        for y in (a, b, c):
            if x in tops and y not in tops:
                linked[x].add(y)
    # The walls must be vertical planes
    assert abs(game_normal(P, a, b, c)[2]) < 1e-3
bottom_of = {}
for t in tops:
    cand = sorted(linked[t], key=lambda i: np.hypot(P[i][0] - P[t][0], P[i][1] - P[t][1]))
    d0 = np.hypot(P[cand[0]][0] - P[t][0], P[cand[0]][1] - P[t][1])
    d1 = np.hypot(P[cand[1]][0] - P[t][0], P[cand[1]][1] - P[t][1]) if len(cand) > 1 else 99.0
    assert d0 < 1.5 and d1 > 10, (t, d0, d1)
    bottom_of[t] = cand[0]
    if d0 > 1e-3:
        print('corner %d leans %.3f m from bottom corner %d' % (t, d0, cand[0]))
assert len(set(bottom_of.values())) == 13
zbot = set(round(P[i][2], 4) for i in bottom_of.values())
assert len(zbot) == 1 and min(zbot) < Z_FLOOR, zbot
print('tower lid z %.4f bottom z %s' % (ztop, zbot))

# New vertices at the floor and the canopy underside, on each tower corner edge
def on_edge(t, z):
    b = bottom_of[t]
    u = (z - P[b][2]) / (P[t][2] - P[b][2])
    return tuple(P[b][k] + (P[t][k] - P[b][k]) * u for k in range(2)) + (z,)
F = {}; C = {}
for t in tops:
    F[t] = len(m.verts); m.verts.append(on_edge(t, Z_FLOOR))
for t in tops:
    C[t] = len(m.verts); m.verts.append(on_edge(t, Z_CEIL))
P = [tuple(v) for v in m.verts]
# The interpolated corners stay within a few cm of the visual roof outline
vis_floor = set((v[0], v[1]) for v in g.verts if abs(v[2] - Z_FLOOR) < 1e-4)
for t in tops:
    for nv in (F[t], C[t]):
        d = min(np.hypot(P[nv][0] - q[0], P[nv][1] - q[1]) for q in vis_floor)
        assert d < 0.2, d
        if d > 1e-3:
            print('new corner %d is %.3f m from the visual outline' % (nv, d))

# Split each wall triangle: the lower part stops at the floor, the upper part starts at the canopy
upper = []
for j in walls:
    a, b, c, s = m.tris[j]
    lo = tuple(F[i] if i in tops else i for i in (a, b, c))
    inv = {v: k for k, v in bottom_of.items()}
    hi = tuple(C[inv[i]] if i in inv else i for i in (a, b, c))
    n0 = game_normal(P, a, b, c)
    assert np.allclose(game_normal(P, *lo), n0, atol=1e-4) and np.allclose(game_normal(P, *hi), n0, atol=1e-4)
    m.tris[j] = (lo[0], lo[1], lo[2], s)
    upper.append((hi[0], hi[1], hi[2], colfmt.Surf(*s.tup())))
m.tris += upper

# Floor of the open level (faces up like the lid) and the canopy underside (faces down)
floor = []; ceil = []
for j in lid:
    a, b, c, s = m.tris[j]
    assert game_normal(P, a, b, c)[2] > 0.999
    floor.append((F[a], F[b], F[c], colfmt.Surf(*s.tup())))
    ceil.append((C[a], C[c], C[b], colfmt.Surf(*s.tup())))
for a, b, c, s in floor:
    assert game_normal(P, a, b, c)[2] > 0.999
for a, b, c, s in ceil:
    assert game_normal(P, a, b, c)[2] < -0.999
m.tris += floor + ceil

# Pillars: the visual corner points of the open level that are not on the tower outline
outline = [(P[t][0], P[t][1]) for t in tops]
pts = sorted(set((v[0], v[1]) for v in g.verts if abs(v[2] - Z_FLOOR) < 1e-4))
pts = [p for p in pts if min(np.hypot(p[0] - q[0], p[1] - q[1]) for q in outline) > 0.01]
assert len(pts) == 24, len(pts)
# The pillar tops must sit right under the canopy, at the same corners
ptop = set((v[0], v[1]) for v in g.verts if abs(v[2] - Z_CEIL) < 1e-4)
assert all(p in ptop for p in pts)
clusters = []
for p in pts:
    for cl in clusters:
        if np.hypot(p[0] - cl[0][0], p[1] - cl[0][1]) < 5.0:
            cl.append(p); break
    else:
        clusters.append([p])
assert len(clusters) == 6 and all(len(cl) == 4 for cl in clusters), [len(cl) for cl in clusters]
pillars = []
surf0 = m.tris[walls[0]][3].tup()
for cl in clusters:
    cx = sum(p[0] for p in cl) / 4; cy = sum(p[1] for p in cl) / 4
    cl.sort(key=lambda p: np.arctan2(p[1] - cy, p[0] - cx))
    base = len(m.verts)
    for p in cl:
        m.verts.append((p[0], p[1], Z_FLOOR))
    for p in cl:
        m.verts.append((p[0], p[1], Z_CEIL))
    P = [tuple(v) for v in m.verts]
    sides = [np.hypot(cl[(k + 1) % 4][0] - cl[k][0], cl[(k + 1) % 4][1] - cl[k][1]) for k in range(4)]
    for k in range(4):
        b0, b1 = base + k, base + (k + 1) % 4
        t0, t1 = b0 + 4, b1 + 4
        mid = np.array([(cl[k][0] + cl[(k + 1) % 4][0]) / 2 - cx, (cl[k][1] + cl[(k + 1) % 4][1]) / 2 - cy, 0])
        for tri in ((b0, b1, t1), (b0, t1, t0)):
            a, b, c = tri
            if np.dot(game_normal(P, a, b, c), mid) < 0:
                b, c = c, b
            assert np.dot(game_normal(P, a, b, c), mid) > 0
            m.tris.append((a, b, c, colfmt.Surf(*surf0)))
    pillars.append(((cx, cy), sides))
for (cx, cy), sides in pillars:
    print('pillar at (%8.3f %8.3f) sides %s' % (cx, cy, ' '.join('%.3f' % s for s in sides)))

# Bounds stay the original ones since every new vertex lies inside them
for v in m.verts[len(orig.verts):]:
    assert all(orig.bmin[k] <= v[k] <= orig.bmax[k] for k in range(3)), v
    d = np.linalg.norm(np.array(v) - orig.center)
    assert d <= orig.radius, d

rec = colfmt.pack_record(m)
open(out_path, 'wb').write(rec)
print('wrote', out_path, len(rec), 'bytes; verts %d -> %d, tris %d -> %d' % (len(orig.verts), len(m.verts), len(orig.tris), len(m.tris)))
