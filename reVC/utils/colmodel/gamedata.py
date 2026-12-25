# The game's map as the loader sees it: IDE models, IPL instances, gta3.img, collision archives, DFF meshes
# usage (as a module): g = gamedata.Game(r'C:\msys\home\reVC\GTA reVC'); g.instances, g.visual(name) ...
import os, re, struct, math
import numpy as np
import colfmt, meshes

class Instance:
    __slots__ = ('id', 'name', 'area', 'pos', 'quat', 'ipl', 'line', 'R')
    def world(self, p):
        """Model-space points (...,3) to world space"""
        return p @ self.R.T + self.pos
    def local(self, p):
        """World-space points (...,3) to this instance's model space"""
        return (p - self.pos) @ self.R

def rotation(quat):
    """Rotation the game builds from an IPL quaternion: RwMatrixRotate(axis xyz, -2 acos(w)) (FileLoader_LoadObjectInstance)"""
    x, y, z, w = quat
    n = math.sqrt(x * x + y * y + z * z)
    if n < 1e-9:
        return np.eye(3)
    k = np.array([x, y, z]) / n
    t = -2.0 * math.acos(max(-1.0, min(1.0, w)))
    K = np.array([[0, -k[2], k[1]], [k[2], 0, -k[0]], [-k[1], k[0], 0]])
    return np.eye(3) + math.sin(t) * K + (1 - math.cos(t)) * (K @ K)

class Game:
    def __init__(self, root, dat='data\\gta_vc.dat'):
        self.root = root
        self.models = {}        # lower name -> dict(id, name, txd, kind, ide, flags)
        self.by_id = {}
        self.instances = []
        self.colfiles = []      # COLFILE archives outside the img
        ides, ipls = [], []
        for line in open(self.path(dat), encoding='latin1'):
            line = line.split('#')[0].strip()
            if line.upper().startswith('IDE '):
                ides.append(line[4:].strip())
            elif line.upper().startswith('IPL '):
                ipls.append(line[4:].strip())
            elif line.upper().startswith('COLFILE '):
                self.colfiles.append(line.split(None, 2)[2].strip())
        for f in ides:
            self._read_ide(f)
        for f in ipls:
            self._read_ipl(f)
        self.img = {}
        d = open(self.path('models\\gta3.dir'), 'rb').read()
        for i in range(0, len(d), 32):
            off, size = struct.unpack_from('<II', d, i)
            name = d[i+8:i+32].split(b'\0')[0].decode('latin1')
            self.img[name.lower()] = (off, size)
        self._cols = None

    def path(self, rel):
        return os.path.join(self.root, rel.replace('\\', os.sep))

    def _read_ide(self, rel):
        sec = None
        for line in open(self.path(rel), encoding='latin1'):
            line = line.split('#')[0].strip()
            if not line:
                continue
            if sec is None:
                sec = line.lower()
                continue
            if line.lower() == 'end':
                sec = None
                continue
            if sec in ('objs', 'tobj'):
                f = [x.strip() for x in line.split(',')]
                m = dict(id=int(f[0]), name=f[1], txd=f[2], kind=sec, ide=rel, flags=int(f[-3] if sec == 'tobj' else f[-1]))
                self.models[f[1].lower()] = m
                self.by_id[m['id']] = m

    def _read_ipl(self, rel):
        sec = None
        for line in open(self.path(rel), encoding='latin1'):
            line = line.split('#')[0].strip()
            if not line:
                continue
            if sec is None:
                sec = line.lower()
                continue
            if line.lower() == 'end':
                sec = None
                continue
            if sec != 'inst':
                continue
            f = [x.strip() for x in line.split(',')]
            if len(f) == 13:
                area = int(f[2]); f = f[:2] + f[3:]
            elif len(f) == 12:
                area = 0
            else:
                continue
            it = Instance()
            it.id = int(f[0]); it.name = f[1]; it.area = area
            it.pos = np.array([float(x) for x in f[2:5]])
            it.quat = tuple(float(x) for x in f[8:12])
            it.R = rotation(it.quat)
            it.ipl = rel; it.line = line
            self.instances.append(it)

    def read_img(self, name):
        off, size = self.img[name.lower()]
        with open(self.path('models\\gta3.img'), 'rb') as f:
            f.seek(off * 2048)
            return f.read(size * 2048)

    def collisions(self):
        """lower model name -> (archive name, ColModel) for every record of every .col archive the game loads"""
        if self._cols is None:
            self._cols = {}
            for rel in self.colfiles:
                for m, raw in colfmt.read_archive(open(self.path(rel), 'rb').read()):
                    self._cols.setdefault(m.name.lower(), (os.path.basename(rel), m))
            for name in sorted(self.img):
                if name.endswith('.col'):
                    for m, raw in colfmt.read_archive(self.read_img(name)):
                        self._cols.setdefault(m.name.lower(), (name, m))
        return self._cols

    def visual(self, name, cache_dir=None):
        """Visual triangles (n,3,3) and texture names of a model's DFF, or None when it has none"""
        key = name.lower() + '.dff'
        if key not in self.img:
            return None
        if cache_dir:
            cp = os.path.join(cache_dir, name.lower() + '.npz')
            if os.path.exists(cp):
                z = np.load(cp, allow_pickle=False)
                return z['tris'], list(z['mats'])
        g, clump = meshes.pick_geometry_bytes(self.read_img(key), None)
        tris, mats = meshes.visual_of(g)
        if cache_dir:
            os.makedirs(cache_dir, exist_ok=True)
            np.savez(cp, tris=tris, mats=np.array([m or '' for m in mats]))
        return tris, mats
