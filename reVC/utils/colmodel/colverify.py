# Check a collision override file against the original model before installing it
# usage: colverify.py <original.col> <override.col> [model] [--probe=x,y,z[,label]]...
#   original.col  the game archive (or an extracted record) holding the original model
#   model         defaults to the record name in the override file
#   --probe       a model-space point to classify as solid or empty in both models (write --probe=-1,2,3
#                 with the = so a leading minus sign is not read as an option)
# Checks: the file is one COL1 record whose size matches its content, it parses the way
# FileLoader_LoadCollisionModelP reads it (int16 counts, 4-byte strides) with valid triangle indices,
# every vertex, sphere and box lies inside the stored bounds (the game culls with them), and it
# reports what changed compared to the original plus the mesh's boundary and non-manifold edges.
import sys, os, struct, argparse
from collections import Counter
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import colfmt, meshes, geom

def game_walk(body):
    """Counts as the game reads them, raising if the record is too short"""
    o = 40
    counts = []
    for es in (20, 24, 28):
        n, = struct.unpack_from('<h', body, o)
        counts.append(n)
        o += 4 + max(n, 0) * es
    nv, = struct.unpack_from('<h', body, o); o += 4 + max(nv, 0) * 12
    nt, = struct.unpack_from('<h', body, o); tri0 = o + 4; o += 4 + max(nt, 0) * 16
    if o > len(body):
        raise SystemExit('record too short: needs %d bytes, has %d' % (o, len(body)))
    idx = np.frombuffer(body, dtype='<i4', count=max(nt, 0) * 4, offset=tri0).reshape(-1, 4)[:, :3]
    return counts + [nv, nt], idx, o

def edge_counts(m):
    c = Counter()
    for a, b, cc, s in m.tris:
        for e in ((a, b), (b, cc), (cc, a)):
            c[tuple(sorted(e))] += 1
    return c

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('original')
    ap.add_argument('override')
    ap.add_argument('model', nargs='?')
    ap.add_argument('--probe', action='append', default=[])
    a = ap.parse_args()

    data = open(a.override, 'rb').read()
    recs = colfmt.read_archive(data)
    if len(recs) != 1:
        print('warning: %d records in the override file, the game uses the one named like the file' % len(recs))
    new, raw = recs[0]
    model = a.model or new.name
    if len(recs) == 1 and len(raw) != len(data):
        print('warning: %d bytes after the record' % (len(data) - len(raw)))
    assert new.parsed_len + 24 == new.record_size, 'record size %d does not match its content %d' % (new.record_size, new.parsed_len + 24)
    (ns, nl, nb, nv, nt), idx, used = game_walk(raw[32:])
    assert used == len(raw) - 32
    assert len(idx) == 0 or (idx.min() >= 0 and idx.max() < nv), 'triangle index out of range'
    print('override %s: COLL record %r, %d bytes, game-style parse OK: spheres %d lines %d boxes %d verts %d tris %d' % (a.override, new.name, len(raw), ns, nl, nb, nv, nt))

    # Everything must lie inside the stored bounds
    lo, hi, c, r = np.array(new.bmin), np.array(new.bmax), np.array(new.center), new.radius
    pts = [np.array(v) for v in new.verts] + [np.array(s[1]) for s in new.spheres]
    pts += [np.array(b[0]) for b in new.boxes] + [np.array(b[1]) for b in new.boxes]
    out_box = sum(1 for p in pts if np.any(p < lo - 1e-3) or np.any(p > hi + 1e-3))
    out_sph = sum(1 for p in pts if np.linalg.norm(p - c) > r + 1e-3)
    print('bounds: %d points outside the box, %d outside the sphere%s' % (out_box, out_sph, '' if out_box + out_sph == 0 else '  <-- update the bounds'))

    # Differences from the original
    old = meshes.load_col(a.original, model)
    print('original %s: spheres %d boxes %d verts %d tris %d' % (old.name, len(old.spheres), len(old.boxes), len(old.verts), len(old.tris)))
    print('bounds %s' % ('identical' if (new.radius, new.center, new.bmin, new.bmax) == (old.radius, old.center, old.bmin, old.bmax) else 'changed'))
    print('spheres %s, boxes %s' % ('identical' if [(s[0], s[1], s[2].tup()) for s in new.spheres] == [(s[0], s[1], s[2].tup()) for s in old.spheres] else 'changed',
                                    'identical' if [(b[0], b[1], b[2].tup()) for b in new.boxes] == [(b[0], b[1], b[2].tup()) for b in old.boxes] else 'changed'))
    kv = 0
    while kv < min(len(old.verts), len(new.verts)) and old.verts[kv] == new.verts[kv]:
        kv += 1
    print('vertices: first %d of %d original ones identical, %d in the override' % (kv, len(old.verts), len(new.verts)))
    otri = Counter((tuple(new.verts[i] for i in t[:3]), t[3].tup()) for t in new.tris)
    same = 0
    for t in old.tris:
        k = (tuple(old.verts[i] for i in t[:3]), t[3].tup())
        if otri[k] > 0:
            otri[k] -= 1
            same += 1
    print('triangles: %d of %d original ones kept (same corners and surface), %d removed or changed, %d new' % (same, len(old.tris), len(old.tris) - same, len(new.tris) - same))

    eo, en = edge_counts(old), edge_counts(new)
    print('edges used once: original %d, override %d; used more than twice: original %d, override %d' % (
        sum(1 for v in eo.values() if v == 1), sum(1 for v in en.values() if v == 1),
        sum(1 for v in eo.values() if v > 2), sum(1 for v in en.values() if v > 2)))

    if a.probe:
        to, tn = meshes.col_surfaces(old), meshes.col_surfaces(new)
        print('%-36s %8s %8s' % ('probe (model space)', 'original', 'override'))
        for p in a.probe:
            f = p.split(',')
            q = np.array([float(x) for x in f[:3]])
            label = f[3] if len(f) > 3 else ''
            print('%-36s %8s %8s' % (('%.2f %.2f %.2f %s' % (*q, label)).strip(),
                                       'solid' if geom.solid_votes(to, q) >= 4 else 'empty',
                                       'solid' if geom.solid_votes(tn, q) >= 4 else 'empty'))

main()
