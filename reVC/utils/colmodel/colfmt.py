# COL1 ('COLL') archive reader/writer, matching what reVC's FileLoader_LoadCollisionModelP reads
import struct

class Surf:
    __slots__ = ('mat', 'flag', 'bright', 'light')
    def __init__(self, mat, flag, bright, light):
        self.mat, self.flag, self.bright, self.light = mat, flag, bright, light
    def pack(self):
        return struct.pack('<4B', self.mat, self.flag, self.bright, self.light)
    def tup(self):
        return (self.mat, self.flag, self.bright, self.light)

class ColModel:
    def __init__(self):
        self.name = ''
        self.radius = 0.0
        self.center = (0.0, 0.0, 0.0)
        self.bmin = (0.0, 0.0, 0.0)
        self.bmax = (0.0, 0.0, 0.0)
        self.spheres = []   # (radius, (x,y,z), Surf)
        self.lines = []     # raw 24-byte blobs (unused by the game)
        self.boxes = []     # ((min), (max), Surf)
        self.verts = []     # (x,y,z)
        self.tris = []      # (a,b,c, Surf)

def parse_body(name, b):
    m = ColModel()
    m.name = name
    o = 0
    m.radius, = struct.unpack_from('<f', b, o)
    m.center = struct.unpack_from('<3f', b, o+4)
    m.bmin = struct.unpack_from('<3f', b, o+16)
    m.bmax = struct.unpack_from('<3f', b, o+28)
    o += 40
    n, = struct.unpack_from('<I', b, o); o += 4
    for i in range(n):
        r, = struct.unpack_from('<f', b, o)
        c = struct.unpack_from('<3f', b, o+4)
        s = Surf(*struct.unpack_from('<4B', b, o+16))
        m.spheres.append((r, c, s)); o += 20
    n, = struct.unpack_from('<I', b, o); o += 4
    for i in range(n):
        m.lines.append(b[o:o+24]); o += 24
    n, = struct.unpack_from('<I', b, o); o += 4
    for i in range(n):
        mn = struct.unpack_from('<3f', b, o)
        mx = struct.unpack_from('<3f', b, o+12)
        s = Surf(*struct.unpack_from('<4B', b, o+24))
        m.boxes.append((mn, mx, s)); o += 28
    n, = struct.unpack_from('<I', b, o); o += 4
    for i in range(n):
        m.verts.append(struct.unpack_from('<3f', b, o)); o += 12
    n, = struct.unpack_from('<I', b, o); o += 4
    for i in range(n):
        a, bb, c = struct.unpack_from('<3I', b, o)
        s = Surf(*struct.unpack_from('<4B', b, o+12))
        m.tris.append((a, bb, c, s)); o += 16
    m.parsed_len = o
    return m

def read_archive(data):
    """Returns a list of (ColModel, raw_record_bytes) for every COLL record"""
    out = []
    o = 0
    while o + 8 <= len(data):
        ident = data[o:o+4]
        if ident != b'COLL':
            break
        size, = struct.unpack_from('<I', data, o+4)
        rec = data[o:o+8+size]
        name = data[o+8:o+32].split(b'\0')[0].decode('latin1')
        m = parse_body(name, data[o+32:o+8+size])
        m.rawname = data[o+8:o+32]
        m.record_size = size
        out.append((m, rec))
        o += 8 + size
    return out

def pack_body(m):
    b = bytearray()
    b += struct.pack('<f3f3f3f', m.radius, *m.center, *m.bmin, *m.bmax)
    b += struct.pack('<I', len(m.spheres))
    for r, c, s in m.spheres:
        b += struct.pack('<f3f', r, *c) + s.pack()
    b += struct.pack('<I', len(m.lines))
    for l in m.lines:
        b += l
    b += struct.pack('<I', len(m.boxes))
    for mn, mx, s in m.boxes:
        b += struct.pack('<3f3f', *mn, *mx) + s.pack()
    b += struct.pack('<I', len(m.verts))
    for v in m.verts:
        b += struct.pack('<3f', *v)
    b += struct.pack('<I', len(m.tris))
    for a, bb, c, s in m.tris:
        b += struct.pack('<3I', a, bb, c) + s.pack()
    return bytes(b)

def pack_record(m):
    nm = m.name.encode('latin1')[:23]
    nm = nm + b'\0' * (24 - len(nm))
    raw = getattr(m, 'rawname', None)
    if raw is not None and raw.split(b'\0')[0] == nm.split(b'\0')[0]:
        nm = raw
    body = pack_body(m)
    return b'COLL' + struct.pack('<I', 24 + len(body)) + nm + body
