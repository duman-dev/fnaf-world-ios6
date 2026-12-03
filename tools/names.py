import re, json, collections
SRC = '/tmp/claude-1000/apkx/out/sources/'
def table(path, cls_prefix, fn):
    txt = open(SRC + path).read()
    m = re.search(r'public static \w+ %s\(.*?\n    \}\n' % fn, txt, re.S)
    body = m.group(0)
    out = {}; pend = []
    for line in body.split('\n'):
        mm = re.match(r'\s*case (-?\d+):', line)
        if mm: pend.append(int(mm.group(1))); continue
        mm = re.search(r'= new (%s\w+)\(\)' % cls_prefix, line)
        if mm and pend:
            for c in pend: out[c] = mm.group(1)
            pend = []
        elif pend and line.strip() and 'break' not in line and 'default' not in line:
            pend = [] if not re.match(r'\s*case', line) else pend
    return out
def lookup(tab, code):
    if code in tab: return tab[code]
    m = ((code & 0xffff0000) ^ 0x80000000) - 0x80000000   # signed high word, low word cleared
    return tab.get(m)
if __name__ == "__main__":
    conds = table('Conditions/CCnd.java', 'CND_', 'create')
    acts = table('Actions/CAct.java', 'ACT_', 'create')
    exps = table('Expressions/CExp.java', 'EXP_', 'create')
    json.dump(dict(conds=conds, acts=acts, exps=exps), open('build/names.json', 'w'), indent=0)
    print(len(conds), len(acts), len(exps))
