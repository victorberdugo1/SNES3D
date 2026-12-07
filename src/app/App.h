#pragma once

#include <string>

#include "emulator/EmulatorCore.h"
#include "graphics/DynamicTexture.h"
#include "graphics/FramebufferView.h"
#include "graphics/Window.h"
#include "inspector/Inspector.h"
#include "reconstruction/WorldScene.h"
#include "renderer/CameraRig.h"
#include "renderer/Renderer3D.h"
#include "ui/DebugPanels.h"
#include "ui/SettingsPanel.h"
#include "ui/Toolbar.h"

class App {
public:
    int run(const std::string& initialRom);

private:
    void openRom(const std::string& path);
    void reset();
    void handleToolbar(ToolbarAction action);
    void handleShortcuts();
    void advanceEmulation(float dt);
    void runFrame(uint16_t input);
    void faceView(uint16_t input);
    void updateCamera(float dt);
    void setCaptured(bool captured);
    void draw(float dt);
    void drawViewports(Rectangle area, float dt);
    void drawSceneView(Rectangle area, float dt);
    void drawOverlay(Rectangle area);
    Rectangle sceneArea(Rectangle viewports) const;
    Rectangle viewportArea() const;

    Window window_;
    EmulatorCore emulator_;
    FramebufferView view_;
    DynamicTexture overlay_;
    Inspector inspector_;
    DebugPanels debugPanels_;
    WorldScene scene_;
    Renderer3D renderer_;
    CameraRig rig_;
    Settings settings_;
    ViewMode viewMode_ = ViewMode::Split;
    std::string romPath_;
    std::string status_ = "Open a SNES ROM (.sfc/.smc) or drop one onto the window";
    std::string inspected_;
    uint64_t placedGeneration_ = 0;
    double accumulator_ = 0.0;
    bool debugOn_ = false;
    bool settingsOpen_ = false;
    bool captured_ = false;
    bool paused_ = false;
    bool stepRequested_ = false;
};
