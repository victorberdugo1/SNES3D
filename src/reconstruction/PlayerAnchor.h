#pragma once

#include "reconstruction/EntityTracker.h"
#include "reconstruction/PlayerProbe.h"

class PlayerAnchor {
public:
    void update(PlayerProbe& probe, const Entity* player);
    bool valid() const { return valid_; }
    float x() const { return x_; }
    float y() const { return y_; }

private:
    void reset(int id);

    int id_ = 0;
    float minArea_ = 0;
    float offsetX_ = 0;
    float offsetY_ = 0;
    float x_ = 0;
    float y_ = 0;
    float lastRawX_ = 0;
    float lastRawY_ = 0;
    float lastEntityX_ = 0;
    float lastEntityY_ = 0;
    int badX_ = 0;
    int badY_ = 0;
    bool tracking_ = false;
    bool valid_ = false;
};
