import struct, zlib
d = open('raw/res/raw/application.ccn','rb').read()
p = 1608756 + 8
cnt, = struct.unpack_from('<I', d, p); print('count', cnt)
q = p + 4
for i in range(5):
    h, ck, ref, sz = struct.unpack_from('<IIII', d, q)
    w, hh, gm, fl, un = struct.unpack_from('<HHBBH', d, q+16)
    hx, hy, ax, ay = struct.unpack_from('<hhhh', d, q+24)
    tr = d[q+32:q+36]
    print(i, 'handle',h,'ck',ck,'ref',ref,'size',sz,'w',w,'h',hh,'mode',gm,'flags',fl,'unk',un,'hot',hx,hy,'act',ax,ay,'tr',tr.hex())
    body = d[q+36:q+36+sz]
    if fl & 4:
        dec, = struct.unpack_from('<I', body, 0)
        raw = zlib.decompress(body[4:])
        print('  lzx dec', dec, 'actual', len(raw), 'w*h*4', w*hh*4, 'w*h*3', w*hh*3)
    else:
        print('  raw', len(body))
    q += 36 + sz
