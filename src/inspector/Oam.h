#pragma once

#include <cstdint>
#include <vector>

#include "emulator/PpuProbe.h"

struct Sprite {
    int index = 0;
    int x = 0;
    int y = 0;
    int width = 8;
    int height = 8;
    uint16_t tile = 0;
    uint8_t palette = 0;
    uint8_t priority = 0;
    bool hFlip = false;
    bool vFlip = false;
    bool secondTable = false;
    bool large = false;
};

void spriteSizes(int objSize, int& small, int& large);
std::vector<Sprite> decodeOam(const PpuState& ppu, const LineState& line);
bool spriteOnScreen(const Sprite& sprite, int screenHeight);
std::vector<uint32_t> renderSprite(const uint8_t* vram, const uint16_t* cgram, const LineState& line, const Sprite& sprite);
