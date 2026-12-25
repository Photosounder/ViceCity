# Orthographic rasterisation of triangle soups (nearest depth along a view direction), and PNG output
import struct, zlib
import numpy as np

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
