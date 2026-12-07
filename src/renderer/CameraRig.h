#pragma once

#include "raylib.h"
#include "reconstruction/WorldScene.h"

enum class RigMode { FirstPerson, FreeFly };

struct CameraInput {
    float forward = 0;
    float strafe = 0;
    float lift = 0;
    bool fast = false;
};

class CameraRig {
public:
    void place(WorldPoint point, const GameProfile& profile);
    void look(Vector2 delta);
    void followPlayer(WorldPoint point, const GameProfile& profile);
    void update(float dt, const CameraInput& input, const GameProfile& profile);
    void setMode(RigMode mode) { mode_ = mode; }

    RigMode mode() const { return mode_; }
    float yaw() const { return yaw_; }
    const Camera3D& camera() const { return camera_; }

private:
    void aim();

    Camera3D camera_{{0, 2, 0}, {0, 2, -1}, {0, 1, 0}, 70, CAMERA_PERSPECTIVE};
    RigMode mode_ = RigMode::FirstPerson;
    float yaw_ = 0;
    float pitch_ = -0.35f;
};
