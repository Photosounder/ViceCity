# Horizontal cross-sections of one instance: visual (thick white), its own collision (thin red, so a red line inside
# white means both agree), neighbours' collision (thin orange), and side views where the visual is coloured by its
# distance to the nearest collision, and the same for the own collision in view against the nearest visual
# usage: slices.py <game dir> <survey dir> <model> <out dir> [--z Z1,Z2,...] [--overrides DIR]
# The survey dir is the output of survey.py (survey.csv picks the instance and the cut height, cache\ holds the visuals).
# --z gives world heights for the sections (default: 8 heights between the cut and the top); --overrides as in survey.py.
# Writes <out dir>\<model>_slices.png, <model>_dist.png and <model>_inv.png and prints the uncovered area by distance band.
import sys, os, csv, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image, ImageDraw
import survey, geom
from raster import view_basis, raster

def section(tris, z):
    """Segments where the plane at height z cuts the triangles"""
    segs = []
    a = tris[:, :, 2] - z
    hit = (a.min(1) < 0) & (a.max(1) > 0)
    for t, d in zip(tris[hit], a[hit]):
        pts = []
        for i in range(3):
            j = (i + 1) % 3
            if (d[i] < 0) != (d[j] < 0):
                s = d[i] / (d[i] - d[j])
                pts.append(t[i] + s * (t[j] - t[i]))
        if len(pts) == 2:
            segs.append(pts)
    return np.array(segs).reshape(-1, 2, 3)

ap = argparse.ArgumentParser()
ap.add_argument('root')
ap.add_argument('survey')
ap.add_argument('model')
ap.add_argument('out')
ap.add_argument('--z')
ap.add_argument('--overrides')
a = ap.parse_args()
name = a.model.lower()
out = a.out
zs = [float(v) for v in a.z.split(',')] if a.z else None
os.makedirs(out, exist_ok=True)
mp = survey.Map(a.root, os.path.join(a.survey, 'cache'), a.overrides)
r = next(r for r in csv.DictReader(open(os.path.join(a.survey, 'survey.csv'))) if r['model'].lower() == name)
k = [i for i, it in enumerate(mp.inst) if it.name.lower() == name and abs(it.pos[0] - float(r['x'])) < 0.1 and abs(it.pos[1] - float(r['y'])) < 0.1][0]
it = mp.inst[k]
lo, hi = mp.boxes()
V0 = it.world(mp.vis_model(name)[0])
C0 = it.world(mp.col_model(name))
rlo, rhi = lo[k] - 2, hi[k] + 2
nb = [j for j in np.nonzero(np.all(hi >= rlo, 1) & np.all(lo <= rhi, 1))[0] if j != k]
Cn = np.concatenate([survey.clip_tris(mp.inst[j].world(mp.col_model(mp.inst[j].name)), rlo - 3, rhi + 3) for j in nb] + [np.zeros((0, 3, 3))])
print('instance', it.name, it.pos, 'neighbours:', sorted(set(mp.inst[j].name for j in nb)))
zcut = float(r['zcut'])
if zs is None:
    top = V0[:, :, 2].max()
    zs = list(np.round(np.linspace(zcut + 2, top - 1, 8), 1))
# Model-space extents for the slices
L = lambda t: it.local(t) if len(t) else t
v0, c0, cn = L(V0), L(C0), L(Cn)
allp = np.concatenate([v0.reshape(-1, 3), c0.reshape(-1, 3)])
mlo, mhi = allp.min(0) - 3, allp.max(0) + 3
scale = 4.0  # pixels per metre
W = int((mhi[0] - mlo[0]) * scale) + 1; H = int((mhi[1] - mlo[1]) * scale) + 1
tiles = []
for z in zs:
    zl = z - it.pos[2]
    img = Image.new('RGB', (W, H), (16, 16, 16)); dr = ImageDraw.Draw(img)
    # Grid every 5 m
    for gx in np.arange(np.ceil(mlo[0] / 5) * 5, mhi[0], 5):
        x = (gx - mlo[0]) * scale; dr.line([(x, 0), (x, H)], fill=(40, 40, 40) if gx % 25 else (70, 70, 70))
    for gy in np.arange(np.ceil(mlo[1] / 5) * 5, mhi[1], 5):
        y = H - (gy - mlo[1]) * scale; dr.line([(0, y), (W, y)], fill=(40, 40, 40) if gy % 25 else (70, 70, 70))
    for tris, col, wd in ((v0, (255, 255, 255), 3), (cn, (255, 150, 0), 1), (c0, (255, 40, 40), 1)):
        if len(tris) == 0:
            continue
        for s in section(tris, zl):
            p = [((q[0] - mlo[0]) * scale, H - (q[1] - mlo[1]) * scale) for q in s]
            dr.line(p, fill=col, width=wd)
    dr.text((4, 4), 'world z %.1f (model %.1f)' % (z, zl), fill=(255, 255, 0))
    tiles.append(img)
