#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>

#include "inspector/TileImages.h"

constexpr int kTilePx = 8;
constexpr int kAtlasSize = 1024;
constexpr int kAtlasColumns = kAtlasSize / kTilePx;

struct AtlasTile {
    uint16_t slot = 0;
    uint16_t solidSlot = 0;
    float opacity = 0;
    float warmth = 0;
};

class TileAtlas {
public:
    TileAtlas();
    void clear();
    bool full() const { return used_ + 2 > static_cast<size_t>(kAtlasColumns) * kAtlasColumns; }
    const AtlasTile* find(uint64_t signature) const;
    AtlasTile add(uint64_t signature, const uint32_t pixels[kTilePx * kTilePx], uint32_t backdrop);
    const Image32& image() const { return image_; }
    uint64_t revision() const { return revision_; }

private:
    uint16_t place(const uint32_t pixels[kTilePx * kTilePx]);

    Image32 image_;
    std::unordered_map<uint64_t, AtlasTile> tiles_;
    size_t used_ = 0;
    uint64_t revision_ = 1;
};
