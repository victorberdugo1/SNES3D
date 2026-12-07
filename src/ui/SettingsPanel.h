#pragma once

#include "raylib.h"
#include "renderer/Renderer3D.h"

struct Settings {
    RenderOptions render;
    bool freeCamera = false;
};

bool drawSettings(Rectangle viewport, Settings& settings);
