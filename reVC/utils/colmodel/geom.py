# Geometry helpers: point-triangle distances, triangle sampling, ray parity solidity and game normals
import numpy as np

def closest_dist(P, A, B, C):
    """Distances from points P (n,3) to every triangle (m,3 each), returns (n,m) array"""
    P = P[:, None, :]
    ab = (B - A)[None]; ac = (C - A)[None]
    ap = P - A[None]
    d1 = (ab * ap).sum(-1); d2 = (ac * ap).sum(-1)
    bp = P - B[None]
    d3 = (ab * bp).sum(-1); d4 = (ac * bp).sum(-1)
    cp = P - C[None]
    d5 = (ab * cp).sum(-1); d6 = (ac * cp).sum(-1)
    va = d3 * d6 - d5 * d4
    vb = d5 * d2 - d1 * d6
    vc = d1 * d4 - d3 * d2
    denom = va + vb + vc
    denom = np.where(np.abs(denom) < 1e-20, 1e-20, denom)
    v = vb / denom; w = vc / denom
    # Interior projection by default
    Q = A[None] + ab * v[..., None] + ac * w[..., None]
    # Edge and vertex regions, applied from least to most specific
    def put(mask, val):
        nonlocal Q
        Q = np.where(mask[..., None], val, Q)
    # Edge BC
    m = (va <= 0) & ((d4 - d3) >= 0) & ((d5 - d6) >= 0)
    t = (d4 - d3) / np.where(((d4 - d3) + (d5 - d6)) == 0, 1e-20, (d4 - d3) + (d5 - d6))
    put(m, B[None] + (C - B)[None] * t[..., None])
    # Edge AC
    m = (vb <= 0) & (d2 >= 0) & (d6 <= 0)
    t = d2 / np.where((d2 - d6) == 0, 1e-20, d2 - d6)
    put(m, A[None] + ac * t[..., None])
    # Edge AB
    m = (vc <= 0) & (d1 >= 0) & (d3 <= 0)
    t = d1 / np.where((d1 - d3) == 0, 1e-20, d1 - d3)
    put(m, A[None] + ab * t[..., None])
    # Vertices
    put((d6 >= 0) & (d5 <= d6), np.broadcast_to(C[None], Q.shape))
    put((d3 >= 0) & (d4 <= d3), np.broadcast_to(B[None], Q.shape))
    put((d1 <= 0) & (d2 <= 0), np.broadcast_to(A[None], Q.shape))
    return np.sqrt(((P - Q) ** 2).sum(-1))

def min_dist(P, A, B, C, chunk=256, maxdist=None):
    out = np.empty(len(P))
    lo = np.minimum(np.minimum(A, B), C); hi = np.maximum(np.maximum(A, B), C)
    for i in range(0, len(P), chunk):
        p = P[i:i+chunk]
        if maxdist is not None:
            pl = p.min(0) - maxdist; ph = p.max(0) + maxdist
            sel = np.all(hi >= pl, 1) & np.all(lo <= ph, 1)
            if not sel.any():
                out[i:i+chunk] = np.inf
                continue
            d = closest_dist(p, A[sel], B[sel], C[sel])
        else:
            d = closest_dist(p, A, B, C)
        out[i:i+chunk] = d.min(1)
    return out

def sample_tri(a, b, c, spacing):
    """Roughly uniform barycentric samples over a triangle with the given spacing"""
    L = max(np.linalg.norm(b - a), np.linalg.norm(c - a), np.linalg.norm(c - b))
    n = max(1, int(np.ceil(L / spacing)))
    pts = []
    for i in range(n + 1):
        for j in range(n + 1 - i):
            u = (i + 1/3) / (n + 1); v = (j + 1/3) / (n + 1)
            if u + v <= 1:
                pts.append(a + (b - a) * u + (c - a) * v)
    if not pts:
        pts.append((a + b + c) / 3)
    return np.array(pts)

RAY_DIRS = [np.array(v, float) / np.linalg.norm(v) for v in
            [(0.123, 0.371, 0.92), (0.9, -0.31, 0.3), (-0.5, 0.8, -0.33), (-0.7, -0.6, 0.4), (0.2, -0.95, -0.25)]]

def solid_votes(tris, p):
    """How many of 5 rays from p cross the triangle soup an odd number of times (4 or 5: p is inside a solid)"""
    A, B, C = tris[:, 0], tris[:, 1], tris[:, 2]
    e1 = B - A; e2 = C - A
    s = p - A
    q = np.cross(s, e1)
    votes = 0
    for d in RAY_DIRS:
        h = np.cross(np.broadcast_to(d, e2.shape), e2)
        a = (e1 * h).sum(1)
        ok = np.abs(a) > 1e-9
        f = np.where(ok, 1 / np.where(ok, a, 1), 0)
        u = f * (s * h).sum(1)
        v = f * (q * d).sum(1)
        t = f * (e2 * q).sum(1)
        votes += int((ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-4)).sum()) & 1
    return votes

def game_normal(a, b, c):
    """Triangle normal as the game computes it (ColTrianglePlane_Set): (c-a) x (b-a), normalised"""
    n = np.cross(np.asarray(c, float) - a, np.asarray(b, float) - a)
    return n / (np.linalg.norm(n) + 1e-12)
