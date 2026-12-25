# Survey the map's buildings for collision that does not match the visual model, in world space
# usage: survey.py <game dir> <out dir> [--min-top Z] [--jobs N] [--only name,...] [--overrides DIR]
# For every exterior, non-LOD instance whose visual top is at least --min-top (world z, default 35)
# it measures, above a cut height (8 m over the instance's lowest collision point, at least 12 m):
#   uncov  visual area farther than 1.2 m from any collision of any nearby instance
#          (you fall or fly through it: missing tops, missing upper parts)
#   far    own collision area farther than 1.5 m from any nearby visual surface (includes collision hidden
#          inside the building, like the faces between stacked boxes)
#   ghost  own collision seen from outside with no visual anywhere along the line of sight, the largest area
#          over the top and side views (invisible walls, blocked openings like the nbt_hotel05 rooftop)
#   topdef roof area where the visual top is more than 2 m above the highest collision there
# Collision boxes and spheres count as surfaces like the triangles.
# It writes <out>/survey.csv (sorted by uncov + ghost) and <out>/img/<model>.png for each candidate:
# a top view (orange = visual above collision, blue = collision above visual, magenta = collision with
# no visual) and four side views along the model axes (red = collision where every visual is
# see-through, cyan = visual with no collision behind it). The dashed line is the cut height.
# --overrides uses DIR/<model>.col files instead of the archive records (to re-survey fixed models).
import sys, os, argparse, csv, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import gamedata, meshes, geom
from raster import view_basis, raster

def area_of(t):
    return 0.5 * np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1)

def samples(tris, spacing, zcut):
    """Sample points over triangles (only those above zcut) and the area each point stands for"""
    pts, wts, owner = [], [], []
    ar = area_of(tris)
    for i in np.nonzero(tris[:, :, 2].max(1) > zcut)[0]:
        if ar[i] < 1e-4:
            continue
        P = geom.sample_tri(tris[i, 0], tris[i, 1], tris[i, 2], spacing)
        keep = P[:, 2] > zcut
        if keep.any():
            pts.append(P[keep]); wts.append(np.full(keep.sum(), ar[i] / len(P))); owner.append(np.full(keep.sum(), i))
    if not pts:
        return np.zeros((0, 3)), np.zeros(0), np.zeros(0, int)
    P = np.concatenate(pts); W = np.concatenate(wts); O = np.concatenate(owner)
    # Spatially compact chunks make the distance prefilter effective
    order = np.lexsort((np.floor(P[:, 2] / 6), np.floor(P[:, 1] / 6), np.floor(P[:, 0] / 6)))
    return P[order], W[order], O[order]

def clip_tris(tris, lo, hi):
    """Triangles whose bounding box touches the box lo..hi"""
    if len(tris) == 0:
        return tris
    tlo = tris.min(1); thi = tris.max(1)
    return tris[np.all(thi >= lo, 1) & np.all(tlo <= hi, 1)]

class Map:
    def __init__(self, root, cache, overrides=None):
        self.g = gamedata.Game(root)
        self.cache = cache
        self.overrides = overrides
        self.cols = self.g.collisions()
        # LOD models, including the whole-island distance models (IslandLOD*), have no collision to check
        self.inst = [i for i in self.g.instances if i.area == 0 and not i.name.lower().startswith(('lod', 'islandlod'))]
        self._vis = {}
        self._col = {}

    def vis_model(self, name):
        k = name.lower()
        if k not in self._vis:
            v = self.g.visual(k, self.cache)
            self._vis[k] = v if v is not None else (np.zeros((0, 3, 3)), [])
        return self._vis[k]

    def col_model(self, name):
        k = name.lower()
        if k not in self._col:
            ov = os.path.join(self.overrides, k + '.col') if self.overrides else None
            if ov and os.path.exists(ov):
                self._col[k] = meshes.col_surfaces(meshes.load_col(ov))
            else:
                self._col[k] = meshes.col_surfaces(self.cols[k][1]) if k in self.cols else np.zeros((0, 3, 3))
        return self._col[k]

    def boxes(self):
        lo, hi = [], []
        for i in self.inst:
            v = self.vis_model(i.name)[0].reshape(-1, 3)
            c = self.col_model(i.name).reshape(-1, 3)
            p = np.concatenate([v, c]) if len(v) + len(c) else i.pos[None]
            w = i.world(p)
            lo.append(w.min(0)); hi.append(w.max(0))
        return np.array(lo), np.array(hi)

