# How far off the collision of the surveyed buildings is, in both directions, counting only what can be seen
# usage: offsets.py <game dir> <survey dir> <out csv> [--only name,...] [--min-score S] [--overrides DIR] [--jobs N]
# Takes the worst instance of each model in <survey dir>\survey.csv (and its cache\), works above the survey's cut
# height and in world space against the collision and visuals of the neighbouring instances. Areas in m2:
#   out12, out2, out4   visible visual surface 1.2-2, 2-4 and over 4 m from any collision: parts sticking out of the
#                       collision, or missing from it (bullets and vehicles pass through, you stand inside them)
#   inv15, inv2, inv4   own collision exposed to view (nothing drawn in front of it) 1.5-2, 2-4 and over 4 m from any
#                       visual: invisible walls, collision standing in front of a recessed facade, filled openings
#   held                own collision far (> 1.5 m) from its own visual but within 1 m of a neighbour's visual: the
#                       model holds another object's collision (rebuilding it would remove that), held_by names them
#   nofloor, nofloor1   visual surface a ped could stand on (flat, either winding, nothing drawn in the 0.5 m above
#                       it) with no collision from 0.3 m under it to 0.1 m over it: balcony floors and ledges (peds
#                       find the ground with a vertical line, so a wall 0.5 m away does not hold them); nofloor1 is
#                       the part of it with no collision within 1 m under it either (a fall, not a sunken floor)
#   water_z             highest own collision triangle with the water surface (19), world z, to keep below a rebuild
# Visible means front-most along one of five views (top and four sides along the model axes), at 0.5 m resolution.
import os, sys, csv, time, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import survey, geom
from raster import view_basis, raster

VIEWS = ('top', 'h0', 'h90', 'h180', 'h270')

def view_rasters(tris_l, lo, hi, res):
    """Depth rasters of model-space triangles for the five views, with each view's frame"""
    out = []
    for view in VIEWS:
        right, up, fwd = view_basis(view)
        corners = np.array([[x, y, z] for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])])
        px0 = (corners @ right).min(); py0 = (corners @ up).min()
        Wd = int(((corners @ right).max() - px0) / res) + 1; Hd = int(((corners @ up).max() - py0) / res) + 1
        d = raster(tris_l, right, up, fwd, px0, py0, res, Wd, Hd) if len(tris_l) else np.full((Hd, Wd), np.inf)
        out.append((right, up, fwd, px0, py0, d))
    return out

def front_most(pl, rasters, res, tol=0.5):
    """Which model-space points are at or in front of the nearest depth in at least one view"""
    vis = np.zeros(len(pl), bool)
    for right, up, fwd, px0, py0, d in rasters:
        ix = np.floor((pl @ right - px0) / res).astype(int); iy = np.floor((pl @ up - py0) / res).astype(int)
        ok = (ix >= 0) & (iy >= 0) & (ix < d.shape[1]) & (iy < d.shape[0])
        dep = np.full(len(pl), -np.inf)
        dep[ok] = d[iy[ok], ix[ok]]
        vis |= ok & (pl @ fwd <= dep + tol)
    return vis

def bands(d, W, edges):
    return [round(float(W[(d > a) & (d <= b)].sum()), 1) for a, b in zip(edges[:-1], edges[1:])]

