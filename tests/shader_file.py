"""The reader of SHADERS.BIN (src/shader_file.cpp): python tests/shader_file.py      in the port's folder. No graphics card, no window
A made-up file, whose programs are known; the player's own file, if game/ is there, against a second reader written here; and 4000 damaged ones in memory that ends where nothing may be read. Built and run in under a minute."""
import os, random, struct, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(Path('kit.txt').read_text().split()[0]) / 'tools')); import where; K = where.enter(); O = Path('build/tests/shader_file').resolve(); O.mkdir(parents=True, exist_ok=True)
MAIN = r'''#include "programs.h"
#include <cstdio>
#include <string>
#include <windows.h>
#ifdef GUARDED                          // every piece of memory ends where a page begins that may not be touched
void* operator new(size_t n) { const size_t room = (n + 0xFFF) & ~(size_t)0xFFF; char* p = (char*)VirtualAlloc(nullptr, room + 0x1000, MEM_RESERVE, PAGE_NOACCESS); VirtualAlloc(p, room, MEM_COMMIT, PAGE_READWRITE); return p + room - n; }
void operator delete(void* p) noexcept { if (p) { MEMORY_BASIC_INFORMATION m; VirtualQuery(p, &m, sizeof m); VirtualFree(m.AllocationBase, 0, MEM_RELEASE); } }
void operator delete(void* p, size_t) noexcept { operator delete(p); }
#endif
using namespace tmx::rt::gpu;
int main(int n, char** a) {              // OUT FOLDER...: each folder's answer behind the other: right?, how many; each: fragment, control, size, text
    FILE* f = fopen(a[1], "wb"); for (int i = 2; i < n; i++) { std::vector<Program> r; std::string why; u32 h[2] = { own_programs.read({ a[i], "" }, r, why), (u32)r.size() }; fwrite(h, 4, 2, f); for (auto& p : r) { u32 q[3] = { p.fragment, p.control(), (u32)p.text.size() }; fwrite(q, 4, 3, f); fwrite(p.text.data(), 1, p.text.size(), f); } }
    fclose(f); return 0;
}'''
(O / 'main.cpp').write_text(MAIN); SRC = where.sources(K)
def build(name, *more):
    r = subprocess.run([where.CLANG_CL, '-nologo', '-std:c++20', '-O1', '-EHsc', '-arch:AVX2', '-MD', '-D_CRT_SECURE_NO_WARNINGS', '-w', *more, f'-I{K}/runtime/include', f'-I{K}/runtime/src', f'-I{K}/third_party', '-Ibuild/made', '-I.', str(O / 'main.cpp'), 'src/shader_file.cpp', *[f'{K}/runtime/src/{s}.cpp' for s in ('programs', 'shaders', 'state')], f'-Fo{O}/', f'-Fe{O / name}.exe', '-link', 'user32.lib'], capture_output=True, text=True, errors='replace')
    if r.returncode: sys.exit((r.stdout + r.stderr)[-3000:])
def ask(folders, name='plain'):
    out = O / 'out.bin'; r = subprocess.run([str(O / f'{name}.exe'), 'out.bin', *(os.path.relpath(f, O) for f in folders)], capture_output=True, text=True, errors='replace', timeout=100, cwd=O)
    if r.returncode: sys.exit(f'{name}: ended with {r.returncode}\n' + (r.stdout + r.stderr)[-2500:])
    d = out.read_bytes(); at = 0; answers = []
    for _ in folders:
        ok, n = struct.unpack_from('<2I', d, at); at += 8; l = []
        for _ in range(n): f, c, s = struct.unpack_from('<3I', d, at); l.append((f, c, d[at + 12:at + 12 + s])); at += 12 + s
        answers.append((ok, l))
    return answers
def put(name, data):
    p = O / 'files' / name / 'PS3_GAME/USRDIR/SHADERS.BIN'; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(data); return O / 'files' / name
halves = lambda b: b''.join(b[i + 2:i + 4] + b[i:i + 2] for i in range(0, len(b), 4))
def expected(d):                                                         # the second reader
    n = struct.unpack_from('>I', d)[0]; at = [struct.unpack_from('>2I', d, 4 + 8 * i)[1] for i in range(n)] + [len(d)]; r = []
    for a, b in zip(at, at[1:]):
        e = d[a:b]; w = lambda o: struct.unpack_from('>I', e, o)[0]; h = lambda o: struct.unpack_from('>H', e, o)[0]
        if w(0): r.append((0, 0, e[h(8):h(8) + 16 * w(0)])); continue
        if not w(0x18): r.append((1, w(0x10) & 0x4E, e[h(0x1E):h(0x1E) + h(0x20)])); continue
        p = [e[w(0x18) + i:w(0x18) + i + 8] for i in range(0, h(0x1C), 8)]; k = struct.unpack_from(f'>{h(0x20) // 8}H', e, h(0x1E)); r.append((1, w(0x10) & 0x4E, halves(b''.join(p[i] if i < len(p) else bytes(8) for i in k))))
    return r
