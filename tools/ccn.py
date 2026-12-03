#!/usr/bin/env python3
"""Clickteam Fusion 2.5 (PAMU, build 295) .ccn reader, derived from the Android runtime's loaders.

Produces a plain Python structure (see parse()) that the exporter turns into the compact game data
for the iOS runtime. All reads mirror the Java loaders in the decompiled APK (CRunApp.load,
CRunFrame.loadFullFrame, COIList.preLoad, CObjectCommon.load, CEventProgram.load, ...).
"""
import struct, sys, json


class R:
    def __init__(self, d, pos=0):
        self.d = d; self.p = pos

    def u8(self):  v = self.d[self.p]; self.p += 1; return v
    def s8(self):  v = struct.unpack_from('<b', self.d, self.p)[0]; self.p += 1; return v
    def u16(self): v = struct.unpack_from('<H', self.d, self.p)[0]; self.p += 2; return v
    def s16(self): v = struct.unpack_from('<h', self.d, self.p)[0]; self.p += 2; return v
    def u32(self): v = struct.unpack_from('<I', self.d, self.p)[0]; self.p += 4; return v
    def s32(self): v = struct.unpack_from('<i', self.d, self.p)[0]; self.p += 4; return v
    def f32(self): return self.s32() / 65536.0           # readAFloat is 16.16 fixed
    def color(self):
        b1, b2, b3 = self.d[self.p:self.p + 3]; self.p += 4
        return (b1 << 16) | (b2 << 8) | b3                # R,G,B as stored (matches runtime's readAColor)
    def skip(self, n): self.p += n
    def raw(self, n): v = self.d[self.p:self.p + n]; self.p += n; return bytes(v)
    def str(self):
        s = self.p
        while self.d[self.p] != 0 or self.d[self.p + 1] != 0:
            self.p += 2
        v = self.d[s:self.p].decode('utf-16le'); self.p += 2
        return v


def chunks(d, p, end=None):
    """yield (id, flags, start, size) until 0x7f7f or end"""
    while True:
        cid, fl, sz = struct.unpack_from('<HHI', d, p)
        yield cid, fl, p + 8, sz
        p += 8 + sz
        if cid == 0x7f7f or (end and p >= end):
            return


# ---------------------------------------------------------------- object info
def parse_movements(r):
    debut = r.p
    n = r.s32()
    out = []
    for i in range(n):
        r.p = 4 + debut + i * 16
        modname, mvt_id, data_off, data_len = r.u32(), r.s32(), r.u32(), r.u32()
        r.p = data_off + debut
        control = r.s16(); typ = r.s16(); move = r.s8(); mo = r.s8(); r.skip(2); dir_start = r.s32()
        m = dict(type=typ, control=control, move=move, opt=mo, dirStart=dir_start)
        ln = data_len - 12
        if typ == 1:
            m.update(dx=r.s16(), fx=r.s16(), dy=r.s16(), fy=r.s16(), flags=r.s16())
        elif typ == 2:
            m.update(speed=r.s16(), acc=r.s16(), dec=r.s16(), rot=r.s16(), bounce=r.s16(), angles=r.s16(), okReverse=r.s16())
        elif typ == 3:
            m.update(speed=r.s16(), acc=r.s16(), dec=r.s16(), bounce=r.s16(), dir=r.s32())
        elif typ == 4:
            m.update(speed=r.s16(), bounce=r.s16(), angles=r.s16(), security=r.s16(), decel=r.s16())
        elif typ == 5:
            number = r.s16(); minsp = r.s16(); maxsp = r.s16(); loop = r.s8(); repos = r.s8(); rev = r.s8(); r.skip(1)
            steps = []
            for k in range(number):
                st = r.p; r.u8(); nxt = r.u8()
                steps.append(parse_path_step(r)); r.p = st + nxt
            m.update(number=number, minSpeed=minsp, maxSpeed=maxsp, loop=loop, repos=repos, reverse=rev, steps=steps)
        elif typ == 9:
            m.update(speed=r.s16(), acc=r.s16(), dec=r.s16(), jumpControl=r.s16(), gravity=r.s16(), jump=r.s16())
        elif typ == 14:
            r.skip(14); m['data'] = r.raw(ln - 14).hex()
            r.p = modname + debut; nm = r.str(); m['module'] = nm[:-4]; m['mvtId'] = mvt_id
        out.append(m)
    return out


