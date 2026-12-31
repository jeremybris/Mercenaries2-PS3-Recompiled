"""Makes title.ttf and title_licence.txt: a wider, leaning face out of Anton (SIL Open Font License 1.1), with nothing but Python.
    python make_font.py KIT/launcher/fonts/Anton-Regular.ttf KIT/launcher/fonts/Anton-OFL.txt OUT_FOLDER

Every outline is made 5 % wider and leans a little; places of accents go along. Widths follow, hints are dropped (they were made for the narrow letters). The font has a name of its own: "Cratemark".
"""
import struct, sys
from pathlib import Path
FAMILY, PS_NAME, VERSION = 'Cratemark', 'Cratemark-Regular', 'Version 1.000'
WIDE, SLANT = 1.05, 0.14
u16 = lambda d, o: struct.unpack_from('>H', d, o)[0]
s16 = lambda d, o: struct.unpack_from('>h', d, o)[0]
u32 = lambda d, o: struct.unpack_from('>I', d, o)[0]

# ---- reading
def tables(d): return {d[12 + 16 * i:16 + 16 * i].decode(): d[u32(d, 20 + 16 * i):u32(d, 20 + 16 * i) + u32(d, 24 + 16 * i)] for i in range(u16(d, 4))}
def glyph_data(t):
    n = u16(t['maxp'], 4); long = s16(t['head'], 50); at = [u32(t['loca'], 4 * i) if long else 2 * u16(t['loca'], 2 * i) for i in range(n + 1)]; return [t['glyf'][at[i]:at[i + 1]] for i in range(n)]
def outline(g):                                                         # contours as lists of (x, y, on)
    n = s16(g, 0); ends = [u16(g, 10 + 2 * i) for i in range(n)]; o = 10 + 2 * n; o += 2 + u16(g, o); flags, count = [], ends[-1] + 1
    while len(flags) < count:
        f = g[o]; o += 1; flags.append(f)
        if f & 8: flags += [f] * g[o]; o += 1
    def line(short, same):
        nonlocal o; v, out = 0, []
        for f in flags:
            if f & short: v += g[o] if f & same else -g[o]; o += 1
            elif not f & same: v += s16(g, o); o += 2
            out.append(v)
        return out
    xs = line(2, 16); ys = line(4, 32); pts = [(x, y, f & 1) for x, y, f in zip(xs, ys, flags)]; a, out = 0, []
    for e in ends: out.append(pts[a:e + 1]); a = e + 1
    return out
def simple(contours):
    p = [q for c in contours for q in c]; ends, n = [], -1
    for c in contours: n += len(c); ends.append(n)
    b = struct.pack('>5h', len(contours), min(q[0] for q in p), min(q[1] for q in p), max(q[0] for q in p), max(q[1] for q in p)) + struct.pack(f'>{len(ends)}H', *ends) + b'\0\0'; f = bytearray(); xs, ys = b'', b''; x = y = 0
    for q in p:
        k = q[2]; dx, dy = q[0] - x, q[1] - y; x, y = q[0], q[1]
        if dx == 0: k |= 16
        elif abs(dx) < 256: k |= 2 | (16 if dx > 0 else 0); xs += bytes([abs(dx)])
        else: xs += struct.pack('>h', dx)
        if dy == 0: k |= 32
        elif abs(dy) < 256: k |= 4 | (32 if dy > 0 else 0); ys += bytes([abs(dy)])
        else: ys += struct.pack('>h', dy)
        f.append(k)
    return b + bytes(f) + xs + ys
def name_table(old):
    n, s = u16(old, 2), u16(old, 4); was = {}
    for i in range(n):
        p, e, l, k, c, o = struct.unpack_from('>6H', old, 6 + 12 * i)
        if p == 3: was[k] = old[s + o:s + o + c].decode('utf-16be')
    now = {0: was[0] + ' Modified version: widened, slanted, hints removed, renamed.', 1: FAMILY, 2: 'Regular', 3: f'1.000;{PS_NAME}', 4: FAMILY, 5: f'{VERSION}; made from Anton {was[5].split(";")[0]}', 6: PS_NAME, 10: 'A modified version of the Anton font by the Anton Project Authors, who have nothing to do with this version.', 13: was[13], 14: was[14]}
    head, words = struct.pack('>3H', 0, len(now), 6 + 12 * len(now)), b''
    for k, v in sorted(now.items()): b = v.encode('utf-16be'); head += struct.pack('>6H', 3, 1, 0x409, k, len(b), len(words)); words += b
    return head + words