def analyse(mp, k, lo, hi, img_dir):
    it = mp.inst[k]
    V0 = it.world(mp.vis_model(it.name)[0])
    C0 = it.world(mp.col_model(it.name))
    rlo, rhi = lo[k] - 2, hi[k] + 2
    nb = np.nonzero(np.all(hi >= rlo, 1) & np.all(lo <= rhi, 1))[0]
    Ca = np.concatenate([clip_tris(mp.inst[j].world(mp.col_model(mp.inst[j].name)), rlo - 3, rhi + 3) for j in nb] + [np.zeros((0, 3, 3))])
    Va = np.concatenate([clip_tris(mp.inst[j].world(mp.vis_model(mp.inst[j].name)[0]), rlo - 3, rhi + 3) for j in nb] + [np.zeros((0, 3, 3))])
    ground = max(4.0, C0[:, :, 2].min()) if len(C0) else max(4.0, V0[:, :, 2].min())
    zcut = max(12.0, ground + 8.0)
    r = dict(model=it.name, ipl=os.path.basename(it.ipl), x=round(it.pos[0], 2), y=round(it.pos[1], 2), z=round(it.pos[2], 2),
             rotated=int(abs(it.quat[3]) < 0.9999), vis_top=round(float(V0[:, :, 2].max()), 2),
             col_top=round(float(C0[:, :, 2].max()), 2) if len(C0) else '', zcut=round(zcut, 2),
             neighbours=len(nb) - 1, vis_tris=len(V0), col_tris=len(C0))

    # Visual surfaces with no collision near them
    P, W, O = samples(V0, 1.0, zcut)
    d = geom.min_dist(P, Ca[:, 0], Ca[:, 1], Ca[:, 2], maxdist=3.0) if len(P) and len(Ca) else np.full(len(P), np.inf)
    un = d > 1.2
    r['vis_area'] = round(float(W.sum()), 1)
    r['uncov'] = round(float(W[un].sum()), 1)
    r['uncov_top_z'] = round(float(P[un, 2].max()), 1) if un.any() else ''
    r['uncov_low_z'] = round(float(P[un, 2].min()), 1) if un.any() else ''

    # Own collision with no visual surface near it
    P2, W2, O2 = samples(C0, 1.0, zcut)
    d2 = geom.min_dist(P2, Va[:, 0], Va[:, 1], Va[:, 2], maxdist=3.0) if len(P2) and len(Va) else np.full(len(P2), np.inf)
    fa = d2 > 1.5
    r['col_area'] = round(float(W2.sum()), 1)
    r['far'] = round(float(W2[fa].sum()), 1)
    r['far_top_z'] = round(float(P2[fa, 2].max()), 1) if fa.any() else ''

    # Roof heights from above, own visual against all collision
    res = 1.0
    right, up, fwd = view_basis('top')
    x0, y0 = lo[k][0] - 1, lo[k][1] - 1
    Wd = int((hi[k][0] - x0 + 1) / res) + 1; Hd = int((hi[k][1] - y0 + 1) / res) + 1
    hv = -raster(V0, right, up, fwd, x0, y0, res, Wd, Hd)
    hc = -raster(Ca, right, up, fwd, x0, y0, res, Wd, Hd)
    deficit = (hv > zcut) & (hv - np.where(np.isfinite(hc), hc, -1e9) > 2.0)
    r['topdef'] = round(float(deficit.sum() * res * res), 1)

    # Own collision seen from outside with no visual anywhere along the line of sight (invisible walls, blocked
    # openings), above the cut: the largest such area over the top and four side views along the model axes.
    # Unlike far, this ignores collision hidden inside the building, such as the faces between stacked boxes.
    r['ghost'] = 0.0
    if len(C0):
        c0l = it.local(C0); val = it.local(Va) if len(Va) else Va
        zc = zcut - it.pos[2]
        glo, ghi = c0l.reshape(-1, 3).min(0) - 1, c0l.reshape(-1, 3).max(0) + 1
        for view in ('top', 'h0', 'h90', 'h180', 'h270'):
            right, up, fwd = view_basis(view)
            corners = np.array([[x, y, z] for x in (glo[0], ghi[0]) for y in (glo[1], ghi[1]) for z in (glo[2], ghi[2])])
            px0 = (corners @ right).min(); py0 = (corners @ up).min()
            Wd = int(((corners @ right).max() - px0) / res) + 1; Hd = int(((corners @ up).max() - py0) / res) + 1
            dc = raster(c0l, right, up, fwd, px0, py0, res, Wd, Hd)
            dv = raster(val, right, up, fwd, px0, py0, res, Wd, Hd) if len(val) else np.full((Hd, Wd), np.inf)
            g = np.isfinite(dc) & ~np.isfinite(dv)
            if view == 'top':
                g &= -dc > zc
            else:
                g &= (py0 + (np.arange(Hd) + 0.5) * res > zc)[:, None]
            r['ghost'] = max(r['ghost'], round(float(g.sum() * res * res), 1))
    r['score'] = round(r['uncov'] + r['ghost'], 1)

    if img_dir:
        draw(it, V0, C0, Va, Ca, zcut, os.path.join(img_dir, it.name.lower() + '.png'), r)
    return r

