import struct, zlib, os, sys
d = open('raw/res/raw/application.ccn','rb').read()
out = 'extracted/images'; os.makedirs(out, exist_ok=True)
def png(path, w, h, rgba):
    raw = b''.join(b'\x00' + rgba[y*w*4:(y+1)*w*4] for y in range(h))
    def ch(t, b): 
        c = struct.pack('>I', len(b)) + t + b
        return c + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) + ch(b'IDAT', zlib.compress(raw, 6)) + ch(b'IEND', b''))
q = 16                                           # locate the image bank chunk (0x6666)
while True:
    cid, fl, sz = struct.unpack_from('<HHI', d, q)
    if cid == 0x6666: break
    q += 8 + sz
q += 8
mx, n = struct.unpack_from('<HH', d, q); q += 4
meta_csv = ['handle,w,h,hotx,hoty,actx,acty']
bad = 0; total = 0
for i in range(n):
    h, = struct.unpack_from('<H', d, q)
    flags, w, hh, hx, hy, ax, ay = struct.unpack_from('<IHHhhhh', d, q+2)
    sz, = struct.unpack_from('<I', d, q+18)
    body = d[q+22:q+22+sz]; q += 22 + sz
    try:
        raw = zlib.decompress(body)
        assert len(raw) == w*hh*4
    except Exception:
        bad += 1; continue
    png(f'{out}/{h:05d}.png', w, hh, raw); total += 1
    meta_csv.append(f'{h},{w},{hh},{hx},{hy},{ax},{ay}')
open('extracted/images.csv','w').write('\n'.join(meta_csv))
print('ok', total, 'bad', bad)