def checksum(b): b += b'\0' * (-len(b) % 4); return sum(struct.unpack(f'>{len(b) // 4}I', b)) & 0xFFFFFFFF
def font_file(t):
    n = len(t); e = n.bit_length() - 1; head = struct.pack('>I4H', 0x10000, n, 16 << e, e, 16 * n - (16 << e)); o = 12 + 16 * n; body = b''
    t['head'] = t['head'][:8] + b'\0\0\0\0' + t['head'][12:]; place = 0
    for k in sorted(t):
        if k == 'head': place = o + len(body)
        head += struct.pack('>4s3I', k.encode(), checksum(t[k]), o + len(body), len(t[k])); body += t[k] + b'\0' * (-len(t[k]) % 4)
    d = bytearray(head + body); struct.pack_into('>I', d, place + 8, (0xB1B0AFBA - checksum(bytes(d))) & 0xFFFFFFFF); return bytes(d)

def move(x, y): return WIDE * x + SLANT * y
def composite(g):
    out, last = bytearray(g[:10]), len(parts(g)) - 1
    for i, (f, n, x, y) in enumerate(parts(g)):
        assert f & 2, 'a part placed by points'; assert not f & 0xC8, 'a scaled part'      # neither is in Anton
        out += struct.pack('>HHhh', f & ~0x120 | 1 | (0x20 if i < last else 0), n, round(move(x, y)), y)
    return bytes(out)
def parts(g):
    o, out = 10, []
    while True:
        f = u16(g, o); out.append((f, u16(g, o + 2), *struct.unpack_from('>2h' if f & 1 else '>2b', g, o + 4))); o += 8 if f & 1 else 6
        if not f & 0x20: return out
def main(anton, licence, out):
    t = tables(Path(anton).read_bytes()); g = glyph_data(t); out = Path(out); new = []
    for b in g:
        if not b: new.append(b)
        elif s16(b, 0) < 0: new.append(composite(b))
        else: new.append(simple([[(round(move(x, y)), y, on) for x, y, on in c] for c in outline(b)]))
    def box(k):                                                        # the box of a glyph, through its parts
        b = new[k]
        if not b: return None
        if s16(b, 0) >= 0: return struct.unpack_from('>4h', b, 2)
        v = [(q[0] + x, q[1] + y, q[2] + x, q[3] + y) for _, n, x, y in parts(b) if (q := box(n))]; return min(q[0] for q in v), min(q[1] for q in v), max(q[2] for q in v), max(q[3] for q in v)
    for k, b in enumerate(new):
        if b and s16(b, 0) < 0: new[k] = b[:2] + struct.pack('>4h', *box(k)) + b[10:]
    loca, body = [0], b''
    for b in new: body += b + b'\0' * (-len(b) % 4); loca.append(len(body))
    t['glyf'] = body; t['loca'] = struct.pack(f'>{len(loca)}I', *loca); hm = bytearray(t['hmtx']); wide = u16(t['hhea'], 34); boxes = [box(k) for k in range(len(new))]
    for k in range(wide): struct.pack_into('>H', hm, 4 * k, round(WIDE * u16(hm, 4 * k)))
    for k, b in enumerate(boxes):
        if b: struct.pack_into('>h', hm, 4 * k + 2 if k < wide else 4 * wide + 2 * (k - wide), b[0])
    t['hmtx'] = bytes(hm); v = bytearray(t['hhea']); struct.pack_into('>H', v, 10, max(u16(hm, 4 * k) for k in range(wide))); t['hhea'] = bytes(v)
    for k in ('DSIG', 'fpgm', 'prep', 'cvt ', 'hdmx', 'LTSH', 'VDMX'): t.pop(k, None)
    q = [b for b in boxes if b]; h = bytearray(t['head']); struct.pack_into('>I', h, 4, 0x10000); struct.pack_into('>H', h, 16, u16(h, 16) & ~0x14); struct.pack_into('>4h', h, 36, min(b[0] for b in q), min(b[1] for b in q), max(b[2] for b in q), max(b[3] for b in q)); struct.pack_into('>h', h, 50, 1); t['head'] = bytes(h)
    m = bytearray(t['maxp']); struct.pack_into('>7H', m, 14, 1, 0, 0, 0, 0, 0, 0); t['maxp'] = bytes(m); t['gasp'] = struct.pack('>4H', 1, 1, 0xFFFF, 0x000F); t['name'] = name_table(t['name']); (out / 'title.ttf').write_bytes(font_file(t))
    (out / 'title_licence.txt').write_text(f'title.ttf is "{FAMILY}", a modified version of the font Anton: its letters were widened and slanted, its hints were removed and\nit was renamed. The Anton Project Authors have nothing to do with this version. Like Anton it is under the SIL Open Font License,\nVersion 1.1:\n\n' + Path(licence).read_text('utf8'), 'utf8'); print(len(new), 'glyphs')
if __name__ == '__main__': main(*sys.argv[1:4])
