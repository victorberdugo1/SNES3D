#define RAYGUI_IMPLEMENTATION
#include "raylib.h"
#include "raygui.h"

#include "ui/Toolbar.h"

ToolbarAction drawToolbar(bool romLoaded, bool paused, ViewMode view)
{
    constexpr const char* kViewLabels[] = {"View: Original", "View: 3D", "View: Split"};
    DrawRectangle(0, 0, GetScreenWidth(), kToolbarHeight, Color{40, 40, 44, 255});

    ToolbarAction action = ToolbarAction::None;
    float x = 6;
    auto button = [&](const char* label, float width, bool enabled, ToolbarAction result) {
        if (!enabled)
            GuiDisable();
        if (GuiButton(Rectangle{x, 4, width, kToolbarHeight - 8}, label))
            action = result;
        if (!enabled)
            GuiEnable();
        x += width + 6;
    };

    button("Open ROM", 90, true, ToolbarAction::OpenRom);
    button(paused ? "Resume (F6)" : "Pause (F6)", 110, romLoaded, ToolbarAction::TogglePause);
    button("Reset", 70, romLoaded, ToolbarAction::Reset);
    button("Step", 70, romLoaded && paused, ToolbarAction::Step);
    button(kViewLabels[static_cast<int>(view)], 110, true, ToolbarAction::CycleView);
    button("Settings", 80, true, ToolbarAction::ToggleSettings);
    button("Debug (F4)", 90, true, ToolbarAction::ToggleDebug);
    return action;
}
