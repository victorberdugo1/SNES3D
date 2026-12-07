#include "inspector/TileDecoder.h"

namespace {

constexpr int kLayerBpp[8][4] = {
    {2, 2, 2, 2}, {4, 4, 2, 0}, {4, 4, 0, 0}, {8, 4, 0, 0},
    {8, 2, 0, 0}, {4, 2, 0, 0}, {4, 0, 0, 0}, {8, 0, 0, 0},
};

}

int layerBpp(int bgMode, int bg)
{
    return kLayerBpp[bgMode & 7][bg & 3];
}

int layerCount(int bgMode)
{
    int count = 0;
    for (int bg = 0; bg < 4; ++bg)
        if (layerBpp(bgMode, bg) != 0)
            ++count;
    return count;
}

void decodeTile(const uint8_t* vram, uint32_t address, int bpp, uint8_t out[64])
{
    const uint8_t* tile = vram + (address & 0xffff);
    const int planePairs = bpp / 2;
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            const int bit = 7 - col;
            int value = 0;
            for (int pair = 0; pair < planePairs; ++pair) {
                const uint8_t* base = tile + ((pair * 16 + row * 2) & 0xffff);
                value |= ((base[0] >> bit) & 1) << (pair * 2);
                value |= ((base[1] >> bit) & 1) << (pair * 2 + 1);
            }
            out[row * 8 + col] = static_cast<uint8_t>(value);
        }
    }
}

uint32_t bgr555ToRgba(uint16_t color)
{
    const uint32_t r = (color & 31) * 255 / 31;
    const uint32_t g = ((color >> 5) & 31) * 255 / 31;
    const uint32_t b = ((color >> 10) & 31) * 255 / 31;
    return r | (g << 8) | (b << 16) | 0xff000000u;
}

int bgMapTilesWide(const BgState& bg)
{
    return (bg.mapSize & 1) ? 64 : 32;
}

int bgMapTilesHigh(const BgState& bg)
{
    return (bg.mapSize & 2) ? 64 : 32;
}

TileEntry readTilemapEntry(const uint8_t* vram, const BgState& bg, int tx, int ty)
{
    const int wide = bgMapTilesWide(bg);
    const int high = bgMapTilesHigh(bg);
    tx &= wide - 1;
    ty &= high - 1;
    int screen = 0;
    if (wide == 64 && tx >= 32)
        screen += 1;
    if (high == 64 && ty >= 32)
        screen += wide == 64 ? 2 : 1;
    const uint32_t address = bg.mapAddr + screen * 0x800 + ((ty & 31) * 32 + (tx & 31)) * 2;
    const uint16_t word = vram[address & 0xffff] | (vram[(address + 1) & 0xffff] << 8);
    TileEntry e;
    e.tile = word & 0x3ff;
    e.palette = (word >> 10) & 7;
    e.priority = (word >> 13) & 1;
    e.hFlip = (word >> 14) & 1;
    e.vFlip = (word >> 15) & 1;
    return e;
}

uint8_t layerPaletteBase(int bgMode, int bg, int paletteField)
{
    const int bpp = layerBpp(bgMode, bg);
    if (bpp == 8)
        return 0;
    if (bpp == 4)
        return static_cast<uint8_t>(paletteField * 16);
    return static_cast<uint8_t>(bgMode == 0 ? bg * 32 + paletteField * 4 : paletteField * 4);
}
