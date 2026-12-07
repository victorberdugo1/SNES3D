#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "inspector/Inspector.h"
#include "inspector/TileDecoder.h"
#include "profile/GameProfile.h"
#include "reconstruction/EntityTracker.h"
#include "reconstruction/PlayerAnchor.h"
#include "reconstruction/PlayerProbe.h"
#include "reconstruction/SpriteBank.h"
#include "reconstruction/TileAtlas.h"
#include "reconstruction/WorldMap.h"

struct WorldPoint {
    float x = 0;
    float y = 0;
};

struct SceneStats {
    int chunks = 0;
    std::array<int, 5> cells{};
    int rebuilds = 0;
};

class WorldScene {
public:
    void setProfile(const GameProfile& profile);
    void clear();
    void update(const Inspector& inspector, uint16_t joypad);

    const GameProfile& profile() const { return profile_; }
    const LayerWorld& layer(int index) const { return layers_[index]; }
    const TileAtlas& atlas() const { return atlas_; }
    const SpriteBank& sprites() const { return sprites_; }
    EntityTracker& tracker() { return tracker_; }
    const EntityTracker& tracker() const { return tracker_; }
    uint64_t generation() const { return generation_; }
    bool active() const { return active_; }
    WorldPoint viewCenter() const { return viewCenter_; }
    WorldPoint playerFeet() const;
    const std::vector<WorldPoint>& fires() const { return fires_; }
    const Cell* cellAt(int layer, float x, float y) const;
    SceneStats stats() const;

private:
    struct Scroll {
        float x = 0;
        float y = 0;
        uint16_t rawX = 0;
        uint16_t rawY = 0;
        bool tracked = false;
    };

    bool trackScroll(const LineState& state);
    void scan(const Inspector& inspector, const Band& band);
    int scanLayer(const Inspector& inspector, const Band& band, int index);
    AtlasTile atlasTile(const Inspector& inspector, int bgMode, int index, const TileEntry& entry, uint32_t chrAddress,
                        uint64_t& signature);
    void updateFires();

    GameProfile profile_;
    std::array<LayerWorld, kLayers> layers_;
    std::array<Scroll, kLayers> scroll_;
    TileAtlas atlas_;
    EntityTracker tracker_;
    SpriteBank sprites_;
    PlayerProbe probe_;
    PlayerAnchor anchor_;
    std::vector<WorldPoint> fires_;
    WorldPoint viewCenter_;
    uint64_t generation_ = 1;
    uint64_t frame_ = 0;
    int rebuilds_ = 0;
    int scannedCellX_ = 0;
    int scannedCellY_ = 0;
    bool active_ = false;
};
