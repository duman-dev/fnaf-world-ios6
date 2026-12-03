import sys, re
SRC = '/tmp/claude-1000/apkx/out/sources/'
def show(path):
    try: txt = open(SRC + path).read()
    except FileNotFoundError: print('//// missing', path); return
    out = []; skip = False
    for line in txt.split('\n'):
        if 'public static C' in line and ' create(' in line: skip = True
        if skip:
            if line.startswith('    }'): skip = False
            continue
        s = line.strip()
        if not s or s.startswith('import ') or s.startswith('package ') or s.startswith('/*') or s.startswith('//') or s.startswith('@Override') or 'JADX' in s: continue
        out.append(line.rstrip())
    print('////', path); print('\n'.join(out))
for a in sys.argv[1:]:
    show(a)
