#pragma once

#include <array>
#include <cstdint>
#include <unordered_map>

#include "profile/GameProfile.h"
#include "reconstruction/TileAtlas.h"

constexpr int kChunkCells = 16;
constexpr int kLayers = 4;

struct Cell {
    uint64_t signature = 0;
    uint16_t slot = 0;
    uint16_t tile = 0;
    uint8_t palette = 0;
    bool priority = false;
    TileClass cls = TileClass::Empty;
    uint8_t activity = 0;
    bool warm = false;
};

struct Chunk {
    int x = 0;
    int y = 0;
    std::array<Cell, kChunkCells * kChunkCells> cells{};
    uint64_t revision = 1;
};

class LayerWorld {
public:
    void clear() { chunks_.clear(); }
    const Cell* find(int cx, int cy) const;
    Cell& at(int cx, int cy);
    void touch(int cx, int cy);
    const std::unordered_map<uint64_t, Chunk>& chunks() const { return chunks_; }

    float offsetX = 0;
    float offsetY = 0;

private:
    std::unordered_map<uint64_t, Chunk> chunks_;
};

int floorDiv(int value, int divisor);
