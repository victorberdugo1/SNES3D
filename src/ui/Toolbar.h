#pragma once

enum class ViewMode { Original, Scene, Split };

enum class ToolbarAction { None, OpenRom, TogglePause, Reset, Step, CycleView, ToggleSettings, ToggleDebug };

constexpr int kToolbarHeight = 36;

ToolbarAction drawToolbar(bool romLoaded, bool paused, ViewMode view);