def analyse(mp, k, lo, hi, row):
    it = mp.inst[k]
    name = it.name.lower()
    V0 = it.world(mp.vis_model(name)[0])
    C0 = it.world(mp.col_model(name))
    rlo, rhi = lo[k] - 2, hi[k] + 2
    nb = np.nonzero(np.all(hi >= rlo, 1) & np.all(lo <= rhi, 1))[0]
    Ca = np.concatenate([survey.clip_tris(mp.inst[j].world(mp.col_model(mp.inst[j].name)), rlo - 3, rhi + 3) for j in nb] + [np.zeros((0, 3, 3))])
    Vn = [(mp.inst[j].name, survey.clip_tris(mp.inst[j].world(mp.vis_model(mp.inst[j].name)[0]), rlo - 3, rhi + 3)) for j in nb if j != k]
    Va = np.concatenate([V0] + [v for n, v in Vn] + [np.zeros((0, 3, 3))])
    zcut = float(row['zcut'])
    r = dict(model=it.name, x=round(it.pos[0], 2), y=round(it.pos[1], 2), z=round(it.pos[2], 2), zcut=zcut,
             vis_top=row['vis_top'], vis_tris=len(V0), col_tris=len(C0), score=row['score'])
    res = 0.5
    L = lambda t: it.local(t) if len(t) else t
    allp = np.concatenate([V0.reshape(-1, 3), C0.reshape(-1, 3)])
    mlo = it.local(allp).min(0) - 2; mhi = it.local(allp).max(0) + 2
    rv = view_rasters(L(Va), mlo, mhi, res)
    # Visible visual surface far from any collision
    P, W, O = survey.samples(V0, 1.0, zcut)
    if len(P):
        seen = front_most(it.local(P), rv, res)
        d = geom.min_dist(P[seen], Ca[:, 0], Ca[:, 1], Ca[:, 2], maxdist=4.5) if len(Ca) else np.full(seen.sum(), np.inf)
        r['out12'], r['out2'], r['out4'] = bands(d, W[seen], [1.2, 2, 4, np.inf])
        # Flat surfaces with room above them and no collision just under them
        n = np.cross(V0[O, 1] - V0[O, 0], V0[O, 2] - V0[O, 0])
        bare = np.abs(n[:, 2]) > 0.7 * np.linalg.norm(n, axis=1)
        if bare.any():
            bare[bare] = ~geom.vertical_hit(P[bare], Va[:, 0], Va[:, 1], Va[:, 2], -0.05, 0.5)
        if bare.any() and len(Ca):
            bare[bare] = ~geom.vertical_hit(P[bare], Ca[:, 0], Ca[:, 1], Ca[:, 2], 0.3, 0.1)
        fall = bare.copy()
        if fall.any() and len(Ca):
            fall[fall] = ~geom.vertical_hit(P[fall], Ca[:, 0], Ca[:, 1], Ca[:, 2], 1.0, 0.1)
        r['nofloor'] = round(float(W[bare].sum()), 1)
        r['nofloor1'] = round(float(W[fall].sum()), 1)
    else:
        r['out12'] = r['out2'] = r['out4'] = r['nofloor'] = r['nofloor1'] = 0.0
    # Own collision exposed to view and far from every visual
    P2, W2, O2 = survey.samples(C0, 1.0, zcut)
    r['inv15'] = r['inv2'] = r['inv4'] = r['held'] = 0.0
    r['held_by'] = ''
    if len(P2):
        rc = view_rasters(L(Ca), mlo, mhi, res)
        both = [(a[0], a[1], a[2], a[3], a[4], np.minimum(a[5], b[5])) for a, b in zip(rv, rc)]
        exposed = front_most(it.local(P2), both, res)
        d2 = geom.min_dist(P2, Va[:, 0], Va[:, 1], Va[:, 2], maxdist=4.5) if len(Va) else np.full(len(P2), np.inf)
        r['inv15'], r['inv2'], r['inv4'] = bands(d2[exposed], W2[exposed], [1.5, 2, 4, np.inf])
        # Collision far from the own visual but on a neighbour's visual
        down = geom.min_dist(P2, V0[:, 0], V0[:, 1], V0[:, 2], maxdist=1.6) if len(V0) else np.full(len(P2), np.inf)
        cand = down > 1.5
        if cand.any():
            held = np.zeros(len(P2), bool); by = {}
            for n, v in Vn:
                if len(v) == 0:
                    continue
                dn = geom.min_dist(P2[cand], v[:, 0], v[:, 1], v[:, 2], maxdist=1.0)
                h = dn <= 1.0
                if h.any():
                    idx = np.nonzero(cand)[0][h]
                    by[n] = by.get(n, 0) + W2[idx][~held[idx]].sum()
                    held[idx] = True
            r['held'] = round(float(W2[held].sum()), 1)
            r['held_by'] = ' '.join('%s:%.0f' % (n, a) for n, a in sorted(by.items(), key=lambda t: -t[1])[:3] if a >= 1)
    # Water surfaces in the own collision
    cm = mp.cols.get(name)
    wz = ''
    if cm is not None:
        m = cm[1]
        wt = [t for t in m.tris if t[3].mat == 19]
        if wt:
            pts = np.array([m.verts[i] for t in wt for i in t[:3]])
            wz = round(float(it.world(pts)[:, 2].max()), 2)
    r['water_z'] = wz
    r['big'] = round(r['out2'] + r['out4'] + r['inv2'] + r['inv4'], 1)
    return r

