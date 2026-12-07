#include "graphics/Window.h"

#include "raylib.h"

Window::Window()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 768, "SNES3D");
    SetWindowMinSize(800, 480);
    SetExitKey(KEY_NULL);
}

Window::~Window()
{
    CloseWindow();
}
