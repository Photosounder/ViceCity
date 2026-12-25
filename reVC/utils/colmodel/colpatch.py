# Rebuild part of a collision model from its visual model
# usage: colpatch.py <file.col> <model.dff> <out.col> [--model NAME] --above Z [--below Z2] [--box x0,y0,x1,y1]...
#                    [--mode rebuild|add] [--gap M] [--far-area A2] [--min-area A] [--surface N]
#   file.col   archive (with --model) or a one-record override file holding the current collision
#   --above    model-space height of the cut; --below optionally limits the rebuilt slab to Z..Z2
#   --box      model-space xy rectangle(s) the change is limited to (triangle centroids); default everywhere
#   rebuild    (default) drop the collision inside the slab, clipping triangles that cross its faces,
#              and put the visual triangles of the slab in its place
#   add        keep the collision and add the visual surfaces of the slab that are farther than --gap
#              (default 1.0 m) from it (boxes and spheres count): for missing parts only. A triangle partly near
#              the collision is added whole when most of it, or more than --far-area (default 2 m2), is far
#   --surface  surface material for the new triangles; default: copied from the nearest original triangle
# The new triangles face outward (game normal (c-a)x(b-a), from the visual front faces), spheres and
# boxes inside the slab are dropped or cut, and the bounds grow to contain everything.
import sys, os, argparse, copy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import colfmt, meshes, geom

def clip_poly(poly, z, keep_above):
    """Sutherland-Hodgman clip of a 3D polygon against the plane at height z"""
    out = []
    n = len(poly)
    for i in range(n):
        a, b = poly[i], poly[(i + 1) % n]
        ina = a[2] >= z if keep_above else a[2] <= z
        inb = b[2] >= z if keep_above else b[2] <= z
        if ina:
            out.append(a)
        if ina != inb:
            t = (z - a[2]) / (b[2] - a[2])
            out.append(a + (b - a) * t)
    return out

def in_slab_parts(tri, z0, z1):
    """Splits a triangle into the polygons inside the slab z0..z1 and outside it"""
    inside = [list(tri)]
    inside = [clip_poly(p, z0, True) for p in inside]
    if z1 is not None:
        inside = [clip_poly(p, z1, False) for p in inside]
    outside = [clip_poly(list(tri), z0, False)]
    if z1 is not None:
        outside.append(clip_poly(list(tri), z1, True))
    return [p for p in inside if len(p) >= 3], [p for p in outside if len(p) >= 3]

def fan(poly):
    return [(poly[0], poly[i], poly[i + 1]) for i in range(1, len(poly) - 1)]

def tri_area(a, b, c):
    return 0.5 * np.linalg.norm(np.cross(b - a, c - a))

class VertexPool:
    """Collision vertices with welding of new ones on a 1 mm grid"""
    def __init__(self, verts):
        self.verts = [tuple(v) for v in verts]
        self.index = {}
    def add(self, p):
        k = tuple(np.round(np.asarray(p, float) * 1000).astype(np.int64).tolist())
        if k not in self.index:
            self.index[k] = len(self.verts)
            self.verts.append(tuple(float(x) for x in p))
        return self.index[k]

def far_fraction(q, C, gap):
    """Share of triangle q farther than gap from the surfaces C"""
    L = max(np.linalg.norm(q[1] - q[0]), np.linalg.norm(q[2] - q[1]), np.linalg.norm(q[0] - q[2]))
    S = geom.sample_tri(q[0], q[1], q[2], max(gap / 2, L / 60))
    return float(np.mean(geom.min_dist(S, C[:, 0], C[:, 1], C[:, 2], maxdist=gap * 2) > gap))

