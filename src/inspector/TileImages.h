#pragma once

#include <cstdint>
#include <vector>

#include "emulator/PpuProbe.h"

struct Image32 {
    int width = 0;
    int height = 0;
    std::vector<uint32_t> pixels;
};

Image32 renderVramTiles(const uint8_t* vram, const uint16_t* cgram, int bpp, int paletteBase, uint32_t chrBase,
                        int firstTile, int cols, int rows);
Image32 renderTilemap(const uint8_t* vram, const uint16_t* cgram, const LineState& line, int bg,
                      uint32_t background = 0xff202020);
Image32 renderLayerScreen(const uint8_t* vram, const uint16_t* cgram, const LineState& line, int bg, int width,
                          int height);
