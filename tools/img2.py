import struct, zlib
d = open('raw/res/raw/application.ccn','rb').read()
q = 1608756 + 8
mx, n = struct.unpack_from('<HH', d, q); print('maxhandle', mx, 'nimg', n)
q += 4
for i in range(6):
    h, = struct.unpack_from('<H', d, q)
    meta = d[q+2:q+18]
    sz, = struct.unpack_from('<I', d, q+18)
    a = struct.unpack_from('<IHHhhhh', meta)
    body = d[q+22:q+22+sz]
    try:
        raw = zlib.decompress(body); info = (len(raw), raw[:8].hex(' '))
    except Exception as e:
        info = ('err', str(e), body[:8].hex(' '))
    print(i, 'handle', h, 'meta', a, 'size', sz, info)
    q += 22 + sz
