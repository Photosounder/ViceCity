# Inspect COL1 files and DFF models, or extract one collision record as a standalone .col
# usage: colinfo.py <file.col>                                  list the records of an archive
#        colinfo.py <file.col> <model> [--dff model.dff] [--above Z] [--extract out.col]
#   --dff      also summarise the visual model (frames, geometry, materials)
#   --above Z  list the z levels and per-material extents above model z Z, and the collision there
#   --extract  write the model's record, byte for byte, as a one-record .col file
import sys, os, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import colfmt, meshes, geom

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('col')
    ap.add_argument('model', nargs='?')
    ap.add_argument('--dff')
    ap.add_argument('--above', type=float)
    ap.add_argument('--extract')
    a = ap.parse_args()

    if a.model is None:
        recs = colfmt.read_archive(open(a.col, 'rb').read())
        print('%d records' % len(recs))
        for m, raw in recs:
            print('%-24s size %6d  spheres %3d boxes %3d verts %5d tris %5d' % (m.name, m.record_size, len(m.spheres), len(m.boxes), len(m.verts), len(m.tris)))
        return

    m = meshes.load_col(a.col, a.model)
    print('collision %s: record size %d' % (m.name, m.record_size))
    print('  sphere r %.3f centre (%.3f %.3f %.3f)' % (m.radius, *m.center))
    print('  box (%.3f %.3f %.3f) .. (%.3f %.3f %.3f)' % (*m.bmin, *m.bmax))
    print('  spheres %d lines %d boxes %d verts %d tris %d' % (len(m.spheres), len(m.lines), len(m.boxes), len(m.verts), len(m.tris)))
    for r, c, s in m.spheres[:50]:
        print('  S r %.3f (%.3f %.3f %.3f) surf %s' % (r, *c, s.tup()))
    for mn, mx, s in m.boxes[:50]:
        print('  B (%.3f %.3f %.3f) .. (%.3f %.3f %.3f) surf %s' % (*mn, *mx, s.tup()))
    hist = {}
    for t in m.tris:
        hist[t[3].tup()] = hist.get(t[3].tup(), 0) + 1
    print('  triangle surfaces (material, flag, brightness, light): count', hist)

    if a.extract:
        raw = meshes.load_col_raw(a.col, a.model)
        open(a.extract, 'wb').write(raw)
        print('wrote %s (%d bytes)' % (a.extract, len(raw)))

    vis = mats = None
    if a.dff:
        g, (frames, fnames, geoms, atomics) = meshes.pick_geometry(a.dff)
        print('visual %s: frames %s' % (a.dff, fnames))
        print('  atomics (frame, geometry) %s, geometries %d' % (atomics, len(geoms)))
        vis, mats = meshes.load_visual(a.dff)
        P = vis.reshape(-1, 3)
        print('  verts %d tris %d box (%.3f %.3f %.3f) .. (%.3f %.3f %.3f)' % (len(g.verts), len(g.tris), *P.min(0), *P.max(0)))
        for j, mt in enumerate(g.materials):
            print('  material %2d %-24s tris %d' % (j, mt[0], sum(1 for t in g.tris if t[3] == j)))

    if a.above is not None:
        z0 = a.above
        if vis is not None:
            P = vis.reshape(-1, 3)
            print('visual z levels above %.3f: %s' % (z0, sorted(set(round(float(z), 3) for z in P[:, 2] if z > z0))))
            bym = {}
            for i in range(len(vis)):
                if vis[i][:, 2].max() > z0:
                    bym.setdefault(mats[i], []).append(i)
            for k, ids in bym.items():
                p = vis[ids].reshape(-1, 3)
                print('  %-24s tris %4d  x %.2f..%.2f y %.2f..%.2f z %.3f..%.3f' % (k, len(ids), p[:, 0].min(), p[:, 0].max(), p[:, 1].min(), p[:, 1].max(), p[:, 2].min(), p[:, 2].max()))
        CV = np.array(m.verts)
        hi = [i for i, v in enumerate(m.verts) if v[2] > z0]
        print('collision vertices above %.3f: %d, z levels %s' % (z0, len(hi), sorted(set(round(m.verts[i][2], 3) for i in hi))))
        for j, (p0, p1, p2, s) in enumerate(m.tris):
            p = CV[[p0, p1, p2]]
            if p[:, 2].max() > z0:
                n = geom.game_normal(*p)
                print('  tri %4d (%3d %3d %3d) game normal (%5.2f %5.2f %5.2f) z %.3f..%.3f surf %s' % (j, p0, p1, p2, *n, p[:, 2].min(), p[:, 2].max(), s.tup()))
        for i in hi:
            print('  v%4d (%9.4f %9.4f %9.4f)' % (i, *m.verts[i]))

main()
