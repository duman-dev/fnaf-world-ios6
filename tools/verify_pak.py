import struct, sys, zlib
import numpy as np
from PIL import Image
pak = open('build/assets.pak','rb').read()
magic, ver, n, sc, io = struct.unpack_from('<4sIIII', pak, 0)
idx = {}
for i in range(n):
    e = struct.unpack_from('<HHHhhHHhhhhIIH', pak, io + 32*i); idx[e[0]] = e
base = io + 32*n
for hnd in map(int, sys.argv[1:]):
    e = idx[hnd]; w, h, ox, oy, ow, oh = e[1:7]
    px = np.frombuffer(zlib.decompress(pak[base+e[11]: base+e[11]+e[12]]), '<u2').reshape(h, w)
    ch = [((px >> s) & 15) * 17 for s in (12, 8, 4, 0)]
    rgba = np.stack(ch, -1).astype(np.float32)
    a = np.clip(rgba[..., 3:4], 1, 255); rgba[..., :3] = np.clip(rgba[..., :3] * 255 / a, 0, 255)
    canvas = Image.new('RGBA', (ow, oh), (60, 60, 70, 255))
    t = Image.fromarray(rgba.astype(np.uint8), 'RGBA'); canvas.paste(t, (ox, oy), t)
    canvas.save(f'build/verify_{hnd}.png'); print(hnd, 'ok', w, h, 'orig', ow, oh)
