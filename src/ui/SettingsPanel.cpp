#include "ui/SettingsPanel.h"

#include "raygui.h"

bool drawSettings(Rectangle viewport, Settings& settings)
{
    constexpr float kWidth = 430;
    constexpr float kHeight = 400;
    const Rectangle panel{viewport.x + (viewport.width - kWidth) / 2, viewport.y + (viewport.height - kHeight) / 2, kWidth,
                          kHeight};
    const bool close = GuiWindowBox(panel, "Settings") != 0;
    float y = panel.y + 34;
    auto check = [&](const char* label, bool& value) {
        GuiCheckBox(Rectangle{panel.x + 14, y, 16, 16}, label, &value);
        y += 24;
    };
    check("Directional lighting", settings.render.lighting);
    check("Distance fog", settings.render.fog);
    check("Fire and smoke particles", settings.render.particles);
    check("Debug rendering (chunks, entities, emitters)", settings.render.debug);
    check("Free-fly inspection camera (Tab)", settings.freeCamera);

    y += 8;
    for (const char* help : {"Game (original, emulated):", "  Z=B, X=A, C=Y, V=X, Q=L, E=R, Enter, Backspace",
                             "3D view: the player's eyes, mouse turns, WASD/arrows move relative to the view",
                             "Free-fly camera (Tab, experimental, not part of the game):",
                             "  WASD move, Space/Ctrl fly up/down, Shift fast, mouse look",
                             "  T teleport to player", "  Click view to capture mouse, Esc releases",
                             "  Left click inspect, right click set player",
                             "F1 original  F2 3D  F3 split  F4 debug  F5 reload  F6 pause"}) {
        DrawText(help, static_cast<int>(panel.x) + 14, static_cast<int>(y), 12, DARKGRAY);
        y += 16;
    }
    return close;
}
