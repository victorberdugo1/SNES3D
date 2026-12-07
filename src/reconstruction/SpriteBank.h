#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <vector>

#include "reconstruction/EntityTracker.h"

struct SpriteView {
    const Image32* image = nullptr;
    uint64_t hash = 0;
};

class SpriteBank {
public:
    static constexpr int kSectors = 8;

    void clear() { types_.clear(); }
    void learn(const Entity& entity);
    SpriteView view(const Entity& entity, float viewAngle) const;

private:
    struct Frame {
        Image32 image;
        uint64_t hash = 0;
    };

    struct Ring {
        std::vector<Frame> frames;
        size_t next = 0;
        void add(const Image32& image, uint64_t hash);
    };

    struct Sectors {
        std::array<Ring, kSectors> real;
        std::array<Ring, kSectors> mirrored;
    };

    const Ring* find(const Sectors& sectors, int sector) const;

    std::map<int, Sectors> types_;
};
