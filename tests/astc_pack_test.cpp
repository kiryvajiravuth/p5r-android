// Self-contained test for the ASTC side pack (nvn_astc_pack.cpp): the FNV keys, the index parse, reading blocks, and the
// size/block guards. Portable across the host builds (no POSIX-only temp APIs).
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "nvn_astc_pack.h"

using namespace nx::nvn;

namespace fs = std::filesystem;

static void set_env(const char* k, const char* v) {
#if defined(_WIN32)
    _putenv_s(k, v);
#else
    setenv(k, v, 1);
#endif
}

int main(int argc, char** argv) {
    if (argc < 2 || std::strcmp(argv[1], "--selftest") != 0) {
        std::fprintf(stderr, "usage: %s --selftest\n", argv[0]);
        return 2;
    }
    if (astc_pack_hash(nullptr, 0) != 0xcbf29ce484222325ull) {
        std::fprintf(stderr, "fnv empty\n");
        return 1;
    }
    if (astc_pack_hash(reinterpret_cast<const uint8_t*>("a"), 1) != 0xaf63dc4c8601ec8cull) {
        std::fprintf(stderr, "fnv a\n");
        return 1;
    }
    std::error_code ec;
    fs::path base = fs::temp_directory_path(ec);
    if (ec) base = fs::current_path();
    unsigned long long tag = std::chrono::steady_clock::now().time_since_epoch().count();
    fs::path pack = base / ("astc_pack_selftest_" + std::to_string(tag));
    fs::path idx = pack;
    idx += ".idx";
    const uint8_t block[16] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P'};
    const uint8_t astc[16] = {'a', 's', 't', 'c', 'b', 'l', 'o', 'c', 'k', '0', '1', '2', '3', '4', '5', '6'};
    uint64_t h = astc_pack_hash(block, 16);
    {
        std::ofstream f(pack, std::ios::binary);
        f.write(reinterpret_cast<const char*>(astc), 16);
    }
    {
        std::ofstream f(idx);
        f << std::hex << h << std::dec << " 16 4 4 0 16 4 4 0\n";
    }
    set_env("NX_ASTC_PACK", pack.string().c_str());
    AstcPackEntry e;
    bool ok = astc_pack_lookup(block, 16, e) && e.size == 16 && e.width == 4 && e.height == 4 && e.bw == 4 && e.bh == 4;
    uint8_t got[16] = {};
    ok = ok && astc_pack_read(e, 0, got, 16) && std::memcmp(got, astc, 16) == 0;
    ok = ok && !astc_pack_lookup(block, 15, e);  // bc_size must match exactly
    AstcPackEntry pe;
    ok = ok && !astc_pack_probe_texture(0, 0, 4, 4, 0, pe);  // no memory: no probe
    fs::remove(idx, ec);
    fs::remove(pack, ec);
    if (!ok) {
        std::fprintf(stderr, "lookup/read/probe\n");
        return 1;
    }
    std::printf("astc_pack selftest: ok\n");
    return 0;
}
