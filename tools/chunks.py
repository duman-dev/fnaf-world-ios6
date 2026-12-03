import struct, sys, zlib
f = open(sys.argv[1], 'rb'); d = f.read()
print(d[:4], struct.unpack_from('<HHII', d, 4))
p = 16
n = 0
while p + 8 <= len(d):
    cid, fl, sz = struct.unpack_from('<HHI', d, p)
    print(f'{p:>10} id=0x{cid:04x} flags={fl} size={sz}')
    p += 8 + sz
    n += 1
    if cid == 0x7f7f: break
    if n > 60: break
