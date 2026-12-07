#pragma once

#include <cstdint>

enum SnesButton : int {
    SNES_B, SNES_Y, SNES_SELECT, SNES_START, SNES_UP, SNES_DOWN,
    SNES_LEFT, SNES_RIGHT, SNES_A, SNES_X, SNES_L, SNES_R
};

uint16_t pollSnesJoypad(float yaw, bool letterKeysMove);
int dpadX(uint16_t joypad);
int dpadY(uint16_t joypad);
