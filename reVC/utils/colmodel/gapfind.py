# Look for places where a collision model and its visual model disagree
# usage: gapfind.py <model.dff> <file.col> [model] [--near M] [--far M] [--top N]
#   1. Collision triangles mostly farther than --near (default 0.3) from every visual surface:
#      collision covering empty space (offset walls, simplified hulls, filled openings)
#   2. Visual triangles farther than --far (default 0.8) from every collision surface that sit inside
#      the collision solid: visual detail swallowed by the collision, the usual sign of a filled gap
# Coordinates are model space; add the IPL instance position (and rotation) for world space.
import sys, os, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import meshes, geom

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dff')
    ap.add_argument('col')
    ap.add_argument('model', nargs='?')
    ap.add_argument('--near', type=float, default=0.3)
    ap.add_argument('--far', type=float, default=0.8)
    ap.add_argument('--top', type=int, default=60)
    a = ap.parse_args()
    vis, mats = meshes.load_visual(a.dff)
    m = meshes.load_col(a.col, a.model)
    col = meshes.col_tris(m)
    VA, VB, VC = vis[:, 0], vis[:, 1], vis[:, 2]
    CA, CB, CC = col[:, 0], col[:, 1], col[:, 2]

    # Collision triangles far from the visual surfaces
    res = []
    for i, (A, B, C) in enumerate(col):
        P = geom.sample_tri(A, B, C, 0.5)
        d = geom.min_dist(P, VA, VB, VC, maxdist=a.near * 4)
        area = 0.5 * np.linalg.norm(np.cross(B - A, C - A))
        frac = float((d > a.near).mean())
        med = float(np.median(np.where(np.isfinite(d), d, a.near * 4)))
        if frac > 0.5 and area * frac > 0.5:
            res.append((i, area, frac, med, geom.game_normal(A, B, C), (A + B + C) / 3))
    res.sort(key=lambda r: -r[1] * r[2])
    print('1. collision triangles mostly more than %.2f m from the visual model: %d, area %.1f m2' % (a.near, len(res), sum(r[1] * r[2] for r in res)))
    for i, area, frac, med, n, cen in res[:a.top]:
        print('  tri %4d area %7.2f far %.2f median %5.2f%s n (%5.2f %5.2f %5.2f) centre (%8.2f %8.2f %8.2f) surf %s' % (i, area, frac, min(med, a.near * 4), '+' if med >= a.near * 4 else ' ', *n, *cen, m.tris[i][3].tup()))

    # Visual triangles far from the collision and inside its solid
    far = []
    for i, (A, B, C) in enumerate(vis):
        area = 0.5 * np.linalg.norm(np.cross(B - A, C - A))
        if area < 0.05:
            continue
        P = geom.sample_tri(A, B, C, 0.75)
        d = geom.min_dist(P, CA, CB, CC, maxdist=3.0)
        med = float(np.median(np.where(np.isfinite(d), d, 3.0)))
        if med > a.far:
            cen = (A + B + C) / 3
            far.append((i, area, med, geom.solid_votes(col, cen), cen))
    inside = [r for r in far if r[3] >= 4]
    print('2. visual triangles more than %.2f m from the collision: %d; inside the collision solid: %d, area %.1f m2' % (a.far, len(far), len(inside), sum(r[1] for r in inside)))
    inside.sort(key=lambda r: (round(float(r[4][2])), float(r[4][0])))
    for i, area, med, votes, cen in inside[:a.top * 3]:
        print('  tri %4d area %7.2f dist %5.2f%s centre (%8.2f %8.2f %8.2f) %s' % (i, area, min(med, 3.0), '+' if med >= 3.0 else ' ', *cen, mats[i]))

main()
