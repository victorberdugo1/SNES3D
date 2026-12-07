#include "reconstruction/EntityTracker.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <numeric>

#include "inspector/Oam.h"
#include "reconstruction/Hash.h"

namespace {

constexpr int kMaxMissingFrames = 6;
constexpr float kLockSmoothing = 0.1f;
constexpr float kLockSwitchMargin = 16.0f;
constexpr int kMotionCap = 512;
constexpr int kMotionToLock = 24;
constexpr float kStillThreshold = 0.5f;
constexpr int kMinVisibleShare = 8;
constexpr float kHeadingBlend = 0.4f;

struct Part {
    Sprite sprite;
    std::vector<uint32_t> pixels;
    bool solo = false;
};

bool touching(const Sprite& a, const Sprite& b, int gap)
{
    return a.x <= b.x + b.width + gap && b.x <= a.x + a.width + gap && a.y <= b.y + b.height + gap &&
           b.y <= a.y + a.height + gap;
}

int root(std::vector<int>& parent, int i)
{
    while (parent[i] != i)
        i = parent[i] = parent[parent[i]];
    return i;
}

std::vector<Part> visibleParts(const Inspector& inspector, const GameProfile& profile, const Band& band)
{
    std::vector<Part> parts;
    for (Sprite s : decodeOam(inspector.ppu(), band.state)) {
        if (s.y + s.height > 256)
            s.y -= 256;
        const int visibleWidth = std::min(s.x + s.width, 256) - std::max(s.x, 0);
        const int visibleHeight = std::min(s.y + s.height, band.last + 1) - std::max(s.y, band.first);
        if (visibleWidth <= 0 || visibleHeight <= 0 || visibleWidth * visibleHeight * kMinVisibleShare < s.width * s.height)
            continue;
        const int tile = s.tile + (s.secondTable ? 256 : 0);
        if (profile.spriteRole(tile, s.palette) == SpriteRole::Ignore)
            continue;
        std::vector<uint32_t> pixels = renderSprite(inspector.vram(), inspector.ppu().cgram, band.state, s);
        if (std::any_of(pixels.begin(), pixels.end(), [](uint32_t p) { return p != 0; }))
            parts.push_back(Part{s, std::move(pixels), profile.spriteSolo(tile, s.palette)});
    }
    return parts;
}

Entity compose(const std::vector<Part>& parts, const std::vector<int>& members, const GameProfile& profile)
{
    int left = INT_MAX, top = INT_MAX, right = INT_MIN, bottom = INT_MIN;
    for (int i : members) {
        const Sprite& s = parts[i].sprite;
        left = std::min(left, s.x);
        top = std::min(top, s.y);
        right = std::max(right, s.x + s.width);
        bottom = std::max(bottom, s.y + s.height);
    }
    Entity e;
    e.image.width = right - left;
    e.image.height = bottom - top;
    e.image.pixels.assign(static_cast<size_t>(e.image.width) * e.image.height, 0);
    for (auto it = members.rbegin(); it != members.rend(); ++it) {
        const Part& part = parts[*it];
        const Sprite& s = part.sprite;
        for (int y = 0; y < s.height; ++y)
            for (int x = 0; x < s.width; ++x)
                if (const uint32_t p = part.pixels[static_cast<size_t>(y) * s.width + x])
                    e.image.pixels[static_cast<size_t>(s.y - top + y) * e.image.width + s.x - left + x] = p;
        const int tile = s.tile + (s.secondTable ? 256 : 0);
        const SpriteRole role = profile.spriteRole(tile, s.palette);
        if (role != SpriteRole::Unknown)
            e.role = role;
        if (const int type = profile.spriteType(tile, s.palette); type >= 0)
            e.type = type;
        e.tile = static_cast<uint16_t>(tile);
        e.palette = s.palette;
    }
    e.x = left + e.image.width / 2.0f;
    e.y = static_cast<float>(bottom);
    e.imageHash = hashBytes(e.image.pixels.data(), e.image.pixels.size() * sizeof(uint32_t),
                            kHashBasis ^ static_cast<uint64_t>(e.image.width));
    return e;
}

std::vector<Entity> groupSprites(const Inspector& inspector, const GameProfile& profile)
{
    const Band* band = inspector.playfield();
    if (!band)
        return {};
    const std::vector<Part> parts = visibleParts(inspector, profile, *band);
    std::vector<int> parent(parts.size());
    std::iota(parent.begin(), parent.end(), 0);
    for (size_t a = 0; a < parts.size(); ++a)
        for (size_t b = a + 1; b < parts.size(); ++b)
            if (!parts[a].solo && !parts[b].solo && touching(parts[a].sprite, parts[b].sprite, profile.groupGap))
                parent[root(parent, static_cast<int>(b))] = root(parent, static_cast<int>(a));

    std::vector<std::vector<int>> groups(parts.size());
    for (size_t i = 0; i < parts.size(); ++i)
        groups[root(parent, static_cast<int>(i))].push_back(static_cast<int>(i));
    std::vector<Entity> found;
    for (const std::vector<int>& members : groups)
        if (!members.empty())
            found.push_back(compose(parts, members, profile));
    return found;
}

int motionVote(float delta, int move)
{
    if (move == 0)
        return 0;
    return std::abs(delta) >= kStillThreshold && (delta > 0) == (move > 0) ? 1 : -1;
}

struct Box {
    float left;
    float top;
    float right;
    float bottom;
};

Box boxOf(const Entity& e)
{
    const float left = e.x - e.image.width / 2.0f;
    return {left, e.y - e.image.height, left + e.image.width, e.y};
}

float boxGap(const Box& a, const Box& b)
{
    return std::hypot(std::max({a.left - b.right, b.left - a.right, 0.0f}),
                      std::max({a.top - b.bottom, b.top - a.bottom, 0.0f}));
}

float distanceToFocus(const Entity& e, float focusX, float focusY)
{
    return std::hypot(e.x - focusX, e.y - e.image.height / 2.0f - focusY);
}

}

