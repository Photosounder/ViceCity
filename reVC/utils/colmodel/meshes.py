# Loading helpers shared by the tools: collision models from .col files, visual meshes from DFF files
import re
import numpy as np
import colfmt, dff

def load_col(path, model=None):
    """The ColModel named model (case-insensitive) in a .col archive or override file.
    Without a model name the file must hold a single record."""
    recs = colfmt.read_archive(open(path, 'rb').read())
    if model is None:
        if len(recs) != 1:
            raise SystemExit('%s holds %d records, give a model name' % (path, len(recs)))
        return recs[0][0]
    for m, raw in recs:
        if m.name.lower() == model.lower():
            return m
    raise SystemExit('no record named %s in %s' % (model, path))

def load_col_raw(path, model):
    """The exact bytes of a model's record (header included) in a .col archive"""
    for m, raw in colfmt.read_archive(open(path, 'rb').read()):
        if m.name.lower() == model.lower():
            return raw
    raise SystemExit('no record named %s in %s' % (model, path))

def col_tris(m):
    """Collision triangles as an (n,3,3) array"""
    V = np.array(m.verts, float).reshape(-1, 3)
    T = np.array([t[:3] for t in m.tris], int).reshape(-1, 3)
    return np.stack([V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]], 1)

def box_tris(mn, mx):
    """The 12 triangles of an axis-aligned box, facing outward with the game's normal (c-a)x(b-a)"""
    x = (mn[0], mx[0]); y = (mn[1], mx[1]); z = (mn[2], mx[2])
    P = np.array([[x[i & 1], y[(i >> 1) & 1], z[i >> 2]] for i in range(8)], float)
    quads = [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)]
    T = []
    for a, b, c, d in quads:
        # Quads are listed counter-clockwise seen from outside; the game wants clockwise
        T += [(P[a], P[c], P[b]), (P[a], P[d], P[c])]
    return np.array(T)

def sphere_tris(c, r, levels=1):
    """A sphere as a subdivided octahedron (32 triangles at level 1), same winding as box_tris"""
    V = [np.array(v, float) for v in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1))]
    T = [(V[4], V[2], V[0]), (V[4], V[1], V[2]), (V[4], V[3], V[1]), (V[4], V[0], V[3]),
         (V[5], V[0], V[2]), (V[5], V[2], V[1]), (V[5], V[1], V[3]), (V[5], V[3], V[0])]
    for _ in range(levels):
        N = []
        for a, b, d in T:
            ab = (a + b) / np.linalg.norm(a + b); bd = (b + d) / np.linalg.norm(b + d); da = (d + a) / np.linalg.norm(d + a)
            N += [(a, ab, da), (ab, b, bd), (da, bd, d), (ab, bd, da)]
        T = N
    return np.array(T) * r + np.asarray(c, float)

def col_surfaces(m):
    """Every collision surface of a model as an (n,3,3) array: triangles, then boxes and spheres as triangles"""
    parts = [col_tris(m)]
    parts += [box_tris(mn, mx) for mn, mx, s in m.boxes]
    parts += [sphere_tris(c, r) for r, c, s in m.spheres]
    return np.concatenate(parts) if len(parts) > 1 else parts[0]

def pick_geometry(path):
    """The DFF geometry the game draws at full detail, with the clump data.
    Building (simple) models get a new identity frame per atomic in FileLoader_FindRelatedModelInfoCB,
    so the raw geometry vertices are already in model space and frame transforms are ignored here."""
    return pick_geometry_bytes(open(path, 'rb').read(), path)

def pick_geometry_bytes(data, label='dff'):
    """Same as pick_geometry for DFF bytes already in memory"""
    frames, fnames, geoms, atomics = dff.read_clump(data)
    gi = atomics[0][1] if atomics else 0
    if len(atomics) > 1:
        # Prefer the atomic without a LOD suffix, or the _L0 one
        for fi, g in atomics:
            nm = fnames[fi] if fi < len(fnames) and fnames[fi] else ''
            if not re.search(r'_[lL][1-9]\d*$', nm):
                gi = g
                break
        if label is not None:
            print('note: %s has %d atomics, using geometry %d' % (label, len(atomics), gi))
    return geoms[gi], (frames, fnames, geoms, atomics)

def load_visual(path):
    """Visual triangles as an (n,3,3) array and the texture name of each triangle"""
    g, clump = pick_geometry(path)
    return visual_of(g)

def visual_of(g):
    """Triangles (n,3,3) and texture names of a parsed geometry"""
    V = g.vert_arr
    T = g.tri_arr[:, :3]
    mats = [g.materials[m][0] if m < len(g.materials) else None for m in g.tri_arr[:, 3].tolist()]
    if len(T) == 0 or len(V) == 0:
        return np.zeros((0, 3, 3)), []
    return np.stack([V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]], 1), mats
