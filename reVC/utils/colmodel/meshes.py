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

def pick_geometry(path):
    """The DFF geometry the game draws at full detail, with the clump data.
    Building (simple) models get a new identity frame per atomic in FileLoader_FindRelatedModelInfoCB,
    so the raw geometry vertices are already in model space and frame transforms are ignored here."""
    frames, fnames, geoms, atomics = dff.read_clump(open(path, 'rb').read())
    gi = atomics[0][1] if atomics else 0
    if len(atomics) > 1:
        # Prefer the atomic without a LOD suffix, or the _L0 one
        for fi, g in atomics:
            nm = fnames[fi] if fi < len(fnames) and fnames[fi] else ''
            if not re.search(r'_[lL][1-9]\d*$', nm):
                gi = g
                break
        print('note: %s has %d atomics, using geometry %d' % (path, len(atomics), gi))
    return geoms[gi], (frames, fnames, geoms, atomics)

def load_visual(path):
    """Visual triangles as an (n,3,3) array and the texture name of each triangle"""
    g, clump = pick_geometry(path)
    V = np.array(g.verts, float)
    T = np.array([t[:3] for t in g.tris], int)
    mats = [g.materials[t[3]][0] if t[3] < len(g.materials) else None for t in g.tris]
    return np.stack([V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]], 1), mats
