import sys, json
sys.path.insert(0, 'tools')
import ccn
from names import lookup
names = json.load(open('build/names.json'))
cn = {int(k): v for k, v in names['conds'].items()}; an = {int(k): v for k, v in names['acts'].items()}
d, c = ccn.parse('build/game.ccn')
oiname = {o['handle']: o.get('name', '?') for o in c['ois']}
fi = int(sys.argv[1]); a = int(sys.argv[2]); b = int(sys.argv[3])
f = c['frames'][fi]
# oiList index -> need rhOiList mapping: oiList in events is index into list of type>=2 objects in OIList order
objs = [o for o in c['ois'] if o['type'] >= 2]
def oiN(e):
    l = e['oiList']
    if l == -1: return '-'
    if l < 0: return 'Q%d' % (l & 0x7fff)
    return objs[l]['name'] if l < len(objs) else '?%d' % l
for i, g in enumerate(f['events']['groups'][a:b], a):
    print('G%d flags=%#x line=%d' % (i, g['flags'] & 0xffff, g['line']))
    for e in g['conds']:
        print('   C', lookup(cn, e['code']) or e['code'], 'oi=', oiN(e), 'fl=%d/%d' % (e['flags'], e['flags2']), 'p=', [(p['code'], p['data'][:24]) for p in e['params']])
    for e in g['acts']:
        print('   A', lookup(an, e['code']) or e['code'], 'oi=', oiN(e), 'p=', [(p['code'], p['data'][:24]) for p in e['params']])