def draw(it, V0, C0, Va, Ca, zcut, path, r, res=0.5):
    from PIL import Image, ImageDraw
    # Work in the instance's model space so the side views look along its walls
    L = [it.local(t) if len(t) else t for t in (V0, C0, Va, Ca)]
    v0, c0, va, ca = L
    allp = np.concatenate([v0.reshape(-1, 3), c0.reshape(-1, 3)])
    lo, hi = allp.min(0) - 1, allp.max(0) + 1
    zc = zcut - it.pos[2]
    lo[2] = max(lo[2], min(zc - 10, hi[2] - 20))
    va = clip_tris(va, lo - 1, hi + 1); ca = clip_tris(ca, lo - 1, hi + 1)
    panels = []
    for view in ('top', 'h0', 'h90', 'h180', 'h270'):
        right, up, fwd = view_basis(view)
        corners = np.array([[x, y, z] for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])])
        px0 = (corners @ right).min(); px1 = (corners @ right).max()
        py0 = (corners @ up).min(); py1 = (corners @ up).max()
        Wd = int((px1 - px0) / res) + 1; Hd = int((py1 - py0) / res) + 1
        dv = raster(v0, right, up, fwd, px0, py0, res, Wd, Hd)
        dc = raster(ca, right, up, fwd, px0, py0, res, Wd, Hd)
        img = np.zeros((Hd, Wd, 3))
        hv = np.isfinite(dv); hc = np.isfinite(dc)
        lo_d = np.nanmin(np.where(hv, dv, np.nan)) if hv.any() else 0
        hi_d = np.nanmax(np.where(hv, dv, np.nan)) if hv.any() else 1
        sh = np.where(hv, 230 - 170 * (dv - lo_d) / max(hi_d - lo_d, 1e-6), 0)
        img[..., 0] = sh; img[..., 1] = sh; img[..., 2] = sh
        if view == 'top':
            # Heights: orange where the visual is above all collision, blue where collision is above the visual
            above = hv & ((~hc) | (dc > dv + 2.0))
            img[above] = img[above] * 0.3 + np.array([255, 140, 0]) * 0.7
            below = hv & hc & (dc < dv - 2.0)
            img[below] = img[below] * 0.3 + np.array([40, 90, 255]) * 0.7
            dvall = raster(va, right, up, fwd, px0, py0, res, Wd, Hd)
            dco = raster(c0, right, up, fwd, px0, py0, res, Wd, Hd)
            ghost = np.isfinite(dco) & ~np.isfinite(dvall)
            img[ghost] = (255, 0, 255)
        else:
            dvall = raster(va, right, up, fwd, px0, py0, res, Wd, Hd)
            dco = raster(c0, right, up, fwd, px0, py0, res, Wd, Hd)
            red = np.isfinite(dco) & ~np.isfinite(dvall)
            img[red] = (255, 0, 0)
            cyan = hv & ~hc
            img[cyan] = img[cyan] * 0.3 + np.array([0, 200, 255]) * 0.7
            # Dashed cut height
            yc = int((zc - py0) / res)
            if 0 <= yc < Hd:
                img[yc, ::6] = (255, 255, 0)
        panels.append((view, img[::-1].astype(np.uint8)))
    pad = 6
    H = max(p.shape[0] for v, p in panels) + 40
    W = sum(p.shape[1] for v, p in panels) + pad * (len(panels) + 1)
    out = Image.new('RGB', (W, H), (24, 24, 24))
    dr = ImageDraw.Draw(out)
    dr.text((pad, 4), '%s (%s) at %.1f %.1f %.1f  vis top %.1f col top %s  uncov %.0f m2  far %.0f m2  topdef %.0f m2' % (
        r['model'], r['ipl'], it.pos[0], it.pos[1], it.pos[2], r['vis_top'], r['col_top'], r['uncov'], r['far'], r['topdef']), fill=(255, 255, 255))
    x = pad
    for view, p in panels:
        out.paste(Image.fromarray(p), (x, 22))
        dr.text((x, H - 16), view, fill=(200, 200, 200))
        x += p.shape[1] + pad
    out.save(path)

