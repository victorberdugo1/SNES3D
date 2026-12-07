#include "reconstruction/WorldMap.h"

namespace {

uint64_t chunkKey(int x, int y)
{
    return static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32 | static_cast<uint32_t>(y);
}

int cellIndex(int cx, int cy)
{
    return (cy - floorDiv(cy, kChunkCells) * kChunkCells) * kChunkCells + cx - floorDiv(cx, kChunkCells) * kChunkCells;
}

}

int floorDiv(int value, int divisor)
{
    return value / divisor - (value % divisor < 0 ? 1 : 0);
}

const Cell* LayerWorld::find(int cx, int cy) const
{
    const auto it = chunks_.find(chunkKey(floorDiv(cx, kChunkCells), floorDiv(cy, kChunkCells)));
    return it == chunks_.end() ? nullptr : &it->second.cells[cellIndex(cx, cy)];
}

Cell& LayerWorld::at(int cx, int cy)
{
    const int x = floorDiv(cx, kChunkCells);
    const int y = floorDiv(cy, kChunkCells);
    Chunk& chunk = chunks_[chunkKey(x, y)];
    chunk.x = x;
    chunk.y = y;
    return chunk.cells[cellIndex(cx, cy)];
}

void LayerWorld::touch(int cx, int cy)
{
    constexpr int kNeighbours[5][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (const auto& n : kNeighbours) {
        const auto it = chunks_.find(chunkKey(floorDiv(cx + n[0], kChunkCells), floorDiv(cy + n[1], kChunkCells)));
        if (it != chunks_.end())
            ++it->second.revision;
    }
}
