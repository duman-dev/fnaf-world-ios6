import collections, sys, struct
sys.path.insert(0, 'tools')
import ccn
d, c = ccn.parse('/tmp/claude-1000/apkx/raw/res/raw/application.ccn')
types = collections.Counter(o['type'] for o in c['ois'])
print('OI types', dict(types))
cond = collections.Counter(); act = collections.Counter(); expc = collections.Counter(); par = collections.Counter()
ngroups = 0
for f in c['frames']:
    for g in f['events']['groups']:
        ngroups += 1
        for e in g['conds']:
            cond[(e['code'] >> 16, e['code'] & 0xffff)] += 1
            for p in e['params']: par[p['code']] += 1
        for e in g['acts']:
            act[(e['code'] >> 16, e['code'] & 0xffff)] += 1
            for p in e['params']: par[p['code']] += 1
print('groups', ngroups)
print('distinct conds', len(cond), 'total', sum(cond.values()))
print('distinct acts', len(act), 'total', sum(act.values()))
print('param types', dict(sorted(par.items())))
print('top conds', cond.most_common(40))
print('top acts', act.most_common(40))
mv = collections.Counter()
for o in c['ois']:
    for m in o.get('oc', {}).get('movements', []) if isinstance(o.get('oc'), dict) else []:
        mv[(m['type'], m.get('module'))] += 1
print('movements', dict(mv))
ext = collections.Counter()
for o in c['ois']:
    oc = o.get('oc')
    if o['type'] >= 32 and isinstance(oc, dict) and 'ext' in oc: ext[(o['type'], oc['ext']['id'])] += 1
print('ext objects (type,id)', dict(ext))
