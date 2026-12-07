#include "app/App.h"

#include <cmath>
#include <filesystem>

#include "input/InputMap.h"
#include "raygui.h"
#include "raylib.h"
#include "renderer/Picking.h"
#include "ui/FileDialog.h"

namespace {

constexpr int kMaxCatchUpFrames = 4;
constexpr float kDebugPanelWidth = 460;
constexpr float kStatusHeight = 24;
constexpr int kOverlayWidth = 256;
constexpr int kOverlayHeight = 224;

const char* sceneBlocker(bool romLoaded, const Band* playfield)
{
    if (!romLoaded)
        return "No ROM loaded";
    if (!playfield)
        return "No visible BG1/BG2 on this screen (blank, fade or text-only screen)";
    if (playfield->state.bgMode == 7)
        return "Mode 7 screens are not reconstructed";
    return "Waiting for the next emulated frame";
}

float axis(int positive, int negative)
{
    return static_cast<float>(IsKeyDown(positive)) - static_cast<float>(IsKeyDown(negative));
}

}

int App::run(const std::string& initialRom)
{
    if (!initialRom.empty())
        openRom(initialRom);

    while (!WindowShouldClose()) {
        if (IsFileDropped()) {
            FilePathList files = LoadDroppedFiles();
            if (files.count > 0)
                openRom(files.paths[0]);
            UnloadDroppedFiles(files);
        }
        const float dt = GetFrameTime();
        handleShortcuts();
        advanceEmulation(dt);
        updateCamera(dt);
        view_.upload(emulator_.frame());
        renderer_.sync(scene_);
        draw(dt);
    }
    return 0;
}

void App::openRom(const std::string& path)
{
    std::string error;
    if (!emulator_.loadRom(path, error)) {
        status_ = "Load failed: " + error;
        return;
    }
    std::string profileError;
    scene_.setProfile(selectProfile(std::string(GetApplicationDirectory()) + "profiles", emulator_.header().title,
                                    profileError));
    if (!profileError.empty())
        TraceLog(LOG_WARNING, "%s", profileError.c_str());
    status_ = profileError;
    inspected_.clear();
    romPath_ = path;
    paused_ = false;
    accumulator_ = 0.0;
    SetWindowTitle(("SNES3D - " + std::filesystem::path(path).filename().string()).c_str());
}

void App::reset()
{
    emulator_.reset();
    scene_.clear();
}

void App::handleToolbar(ToolbarAction action)
{
    switch (action) {
    case ToolbarAction::OpenRom:
        if (auto path = openRomDialog())
            openRom(*path);
        else
            status_ = "No file selected (drop a ROM onto the window if no dialog is available)";
        break;
    case ToolbarAction::TogglePause:
        paused_ = !paused_;
        break;
    case ToolbarAction::Reset:
        reset();
        break;
    case ToolbarAction::Step:
        stepRequested_ = true;
        break;
    case ToolbarAction::CycleView:
        viewMode_ = static_cast<ViewMode>((static_cast<int>(viewMode_) + 1) % 3);
        break;
    case ToolbarAction::ToggleSettings:
        settingsOpen_ = !settingsOpen_;
        break;
    case ToolbarAction::ToggleDebug:
        debugOn_ = !debugOn_;
        break;
    case ToolbarAction::None:
        break;
    }
}

void App::setCaptured(bool captured)
{
    if (captured == captured_)
        return;
    captured_ = captured;
    if (captured_)
        DisableCursor();
    else
        EnableCursor();
}

void App::handleShortcuts()
{
    if (IsKeyPressed(KEY_F1))
        viewMode_ = ViewMode::Original;
    if (IsKeyPressed(KEY_F2))
        viewMode_ = ViewMode::Scene;
    if (IsKeyPressed(KEY_F3))
        viewMode_ = ViewMode::Split;
    if (IsKeyPressed(KEY_F4))
        debugOn_ = !debugOn_;
    if (IsKeyPressed(KEY_F5) && !romPath_.empty())
        openRom(romPath_);
    if (IsKeyPressed(KEY_F6) && emulator_.loaded())
        paused_ = !paused_;
    if (IsKeyPressed(KEY_TAB))
        settings_.freeCamera = !settings_.freeCamera;
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (captured_)
            setCaptured(false);
        else
            settingsOpen_ = !settingsOpen_;
    }
    if (captured_ && (viewMode_ == ViewMode::Original || !IsWindowFocused()))
        setCaptured(false);
}

