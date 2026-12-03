#!/usr/bin/env python3
"""Aggregate FWIMGLOG output (lines 'FRAME n' / 'IMG handle w h') into build/hot.bin:
u32 nFrames; per frame: u32 frameIndex, u32 count, count * u16 handle. The engine warms these textures a few per frame."""
import struct, sys, collections
frames = collections.OrderedDict(); cur = None
for line in sys.stdin:
    p = line.split()
    if len(p) == 2 and p[0] == 'FRAME': cur = int(p[1]); frames.setdefault(cur, [])
    elif len(p) == 4 and p[0] == 'IMG' and cur is not None:
        h = int(p[1])
        if h not in frames[cur]: frames[cur].append(h)
out = struct.pack('<I', len(frames))
for f, hs in frames.items(): out += struct.pack('<II', f, len(hs)) + b''.join(struct.pack('<H', h) for h in hs)
open('build/hot.bin', 'wb').write(out)
print({f: len(h) for f, h in frames.items()}, len(out), 'bytes')
