#include "reconstruction/PlayerAnchor.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr float kBlend = 0.1f;
constexpr float kTolerance = 8.0f;

}

void PlayerAnchor::reset(int id)
{
    id_ = id;
    minArea_ = std::numeric_limits<float>::max();
    valid_ = false;
    clean_ = true;
}

void PlayerAnchor::update(const PlayerProbe& probe, const Entity* player)
{
    if (!player || !probe.locked()) {
        reset(0);
        return;
    }
    if (player->id != id_ && !valid_)
        reset(player->id);

    const float rawX = static_cast<float>(probe.x());
    const float rawY = static_cast<float>(probe.y());
    const float area = static_cast<float>(player->image.width) * player->image.height;
    minArea_ = std::min(minArea_, area);
    clean_ = area <= minArea_;
    if (clean_) {
        const float sampleX = player->x - rawX;
        const float sampleY = player->y - rawY;
        if (valid_ && std::hypot(sampleX - offsetX_, sampleY - offsetY_) > kTolerance)
            valid_ = false;
        if (valid_) {
            offsetX_ += (sampleX - offsetX_) * kBlend;
            offsetY_ += (sampleY - offsetY_) * kBlend;
        } else {
            offsetX_ = sampleX;
            offsetY_ = sampleY;
            valid_ = true;
        }
    }
    x_ = rawX + offsetX_;
    y_ = rawY + offsetY_;
}
