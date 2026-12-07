#include "renderer/ParticleSystem.h"

#include <algorithm>

#include "raymath.h"
#include "rlgl.h"

namespace {

constexpr float kSpawnInterval = 0.07f;
constexpr size_t kMaxParticles = 1500;
constexpr int kPuffSize = 32;

float random(float low, float high)
{
    return low + (high - low) * GetRandomValue(0, 1000) / 1000.0f;
}

}

ParticleSystem::ParticleSystem()
{
    const Image image = GenImageGradientRadial(kPuffSize, kPuffSize, 0.0f, WHITE, BLANK);
    puff_ = LoadTextureFromImage(image);
    UnloadImage(image);
}

ParticleSystem::~ParticleSystem()
{
    UnloadTexture(puff_);
}

void ParticleSystem::spawn(Vector3 origin, bool smoke, float unit)
{
    if (particles_.size() >= kMaxParticles)
        return;
    const float spread = unit * 0.25f;
    Particle p;
    p.position = Vector3Add(origin, {random(-spread, spread), smoke ? unit : 0.0f, random(-spread, spread)});
    p.velocity = {random(-spread, spread), unit * random(0.6f, 1.4f), random(-spread, spread)};
    p.age = 0;
    p.life = smoke ? random(1.4f, 2.2f) : random(0.35f, 0.7f);
    p.size = unit * (smoke ? random(0.7f, 1.1f) : random(0.45f, 0.8f));
    p.smoke = smoke;
    particles_.push_back(p);
}

void ParticleSystem::update(float dt, const std::vector<Vector3>& emitters, float unit)
{
    for (Particle& p : particles_) {
        p.age += dt;
        p.position = Vector3Add(p.position, Vector3Scale(p.velocity, dt));
    }
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(), [](const Particle& p) { return p.age >= p.life; }),
                     particles_.end());
    for (pending_ += dt; pending_ >= kSpawnInterval; pending_ -= kSpawnInterval) {
        for (const Vector3& e : emitters) {
            spawn(e, false, unit);
            if (GetRandomValue(0, 3) == 0)
                spawn(e, true, unit);
        }
    }
}

void ParticleSystem::draw(const Camera3D& camera) const
{
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    for (const bool smoke : {true, false}) {
        BeginBlendMode(smoke ? BLEND_ALPHA : BLEND_ADDITIVE);
        for (const Particle& p : particles_) {
            if (p.smoke != smoke)
                continue;
            const float t = p.age / p.life;
            const Color color = smoke ? Fade(Color{90, 90, 90, 255}, 0.45f * (1 - t))
                                      : Fade(Color{255, static_cast<unsigned char>(190 - 140 * t), 40, 255}, 1 - t);
            DrawBillboard(camera, puff_, p.position, p.size * (smoke ? 1 + t : 1 - t * 0.5f), color);
        }
        EndBlendMode();
    }
    rlEnableDepthMask();
}
