import sys, json
sys.path.insert(0, 'tools')
import ccn
from names import lookup
names = json.load(open('build/names.json'))
cn = {int(k): v for k, v in names['conds'].items()}
d, c = ccn.parse('/tmp/claude-1000/apkx/raw/res/raw/application.ccn')
import collections
fl = collections.Counter()
for fi, f in enumerate(c['frames']):
    for i, g in enumerate(f['events']['groups']):
        names_ = [lookup(cn, e['code']) for e in g['conds']]
        fl[(g['flags'] & 0xffff, names_[0] == 'CND_STARTCHILDEVENT' if names_ else None)] += 1
for k, v in sorted(fl.items()): print(hex(k[0]), k[1], v)
