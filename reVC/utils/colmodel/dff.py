# Minimal RenderWare DFF reader (clump: frames, geometries with triangles/materials, atomics)
import struct

def chunks(d, o, end):
    while o + 12 <= end:
        t, s, v = struct.unpack_from('<III', d, o)
        yield t, s, v, o + 12
        o += 12 + s

def libver(v):
    if v & 0xFFFF0000:
        return (v >> 14 & 0x3FF00) + 0x30000 | (v >> 16 & 0x3F)
    return v << 8

def read_string(d, o, s):
    return d[o:o+s].split(b'\0')[0].decode('latin1')

class Geometry:
    pass

def read_material(d, o, end):
    tex = None
    for t, s, v, p in chunks(d, o, end):
        if t == 0x01:
            flags, = struct.unpack_from('<I', d, p)
            col = struct.unpack_from('<4B', d, p+4)
            textured, = struct.unpack_from('<I', d, p+12)
        elif t == 0x06:
            names = []
            for t2, s2, v2, p2 in chunks(d, p, p+s):
                if t2 == 0x02:
                    names.append(read_string(d, p2, s2))
            tex = names[0] if names else None
    return tex, col

def read_geometry(d, o, end):
    g = Geometry()
    it = chunks(d, o, end)
    t, s, v, p = next(it)
    assert t == 0x01
    lv = libver(v)
    flags, ntri, nvert, nmorph = struct.unpack_from('<IIII', d, p)
    g.flags = flags
    q = p + 16
    if lv < 0x34000:
        q += 12
    native = flags & 0x01000000
    assert not native
    numuv = (flags >> 16) & 0xFF
    if numuv == 0:
        numuv = 2 if flags & 0x80 else (1 if flags & 0x04 else 0)
    if flags & 0x08:
        q += 4 * nvert
    q += 8 * nvert * numuv
    g.tris = []
    for i in range(ntri):
        a, b, mat, c = struct.unpack_from('<4H', d, q)
        # librw: v01 = (a | b<<16): v[0]=b, v[1]=a ; v2id: v[2]=c, matId=mat
        g.tris.append((b, a, c, mat))
        q += 8
    g.verts = []
    for mt in range(nmorph):
        sph = struct.unpack_from('<4f', d, q); q += 16
        hasv, hasn = struct.unpack_from('<II', d, q); q += 8
        vs = []
        if hasv:
            for i in range(nvert):
                vs.append(struct.unpack_from('<3f', d, q)); q += 12
        if hasn:
            q += 12 * nvert
        if mt == 0:
            g.verts = vs
            g.sphere = sph
    g.materials = []
    for t, s, v, p in it:
        if t == 0x08:
            mats = []
            for t2, s2, v2, p2 in chunks(d, p, p+s):
                if t2 == 0x07:
                    mats.append(read_material(d, p2, p2+s2))
            g.materials = mats
    return g

def read_clump(d):
    t, s, v, p = struct.unpack_from('<III', d, 0) + (12,)
    assert t == 0x10
    frames = []
    framenames = []
    geoms = []
    atomics = []
    for t, s, v, p in chunks(d, 12, 12 + s):
        if t == 0x0E:
            it = chunks(d, p, p+s)
            t2, s2, v2, p2 = next(it)
            n, = struct.unpack_from('<I', d, p2)
            q = p2 + 4
            for i in range(n):
                rot = struct.unpack_from('<9f', d, q)
                pos = struct.unpack_from('<3f', d, q+36)
                parent, fl = struct.unpack_from('<iI', d, q+48)
                frames.append((rot, pos, parent))
                q += 56
            for t2, s2, v2, p2 in it:
                if t2 == 0x03:
                    nm = None
                    for t3, s3, v3, p3 in chunks(d, p2, p2+s2):
                        if t3 == 0x253F2FE:
                            nm = read_string(d, p3, s3)
                    framenames.append(nm)
        elif t == 0x1A:
            it = chunks(d, p, p+s)
            t2, s2, v2, p2 = next(it)
            for t2, s2, v2, p2 in it:
                if t2 == 0x0F:
                    geoms.append(read_geometry(d, p2, p2+s2))
        elif t == 0x14:
            it = chunks(d, p, p+s)
            t2, s2, v2, p2 = next(it)
            fi, gi, fl, _ = struct.unpack_from('<4I', d, p2)
            atomics.append((fi, gi))
    return frames, framenames, geoms, atomics
