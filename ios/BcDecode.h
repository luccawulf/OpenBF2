// [CHOSEN, not recovered] iOS port (ios/README.md): BC1/BC2/BC3 (DXT1/3/5) to RGBA8, for GPUs
// that can't sample block-compressed textures (the iPad Pro 10.5's A10X and other A-series
// GPUs without supportsBCTextureCompression). The game's DDS files stay as they are; only the
// bytes uploaded to Metal change. Shared by the Metal backend's texture uploads.
#pragma once

#include <cstddef>
#include <cstdint>

namespace openbf2ios {

// Block bytes of a DXT format: 8 for DXT1, 16 for DXT2-5, 0 for anything else. `fourCC` is the
// D3DFORMAT value ('DXT1' etc.).
unsigned bcBlockBytes(std::uint32_t fourCC);

// Decodes the blocks covering a width x height texel region. `blocks` holds rows of 4x4 blocks,
// `blockRowPitch` bytes apart; `rgba` receives width x height texels of 4 bytes (R, G, B, A),
// `rgbaRowPitch` bytes apart. Partial blocks at the right and bottom edges write only their
// texels inside the region.
void decodeBcRegion(std::uint32_t fourCC, const std::uint8_t* blocks, std::size_t blockRowPitch,
                    unsigned width, unsigned height, std::uint8_t* rgba, std::size_t rgbaRowPitch);

} // namespace openbf2ios
