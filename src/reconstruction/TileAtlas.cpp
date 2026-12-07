#include "reconstruction/TileAtlas.h"

#include <algorithm>
#include <iterator>

TileAtlas::TileAtlas()
{
    image_.width = image_.height = kAtlasSize;
    clear();
}

void TileAtlas::clear()
{
    image_.pixels.assign(static_cast<size_t>(kAtlasSize) * kAtlasSize, 0);
    tiles_.clear();
    used_ = 0;
    ++revision_;
}

const AtlasTile* TileAtlas::find(uint64_t signature) const
{
    const auto it = tiles_.find(signature);
    return it == tiles_.end() ? nullptr : &it->second;
}

uint16_t TileAtlas::place(const uint32_t pixels[kTilePx * kTilePx])
{
    const uint16_t slot = static_cast<uint16_t>(used_++);
    const int x = (slot % kAtlasColumns) * kTilePx;
    const int y = (slot / kAtlasColumns) * kTilePx;
    for (int i = 0; i < kTilePx * kTilePx; ++i)
        image_.pixels[static_cast<size_t>(y + i / kTilePx) * kAtlasSize + x + i % kTilePx] = pixels[i];
    return slot;
}

AtlasTile TileAtlas::add(uint64_t signature, const uint32_t pixels[kTilePx * kTilePx], uint32_t backdrop)
{
    AtlasTile tile;
    tile.slot = place(pixels);
    int opaque = 0;
    int warm = 0;
    uint32_t sum[3] = {};
    for (int i = 0; i < kTilePx * kTilePx; ++i) {
        const uint32_t p = pixels[i];
        if ((p >> 24) == 0)
            continue;
        ++opaque;
        const uint32_t r = p & 255;
        const uint32_t g = (p >> 8) & 255;
        const uint32_t b = (p >> 16) & 255;
        sum[0] += r;
        sum[1] += g;
        sum[2] += b;
        warm += r > 180 && r > b + 100 && g < r + 16;
    }
    tile.opacity = static_cast<float>(opaque) / (kTilePx * kTilePx);
    tile.warmth = opaque ? static_cast<float>(warm) / opaque : 0;
    tile.solidSlot = tile.slot;
    if (opaque < kTilePx * kTilePx) {
        const uint32_t fill =
            opaque ? 0xFF000000u | (sum[2] / opaque) << 16 | (sum[1] / opaque) << 8 | sum[0] / opaque : backdrop;
        uint32_t solid[kTilePx * kTilePx];
        std::fill(std::begin(solid), std::end(solid), fill);
        tile.solidSlot = place(solid);
    }
    tiles_.emplace(signature, tile);
    ++revision_;
    return tile;
}
