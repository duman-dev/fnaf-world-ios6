#!/usr/bin/env python3
"""Optimise extracted sprites for a low-RAM iOS 6 device.

Per image: trim transparent borders, de-duplicate, downscale, premultiply
alpha, dither to RGBA4444, zlib-compress, and pack into one random-access .pak.

Usage: build_pak.py [--scale 0.6] [--src extracted] [--out build/assets.pak]
"""
import argparse, csv, hashlib, os, struct, sys, zlib
import numpy as np
from PIL import Image

ap = argparse.ArgumentParser()
ap.add_argument('--scale', type=float, default=0.6)
ap.add_argument('--src', default='extracted')
ap.add_argument('--out', default='build/assets.pak')
a = ap.parse_args()

BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]], np.float32) / 16.0 - 0.5

def to4444(rgba):
    """rgba: HxWx4 uint8 (straight alpha). Returns HxW uint16, premultiplied, dithered."""
    h, w, _ = rgba.shape
    f = rgba.astype(np.float32)
    al = f[..., 3:4] / 255.0
    f[..., :3] *= al                      # premultiply
    d = np.tile(BAYER, (h // 4 + 1, w // 4 + 1))[:h, :w, None]
    q = np.clip(np.floor(f / 17.0 + 0.5 + d * 0.9), 0, 15).astype(np.uint16)
    return (q[..., 0] << 12) | (q[..., 1] << 8) | (q[..., 2] << 4) | q[..., 3]

rows = list(csv.DictReader(open(os.path.join(a.src, 'images.csv'))))
sc = a.scale
blobs, seen, index = [], {}, []
pos = 0
raw_bytes = orig_px = 0
for r in rows:
    hnd = int(r['handle'])
    im = Image.open(os.path.join(a.src, 'images', f'{hnd:05d}.png')).convert('RGBA')
    ow, oh = im.size
    orig_px += ow * oh
    arr = np.asarray(im)
    ys, xs = np.nonzero(arr[..., 3] > 6)
    if len(xs) == 0:
        x0 = y0 = 0; x1 = y1 = 1; crop = np.zeros((1, 1, 4), np.uint8)
    else:
        x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
        crop = arr[y0:y1, x0:x1]
    key = hashlib.sha1(crop.tobytes() + struct.pack('<HH', *crop.shape[:2])).digest()
    if key in seen:
        off, cs, w, h = seen[key]
    else:
        w = max(1, int(round(crop.shape[1] * sc))); h = max(1, int(round(crop.shape[0] * sc)))
        # resize in premultiplied space to avoid dark/bright halos, then un-premultiply for dithering
        p = crop.astype(np.float32); p[..., :3] *= p[..., 3:4] / 255.0
        ch = [np.asarray(Image.fromarray(p[..., i]).resize((w, h), Image.LANCZOS)) for i in range(4)]
        p = np.stack(ch, -1)
        al = np.clip(p[..., 3:4], 1e-3, 255)
        p[..., :3] = np.clip(p[..., :3] * 255.0 / al, 0, 255)
        px = to4444(np.clip(p, 0, 255).astype(np.uint8))
        blob = zlib.compress(px.astype('<u2').tobytes(), 9)
        off, cs = pos, len(blob)
        blobs.append(blob); pos += cs
        seen[key] = (off, cs, w, h)
        raw_bytes += w * h * 2
    s = lambda v: int(round(int(v) * sc))
    index.append((hnd, w, h, s(x0), s(y0), s(ow), s(oh), s(r['hotx']), s(r['hoty']), s(r['actx']), s(r['acty']), off, cs))

hdr_size = 20
idx_size = 32 * len(index)
os.makedirs(os.path.dirname(a.out) or '.', exist_ok=True)
with open(a.out, 'wb') as f:
    f.write(b'FW6P' + struct.pack('<IIII', 1, len(index), int(sc * 1000), hdr_size))
    for e in index:
        f.write(struct.pack('<HHHhhHHhhhhIIH', *e, 0))   # 32 bytes
    for b in blobs: f.write(b)
tot = os.path.getsize(a.out)
print(f'images {len(index)}  unique {len(blobs)}  pak {tot/1e6:.1f} MB')
print(f'uncompressed GPU size if ALL resident: {raw_bytes/1e6:.1f} MB (orig RGBA8888 {orig_px*4/1e6:.0f} MB)')