def parse_path_step(r):
    # CPathStep.load: see Movements/CPathStep.java
    return dict(speed=r.s8(), dir=r.s8(), dx=r.s16(), dy=r.s16(), cosinus=r.s16(), sinus=r.s16(), length=r.s16(), pause=r.s16(), name=r.str() if False else None)


def parse_anims(r):
    debut = r.p
    r.skip(2)
    mx = r.s16()
    offs = [r.s16() for _ in range(mx)]
    anims = [None] * mx
    for i, o in enumerate(offs):
        if o != 0:
            r.p = o + debut
            ad = r.p
            doffs = [r.s16() for _ in range(32)]
            dirs = [None] * 32
            for k, do in enumerate(doffs):
                if do != 0:
                    r.p = do + ad
                    mn = r.s8(); mxs = r.s8(); rep = r.s16(); repf = r.s16(); nf = r.s16()
                    dirs[k] = dict(minSpeed=mn, maxSpeed=mxs, repeat=rep, repeatFrame=repf, frames=[r.s16() for _ in range(nf)])
            anims[i] = dirs
    return anims


def parse_object_common(r, typ):
    debut = r.p
    r.skip(4)
    o_mov = r.s16(); o_val = r.s16(); r.skip(2); o_cnt = r.s16(); o_data = r.s16(); o_ext = r.s16()
    oe_flags = r.s32()
    quals = [r.s16() for _ in range(8)]
    o_anim = r.s16(); r.skip(2); o_str = r.s16()
    flags2 = r.s16(); prefs = r.s16(); ident = r.s32(); back = r.color(); fin = r.s32(); fout = r.s32()
    oc = dict(oeFlags=oe_flags & ~4096, quals=quals, flags2=flags2, prefs=prefs, identifier=ident, backColor=back)
    if o_mov:
        r.p = o_mov + debut; oc['movements'] = parse_movements(r)
    if o_val:
        r.p = o_val + debut; n = r.s16(); vals = [r.s32() for _ in range(n)]
        oc['values'] = vals
        if flags2 & 128: oc['valueFlags'] = r.s32()
    if o_str:
        r.p = o_str + debut; n = r.s16(); oc['strings'] = [r.str() for _ in range(n)]
    if o_anim:
        r.p = o_anim + debut; oc['anims'] = parse_anims(r)
    if o_cnt:
        r.p = o_cnt + debut; r.skip(2); oc['counter'] = dict(init=r.s32(), mini=r.s32(), maxi=r.s32())
    if o_ext:
        r.p = o_ext + debut; size = r.s32(); r.skip(4); ver = r.s32(); eid = r.s32(); priv = r.s32()
        oc['ext'] = dict(version=ver, id=eid, private=priv, data=r.raw(size - 20).hex() if size - 20 else '')
    if o_data:
        r.p = o_data + debut
        if typ in (3, 4):
            d0 = r.p; r.skip(4); cx = r.s32(); cy = r.s32(); n = r.s32(); offs = [r.s32() for _ in range(n)]
            texts = []
            for o in offs:
                r.p = o + d0
                texts.append(dict(font=r.s16(), flags=r.s16(), color=r.color(), text=r.str()))
            oc['text'] = dict(cx=cx, cy=cy, texts=texts)
        elif typ in (5, 6, 7):
            r.skip(4); cx = r.s32(); cy = r.s32(); player = r.s16(); dtype = r.s16(); dflags = r.s16(); font = r.s16()
            c = dict(cx=cx, cy=cy, player=player, dispType=dtype, dispFlags=dflags, font=font)
            if dtype in (1, 4):
                n = r.s16(); c['frames'] = [r.s16() for _ in range(n)]
            elif dtype in (2, 3, 5):
                c['borderSize'] = r.s16(); c['borderColor'] = r.color(); c['shape'] = r.s16(); fill = r.s16(); c['fill'] = fill
                if c['shape'] == 1: c['lineFlags'] = r.s16()
                elif fill == 1: c['color1'] = r.color()
                elif fill == 2: c['color1'] = r.color(); c['color2'] = r.color(); c['gradFlags'] = r.s32()
            oc['counters'] = c
        elif typ == 9:
            r.skip(4); oc['cca'] = dict(cx=r.s32(), cy=r.s32(), version=r.s16(), startFrame=r.s16(), options=r.s32())
            r.skip(8); oc['cca']['name'] = r.str()
    return oc


