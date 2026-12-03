#!/usr/bin/env python3
"""extracted/images.csv -> build/images.inf: u32 count, then per handle {w,h,hotx,hoty,actx,acty} as int16 (original resolution)."""
import csv, struct
rows = {int(r['handle']): r for r in csv.DictReader(open('extracted/images.csv'))}
n = max(rows) + 1; out = struct.pack('<I', n)
for h in range(n):
    r = rows.get(h); out += struct.pack('<6h', *(int(r[k]) for k in ('w', 'h', 'hotx', 'hoty', 'actx', 'acty'))) if r else b'\0' * 12
open('build/images.inf', 'wb').write(out); print('images.inf', n, 'entries')
