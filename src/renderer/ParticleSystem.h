#pragma once

#include <vector>

#include "raylib.h"

class ParticleSystem {
public:
    ParticleSystem();
    ~ParticleSystem();
    ParticleSystem(const ParticleSystem&) = delete;
    ParticleSystem& operator=(const ParticleSystem&) = delete;

    void clear() { particles_.clear(); }
    void update(float dt, const std::vector<Vector3>& emitters, float unit);
    void draw(const Camera3D& camera) const;
    int count() const { return static_cast<int>(particles_.size()); }

private:
    struct Particle {
        Vector3 position;
        Vector3 velocity;
        float age;
        float life;
        float size;
        bool smoke;
    };

    void spawn(Vector3 origin, bool smoke, float unit);

    std::vector<Particle> particles_;
    Texture2D puff_{};
    float pending_ = 0;
};