MOV, END = bytes.fromhex('1E800100C8001C9DC8000001C8000001'), bytes.fromhex('1E810100C8001C9DC8000001C8000001'); NUL = bytes(16)       # as in memory; the bit 1 of the second byte ends a program
def pieces(units, index): at = 0x28; return struct.pack('>IIIIIIIHHHH', 0, 0, 0, 0, 0x840E, 0, at, 8 * len(units), at + 8 * len(units), 8 * len(index), 0x28) + bytes(4) + b''.join(units) + struct.pack(f'>{len(index)}H', *index)
def whole(text): return struct.pack('>IIIIIIIHHHH', 0, 0, 0, 0, 0x8400, 0, 0, 0, 0x28, len(text), 0) + bytes(4) + text
def vertex(n): return struct.pack('>IIHH', n, 0, 16, 0) + bytes(4) + b''.join(bytes([0x40, 0x1F, 0x9C, 0x6C, 0, 0x40, 0, 0x0D, 0x81, 6, 0xC0, 0x83, 0x60, 0x41, 0xFF, 0x80 | (i == n - 1)]) for i in range(n))
def file(l):
    at = 4 + 8 * len(l); table = b''
    for i, e in enumerate(l): table += struct.pack('>2I', i, at); at += len(e)
    return struct.pack('>I', len(l)) + table + b''.join(l)
bad = 0
def say(ok, what): global bad; bad += not ok; print('right' if ok else 'WRONG', what, flush=True)
build('plain'); a, b = halves(MOV[:8]), halves(MOV[8:]); z = halves(END[:8]); made = file([whole(MOV + END), pieces([a, b, z], [0, 1, 0, 9, 2, 1]), vertex(3), vertex(512)])
ok, got = ask([put('made', made)])[0]; say(ok and got[0] == (1, 0, MOV + END) and got[1] == (1, 0xE, MOV + MOV[:8] + bytes(8) + END) and [(x[0], x[1], len(x[2])) for x in got[2:]] == [(0, 0, 48), (0, 0, 8192)], 'four made-up programs: whole, out of pieces with a constant, two vertex programs')
l = [whole(MOV + END), vertex(513), whole(MOV + MOV), pieces([a, b], [0, 1]), vertex(2)]; ok, got = ask([put('some', file(l))])[0]; say(not ok and [x[0] for x in got] == [1, 0], 'three that are none are left out and reported, the others count')
two = vertex(2); ok, got = ask([put('over', file([two[:-16], two[-16:] + bytes(4)]))])[0]; say(not ok and got == [], 'a program that goes on in the next one')
r = ask([put('empty', b''), put('short', made[:3]), put('many', b'\xff' * 64), O / 'files/nowhere']); say(all(x == (0, []) for x in r), 'an empty file, a cut one, nonsense, none')
up = O / 'files/update/USRDIR'; up.mkdir(parents=True, exist_ok=True); (up / 'SHADERS.BIN').write_bytes(made); ok, got = ask([O / 'files/update'])[0]; say(ok and len(got) == 4, "an update's folder")
own = Path('game/disc'); real = own / 'PS3_GAME/USRDIR/SHADERS.BIN'
if real.exists(): d = real.read_bytes(); want = expected(d); ok, got = ask([own])[0]; say(ok and got == want, f"the game's own file: {len(got)} programs, all as the second reader has them")
else: print('left out: game/disc is not there')
build('watched', '-DGUARDED'); r = random.Random(5); damaged = []
for i in range(4000):
    d = bytearray(made[:len(made) - 8192 + 160] if i % 2 else file([pieces([a, b, z], [0, 1, 0, 9, 2, 1])]))
    for _ in range(1 + r.randrange(4)): p = r.randrange(len(d)) if r.random() < .3 else r.randrange(min(len(d), 0x60)); d[p] = r.choice((0, 1, 0x7F, 0x80, 0xFF, r.randrange(256)))
    if r.random() < .3: d = d[:r.randrange(len(d))]
    damaged.append(put(f'd{i % 400}', bytes(d)))
    if len(damaged) == 400: ask(damaged, 'watched'); damaged = []
say(True, '4000 damaged files: never outside the file'); sys.exit(bad != 0)
