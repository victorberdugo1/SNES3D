#include "reconstruction/PlayerAnchor.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr float kBlend = 0.1f;
constexpr float kTolerance = 8.0f;
constexpr float kStill = 0.5f;
constexpr int kBadLimit = 12;

int mismatch(int bad, float rawDelta, float entityDelta)
{
    if (std::abs(rawDelta) >= 1.0f && std::abs(entityDelta) < kStill)
        return bad + 1;
    if (std::abs(rawDelta) >= 1.0f && std::abs(entityDelta) >= kStill)
        return std::max(0, bad - 1);
    return bad;
}

}

void PlayerAnchor::reset(int id)
{
    id_ = id;
    minArea_ = std::numeric_limits<float>::max();
    valid_ = false;
    tracking_ = false;
    badX_ = 0;
    badY_ = 0;
}

void PlayerAnchor::update(PlayerProbe& probe, const Entity* player)
{
    if (!player || !probe.locked()) {
        reset(0);
        return;
    }
    if (player->id != id_ && !valid_)
        reset(player->id);

    const float rawX = static_cast<float>(probe.x());
    const float rawY = static_cast<float>(probe.y());
    if (tracking_ && player->id == id_) {
        badX_ = mismatch(badX_, rawX - lastRawX_, player->x - lastEntityX_);
        badY_ = mismatch(badY_, rawY - lastRawY_, player->y - lastEntityY_);
    }
    lastRawX_ = rawX;
    lastRawY_ = rawY;
    lastEntityX_ = player->x;
    lastEntityY_ = player->y;
    tracking_ = true;
    if (badX_ > kBadLimit || badY_ > kBadLimit) {
        if (badX_ > kBadLimit)
            probe.rejectX();
        if (badY_ > kBadLimit)
            probe.rejectY();
        reset(0);
        return;
    }
    const float area = static_cast<float>(player->image.width) * player->image.height;
    minArea_ = std::min(minArea_, area);
    if (area <= minArea_) {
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
