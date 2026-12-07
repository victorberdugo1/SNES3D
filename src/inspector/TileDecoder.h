#pragma once

#include <cstdint>

#include "emulator/PpuProbe.h"

struct TileEntry {
    uint16_t tile = 0;
    uint8_t palette = 0;
    bool priority = false;
    bool hFlip = false;
    bool vFlip = false;
};

int layerBpp(int bgMode, int bg);
int layerCount(int bgMode);
void decodeTile(const uint8_t* vram, uint32_t address, int bpp, uint8_t out[64]);
uint32_t bgr555ToRgba(uint16_t color);
int bgMapTilesWide(const BgState& bg);
int bgMapTilesHigh(const BgState& bg);
TileEntry readTilemapEntry(const uint8_t* vram, const BgState& bg, int tx, int ty);
uint8_t layerPaletteBase(int bgMode, int bg, int paletteField);
