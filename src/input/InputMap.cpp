#include "input/InputMap.h"

#include <cmath>

#include "raylib.h"

namespace {

struct Binding {
    int input;
    SnesButton button;
};

constexpr Binding kKeys[] = {
    {KEY_Z, SNES_B}, {KEY_X, SNES_A}, {KEY_C, SNES_Y}, {KEY_V, SNES_X},
    {KEY_Q, SNES_L}, {KEY_E, SNES_R},
    {KEY_ENTER, SNES_START}, {KEY_BACKSPACE, SNES_SELECT}, {KEY_RIGHT_SHIFT, SNES_SELECT},
};

constexpr Binding kPad[] = {
    {GAMEPAD_BUTTON_RIGHT_FACE_DOWN, SNES_B}, {GAMEPAD_BUTTON_RIGHT_FACE_RIGHT, SNES_A},
    {GAMEPAD_BUTTON_RIGHT_FACE_LEFT, SNES_Y}, {GAMEPAD_BUTTON_RIGHT_FACE_UP, SNES_X},
    {GAMEPAD_BUTTON_LEFT_TRIGGER_1, SNES_L}, {GAMEPAD_BUTTON_RIGHT_TRIGGER_1, SNES_R},
    {GAMEPAD_BUTTON_MIDDLE_LEFT, SNES_SELECT}, {GAMEPAD_BUTTON_MIDDLE_RIGHT, SNES_START},
};

constexpr uint16_t bit(SnesButton button)
{
    return static_cast<uint16_t>(1u << button);
}

constexpr uint16_t kSectors[8] = {
    bit(SNES_RIGHT), bit(SNES_RIGHT) | bit(SNES_DOWN), bit(SNES_DOWN),  bit(SNES_DOWN) | bit(SNES_LEFT),
    bit(SNES_LEFT),  bit(SNES_LEFT) | bit(SNES_UP),    bit(SNES_UP),    bit(SNES_UP) | bit(SNES_RIGHT),
};

constexpr float kDeadzone = 0.5f;

float held(int key)
{
    return IsKeyDown(key) ? 1.0f : 0.0f;
}

float padHeld(int button)
{
    return IsGamepadAvailable(0) && IsGamepadButtonDown(0, button) ? 1.0f : 0.0f;
}

uint16_t worldDirection(float forward, float strafe, float yaw)
{
    const float x = std::sin(yaw) * forward + std::cos(yaw) * strafe;
    const float y = std::sin(yaw) * strafe - std::cos(yaw) * forward;
    if (std::hypot(x, y) < kDeadzone)
        return 0;
    const int sector = static_cast<int>(std::lround(std::atan2(y, x) / (PI / 4))) & 7;
    return kSectors[sector];
}

}

int dpadX(uint16_t joypad)
{
    return ((joypad >> SNES_RIGHT) & 1) - ((joypad >> SNES_LEFT) & 1);
}

int dpadY(uint16_t joypad)
{
    return ((joypad >> SNES_DOWN) & 1) - ((joypad >> SNES_UP) & 1);
}

uint16_t pollSnesJoypad(float yaw, bool letterKeysMove)
{
    uint16_t mask = 0;
    for (const auto& k : kKeys)
        if (IsKeyDown(k.input))
            mask |= bit(k.button);
    if (IsGamepadAvailable(0))
        for (const auto& p : kPad)
            if (IsGamepadButtonDown(0, p.input))
                mask |= bit(p.button);

    float forward = held(KEY_UP) - held(KEY_DOWN) + padHeld(GAMEPAD_BUTTON_LEFT_FACE_UP) - padHeld(GAMEPAD_BUTTON_LEFT_FACE_DOWN);
    float strafe = held(KEY_RIGHT) - held(KEY_LEFT) + padHeld(GAMEPAD_BUTTON_LEFT_FACE_RIGHT) - padHeld(GAMEPAD_BUTTON_LEFT_FACE_LEFT);
    if (letterKeysMove) {
        forward += held(KEY_W) - held(KEY_S);
        strafe += held(KEY_D) - held(KEY_A);
    }
    return mask | worldDirection(forward, strafe, yaw);
}
