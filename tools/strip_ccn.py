#!/usr/bin/env python3
"""application.ccn -> game.ccn: copy every chunk but empty the image bank (0x6666, ~210 MB). Images go to the .pak instead."""
import struct, sys
d = open(sys.argv[1], 'rb').read(); out = bytearray(d[:16]); p = 16
while p + 8 <= len(d):
    cid, fl, sz = struct.unpack_from('<HHI', d, p)
    out += struct.pack('<HHI', cid, fl, 0) if cid == 0x6666 else d[p:p + 8 + sz]      # keep an empty 0x6666 chunk so the layout stays valid
    p += 8 + sz
    if cid == 0x7f7f: break
open(sys.argv[2], 'wb').write(out); print(f'{sys.argv[2]}: {len(out)/1e6:.1f} MB')