cols = 4
rows = (len(tiles) + cols - 1) // cols
sheet = Image.new('RGB', (cols * (W + 6) + 6, rows * (H + 6) + 6), (60, 60, 60))
for i, t in enumerate(tiles):
    sheet.paste(t, (6 + (i % cols) * (W + 6), 6 + (i // cols) * (H + 6)))
sheet.save(os.path.join(out, name + '_slices.png'))
# Distance of the visual samples to the nearest collision, coloured on side views
Ca = np.concatenate([C0, Cn])
P, Wt, O = survey.samples(V0, 0.5, zcut)
d = geom.min_dist(P, Ca[:, 0], Ca[:, 1], Ca[:, 2], maxdist=20.0)
pl = it.local(P)
print('visual samples above the cut: %d, uncovered (>1.2 m) area %.0f m2' % (len(P), Wt[d > 1.2].sum()))
for b0, b1 in ((1.2, 2), (2, 4), (4, 8), (8, 1e9)):
    m = (d > b0) & (d <= b1)
    if m.any():
        print('  %4.1f-%-4s m: %6.0f m2, model z %.1f..%.1f, x %.1f..%.1f, y %.1f..%.1f' % (b0, '' if b1 > 1e8 else b1, Wt[m].sum(), pl[m, 2].min(), pl[m, 2].max(), pl[m, 0].min(), pl[m, 0].max(), pl[m, 1].min(), pl[m, 1].max()))
def dist_views(pl, d, near, front, back, title, path, res=0.5):
    """Top and side views of the model-space points pl coloured by d (grey up to near, then cyan, green, yellow, red at
    2, 4 and 8 m), drawn where they are front-most among the triangles front, over the triangles back in dark grey"""
    panels = []
    for view in ('top', 'h0', 'h90', 'h180', 'h270'):
        right, up, fwd = view_basis(view)
        corners = np.array([[x, y, zz] for x in (mlo[0], mhi[0]) for y in (mlo[1], mhi[1]) for zz in (mlo[2], mhi[2])])
        px0 = (corners @ right).min(); px1 = (corners @ right).max(); py0 = (corners @ up).min(); py1 = (corners @ up).max()
        Wd = int((px1 - px0) / res) + 1; Hd = int((py1 - py0) / res) + 1
        df = raster(front, right, up, fwd, px0, py0, res, Wd, Hd) if len(front) else np.full((Hd, Wd), np.inf)
        db = raster(back, right, up, fwd, px0, py0, res, Wd, Hd) if len(back) else np.full((Hd, Wd), np.inf)
        img = np.zeros((Hd, Wd, 3))
        img[np.isfinite(db)] = 90
        # Nearest point per pixel decides the colour (front-most along the view)
        ix = ((pl @ right - px0) / res).astype(int); iy = ((pl @ up - py0) / res).astype(int); dep = pl @ fwd
        for i in np.argsort(-dep):
            if 0 <= ix[i] < Wd and 0 <= iy[i] < Hd and dep[i] <= df[iy[i], ix[i]] + 0.5:
                dd = d[i]
                img[iy[i], ix[i]] = (200, 200, 200) if dd <= near else (0, 220, 255) if dd <= 2 else (0, 255, 0) if dd <= 4 else (255, 220, 0) if dd <= 8 else (255, 0, 0)
        panels.append((view, img[::-1].astype(np.uint8)))
    Hh = max(p.shape[0] for v, p in panels) + 40; Ww = sum(p.shape[1] for v, p in panels) + 6 * (len(panels) + 1)
    o = Image.new('RGB', (Ww, Hh), (24, 24, 24)); dr = ImageDraw.Draw(o)
    dr.text((6, 4), '%s  grey <%.1f  cyan -2  green 2-4  yellow 4-8  red 8+ m' % (title, near), fill=(255, 255, 255))
    x = 6
    for view, p in panels:
        o.paste(Image.fromarray(p), (x, 22)); dr.text((x, Hh - 16), view, fill=(200, 200, 200)); x += p.shape[1] + 6
    o.save(path)

dist_views(pl, d, 1.2, v0, v0, '%s: distance from the visual to the nearest collision' % name, os.path.join(out, name + '_dist.png'))
# Own collision exposed to view, coloured by its distance to the nearest visual (invisible walls stand out)
Va = np.concatenate([V0] + [survey.clip_tris(mp.inst[j].world(mp.vis_model(mp.inst[j].name)[0]), rlo - 3, rhi + 3) for j in nb])
P2, W2, O2 = survey.samples(C0, 0.5, zcut)
if len(P2):
    d2 = geom.min_dist(P2, Va[:, 0], Va[:, 1], Va[:, 2], maxdist=20.0)
    print('own collision above the cut: far (>1.5 m) from every visual %.0f m2 (hidden parts included)' % W2[d2 > 1.5].sum())
    dist_views(it.local(P2), d2, 1.5, np.concatenate([L(Va), c0, cn]), v0, '%s: own collision in view, distance to the nearest visual' % name,
               os.path.join(out, name + '_inv.png'))