void App::faceView(uint16_t input)
{
    const FacingRule& facing = scene_.profile().facing;
    if (!facing.enabled || !scene_.active() || settings_.freeCamera || dpadX(input) != 0 || dpadY(input) != 0)
        return;
    for (const uint32_t address : facing.idleAddresses)
        if (emulator_.peek(address) != 0)
            return;
    const int quarter = static_cast<int>(std::lround(rig_.yaw() / (PI / 2))) & 3;
    emulator_.poke(facing.address, facing.values[quarter]);
}

void App::runFrame(uint16_t input)
{
    faceView(input);
    emulator_.runFrame(input);
    inspector_.update();
    scene_.update(inspector_, input);
}

void App::advanceEmulation(float dt)
{
    if (!emulator_.loaded())
        return;
    const uint16_t input = settings_.freeCamera ? pollSnesJoypad(0.0f, false) : pollSnesJoypad(rig_.yaw(), true);

    if (paused_) {
        if (stepRequested_)
            runFrame(input);
        stepRequested_ = false;
        accumulator_ = 0.0;
        return;
    }

    const double period = 1.0 / emulator_.fps();
    accumulator_ += dt;
    int frames = 0;
    while (accumulator_ >= period && frames < kMaxCatchUpFrames) {
        runFrame(input);
        accumulator_ -= period;
        ++frames;
    }
    if (frames == kMaxCatchUpFrames)
        accumulator_ = 0.0;
}

void App::updateCamera(float dt)
{
    const RigMode mode = settings_.freeCamera ? RigMode::FreeFly : RigMode::FirstPerson;
    rig_.setMode(mode);
    if (!scene_.active())
        return;

    if (captured_)
        rig_.look(GetMouseDelta());

    if (mode == RigMode::FirstPerson) {
        rig_.followPlayer(scene_.playerFeet(), scene_.profile());
        return;
    }

    const WorldPoint spawn = scene_.viewCenter();

    if (placedGeneration_ != scene_.generation() || (captured_ && IsKeyPressed(KEY_T))) {
        rig_.place(spawn, scene_.profile());
        placedGeneration_ = scene_.generation();
    }

    CameraInput input;
    if (captured_) {
        input.forward = axis(KEY_W, KEY_S);
        input.strafe = axis(KEY_D, KEY_A);
        input.lift = axis(KEY_SPACE, KEY_LEFT_CONTROL);
        input.fast = IsKeyDown(KEY_LEFT_SHIFT);
    }
    rig_.update(dt, input, scene_.profile());
}

Rectangle App::viewportArea() const
{
    const float panelWidth = debugOn_ ? kDebugPanelWidth : 0;
    return {0, kToolbarHeight, GetScreenWidth() - panelWidth, GetScreenHeight() - kToolbarHeight - kStatusHeight};
}

Rectangle App::sceneArea(Rectangle viewports) const
{
    if (viewMode_ == ViewMode::Scene)
        return viewports;
    const float width = std::floor(viewports.width * 0.62f);
    return {viewports.x, viewports.y, width, viewports.height};
}

void App::drawSceneView(Rectangle area, float dt)
{
    if (!scene_.active()) {
        DrawText(sceneBlocker(emulator_.loaded(), inspector_.playfield()), static_cast<int>(area.x) + 12, static_cast<int>(area.y) + 12, 16, GRAY);
        return;
    }
    const Entity* player = scene_.tracker().player();
    const int hiddenEntity = rig_.mode() == RigMode::FirstPerson && player ? player->id : 0;
    renderer_.draw(area, scene_, rig_.camera(), settings_.render, hiddenEntity, dt);
    drawOverlay(area);

    const int x = static_cast<int>(area.x) + 8;
    const int y = static_cast<int>(area.y) + 8;
    DrawText(rig_.mode() == RigMode::FreeFly ? "Free-fly camera - independent of game controls"
                                             : "First person - WASD/arrows move relative to the view",
             x, y, 12, YELLOW);
    DrawText(captured_ ? "Esc releases the mouse" : "Click to capture the mouse", x, y + 16, 12, LIGHTGRAY);
    DrawText(inspected_.c_str(), x, static_cast<int>(area.y + area.height) - 20, 12, RAYWHITE);
    if (captured_)
        DrawCircleLines(static_cast<int>(area.x + area.width / 2), static_cast<int>(area.y + area.height / 2), 3, RAYWHITE);
}

