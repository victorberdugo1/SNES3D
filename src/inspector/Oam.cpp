#include "inspector/Oam.h"

#include "inspector/TileDecoder.h"

void spriteSizes(int objSize, int& small, int& large)
{
    static constexpr int kSizes[8][2] = {{8, 16}, {8, 32}, {8, 64}, {16, 32}, {16, 64}, {32, 64}, {16, 32}, {16, 32}};
    small = kSizes[objSize & 7][0];
    large = kSizes[objSize & 7][1];
}

std::vector<Sprite> decodeOam(const PpuState& ppu, const LineState& line)
{
    int small = 0;
    int large = 0;
    spriteSizes(line.objSize, small, large);
    std::vector<Sprite> sprites;
    sprites.reserve(128);
    for (int i = 0; i < 128; ++i) {
        const uint8_t* e = ppu.oam + i * 4;
        const int high = (ppu.oam[512 + i / 4] >> ((i % 4) * 2)) & 3;
        Sprite s;
        s.index = i;
        s.x = e[0] | ((high & 1) << 8);
        if (s.x >= 256)
            s.x -= 512;
        s.y = (e[1] + 1) & 0xff;
        s.large = (high & 2) != 0;
        s.width = s.height = s.large ? large : small;
        s.tile = e[2];
        s.secondTable = (e[3] & 1) != 0;
        s.palette = (e[3] >> 1) & 7;
        s.priority = (e[3] >> 4) & 3;
        s.hFlip = (e[3] & 0x40) != 0;
        s.vFlip = (e[3] & 0x80) != 0;
        sprites.push_back(s);
    }
    return sprites;
}

bool spriteOnScreen(const Sprite& sprite, int screenHeight)
{
    const bool vertical = sprite.y < screenHeight || sprite.y + sprite.height > 256;
    const bool horizontal = sprite.x + sprite.width > 0 && sprite.x < 256;
    return vertical && horizontal;
}

std::vector<uint32_t> renderSprite(const uint8_t* vram, const uint16_t* cgram, const LineState& line, const Sprite& sprite)
{
    std::vector<uint32_t> image(static_cast<size_t>(sprite.width) * sprite.height, 0);
    const int tilesWide = sprite.width / 8;
    const int tilesHigh = sprite.height / 8;
    const uint32_t table = line.objBase + (sprite.secondTable ? line.objGap + 0x2000 : 0);
    for (int ty = 0; ty < tilesHigh; ++ty) {
        for (int tx = 0; tx < tilesWide; ++tx) {
            const int srcX = sprite.hFlip ? tilesWide - 1 - tx : tx;
            const int srcY = sprite.vFlip ? tilesHigh - 1 - ty : ty;
            const int tile = (((sprite.tile >> 4) + srcY) & 0x0f) << 4 | ((sprite.tile + srcX) & 0x0f);
            uint8_t px[64];
            decodeTile(vram, table + tile * 32, 4, px);
            for (int y = 0; y < 8; ++y) {
                for (int x = 0; x < 8; ++x) {
                    const int sx = sprite.hFlip ? 7 - x : x;
                    const int sy = sprite.vFlip ? 7 - y : y;
                    const uint8_t v = px[sy * 8 + sx];
                    if (v)
                        image[static_cast<size_t>(ty * 8 + y) * sprite.width + tx * 8 + x] =
                            bgr555ToRgba(cgram[128 + sprite.palette * 16 + v]);
                }
            }
        }
    }
    return image;
}
