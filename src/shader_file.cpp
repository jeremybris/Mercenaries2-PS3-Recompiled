// The game's own file of shaders, USRDIR/SHADERS.BIN: all its 1102 programs for the graphics chip (1040 fragment, 62 vertex). Read before the first picture, so that none has to be made while a picture waits.
// The file, big-endian: number of programs; for each a number of its name and its place; then the programs one behind the other.
// Fragment program: 0 at +0; register 0x1D60 at +10; +18: place of the pieces, or 0; +1C: bytes of pieces; +1E: place of the list, or of the text; +20: bytes of the text.
//   With pieces: the text is put together from pieces of 8 bytes; the list has a number of 16 bits for each, and numbers behind the last piece are constants that the game fills in. The pieces stand there with their words whole; in memory the halves of each word are exchanged.
//   Without: the text stands there as in memory.
// Vertex program: number of instructions at +0 (never 0), place of the text at +8 (16 bits).
// Checked on 31 December 2026: all 1102 end where they should, and all 330 programs that had been met in play are among them, byte for byte but for the constants.
#include "programs.h"
#include <cstdio>
#include <filesystem>
#include <string>
namespace tmx::rt {
namespace {
using gpu::Program; using gpu::u8; using gpu::u32;
struct Bytes { const u8* p; size_t n; bool has(size_t at, size_t bytes) const { return at <= n && bytes <= n - at; } u32 half(size_t at) const { return (u32)p[at] << 8 | p[at + 1]; } u32 word(size_t at) const { return half(at) << 16 | half(at + 2); } };
bool one(const Bytes& b, Program& to) {
    if (!b.has(0, 0x24)) return false; std::vector<u8> text;
    if (const u32 count = b.word(0)) { const size_t at = b.half(8), size = (size_t)count * 16; if (count > 512 || !b.has(at, size)) return false; text.assign(b.p + at, b.p + at + size); return gpu::bare_program(false, 0, std::move(text), to); }
    const size_t pieces = b.word(0x18), bytes = b.half(0x1C), from = b.half(0x1E), size = b.half(0x20); const u32 control = b.word(0x10); if (size & 15) return false;
    if (!pieces) { if (!b.has(from, size)) return false; text.assign(b.p + from, b.p + from + size); return gpu::bare_program(true, control, std::move(text), to); }
    if (!b.has(pieces, bytes) || !b.has(from, size / 4)) return false; text.resize(size);
    for (size_t i = 0; i < size / 8; i++) if (const size_t k = b.half(from + i * 2); k < bytes / 8) { const u8* q = b.p + pieces + k * 8; for (size_t j = 0; j < 8; j++) text[i * 8 + j] = q[j ^ 2]; }
    return gpu::bare_program(true, control, std::move(text), to);
}
bool read(const std::vector<std::string>& folders, std::vector<Program>& to, std::string& trouble) {
    bool found = false, good = true;
    for (auto& folder : folders) for (const char* where : { "/PS3_GAME/USRDIR/SHADERS.BIN", "/USRDIR/SHADERS.BIN" }) {          // the disc and the folder of an update are laid out differently
        if (folder.empty()) continue; const std::string name = folder + where; FILE* f = _wfopen(std::filesystem::path((const char8_t*)name.c_str()).c_str(), L"rb"); if (!f) continue; found = true;
        std::vector<u8> d; _fseeki64(f, 0, SEEK_END); const long long size = _ftelli64(f); _fseeki64(f, 0, SEEK_SET); if (size > 0 && size < 64 << 20) d.resize((size_t)size); d.resize(fread(d.data(), 1, d.size(), f)); fclose(f);
        const Bytes b{ d.data(), d.size() }; const u32 count = b.has(0, 4) ? b.word(0) : 0; u32 bad = 0; if (!count || count > 1 << 16 || !b.has(4, (size_t)count * 8)) { good = false; trouble = name + ": is not the game's file of shaders"; continue; }
        for (u32 i = 0; i < count; i++) {
            const size_t at = b.word(8 + (size_t)i * 8), end = i + 1 < count ? b.word(16 + (size_t)i * 8) : b.n; Program p; if (at < end && end <= b.n && one({ b.p + at, end - at }, p)) to.push_back(std::move(p)); else bad++;
        }
        if (bad) { good = false; trouble = name + ": " + std::to_string(bad) + " of " + std::to_string(count) + " shaders cannot be read"; }
    }
    if (!found) { good = false; trouble = "SHADERS.BIN is not there"; } return good;
}
[[maybe_unused]] const bool on = [] { gpu::own_programs = { read, 1 }; return true; }();
}
}
