#pragma once

#include <cstdint>
#include <vector>

#include "inspector/Inspector.h"
#include "inspector/TileImages.h"
#include "profile/GameProfile.h"
#include "reconstruction/PlayerProbe.h"

struct Entity {
    int id = 0;
    float x = 0;
    float y = 0;
    Image32 image;
    uint64_t imageHash = 0;
    SpriteRole role = SpriteRole::Unknown;
    uint16_t tile = 0;
    uint8_t palette = 0;
    int missing = 0;
    float lockDistance = 0;
    int motion = 0;
    int type = -1;
    int age = 0;
    float headingX = 0;
    float headingY = 0;
};

class EntityTracker {
public:
    void reset();
    void update(const Inspector& inspector, const GameProfile& profile, float cameraX, float cameraY, float focusX,
                float focusY, const PlayerProbe& probe);
    const std::vector<Entity>& entities() const { return entities_; }
    const Entity* find(int id) const;
    const Entity* player() const { return find(playerId_); }
    void assignPlayer(int id);
    void follow(float x, float y);
    void release() { following_ = false; }

private:
    void identifyPlayer();

    std::vector<Entity> entities_;
    int nextId_ = 1;
    int playerId_ = 0;
    int assignedId_ = 0;
    bool latched_ = false;
    bool following_ = false;
    float followX_ = 0;
    float followY_ = 0;
};