def parse_oi(d, off, typ):
    r = R(d, off)
    if typ == 0:   # quick backdrop
        r.skip(4)
        o = dict(obstacle=r.s16(), colMode=r.s16(), cx=r.s32(), cy=r.s32(), borderSize=r.s16(), borderColor=r.color(),
                 shape=r.s16(), fill=r.s16())
        if o['shape'] == 1: o['lineFlags'] = r.s16()
        elif o['fill'] == 1: o['color1'] = r.color()
        elif o['fill'] == 2: o['color1'] = r.color(); o['color2'] = r.color(); o['gradFlags'] = r.s32()
        elif o['fill'] == 3: o['image'] = r.s16()
        return o
    if typ == 1:   # backdrop
        r.skip(4)
        return dict(obstacle=r.s16(), colMode=r.s16(), cx=r.s32(), cy=r.s32(), image=r.s16())
    return parse_object_common(r, typ)


# ---------------------------------------------------------------- events
def parse_events(d, start, size):
    r = R(d, start)
    end = start + size
    ev = dict(groups=[], qualifiers=[], counts=[])
    while r.p < end:
        code = bytes(d[r.p:r.p + 4]); r.p += 4
        if code == b'ER>>':
            ev['maxObjects'] = r.s16(); ev['maxOi'] = r.s16(); ev['nPlayers'] = r.s16()
            ev['counts'] = [r.s16() for _ in range(17)]
            nq = r.s16()
            ev['qualifiers'] = [dict(oi=r.s16(), type=r.s16()) for _ in range(nq)]
        elif code == b'ERes':
            r.s32(); ev['nEvents'] = r.s32()
        elif code == b'ERev':
            r.s32(); number = r.s32()
            for _ in range(number):
                ev['groups'].append(parse_group(r))
        elif code == b'ERop':
            ev['options'] = r.s32()
        elif code == b'<<ER':
            break
        else:
            raise ValueError('bad event marker %r at %d' % (code, r.p - 4))
    return ev


def parse_group(r):
    debut = r.p
    size = r.s16()
    g = dict(nCond=r.u8(), nAct=r.u8(), flags=r.s16(), line=r.s16(), inhibit=r.s32(), inhibitCpt=r.s32())
    g['conds'] = [parse_event(r, True) for _ in range(g['nCond'])]
    g['acts'] = [parse_event(r, False) for _ in range(g['nAct'])]
    r.p = debut - size
    return g


def parse_event(r, is_cond):
    debut = r.p
    size = r.s16()
    code = r.s32()
    e = dict(code=code, oi=r.s16(), oiList=r.s16(), flags=r.s8(), flags2=r.s8())
    n = r.s8(); e['defType'] = r.s8()
    if is_cond:
        e['identifier'] = r.s16()
    e['params'] = [parse_param(r) for _ in range(n)]
    r.p = debut + size
    return e


def parse_param(r):
    debut = r.p
    size = r.s16(); code = r.s16()
    body = r.raw(size - 4)
    r.p = debut + size
    return dict(code=code, data=body.hex())


