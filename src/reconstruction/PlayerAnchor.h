#pragma once

#include "reconstruction/EntityTracker.h"
#include "reconstruction/PlayerProbe.h"

class PlayerAnchor {
public:
    void update(const PlayerProbe& probe, const Entity* player);
    bool valid() const { return valid_; }
    bool clean() const { return clean_; }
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
    bool valid_ = false;
    bool clean_ = true;
};
