#include "renderer/CameraRig.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"

namespace {

constexpr float kPitchLimit = 1.5f;
constexpr float kEyePitch = -0.45f;
constexpr float kLookSpeed = 0.0025f;
constexpr float kFastFactor = 3.0f;

}

void CameraRig::place(WorldPoint point, const GameProfile& profile)
{
    camera_.position = {point.x / profile.pixelsPerUnit, profile.eyeHeight / profile.pixelsPerUnit,
                        point.y / profile.pixelsPerUnit};
    camera_.fovy = profile.fov;
    aim();
}

void CameraRig::look(Vector2 delta)
{
    yaw_ += delta.x * kLookSpeed;
    if (mode_ == RigMode::FreeFly)
        pitch_ = std::clamp(pitch_ - delta.y * kLookSpeed, -kPitchLimit, kPitchLimit);
}

void CameraRig::followPlayer(WorldPoint point, const GameProfile& profile)
{
    pitch_ = kEyePitch;
    place({point.x - std::sin(yaw_) * profile.eyeBack, point.y + std::cos(yaw_) * profile.eyeBack}, profile);
}

void CameraRig::update(float dt, const CameraInput& input, const GameProfile& profile)
{
    const float step = profile.moveSpeed * (input.fast ? kFastFactor : 1.0f) * dt / profile.pixelsPerUnit;
    const Vector3 forward{std::sin(yaw_) * std::cos(pitch_), std::sin(pitch_), -std::cos(yaw_) * std::cos(pitch_)};
    const Vector3 right{std::cos(yaw_), 0.0f, std::sin(yaw_)};
    Vector3 move = Vector3Add(Vector3Scale(forward, input.forward), Vector3Scale(right, input.strafe));
    if (Vector3Length(move) > 1.0f)
        move = Vector3Normalize(move);
    move = Vector3Scale(move, step);
    move.y += input.lift * step;
    camera_.position = Vector3Add(camera_.position, move);
    aim();
}

void CameraRig::aim()
{
    const Vector3 look{std::sin(yaw_) * std::cos(pitch_), std::sin(pitch_), -std::cos(yaw_) * std::cos(pitch_)};
    camera_.target = Vector3Add(camera_.position, look);
}
