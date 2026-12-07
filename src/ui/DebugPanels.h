#pragma once

#include <string>

#include "emulator/EmulatorCore.h"
#include "graphics/DynamicTexture.h"
#include "inspector/Inspector.h"
#include "raylib.h"
#include "reconstruction/WorldScene.h"

class DebugPanels {
public:
    void draw(Rectangle area, const Inspector& inspector, const EmulatorCore& emulator, const std::string& romName,
              const WorldScene& scene, int meshes, int particles);
    void drawFramebufferOverlay(Rectangle framebufferArea, const Inspector& inspector, int frameWidth, int frameHeight) const;

private:
    void drawStatus(Rectangle area, const Inspector& inspector, const EmulatorCore& emulator, const std::string& romName);
    void drawPalette(Rectangle area, const Inspector& inspector);
    void drawVram(Rectangle area, const Inspector& inspector);
    void drawTilemap(Rectangle area, const Inspector& inspector);
    void drawOam(Rectangle area, const Inspector& inspector);
    void drawMemory(Rectangle area, const Inspector& inspector);
    void drawRegisters(Rectangle area, const Inspector& inspector);
    void drawScene(Rectangle area, const WorldScene& scene, int meshes, int particles);

    int tab_ = 0;
    int vramBpp_ = 4;
    int vramPalette_ = 0;
    int vramChrBase_ = 0;
    int vramRow_ = 0;
    int mapBg_ = 1;
    int line_ = -1;
    int memoryRow_ = 0;
    DynamicTexture texture_;
};
