// [CHOSEN, not recovered] iOS port: see BcDecode.h. The block layouts are Microsoft's published
// BC1-BC3 formats (D3D9 DXT1-DXT5).
#include "BcDecode.h"

#include <algorithm>
#include <cstring>

namespace openbf2ios {
namespace {

constexpr std::uint32_t fourCC(char a, char b, char c, char d)
{
    return std::uint32_t(std::uint8_t(a)) | std::uint32_t(std::uint8_t(b)) << 8 |
           std::uint32_t(std::uint8_t(c)) << 16 | std::uint32_t(std::uint8_t(d)) << 24;
}

std::uint16_t read16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0] | (p[1] << 8)); }

void rgb565(std::uint16_t c, std::uint8_t out[3])
{
    const int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
    out[0] = static_cast<std::uint8_t>((r << 3) | (r >> 2));
    out[1] = static_cast<std::uint8_t>((g << 2) | (g >> 4));
    out[2] = static_cast<std::uint8_t>((b << 3) | (b >> 2));
}

// The colour half of a block. DXT1 alone has the three-colour mode (colour 0 not above colour 1)
// whose fourth entry is transparent black; DXT2-5 always use four colours.
void decodeColour(const std::uint8_t* block, bool dxt1, std::uint8_t rgba[64])
{
    const std::uint16_t c0 = read16(block), c1 = read16(block + 2);
    std::uint8_t palette[4][4];
    rgb565(c0, palette[0]);
    rgb565(c1, palette[1]);
    palette[0][3] = palette[1][3] = 255;
    if (!dxt1 || c0 > c1) {
        for (int i = 0; i < 3; ++i) {
            palette[2][i] = static_cast<std::uint8_t>((2 * palette[0][i] + palette[1][i] + 1) / 3);
            palette[3][i] = static_cast<std::uint8_t>((palette[0][i] + 2 * palette[1][i] + 1) / 3);
        }
        palette[2][3] = palette[3][3] = 255;
    } else {
        for (int i = 0; i < 3; ++i) {
            palette[2][i] = static_cast<std::uint8_t>((palette[0][i] + palette[1][i]) / 2);
            palette[3][i] = 0;
        }
        palette[2][3] = 255;
        palette[3][3] = 0;
    }
    const std::uint32_t indices = std::uint32_t(block[4]) | std::uint32_t(block[5]) << 8 |
                                  std::uint32_t(block[6]) << 16 | std::uint32_t(block[7]) << 24;
    for (int p = 0; p < 16; ++p) std::memcpy(rgba + p * 4, palette[(indices >> (2 * p)) & 3], 4);
}

void decodeBlock(std::uint32_t format, const std::uint8_t* block, std::uint8_t rgba[64])
{
    if (format == fourCC('D', 'X', 'T', '1')) {
        decodeColour(block, true, rgba);
    } else if (format == fourCC('D', 'X', 'T', '2') || format == fourCC('D', 'X', 'T', '3')) {
        decodeColour(block + 8, false, rgba);
        for (int p = 0; p < 16; ++p) {
            const int nibble = (block[p / 2] >> ((p & 1) * 4)) & 15;
            rgba[p * 4 + 3] = static_cast<std::uint8_t>(nibble * 17);
        }
    } else {
        decodeColour(block + 8, false, rgba);
        const int a0 = block[0], a1 = block[1];
        std::uint8_t alpha[8];
        alpha[0] = static_cast<std::uint8_t>(a0);
        alpha[1] = static_cast<std::uint8_t>(a1);
        if (a0 > a1) {
            for (int i = 1; i < 7; ++i) alpha[i + 1] = static_cast<std::uint8_t>(((7 - i) * a0 + i * a1 + 3) / 7);
        } else {
            for (int i = 1; i < 5; ++i) alpha[i + 1] = static_cast<std::uint8_t>(((5 - i) * a0 + i * a1 + 2) / 5);
            alpha[6] = 0;
            alpha[7] = 255;
        }
        std::uint64_t bits = 0;
        for (int i = 0; i < 6; ++i) bits |= std::uint64_t(block[2 + i]) << (8 * i);
        for (int p = 0; p < 16; ++p) rgba[p * 4 + 3] = alpha[(bits >> (3 * p)) & 7];
    }
}

} // namespace

unsigned bcBlockBytes(std::uint32_t format)
{
    if (format == fourCC('D', 'X', 'T', '1')) return 8;
    if (format == fourCC('D', 'X', 'T', '2') || format == fourCC('D', 'X', 'T', '3') ||
        format == fourCC('D', 'X', 'T', '4') || format == fourCC('D', 'X', 'T', '5')) return 16;
    return 0;
}

void decodeBcRegion(std::uint32_t format, const std::uint8_t* blocks, std::size_t blockRowPitch,
                    unsigned width, unsigned height, std::uint8_t* rgba, std::size_t rgbaRowPitch)
{
    const unsigned blockBytes = bcBlockBytes(format);
    if (!blockBytes || !blocks || !rgba) return;
    std::uint8_t texels[64];
    for (unsigned by = 0; by < (height + 3) / 4; ++by) {
        const std::uint8_t* row = blocks + by * blockRowPitch;
        const unsigned rows = std::min(4u, height - by * 4);
        for (unsigned bx = 0; bx < (width + 3) / 4; ++bx) {
            decodeBlock(format, row + bx * blockBytes, texels);
            const unsigned columns = std::min(4u, width - bx * 4);
            for (unsigned y = 0; y < rows; ++y)
                std::memcpy(rgba + (by * 4 + y) * rgbaRowPitch + bx * 16, texels + y * 16, columns * 4);
        }
    }
}

} // namespace openbf2ios