def patch(orig, vis, mats, above, below=None, boxes=(), mode='rebuild', gap=1.0, far_area=2.0, min_area=0.001, surface=None, log=print):
    """A copy of the ColModel orig with the slab above..below rebuilt from (or completed with) the visual triangles vis"""
    m = copy.deepcopy(orig)
    z0, z1 = above, below

    def in_box(p):
        return not boxes or any(b[0] <= p[0] <= b[2] and b[1] <= p[1] <= b[3] for b in boxes)

    def touches_slab(zs):
        return max(zs) > z0 and (z1 is None or min(zs) < z1)

    P = np.array(orig.verts, float).reshape(-1, 3)
    otris = [(np.array([P[t[0]], P[t[1]], P[t[2]]]), t[3]) for t in orig.tris]
    ocent = np.array([t.mean(0) for t, s in otris]) if otris else np.zeros((0, 3))
    pool = VertexPool(orig.verts)
    new_tris = []
    removed = clipped = 0

    # Existing triangles: keep, or keep only their part outside the slab
    for (t, s), tri in zip(otris, orig.tris):
        if mode == 'add' or not in_box(t.mean(0)) or not touches_slab(t[:, 2]):
            new_tris.append(tri)
            continue
        ins, outs = in_slab_parts(t, z0, z1)
        if not outs:
            removed += 1
            continue
        clipped += 1
        for poly in outs:
            for q in fan(poly):
                if tri_area(*q) > 1e-6:
                    new_tris.append((pool.add(q[0]), pool.add(q[1]), pool.add(q[2]), colfmt.Surf(*s.tup())))

    # Spheres and boxes inside the slab
    if mode == 'rebuild':
        sp = []
        for r, c, s in m.spheres:
            if in_box(c) and c[2] - r >= z0 and (z1 is None or c[2] + r <= z1):
                continue
            sp.append((r, c, s))
        bx = []
        for mn, mx, s in m.boxes:
            cen = [(mn[k] + mx[k]) / 2 for k in range(3)]
            if in_box(cen) and touches_slab((mn[2], mx[2])):
                if mn[2] < z0:
                    bx.append((mn, (mx[0], mx[1], z0), s))
                if z1 is not None and mx[2] > z1:
                    bx.append(((mn[0], mn[1], z1), mx, s))
                continue
            bx.append((mn, mx, s))
        log('spheres %d -> %d, boxes %d -> %d' % (len(m.spheres), len(sp), len(m.boxes), len(bx)))
        m.spheres, m.boxes = sp, bx

    # Visual triangles of the slab
    cand = []
    for i in range(len(vis)):
        t = vis[i]
        if not in_box(t.mean(0)) or not touches_slab(t[:, 2]):
            continue
        ins, outs = in_slab_parts(t, z0, z1)
        for poly in ins:
            for q in fan(poly):
                if tri_area(*q) >= min_area:
                    cand.append((np.array(q), mats[i]))
    C = meshes.col_surfaces(orig)
    if mode == 'add' and cand and len(C):
        # Only what is far from the existing collision; a partly covered triangle is kept whole when most of it
        # or more than far_area of it is uncovered (the overlap with the old collision does no harm)
        keep = []
        for q, mt in cand:
            f = far_fraction(q, C, gap)
            if f > 0.5 or f * tri_area(*q) >= far_area:
                keep.append((q, mt))
        log('add mode: %d of %d slab triangles are farther than %.2f m from the collision' % (len(keep), len(cand), gap))
        cand = keep

    added = 0
    for q, mt in cand:
        if surface is not None:
            s = colfmt.Surf(surface, 0, 0, 0)
        elif len(ocent):
            s = otris[int(np.argmin(((ocent - q.mean(0)) ** 2).sum(1)))][1]
            s = colfmt.Surf(*s.tup())
        else:
            s = colfmt.Surf(0, 0, 0, 0)
        # Visual front faces are (b-a)x(c-a), the game's collision normal is (c-a)x(b-a)
        ia, ib, ic = pool.add(q[0]), pool.add(q[2]), pool.add(q[1])
        if len({ia, ib, ic}) == 3:
            new_tris.append((ia, ib, ic, s))
            added += 1

    # Drop vertices nothing uses any more
    used = sorted(set(i for t in new_tris for i in t[:3]))
    remap = {o: n for n, o in enumerate(used)}
    m.verts = [pool.verts[i] for i in used]
    m.tris = [(remap[t[0]], remap[t[1]], remap[t[2]], t[3]) for t in new_tris]
    assert len(m.verts) < 32768 and len(m.tris) < 32768, 'counts are int16 in the game'

    # Bounds: grow the original ones to contain everything
    pts = [np.array(v) for v in m.verts]
    for r, c, s in m.spheres:
        pts += [np.array(c) - r, np.array(c) + r]
    for mn, mx, s in m.boxes:
        pts += [np.array(mn), np.array(mx)]
    if pts:
        A = np.array(pts)
        # Points within 1 mm of the original box don't make it grow
        omin, omax = np.array(orig.bmin), np.array(orig.bmax)
        bmin = np.where(A.min(0) < omin - 1e-3, A.min(0), omin); bmax = np.where(A.max(0) > omax + 1e-3, A.max(0), omax)
        if np.any(bmin < omin) or np.any(bmax > omax):
            m.bmin, m.bmax = tuple(float(x) for x in bmin), tuple(float(x) for x in bmax)
        c = np.array(m.center)
        far = max(np.linalg.norm(A - c, axis=1).max(), 0)
        if far > m.radius + 1e-3:
            c = (np.array(m.bmin) + np.array(m.bmax)) / 2
            m.center = tuple(float(x) for x in c)
            m.radius = float(np.linalg.norm(A - c, axis=1).max() + 0.01)
    return m, dict(removed=removed, clipped=clipped, added=added)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('col'); ap.add_argument('dff'); ap.add_argument('out')
    ap.add_argument('--model')
    ap.add_argument('--above', type=float, required=True)
    ap.add_argument('--below', type=float)
    ap.add_argument('--box', action='append', default=[])
    ap.add_argument('--mode', choices=('rebuild', 'add'), default='rebuild')
    ap.add_argument('--gap', type=float, default=1.0)
    ap.add_argument('--far-area', type=float, default=2.0)
    ap.add_argument('--min-area', type=float, default=0.001)
    ap.add_argument('--surface', type=int)
    a = ap.parse_args()

    orig = meshes.load_col(a.col, a.model)
    vis, mats = meshes.load_visual(a.dff)
    boxes = [tuple(float(x) for x in b.split(',')) for b in a.box]
    m, st = patch(orig, vis, mats, a.above, a.below, boxes, a.mode, a.gap, a.far_area, a.min_area, a.surface)
    rec = colfmt.pack_record(m)
    open(a.out, 'wb').write(rec)
    print('%s: removed %d triangles, clipped %d, added %d from the visual; verts %d -> %d, tris %d -> %d; %d bytes' % (
        a.out, st['removed'], st['clipped'], st['added'], len(orig.verts), len(m.verts), len(orig.tris), len(m.tris), len(rec)))
    if (m.bmin, m.bmax, m.radius, m.center) != (orig.bmin, orig.bmax, orig.radius, orig.center):
        print('bounds changed: box (%.2f %.2f %.2f)..(%.2f %.2f %.2f) sphere r %.2f at (%.2f %.2f %.2f)' % (*m.bmin, *m.bmax, m.radius, *m.center))

if __name__ == '__main__':
    main()
