# Builds a test model_override folder with valid and broken override files (used by run.sh)
# usage: mkcases.py <root dir> <valid override .col>
import sys, os, struct
root, valid = sys.argv[1], sys.argv[2]
d = os.path.join(root, 'model_override')
os.makedirs(d, exist_ok=True)
v = open(valid, 'rb').read()
body = v[32:]

def rec(name, body, ident=b'COLL'):
    nm = name.encode()[:23]
    nm += b'\0' * (24 - len(nm))
    return ident + struct.pack('<I', 24 + len(body)) + nm + body

# A valid copy under a different model name, record named like the file
open(os.path.join(d, 'goodmodel.col'), 'wb').write(rec('goodmodel', body))
# Record named differently from the file: the first record is used
open(os.path.join(d, 'renamed.col'), 'wb').write(rec('somethingelse', body))
# Two records, the second one named like the file wins
open(os.path.join(d, 'second.col'), 'wb').write(rec('first', body[:]) + rec('second', body))
# COL2 header: not supported
open(os.path.join(d, 'col2model.col'), 'wb').write(rec('col2model', body, b'COL2'))
# Truncated record
open(os.path.join(d, 'truncated.col'), 'wb').write(rec('truncated', body)[:-100])
# Triangle index out of range
b = bytearray(body)
o = 40
for es in (20, 24, 28):
    n, = struct.unpack_from('<h', b, o); o += 4 + max(n, 0) * es
nv, = struct.unpack_from('<h', b, o); o += 4 + nv * 12
o += 4
struct.pack_into('<i', b, o, nv)
open(os.path.join(d, 'badindex.col'), 'wb').write(rec('badindex', bytes(b)))
# Vertex count larger than the data
b = bytearray(body)
o = 40
for es in (20, 24, 28):
    n, = struct.unpack_from('<h', b, o); o += 4 + max(n, 0) * es
struct.pack_into('<h', b, o, 30000)
open(os.path.join(d, 'badcount.col'), 'wb').write(rec('badcount', bytes(b)))
# Wrong extension and a directory named like an override: both ignored
open(os.path.join(d, 'cola.cola'), 'wb').write(rec('cola', body))
os.makedirs(os.path.join(d, 'dirmodel.col'), exist_ok=True)
# Empty file
open(os.path.join(d, 'empty.col'), 'wb').write(b'')
# Upper case file name, lower case lookup
open(os.path.join(d, 'UPPER.COL'), 'wb').write(rec('UPPER', body))
print('cases written to', d)
