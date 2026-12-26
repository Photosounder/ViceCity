# Apply a list of collision fixes to models straight from the game files and write the override files
# usage: colfix.py <game dir> <fixes.txt> <out dir> [--only name,...]
# fixes.txt has one step per line (# starts a comment, the rest of the line is the note):
#   <model> <add|rebuild> [above=Z|auto] [below=Z] [box=x0,y0,x1,y1]... [gap=M] [far-area=A2] [floor-area=A2] [surface=N]
#           [skip=TEX,...]
# Heights and boxes are in model space. above=auto (the default) is the survey's cut height: 8 m above the
# lowest collision point of the model's first instance, at least 12 m above sea level, so ground-level collision
# (ramps over steps, curbs) stays as it is. Several lines for one model are applied in order, each to the
# result of the previous one. See colpatch.py for what add and rebuild do.
# Writes <out dir>/<model>.col (one COL1 record named after the model) and prints what changed.
import sys, os, argparse, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import gamedata, colfmt, meshes, colpatch

def read_fixes(path):
    """Steps as (model, mode, options, note) in file order"""
    steps = []
    for ln, line in enumerate(open(path), 1):
        body, _, note = line.partition('#')
        f = body.split()
        if not f:
            continue
        if len(f) < 2 or f[1] not in ('add', 'rebuild'):
            sys.exit('%s:%d: expected "<model> <add|rebuild> ..."' % (path, ln))
        opt = dict(above='auto', below=None, boxes=[], gap=1.0, far_area=2.0, floor_area=0.3, surface=None, skip=[])
        for kv in f[2:]:
            k, _, v = kv.partition('=')
            if k == 'box':
                opt['boxes'].append(tuple(float(x) for x in v.split(',')))
            elif k in ('above', 'below'):
                opt[k] = v if v == 'auto' else float(v)
            elif k in ('gap', 'far-area', 'floor-area'):
                opt[k.replace('-', '_')] = float(v)
            elif k == 'surface':
                opt[k] = int(v)
            elif k == 'skip':
                opt[k] += [t for t in v.split(',') if t]
            else:
                sys.exit('%s:%d: unknown option %s' % (path, ln, kv))
        steps.append((f[0].lower(), f[1], opt, note.strip()))
    return steps

def auto_above(g, name, col, vis):
    """The survey's cut height for the model's first exterior instance, in model space"""
    inst = [i for i in g.instances if i.name.lower() == name and i.area == 0] or [i for i in g.instances if i.name.lower() == name]
    if not inst:
        sys.exit('%s has no instance in the map' % name)
    it = inst[0]
    pts = col if len(col) else vis
    ground = max(4.0, it.world(pts)[:, :, 2].min())
    zcut = max(12.0, ground + 8.0)
    # Model-space height of the world cut plane below the instance origin (exact for rotations about z)
    return zcut - it.pos[2]

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('root'); ap.add_argument('fixes'); ap.add_argument('out')
    ap.add_argument('--only')
    a = ap.parse_args()
    steps = read_fixes(a.fixes)
    only = set(n.strip().lower() for n in a.only.split(',')) if a.only else None
    g = gamedata.Game(a.root)
    cols = g.collisions()
    os.makedirs(a.out, exist_ok=True)
    models = []
    for s in steps:
        if s[0] not in models and (only is None or s[0] in only):
            models.append(s[0])
    for name in models:
        if name not in cols:
            sys.exit('%s has no collision model in the game' % name)
        archive, orig = cols[name]
        v = g.visual(name)
        if v is None:
            sys.exit('%s has no DFF in gta3.img' % name)
        vis, mats = v
        m = orig
        print('%s (%s): %d tris, %d boxes, %d spheres' % (name, archive, len(orig.tris), len(orig.boxes), len(orig.spheres)))
        for mn, mode, opt, note in [s for s in steps if s[0] == name]:
            above = opt['above']
            if above == 'auto':
                above = auto_above(g, name, meshes.col_surfaces(m), vis)
            m, st = colpatch.patch(m, vis, mats, above, opt['below'], opt['boxes'], mode, opt['gap'], opt['far_area'],
                                   surface=opt['surface'], log=lambda t: print('    ' + t), skip=opt['skip'],
                                   floor_area=opt['floor_area'])
            print('  %s above %.2f%s%s: removed %d, clipped %d, added %d -> %d tris  %s' % (
                mode, above, '' if opt['below'] is None else ' below %.2f' % opt['below'],
                ' in %d box(es)' % len(opt['boxes']) if opt['boxes'] else '', st['removed'], st['clipped'], st['added'], len(m.tris), note))
        rec = colfmt.pack_record(m)
        # Write to a temporary name first so a failure never leaves a truncated override behind
        path = os.path.join(a.out, name + '.col')
        open(path + '.tmp', 'wb').write(rec)
        os.replace(path + '.tmp', path)
        if (m.bmin, m.bmax, m.radius) != (orig.bmin, orig.bmax, orig.radius):
            print('  bounds grew: box z %.2f..%.2f -> %.2f..%.2f, radius %.2f -> %.2f' % (orig.bmin[2], orig.bmax[2], m.bmin[2], m.bmax[2], orig.radius, m.radius))
        print('  wrote %s (%d bytes)' % (path, len(rec)))

if __name__ == '__main__':
    main()
