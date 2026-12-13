// Offline BC->ASTC side pack (docs/nvn/ANDROID-PORT.md D1): a texture whose untiled level-0 BC blocks match an entry
// is uploaded as ASTC blocks instead of being decoded to RGBA8 on a GPU without BC (nvn_upload.cpp, nvn_image.cpp).
#pragma once

#include <cstdint>

namespace nx::nvn {

struct AstcPackEntry {
    uint64_t hash = 0, offset = 0, size = 0, bc_size = 0;
    uint32_t width = 0, height = 0;
    uint8_t bw = 4, bh = 4, srgb = 0;
};

bool astc_pack_enabled();  // NX_ASTC_PACK points at an astc.pack with an astc.pack.idx beside it
uint64_t astc_pack_hash(const uint8_t* p, uint64_t n);
bool astc_pack_lookup(const uint8_t* linear, uint64_t n, AstcPackEntry& out);
bool astc_pack_read(const AstcPackEntry& e, uint64_t rel, uint8_t* dst, uint64_t n);
// Untiles level 0 of a 2D texture (BC 4x4, 16 bytes per block) and looks it up.
bool astc_pack_probe_texture(uint64_t memory, uint64_t storage_size, uint32_t width, uint32_t height,
                             uint32_t block_height_gobs, AstcPackEntry& out);

}  // namespace nx::nvn