# ---------------------------------------------------------------- app
def parse(path):
    d = open(path, 'rb').read()
    assert d[:4] == b'PAMU'
    ccn = dict(frames=[], ois=[])
    banks = {}
    p = 16
    for cid, fl, st, sz in chunks(d, p):
        r = R(d, st)
        if cid == 0x2223:
            r.skip(4)
            ccn['header'] = dict(flags=r.s16(), newFlags=r.s16(), mode=r.s16(), otherFlags=r.s16(), width=r.s16(), height=r.s16(),
                                 scoreInit=r.s32(), livesInit=r.s32())
            r.skip(8 + 64); r.skip(4)  # ctrl types (4*2) and keys (4*8*2) and border colour
            ccn['header']['nFrames'] = r.s32(); ccn['header']['frameRate'] = r.s32()
        elif cid == 0x2224:
            ccn['name'] = r.str()
        elif cid in (0x2229, 0x223f):
            n = r.s16() if False else (r.s32() & 0xffff)
            for _ in range(n):
                oi = dict()
                for c2, f2, s2, z2 in chunks(d, r.p):
                    rr = R(d, s2)
                    if c2 == 0x4444:
                        oi.update(handle=rr.s16(), type=rr.s16(), flags=rr.s16()); rr.skip(2)
                        oi['ink'] = rr.s32(); oi['inkParam'] = rr.s32()
                    elif c2 == 0x4445:
                        oi['name'] = rr.str()
                    elif c2 == 0x4446:
                        oi['propOffset'] = s2
                    elif c2 == 0x4448:
                        pass
                    r.p = s2 + z2
                    if c2 == 0x7f7f:
                        break
                ccn['ois'].append(oi)
        elif cid == 0x2232:
            n = r.s16(); vals = [r.s32() for _ in range(n)]
            ccn['globalValues'] = vals
        elif cid == 0x2233:
            n = r.s32() & 0xffff; ccn['globalStrings'] = [r.str() for _ in range(n)]
        elif cid == 0x2234:
            cnt = r.s16(); mh = r.s16(); exts = []
            for _ in range(cnt):
                debut = r.p; size = abs(r.s16()); h = r.s16(); r.skip(12); nm = r.str(); sub = r.str()
                exts.append(dict(handle=h, name=nm, subType=sub)); r.p = debut + size
            ccn['extensions'] = exts
        elif cid == 0x3333:
            ccn['frames'].append(parse_frame(d, st, sz))
        elif cid in (0x6666, 0x6667, 0x6668, 0x6669):
            banks[cid] = (st, sz)
    ccn['banks'] = banks
    for oi in ccn['ois']:
        if 'propOffset' in oi:
            oi['oc'] = parse_oi(d, oi['propOffset'], oi['type'])
    return d, ccn


def parse_frame(d, start, size):
    f = dict(layers=[], los=[])
    end = start + size
    for cid, fl, st, sz in chunks(d, start):
        r = R(d, st)
        if cid == 0x3334:
            f.update(width=r.s32(), height=r.s32(), background=r.color(), flags=r.s32())
        elif cid == 0x3335:
            f['name'] = r.str()
        elif cid == 0x3338:
            n = r.s32()
            for _ in range(n):
                lo = dict(handle=r.s16(), oi=r.s16(), x=r.s32(), y=r.s32(), parentType=r.s16(), value=r.s16(), layer=r.s16()); r.skip(2)
                f['los'].append(lo)
        elif cid == 0x333d:
            f['events'] = parse_events(d, st, sz)
        elif cid == 0x3341:
            n = r.s32()
            for _ in range(n):
                f['layers'].append(dict(options=r.s32(), xCoef=r.f32(), yCoef=r.f32(), nBkdLOs=r.s32(), firstLO=r.s32(), name=r.str()))
        elif cid == 0x3342:
            f['virtualRect'] = (r.s32(), r.s32(), r.s32(), r.s32())
        elif cid == 0x3344:
            f['randomSeed'] = r.s16()
        elif cid == 0x3346:
            f['alpha'] = r.s32(); f['keyTimeout'] = r.s32()
        elif cid == 0x3347:
            f['mvtTimerBase'] = r.s32()
        elif cid == 0x3349:
            pass
        elif cid == 0x334a:
            f['joystick'] = r.s16(); f['iphoneOptions'] = r.s16()
    return f


if __name__ == '__main__':
    d, ccn = parse(sys.argv[1])
    print('name', ccn.get('name'), ccn['header'])
    print('frames', len(ccn['frames']), 'ois', len(ccn['ois']))
    for i, f in enumerate(ccn['frames']):
        ev = f.get('events', {})
        print(i + 1, f.get('name'), f.get('width'), f.get('height'), 'los', len(f['los']), 'layers', len(f['layers']), 'groups', len(ev.get('groups', [])))
