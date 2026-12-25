# Extract entries from a GTA VC IMG v1 archive (.dir + .img), or list them
# usage: imgx.py <gta3.dir> <gta3.img> <outdir> name...     (names are case-insensitive, e.g. nbeachbt.col)
#        imgx.py <gta3.dir> --list [substring]
import struct, sys, os

def read_dir(dirpath):
    d = open(dirpath, 'rb').read()
    out = []
    for i in range(0, len(d), 32):
        off, size = struct.unpack_from('<II', d, i)
        name = d[i+8:i+32].split(b'\0')[0].decode('latin1')
        out.append((name, off, size))
    return out

def main():
    if len(sys.argv) >= 3 and sys.argv[2] == '--list':
        sub = sys.argv[3].lower() if len(sys.argv) > 3 else ''
        for name, off, size in read_dir(sys.argv[1]):
            if sub in name.lower():
                print('%-24s offset %8d sectors %6d' % (name, off, size))
        return
    if len(sys.argv) < 5:
        raise SystemExit(__doc__ or 'usage: imgx.py <gta3.dir> <gta3.img> <outdir> name...')
    dirpath, imgpath, outdir = sys.argv[1:4]
    wanted = {w.lower() for w in sys.argv[4:]}
    os.makedirs(outdir, exist_ok=True)
    found = set()
    with open(imgpath, 'rb') as f:
        for name, off, size in read_dir(dirpath):
            if name.lower() in wanted:
                # Entries are padded to whole 2048-byte sectors
                f.seek(off * 2048)
                data = f.read(size * 2048)
                open(os.path.join(outdir, name), 'wb').write(data)
                found.add(name.lower())
                print('%s: %d bytes' % (name, len(data)))
    for w in sorted(wanted - found):
        print('not found:', w)

main()
