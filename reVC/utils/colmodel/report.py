# HTML review page for a survey: one row per model with its numbers, verdict and image
# usage: report.py <survey out dir> [--verdicts verdicts.csv] [--after DIR] [--min-score M] [--title T]
#   verdicts.csv  optional columns model,verdict,note (what was decided for each model)
#   --after       a second survey of the fixed models (survey.py --only ... --overrides ...): its numbers and
#                 image are shown next to the original ones
#   --min-score   leave out models scoring less (uncov + ghost), unless they have a verdict
# Writes <survey out dir>/report.html next to survey.csv and img/ (images of --after are linked from there).
import sys, os, csv, html, argparse

def best_rows(path):
    """The highest-scoring instance of each model, in survey order"""
    rows, seen = [], set()
    for r in csv.DictReader(open(path)):
        k = r['model'].lower()
        if k not in seen and r.get('score'):
            seen.add(k)
            rows.append(r)
    return rows

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dir')
    ap.add_argument('--verdicts')
    ap.add_argument('--after')
    ap.add_argument('--min-score', type=float, default=0.0)
    ap.add_argument('--title', default='Collision survey')
    a = ap.parse_args()
    rows = best_rows(os.path.join(a.dir, 'survey.csv'))
    verdicts = {}
    if a.verdicts:
        for v in csv.DictReader(open(a.verdicts)):
            verdicts[v['model'].lower()] = v
    after = {}
    if a.after:
        after = {r['model'].lower(): r for r in best_rows(os.path.join(a.after, 'survey.csv'))}
        after_img = os.path.relpath(os.path.join(a.after, 'img'), a.dir).replace('\\', '/')
    out = ['<!doctype html><meta charset="utf-8"><title>%s</title>' % html.escape(a.title),
           '<style>body{font:13px sans-serif;background:#111;color:#ddd} table{border-collapse:collapse} '
           'td,th{border-bottom:1px solid #333;padding:4px 8px;vertical-align:top;text-align:left} '
           'img{max-width:1500px;display:block;margin:4px 0 12px} .v{font-weight:bold} a{color:#8cf}</style>',
           '<h1>%s</h1>' % html.escape(a.title),
           '<p>uncov = visual area (m2) with no collision within 1.2 m; ghost = collision area seen from outside with no '
           'visual along the line of sight (largest over the views); topdef = roof area where the visual is more than '
           '2 m above all collision. Only what is above the cut height (8 m over the lowest collision) counts. Heights '
           'are world z. Images: top view (orange visual above collision, blue collision above visual, magenta collision '
           'without visual) and side views along the model axes (red collision without visual, cyan visual without '
           'collision).%s</p>' % (' A second image and the numbers after the arrow are with the fix.' if after else ''),
           '<table><tr><th>#</th><th>model</th><th>verdict</th><th>uncov</th><th>ghost</th><th>topdef</th><th>vis top</th><th>col top</th><th>where</th></tr>']
    shown = [r for r in rows if float(r['score']) >= a.min_score or r['model'].lower() in verdicts]

    def num(r, k):
        f = after.get(r['model'].lower())
        return r[k] + (' &rarr; ' + f[k] if f else '')

    for n, r in enumerate(shown, 1):
        v = verdicts.get(r['model'].lower(), {})
        out.append('<tr><td>%d</td><td><a href="#%s">%s</a></td><td class="v">%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s %s, %s, %s</td></tr>' % (
            n, html.escape(r['model']), html.escape(r['model']), html.escape(v.get('verdict', '')), num(r, 'uncov'), num(r, 'ghost'),
            num(r, 'topdef'), r['vis_top'], num(r, 'col_top'), html.escape(r['ipl']), r['x'], r['y'], r['z']))
    out.append('</table>')
    for n, r in enumerate(shown, 1):
        v = verdicts.get(r['model'].lower(), {})
        out.append('<h3 id="%s">%d. %s <span class="v">%s</span></h3><div>%s</div>' % (
            html.escape(r['model']), n, html.escape(r['model']), html.escape(v.get('verdict', '')), html.escape(v.get('note', ''))))
        out.append('<img loading="lazy" src="img/%s.png">' % html.escape(r['model'].lower()))
        if r['model'].lower() in after:
            out.append('<div>with the fix:</div><img loading="lazy" src="%s/%s.png">' % (after_img, html.escape(r['model'].lower())))
    path = os.path.join(a.dir, 'report.html')
    open(path + '.tmp', 'w', encoding='utf-8', newline='\n').write('\n'.join(out))
    os.replace(path + '.tmp', path)
    print('wrote', path, len(shown), 'models')

if __name__ == '__main__':
    main()