void EntityTracker::reset()
{
    entities_.clear();
    playerId_ = 0;
    assignedId_ = 0;
    latched_ = false;
    following_ = false;
}

const Entity* EntityTracker::find(int id) const
{
    for (const Entity& e : entities_)
        if (e.id == id)
            return &e;
    return nullptr;
}

void EntityTracker::assignPlayer(int id)
{
    assignedId_ = id;
    identifyPlayer();
}

void EntityTracker::follow(float x, float y)
{
    following_ = true;
    followX_ = x;
    followY_ = y;
    identifyPlayer();
}

void EntityTracker::update(const Inspector& inspector, const GameProfile& profile, float cameraX, float cameraY,
                           float focusX, float focusY, const PlayerProbe& probe)
{
    std::vector<Entity> found = groupSprites(inspector, profile);
    for (Entity& e : found) {
        e.x += cameraX;
        e.y += cameraY;
    }

    std::vector<bool> taken(found.size(), false);
    std::vector<Entity> next;
    for (Entity& old : entities_) {
        int best = -1;
        float bestGap = 0;
        float bestCenter = 0;
        for (size_t i = 0; i < found.size(); ++i) {
            if (taken[i])
                continue;
            const float gap = boxGap(boxOf(found[i]), boxOf(old));
            const float center = std::hypot(found[i].x - old.x, found[i].y - old.y);
            if (gap > static_cast<float>(profile.maxStep))
                continue;
            if (best < 0 || gap < bestGap || (gap == bestGap && center < bestCenter)) {
                best = static_cast<int>(i);
                bestGap = gap;
                bestCenter = center;
            }
        }
        if (best < 0) {
            if (++old.missing <= kMaxMissingFrames)
                next.push_back(std::move(old));
            continue;
        }
        taken[best] = true;
        Entity& now = found[best];
        now.id = old.id;
        now.age = old.age + 1;
        now.headingX = old.headingX;
        now.headingY = old.headingY;
        const float stepX = now.x - old.x;
        const float stepY = now.y - old.y;
        const float stepLength = std::hypot(stepX, stepY);
        if (stepLength >= kStillThreshold) {
            const bool known = old.headingX != 0 || old.headingY != 0;
            now.headingX = known ? old.headingX + (stepX / stepLength - old.headingX) * kHeadingBlend : stepX / stepLength;
            now.headingY = known ? old.headingY + (stepY / stepLength - old.headingY) * kHeadingBlend : stepY / stepLength;
        }
        now.motion = std::clamp(old.motion + motionVote(now.x - old.x, probe.moveX()) + motionVote(now.y - old.y, probe.moveY()),
                                -kMotionCap, kMotionCap);
        now.lockDistance = old.lockDistance + (distanceToFocus(now, focusX, focusY) - old.lockDistance) * kLockSmoothing;
        next.push_back(std::move(now));
    }
    for (size_t i = 0; i < found.size(); ++i) {
        if (taken[i])
            continue;
        found[i].lockDistance = distanceToFocus(found[i], focusX, focusY);
        found[i].id = nextId_++;
        next.push_back(std::move(found[i]));
    }
    entities_ = std::move(next);
    identifyPlayer();
}

void EntityTracker::identifyPlayer()
{
    const Box point{followX_, followY_, followX_, followY_};
    const Entity* chosen = nullptr;
    float chosenGap = 0;
    for (const Entity& e : entities_) {
        if (e.role != SpriteRole::Player)
            continue;
        const float gap = following_ ? boxGap(boxOf(e), point) : 0.0f;
        const bool better = !chosen || gap < chosenGap ||
                            (gap == chosenGap && (e.id == playerId_ || (chosen->id != playerId_ && e.motion > chosen->motion)));
        if (better) {
            chosen = &e;
            chosenGap = gap;
        }
    }
    if (chosen) {
        playerId_ = chosen->id;
        return;
    }
    if (find(assignedId_)) {
        playerId_ = assignedId_;
        return;
    }
    if (following_) {
        const Entity* nearest = nullptr;
        float nearestGap = 0;
        for (const Entity& e : entities_) {
            const float gap = boxGap(boxOf(e), point);
            if (!nearest || gap < nearestGap) {
                nearest = &e;
                nearestGap = gap;
            }
        }
        if (nearest) {
            playerId_ = nearest->id;
            return;
        }
    }
    const Entity* current = find(playerId_);
    if (latched_ && current)
        return;
    latched_ = false;
    const Entity* moving = nullptr;
    const Entity* closest = nullptr;
    for (const Entity& e : entities_) {
        if (!moving || e.motion > moving->motion)
            moving = &e;
        if (!closest || e.lockDistance < closest->lockDistance)
            closest = &e;
    }
    if (moving && moving->motion >= kMotionToLock) {
        playerId_ = moving->id;
        latched_ = true;
        return;
    }
    const bool keep = current && closest && current->lockDistance <= closest->lockDistance + kLockSwitchMargin;
    playerId_ = keep ? current->id : closest ? closest->id : 0;
}
