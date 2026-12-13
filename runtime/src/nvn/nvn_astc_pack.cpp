// The offline BC->ASTC side pack: astc.idx lines "<fnv64> <bc_bytes> <w> <h> <offset> <astc_bytes> <bw> <bh> <srgb>"
// index ASTC blocks in astc.pack. Keys are FNV-1a 64 of the untiled level-0 BC blocks, so the runtime hashes what it
// already untiled for the BC decode (nvn_upload.cpp). Built by the offline tool, never by the game.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "nvn_astc_pack.h"
#include "nvn_tiling.h"

namespace nx::nvn {

namespace {

std::ifstream g_pack;
bool g_tried = false;
std::map<uint64_t, AstcPackEntry> g_entries;

uint64_t fnv1a(const uint8_t* p, uint64_t n) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (uint64_t k = 0; k < n; k++) h = (h ^ p[k]) * 0x100000001b3ull;
    return h;
}

void open_pack() {
    g_tried = true;
    const char* path = std::getenv("NX_ASTC_PACK");
    if (!path || !*path) return;
    std::ifstream idx(std::string(path) + ".idx");
    if (!idx) return;
    std::string line;
    while (std::getline(idx, line)) {
        AstcPackEntry e;
        unsigned long long hash = 0, bc = 0, off = 0, size = 0;
        unsigned w = 0, h = 0, bw = 4, bh = 4, srgb = 0;
        int got = std::sscanf(line.c_str(), "%llx %llu %u %u %llu %llu %u %u %u", &hash, &bc, &w, &h, &off, &size, &bw,
                              &bh, &srgb);
        if (got < 6) continue;
        e.hash = hash, e.bc_size = bc, e.width = w, e.height = h, e.offset = off, e.size = size;
        e.bw = uint8_t(bw), e.bh = uint8_t(bh), e.srgb = uint8_t(srgb);
        g_entries[e.hash] = e;
    }
    g_pack.open(path, std::ios::binary);
    if (!g_pack) g_entries.clear();
}

}  // namespace

bool astc_pack_enabled() {
    if (!g_tried) open_pack();
    return g_pack.is_open() && !g_entries.empty();
}

uint64_t astc_pack_hash(const uint8_t* p, uint64_t n) { return fnv1a(p, n); }

bool astc_pack_lookup(const uint8_t* linear, uint64_t n, AstcPackEntry& out) {
    if (!astc_pack_enabled()) return false;
    auto it = g_entries.find(fnv1a(linear, n));
    if (it == g_entries.end() || it->second.bc_size != n || it->second.bw != 4 || it->second.bh != 4) return false;
    out = it->second;
    return true;
}

bool astc_pack_read(const AstcPackEntry& e, uint64_t rel, uint8_t* dst, uint64_t n) {
    if (!g_pack.is_open() || rel + n > e.size) return false;
    g_pack.clear();
    g_pack.seekg(std::streamoff(e.offset + rel), std::ios::beg);
    if (!g_pack) return false;
    g_pack.read(reinterpret_cast<char*>(dst), std::streamsize(n));
    return uint64_t(g_pack.gcount()) == n;
}

bool astc_pack_probe_texture(uint64_t memory, uint64_t storage_size, uint32_t width, uint32_t height,
                             uint32_t block_height_gobs, AstcPackEntry& out) {
    if (!astc_pack_enabled() || !memory || !storage_size) return false;
    std::vector<uint8_t> linear;
    std::vector<LinearLevel> levels = deswizzle_texture(reinterpret_cast<const uint8_t*>(memory), storage_size, width,
                                                        height, 1, 1, 4, 4, 16, linear, block_height_gobs);
    if (levels.empty()) return false;
    return astc_pack_lookup(linear.data() + levels[0].offset, levels[0].layer_size, out);
}

}  // namespace nx::nvn