def worker(args):
    root, cache, overrides, jobs = args
    global _mp, _lo, _hi
    if '_mp' not in globals():
        _mp = survey.Map(root, cache, overrides)
        _lo, _hi = _mp.boxes()
    out = []
    for k, row in jobs:
        t = time.time()
        try:
            r = analyse(_mp, k, _lo, _hi, row)
        except Exception as e:
            import traceback
            r = dict(model=_mp.inst[k].name, error=traceback.format_exc(limit=3).replace('\n', ' | '))
        r['secs'] = round(time.time() - t, 1)
        out.append(r)
    return out

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('root')
    ap.add_argument('survey')
    ap.add_argument('out')
    ap.add_argument('--only')
    ap.add_argument('--min-score', type=float, default=0.0)
    ap.add_argument('--overrides')
    ap.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 2) - 2))
    a = ap.parse_args()
    t0 = time.time()
    cache = os.path.join(a.survey, 'cache')
    rows = {}
    for r in csv.DictReader(open(os.path.join(a.survey, 'survey.csv'))):
        if r.get('error') or r['model'].lower() in rows:
            continue
        rows[r['model'].lower()] = r
    names = set(n.strip().lower() for n in a.only.split(',')) if a.only else None
    sel = [r for n, r in rows.items() if (names is None or n in names) and float(r['score']) >= a.min_score]
    mp = survey.Map(a.root, cache, a.overrides)
    jobs = []
    for r in sel:
        ks = [i for i, it in enumerate(mp.inst) if it.name.lower() == r['model'].lower() and abs(it.pos[0] - float(r['x'])) < 0.1 and abs(it.pos[1] - float(r['y'])) < 0.1]
        if ks:
            jobs.append((ks[0], r))
    print('%d models' % len(jobs), flush=True)
    out = []
    if a.jobs > 1 and len(jobs) > 1:
        import multiprocessing as mpc
        with mpc.Pool(min(a.jobs, len(jobs))) as pool:
            for res in pool.imap_unordered(worker, [(a.root, cache, a.overrides, [j]) for j in jobs]):
                out += res
                if len(out) % 20 == 0:
                    print('  %d/%d done, %.0f s' % (len(out), len(jobs), time.time() - t0), flush=True)
    else:
        out = worker((a.root, cache, a.overrides, jobs))
    out.sort(key=lambda r: -r.get('big', 1e9))
    keys = ['model', 'x', 'y', 'z', 'zcut', 'vis_top', 'score', 'big', 'out12', 'out2', 'out4', 'inv15', 'inv2', 'inv4', 'nofloor', 'nofloor1', 'held',
            'held_by', 'water_z', 'vis_tris', 'col_tris', 'secs', 'error']
    tmp = a.out + '.tmp'
    with open(tmp, 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=keys, extrasaction='ignore')
        w.writeheader()
        for r in out:
            w.writerow(r)
    os.replace(tmp, a.out)
    print('wrote %s, %d rows, %.0f s' % (a.out, len(out), time.time() - t0))

if __name__ == '__main__':
    main()
