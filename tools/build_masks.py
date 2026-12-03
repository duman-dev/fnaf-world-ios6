#!/usr/bin/env python3
"""1-bit collision masks (original resolution) for obstacle backdrops -> build/masks.bin.
Layout: u32 count; count * {u16 handle, u16 w, u16 h, u16 pad, u32 off, u32 size}; bit rows (MSB first)."""
import os, struct, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ccn
_, game = ccn.parse('build/game.ccn')          # obstacle backdrops of every frame
_ois = {o['handle']: o for o in game['ois']}
handles = sorted({_ois[lo.get('oi', lo.get('handle'))]['oc']['image'] for f in game['frames'] for lo in f['los']
                  if lo.get('oi', lo.get('handle')) in _ois and _ois[lo.get('oi', lo.get('handle'))]['type'] == 1 and _ois[lo.get('oi', lo.get('handle'))]['oc'].get('obstacle')})
ents, blob = [], b''
for h in handles:
    im = Image.open(f'extracted/images/{h:05d}.png').convert('RGBA'); a = np.asarray(im)[..., 3] > 127
    hh, ww = a.shape; bits = np.packbits(a, axis=1).tobytes()
    ents.append((h, ww, hh, 0, len(blob), len(bits))); blob += bits
hdr = struct.pack('<I', len(ents)) + b''.join(struct.pack('<HHHHII', *e) for e in ents)
open('build/masks.bin', 'wb').write(hdr + blob)
print(len(ents), 'masks', len(hdr) + len(blob), 'bytes')
