#include "reconstruction/SpriteBank.h"

#include <cmath>

#include "reconstruction/Hash.h"

namespace {

constexpr float kPi = 3.14159265358979f;
constexpr size_t kFramesPerSector = 6;
constexpr int kTicksPerFrame = 6;
constexpr float kMinHeading = 0.3f;

int sectorOf(float angle)
{
    return static_cast<int>(std::lround(angle / (kPi / 4))) & (SpriteBank::kSectors - 1);
}

int mirrorOf(int sector)
{
    return (4 - sector) & (SpriteBank::kSectors - 1);
}

bool hasHeading(const Entity& e)
{
    return std::hypot(e.headingX, e.headingY) >= kMinHeading;
}

Image32 flipped(const Image32& image)
{
    Image32 out = image;
    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x)
            out.pixels[static_cast<size_t>(y) * image.width + x] =
                image.pixels[static_cast<size_t>(y) * image.width + image.width - 1 - x];
    return out;
}

uint64_t hashImage(const Image32& image)
{
    return hashBytes(image.pixels.data(), image.pixels.size() * sizeof(uint32_t),
                     kHashBasis ^ static_cast<uint64_t>(image.width));
}

}

void SpriteBank::Ring::add(const Image32& image, uint64_t hash)
{
    for (const Frame& f : frames)
        if (f.hash == hash)
            return;
    if (frames.size() < kFramesPerSector) {
        frames.push_back(Frame{image, hash});
        return;
    }
    frames[next] = Frame{image, hash};
    next = (next + 1) % kFramesPerSector;
}

void SpriteBank::learn(const Entity& e)
{
    if (e.role != SpriteRole::Enemy || e.type < 0 || e.missing > 0 || !hasHeading(e))
        return;
    const int sector = sectorOf(std::atan2(e.headingY, e.headingX));
    Sectors& sectors = types_[e.type];
    sectors.real[sector].add(e.image, e.imageHash);
    const Image32 mirror = flipped(e.image);
    sectors.mirrored[mirrorOf(sector)].add(mirror, hashImage(mirror));
}

const SpriteBank::Ring* SpriteBank::find(const Sectors& sectors, int sector) const
{
    if (!sectors.real[sector].frames.empty())
        return &sectors.real[sector];
    if (!sectors.mirrored[sector].frames.empty())
        return &sectors.mirrored[sector];
    return nullptr;
}

SpriteView SpriteBank::view(const Entity& e, float viewAngle) const
{
    const SpriteView live{&e.image, e.imageHash};
    if (e.role != SpriteRole::Enemy || e.type < 0 || !hasHeading(e))
        return live;
    const auto it = types_.find(e.type);
    if (it == types_.end())
        return live;

    const float heading = std::atan2(e.headingY, e.headingX);
    const int own = sectorOf(heading);
    const int wanted = sectorOf(heading - viewAngle + kPi / 2);
    if (wanted == own)
        return live;
    for (int distance = 0; distance <= kSectors / 2; ++distance) {
        for (const int sector : {(wanted + distance) & (kSectors - 1), (wanted - distance) & (kSectors - 1)}) {
            if (const Ring* ring = find(it->second, sector)) {
                const Frame& frame = ring->frames[static_cast<size_t>(e.age / kTicksPerFrame) % ring->frames.size()];
                return SpriteView{&frame.image, frame.hash};
            }
        }
    }
    return live;
}
