# See-through maps of a visual model against its collision model, written as PNG
# usage: seethrough.py <model.dff> <file.col> [model] [--out PREFIX] [--res M] [--zmin Z] [--view V]...
#   file.col  an archive (give the model name) or a one-record override file
#   --view    top, or h<deg> for a horizontal view looking along direction <deg> in model space
#             (default: top h0 h45 h90 h135)
# Colours: red = the ray hits the collision but goes straight through the visual model (blocked gaps),
# yellow = collision more than 1.5 m in front of the visual surface, cyan = visual with no collision
# behind it, grey = both, shaded by visual depth. Prints the pixel count of each colour.
import sys, os, struct, zlib, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import meshes

def write_png(path, img):
    h, w, _ = img.shape
    raw = b''.join(b'\0' + img[y].astype(np.uint8).tobytes() for y in range(h))
    def chunk(t, d):
        c = struct.pack('>I', len(d)) + t + d
        return c + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
    png += chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b'')
    open(path, 'wb').write(png)

def view_basis(view):
    """Returns right, up, forward (unit vectors in model space)"""
    if view == 'top':
        return np.array([1., 0, 0]), np.array([0., 1, 0]), np.array([0., 0, -1])
    a = np.radians(float(view[1:]))
    fwd = np.array([np.cos(a), np.sin(a), 0.])
    right = np.array([np.sin(a), -np.cos(a), 0.])
    return right, np.array([0., 0, 1]), fwd

def raster(tris, right, up, fwd, x0, y0, res, W, H):
    """Nearest depth along fwd per pixel (inf where no triangle covers it)"""
    depth = np.full((H, W), np.inf)
    P = np.stack([(tris @ right - x0) / res, (tris @ up - y0) / res, tris @ fwd], -1)
    for t in P:
        xs, ys, zs = t[:, 0], t[:, 1], t[:, 2]
        ix0 = max(int(np.floor(xs.min())), 0); ix1 = min(int(np.ceil(xs.max())), W - 1)
        iy0 = max(int(np.floor(ys.min())), 0); iy1 = min(int(np.ceil(ys.max())), H - 1)
        if ix0 > ix1 or iy0 > iy1:
            continue
        gx, gy = np.meshgrid(np.arange(ix0, ix1 + 1) + 0.5, np.arange(iy0, iy1 + 1) + 0.5)
        (ax, ay), (bx, by), (cx, cy) = t[0, :2], t[1, :2], t[2, :2]
        den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
        if abs(den) < 1e-12:
            continue
        l1 = ((by - cy) * (gx - cx) + (cx - bx) * (gy - cy)) / den
        l2 = ((cy - ay) * (gx - cx) + (ax - cx) * (gy - cy)) / den
        l3 = 1 - l1 - l2
        m = (l1 >= -1e-6) & (l2 >= -1e-6) & (l3 >= -1e-6)
        if not m.any():
            continue
        z = l1 * zs[0] + l2 * zs[1] + l3 * zs[2]
        sub = depth[iy0:iy1 + 1, ix0:ix1 + 1]
        np.copyto(sub, np.minimum(sub, np.where(m, z, np.inf)))
    return depth

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dff')
    ap.add_argument('col')
    ap.add_argument('model', nargs='?')
    ap.add_argument('--out', default='seethrough')
    ap.add_argument('--res', type=float, default=0.4, help='metres per pixel')
    ap.add_argument('--zmin', type=float, help='lowest z drawn in side views')
    ap.add_argument('--view', action='append')
    a = ap.parse_args()
    vis, mats = meshes.load_visual(a.dff)
    col = meshes.col_tris(meshes.load_col(a.col, a.model))
    for view in a.view or ['top', 'h0', 'h45', 'h90', 'h135']:
        right, up, fwd = view_basis(view)
        allp = np.concatenate([vis.reshape(-1, 3), col.reshape(-1, 3)])
        x0 = (allp @ right).min() - 2; x1 = (allp @ right).max() + 2
        y0 = (allp @ up).min() - 2; y1 = (allp @ up).max() + 2
        if a.zmin is not None and view != 'top':
            y0 = a.zmin
        W = int((x1 - x0) / a.res) + 1; H = int((y1 - y0) / a.res) + 1
        dv = raster(vis, right, up, fwd, x0, y0, a.res, W, H)
        dc = raster(col, right, up, fwd, x0, y0, a.res, W, H)
        img = np.zeros((H, W, 3))
        hv = np.isfinite(dv); hc = np.isfinite(dc)
        # Grey shading by visual depth
        lo = np.nanmin(np.where(hv, dv, np.nan)); hi = np.nanmax(np.where(hv, dv, np.nan))
        sh = np.where(hv, 230 - 170 * (dv - lo) / max(hi - lo, 1e-6), 0)
        img[..., 0] = sh; img[..., 1] = sh; img[..., 2] = sh
        # Red: the ray hits the collision but goes straight through the visual model
        only_c = hc & ~hv
        img[only_c] = (255, 0, 0)
        # Yellow: the collision surface is more than 1.5 m in front of the visual surface
        front = hc & hv & (dc < dv - 1.5)
        img[front] = img[front] * 0.4 + np.array([255, 200, 0]) * 0.6
        # Cyan: the visual is hit but the collision is not
        only_v = hv & ~hc
        img[only_v] = img[only_v] * 0.4 + np.array([0, 200, 255]) * 0.6
        path = '%s_%s.png' % (a.out, view)
        write_png(path, img[::-1])
        print('%-5s %4dx%-4d left %.2f bottom %.2f (model units, %.2f m/px)  red %d  yellow %d  cyan %d  -> %s' % (view, W, H, x0, y0, a.res, int(only_c.sum()), int(front.sum()), int(only_v.sum()), path))

main()
