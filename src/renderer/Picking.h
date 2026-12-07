#pragma once

#include <string>

#include "raylib.h"
#include "reconstruction/WorldScene.h"

struct AimTarget {
    int entityId = 0;
    std::string description = "Nothing in reach";
};

AimTarget pickTarget(const WorldScene& scene, const Camera3D& camera);