def worker(args):
    root, cache, img_dir, idx, overrides = args
    global _mp, _lo, _hi
    if '_mp' not in globals():
        _mp = Map(root, cache, overrides)
        _lo, _hi = _mp.boxes()
    out = []
    for k in idx:
        t = time.time()
        try:
            r = analyse(_mp, k, _lo, _hi, img_dir)
        except Exception as e:
            r = dict(model=_mp.inst[k].name, error=repr(e))
        r['secs'] = round(time.time() - t, 1)
        out.append(r)
    return out

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('root')
    ap.add_argument('out')
    ap.add_argument('--min-top', type=float, default=35.0)
    ap.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 2) - 2))
    ap.add_argument('--only')
    ap.add_argument('--overrides')
    a = ap.parse_args()
    cache = os.path.join(a.out, 'cache')
    img_dir = os.path.join(a.out, 'img')
    os.makedirs(img_dir, exist_ok=True)
    t0 = time.time()
    mp = Map(a.root, cache, a.overrides)
    lo, hi = mp.boxes()
    print('instances %d, map loaded and visual cache filled in %.0f s' % (len(mp.inst), time.time() - t0))
    if a.only:
        names = set(n.strip().lower() for n in a.only.split(','))
        cand = [k for k, i in enumerate(mp.inst) if i.name.lower() in names]
    else:
        cand = [k for k, i in enumerate(mp.inst) if hi[k][2] >= a.min_top and len(mp.vis_model(i.name)[0])]
    print('candidates', len(cand))
    chunks = [cand[i::a.jobs] for i in range(a.jobs)]
    rows = []
    if a.jobs > 1:
        import multiprocessing as mpc
        with mpc.Pool(a.jobs) as pool:
            for res in pool.imap_unordered(worker, [(a.root, cache, img_dir, [k], a.overrides) for k in cand]):
                rows += res
                if len(rows) % 20 == 0:
                    print('  %d/%d done, %.0f s' % (len(rows), len(cand), time.time() - t0), flush=True)
    else:
        rows = worker((a.root, cache, img_dir, cand, a.overrides))
    rows.sort(key=lambda r: -r.get('score', 1e9))
    keys = ['model', 'ipl', 'x', 'y', 'z', 'rotated', 'vis_top', 'col_top', 'zcut', 'uncov', 'uncov_low_z', 'uncov_top_z', 'vis_area',
            'far', 'far_top_z', 'col_area', 'topdef', 'ghost', 'score', 'neighbours', 'vis_tris', 'col_tris', 'secs', 'error']
    with open(os.path.join(a.out, 'survey.csv'), 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=keys, extrasaction='ignore')
        w.writeheader()
        for r in rows:
            w.writerow(r)
    print('wrote %s, %d rows, %.0f s' % (os.path.join(a.out, 'survey.csv'), len(rows), time.time() - t0))

if __name__ == '__main__':
    main()
