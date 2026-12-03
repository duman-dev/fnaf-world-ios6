import collections, sys, struct, json
sys.path.insert(0, 'tools')
import ccn
names = json.load(open('build/names.json'))
from names import lookup
cn = {int(k): v for k, v in names['conds'].items()}; an = {int(k): v for k, v in names['acts'].items()}; en = {int(k): v for k, v in names['exps'].items()}
d, c = ccn.parse('/tmp/claude-1000/apkx/raw/res/raw/application.ccn')
EXPR_PARAMS = {15, 22, 23, 27, 28, 45, 46, 52, 53, 54, 59, 62}
cc = collections.Counter(); ac = collections.Counter(); ec = collections.Counter(); miss = collections.Counter()
def toks(data):
    b = bytes.fromhex(data); p = 2; out = []
    while p < len(b):
        code, = struct.unpack_from('<i', b, p)
        if code == 0: out.append((0, b'')); break
        sz, = struct.unpack_from('<H', b, p + 4)
        out.append((code, b[p + 6:p + sz])); p += max(sz, 6)
    return out
for f in c['frames']:
    for g in f['events']['groups']:
        for e in g['conds'] + g['acts']:
            isc = e in g['conds']
            nm = lookup(cn if isc else an, e['code'])
            (cc if isc else ac)[nm or ('?%d' % e['code'])] += 1
            for p in e['params']:
                if p['code'] in EXPR_PARAMS:
                    for code, pl in toks(p['data']):
                        n2 = lookup(en, code)
                        ec[n2 or ('?%d' % code)] += 1
print('COND', len(cc)); print(sorted(cc.items(), key=lambda x: -x[1]))
print('ACT', len(ac)); print(sorted(ac.items(), key=lambda x: -x[1]))
print('EXP', len(ec)); print(sorted(ec.items(), key=lambda x: -x[1]))