void App::drawOverlay(Rectangle area)
{
    const int layer = scene_.profile().overlayLayer;
    const Band* band = inspector_.playfield();
    if (layer < 0 || !band)
        return;
    overlay_.upload(renderLayerScreen(inspector_.vram(), inspector_.ppu().cgram, band->state, layer,
                                      kOverlayWidth, kOverlayHeight));
    const float scale = std::min(area.width / kOverlayWidth, area.height / kOverlayHeight);
    const float width = kOverlayWidth * scale;
    overlay_.draw({area.x + (area.width - width) / 2, area.y, width, kOverlayHeight * scale});
}

void App::drawViewports(Rectangle area, float dt)
{
    if (viewMode_ == ViewMode::Original) {
        view_.draw(area, emulator_.aspect());
        if (debugOn_ && emulator_.loaded())
            debugPanels_.drawFramebufferOverlay(view_.fittedRect(area, emulator_.aspect()), inspector_,
                                                emulator_.frame().width, emulator_.frame().height);
        return;
    }
    const Rectangle scene = sceneArea(area);
    drawSceneView(scene, dt);
    if (viewMode_ == ViewMode::Split) {
        const Rectangle original{scene.x + scene.width, area.y, area.width - scene.width, area.height};
        view_.draw(original, emulator_.aspect());
        if (debugOn_ && emulator_.loaded())
            debugPanels_.drawFramebufferOverlay(view_.fittedRect(original, emulator_.aspect()), inspector_,
                                                emulator_.frame().width, emulator_.frame().height);
    }

    const bool clickedScene = !settingsOpen_ && scene_.active() && CheckCollisionPointRec(GetMousePosition(), scene);
    if (captured_) {
        const bool inspect = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const bool assign = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
        if (inspect || assign) {
            const AimTarget target = pickTarget(scene_, rig_.camera());
            inspected_ = target.description;
            if (assign && target.entityId != 0)
                scene_.tracker().assignPlayer(target.entityId);
        }
    } else if (clickedScene && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        setCaptured(true);
    }
}

void App::draw(float dt)
{
    BeginDrawing();
    ClearBackground(Color{18, 18, 20, 255});

    const float width = static_cast<float>(GetScreenWidth());
    const float height = static_cast<float>(GetScreenHeight());
    const Rectangle viewports = viewportArea();
    drawViewports(viewports, dt);

    if (captured_)
        GuiLock();
    if (debugOn_ && emulator_.loaded())
        debugPanels_.draw(Rectangle{viewports.width, kToolbarHeight, kDebugPanelWidth, viewports.height}, inspector_,
                          emulator_, std::filesystem::path(romPath_).filename().string(), scene_, renderer_.meshCount(),
                          renderer_.particleCount());
    if (settingsOpen_ && drawSettings(viewports, settings_))
        settingsOpen_ = false;

    DrawRectangle(0, static_cast<int>(height - kStatusHeight), static_cast<int>(width), static_cast<int>(kStatusHeight),
                  Color{40, 40, 44, 255});
    std::string line = status_;
    if (emulator_.loaded())
        line = TextFormat("%s | %s | %.2f Hz | frame %llu%s %s",
                          std::filesystem::path(romPath_).filename().string().c_str(), scene_.profile().name.c_str(),
                          emulator_.fps(), static_cast<unsigned long long>(emulator_.frameCount()),
                          paused_ ? " | PAUSED" : "", status_.c_str());
    DrawText(line.c_str(), 8, static_cast<int>(height - kStatusHeight) + 5, 14, RAYWHITE);

    handleToolbar(drawToolbar(emulator_.loaded(), paused_, viewMode_));
    GuiUnlock();
    EndDrawing();
}
