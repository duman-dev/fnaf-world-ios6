#!/usr/bin/env python3
"""Append the start-screen easter egg (border collie, handle 8772) to build/assets.pak + build/images.inf and
synthesize its squeak sound (build/audio/s9999.caf). Idempotent. Run after build_pak.py, before ios/build.sh."""
import os, struct, subprocess, wave, zlib, math
import numpy as np
from PIL import Image
H, OW, OH = 8772, 190, 256
PAK = os.environ.get('FW_PAK', 'build/assets.pak'); SC = float(os.environ.get('FW_SC', '0.6'))
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]], np.float32) / 16.0 - 0.5
def to4444(rgba):
    h, w, _ = rgba.shape; f = rgba.astype(np.float32); f[..., :3] *= f[..., 3:4] / 255.0
    d = np.tile(BAYER, (h // 4 + 1, w // 4 + 1))[:h, :w, None]
    q = np.clip(np.floor(f / 17.0 + 0.5 + d * 0.9), 0, 15).astype(np.uint16)
    return (q[..., 0] << 12) | (q[..., 1] << 8) | (q[..., 2] << 4) | q[..., 3]
im = Image.open('art/dog_cut.png').convert('RGBA').resize((OW, OH), Image.LANCZOS)
arr = np.asarray(im); ys, xs = np.nonzero(arr[..., 3] > 6); x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
crop = arr[y0:y1, x0:x1]; w = int(round(crop.shape[1] * SC)); h = int(round(crop.shape[0] * SC))
p = crop.astype(np.float32); p[..., :3] *= p[..., 3:4] / 255.0
p = np.stack([np.asarray(Image.fromarray(p[..., i]).resize((w, h), Image.LANCZOS)) for i in range(4)], -1)
al = np.clip(p[..., 3:4], 1e-3, 255); p[..., :3] = np.clip(p[..., :3] * 255.0 / al, 0, 255)
blob = zlib.compress(to4444(np.clip(p, 0, 255).astype(np.uint8)).astype('<u2').tobytes(), 9)
s = lambda v: int(round(v * SC))
# pak
d = open(PAK, 'rb').read(); ver, cnt, scl, ioff = struct.unpack('<IIII', d[4:20])
idx = d[ioff:ioff + 32 * cnt]; data = d[ioff + 32 * cnt:]
ents = [idx[i * 32:(i + 1) * 32] for i in range(cnt) if struct.unpack('<H', idx[i * 32:i * 32 + 2])[0] != H]
off = len(data) if len(ents) == cnt else None
if off is None:   # already present: strip old blob by rebuilding data from remaining entries is overkill; just append anew
    off = len(data)
ents.append(struct.pack('<HHHhhHHhhhhIIH', H, w, h, s(x0), s(y0), s(OW), s(OH), s(OW // 2), s(OH // 2), s(OW // 2), s(OH // 2), off, len(blob), 0))
open(PAK, 'wb').write(b'FW6P' + struct.pack('<IIII', ver, len(ents), scl, ioff) + b''.join(ents) + data + blob)
# images.inf (indexed by handle)
inf = bytearray(open('build/images.inf', 'rb').read()); n = struct.unpack('<I', inf[:4])[0]
if n <= H: inf += b'\0' * (12 * (H + 1 - n)); n = H + 1
inf[:4] = struct.pack('<I', n); inf[4 + 12 * H:16 + 12 * H] = struct.pack('<6h', OW, OH, OW // 2, OH // 2, OW // 2, OH // 2)
open('build/images.inf', 'wb').write(inf)
# nose honk: soft rubber-horn "boing" (low fundamental, few harmonics, no shrill highs)
sr = 22050; t = np.arange(int(sr * 0.42)) / sr
f = 330 + 120 * (1 - np.exp(-t / 0.035)) - 140 * np.maximum(t - 0.16, 0) / 0.26      # quick bend up, lazy slide down
ph = 2 * np.pi * np.cumsum(f) / sr
sig = sum(np.sin(k * ph) / k ** 1.3 for k in range(1, 8)) * (1 + 0.06 * np.sin(2 * np.pi * 26 * t))
env = np.minimum(t / 0.012, 1) * np.where(t < 0.2, 1.0, np.exp(-7.0 * (t - 0.2)))
sig = sig * env
y = np.zeros_like(sig); a_ = 0.0
for i, v in enumerate(sig): a_ += 0.38 * (v - a_); y[i] = a_                           # one-pole low-pass (~1.4 kHz)
sig = y / np.abs(y).max() * 0.75
with wave.open('/tmp/egg.wav', 'wb') as wv: wv.setnchannels(1); wv.setsampwidth(2); wv.setframerate(sr); wv.writeframes((sig * 32767).astype('<i2').tobytes())
os.makedirs('build/audio', exist_ok=True)
subprocess.check_call(['ffmpeg', '-v', 'error', '-y', '-i', '/tmp/egg.wav', '-ac', '1', '-ar', '22050', '-c:a', 'adpcm_ima_qt', 'build/audio/s9999.caf'])
print('egg added: pak entries', len(ents), 'img', w, 'x', h, 'blob', len(blob))
