import collections, sys, struct, json
sys.path.insert(0, 'tools')
import ccn
from names import lookup
names = json.load(open('build/names.json'))
cn = {int(k): v for k, v in names['conds'].items()}; an = {int(k): v for k, v in names['acts'].items()}; en = {int(k): v for k, v in names['exps'].items()}
d, c = ccn.parse('/tmp/claude-1000/apkx/raw/res/raw/application.ccn')
EXPR_PARAMS = {15, 22, 23, 27, 28, 45, 46, 52, 53, 54, 59, 62}
cc = collections.Counter(); ac = collections.Counter(); ec = collections.Counter()
for f in c['frames']:
    for g in f['events']['groups']:
        for e in g['conds']: cc[lookup(cn, e['code']) or 'EXT%d' % e['code']] += 1
        for e in g['acts']: ac[lookup(an, e['code']) or 'EXT%d' % e['code']] += 1
        for e in g['conds'] + g['acts']:
            for p in e['params']:
                if p['code'] in EXPR_PARAMS:
                    b = bytes.fromhex(p['data']); q = 2
                    while q < len(b):
                        code, = struct.unpack_from('<i', b, q)
                        if code == 0: break
                        sz, = struct.unpack_from('<H', b, q + 4)
                        ec[lookup(en, code) or 'EXT%d' % code] += 1; q += max(sz, 6)
json.dump(dict(conds=cc, acts=ac, exps=ec), open('build/used.json', 'w'))
print(len(cc), len(ac), len(ec))
