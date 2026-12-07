#include "inspector/TileImages.h"

#include "inspector/TileDecoder.h"

namespace {

void blitTile(Image32& image, int px, int py, const uint8_t* vram, const uint16_t* cgram, uint32_t address, int bpp,
              int paletteBase, bool hFlip, bool vFlip, bool transparentZero)
{
    uint8_t pixels[64];
    decodeTile(vram, address, bpp, pixels);
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            const uint8_t v = pixels[(vFlip ? 7 - y : y) * 8 + (hFlip ? 7 - x : x)];
            if (v == 0 && transparentZero)
                continue;
            image.pixels[static_cast<size_t>(py + y) * image.width + px + x] = bgr555ToRgba(cgram[(paletteBase + v) & 255]);
        }
    }
}

}

Image32 renderVramTiles(const uint8_t* vram, const uint16_t* cgram, int bpp, int paletteBase, uint32_t chrBase,
                        int firstTile, int cols, int rows)
{
    Image32 image;
    image.width = cols * 8;
    image.height = rows * 8;
    image.pixels.assign(static_cast<size_t>(image.width) * image.height, 0xff202020);
    const int tileBytes = bpp * 8;
    for (int row = 0; row < rows; ++row)
        for (int col = 0; col < cols; ++col)
            blitTile(image, col * 8, row * 8, vram, cgram, chrBase + (firstTile + row * cols + col) * tileBytes, bpp,
                     paletteBase, false, false, false);
    return image;
}

Image32 renderTilemap(const uint8_t* vram, const uint16_t* cgram, const LineState& line, int bg, uint32_t background)
{
    const BgState& state = line.bg[bg];
    const int bpp = layerBpp(line.bgMode, bg);
    Image32 image;
    if (bpp == 0)
        return image;
    const int cell = state.tile16 ? 16 : 8;
    const int cellsWide = bgMapTilesWide(state);
    const int cellsHigh = bgMapTilesHigh(state);
    image.width = cellsWide * cell;
    image.height = cellsHigh * cell;
    image.pixels.assign(static_cast<size_t>(image.width) * image.height, background);
    const int tileBytes = bpp * 8;
    for (int cy = 0; cy < cellsHigh; ++cy) {
        for (int cx = 0; cx < cellsWide; ++cx) {
            const TileEntry e = readTilemapEntry(vram, state, cx, cy);
            const int base = layerPaletteBase(line.bgMode, bg, e.palette);
            const int subtiles = state.tile16 ? 2 : 1;
            for (int sy = 0; sy < subtiles; ++sy) {
                for (int sx = 0; sx < subtiles; ++sx) {
                    const int srcX = e.hFlip ? subtiles - 1 - sx : sx;
                    const int srcY = e.vFlip ? subtiles - 1 - sy : sy;
                    const int tile = e.tile + srcY * 16 + srcX;
                    blitTile(image, cx * cell + sx * 8, cy * cell + sy * 8, vram, cgram, state.chrAddr + tile * tileBytes,
                             bpp, base, e.hFlip, e.vFlip, true);
                }
            }
        }
    }
    return image;
}

Image32 renderLayerScreen(const uint8_t* vram, const uint16_t* cgram, const LineState& line, int bg, int width,
                          int height)
{
    const Image32 map = renderTilemap(vram, cgram, line, bg, 0);
    Image32 screen;
    if (map.width == 0)
        return screen;
    screen.width = width;
    screen.height = height;
    screen.pixels.resize(static_cast<size_t>(width) * height);
    const BgState& state = line.bg[bg];
    for (int y = 0; y < height; ++y) {
        const size_t row = static_cast<size_t>((state.vScroll + 1 + y) & (map.height - 1)) * map.width;
        for (int x = 0; x < width; ++x)
            screen.pixels[static_cast<size_t>(y) * width + x] = map.pixels[row + ((state.hScroll + x) & (map.width - 1))];
    }
    return screen;
}
