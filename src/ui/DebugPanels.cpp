#include "ui/DebugPanels.h"

#include <algorithm>
#include <cmath>

#include "raygui.h"

#include "inspector/Oam.h"
#include "inspector/TileDecoder.h"
#include "inspector/TileImages.h"

namespace {

constexpr int kLineHeight = 15;
constexpr Color kText{225, 225, 230, 255};
constexpr Color kDim{150, 150, 160, 255};

void text(float x, float y, const std::string& s, Color color = kText)
{
    DrawText(s.c_str(), static_cast<int>(x), static_cast<int>(y), 12, color);
}

bool stepper(float x, float y, const char* label, int& value, int low, int high, int step = 1)
{
    const int before = value;
    text(x, y + 4, label);
    const float bx = x + 110;
    if (GuiButton(Rectangle{bx, y, 22, 20}, "-"))
        value = std::max(low, value - step);
    text(bx + 28, y + 4, TextFormat("%d", value));
    if (GuiButton(Rectangle{bx + 84, y, 22, 20}, "+"))
        value = std::min(high, value + step);
    return value != before;
}

std::string enabledLayers(const LineState& s)
{
    std::string out;
    const char* names[] = {"BG1", "BG2", "BG3", "BG4", "OBJ"};
    for (int i = 0; i < 5; ++i)
        if (s.mainScreen & (1 << i))
            out += std::string(out.empty() ? "" : "+") + names[i];
    return out.empty() ? "none" : out;
}

}

void DebugPanels::draw(Rectangle area, const Inspector& inspector, const EmulatorCore& emulator, const std::string& romName,
                       const WorldScene& scene, int meshes, int particles)
{
    DrawRectangleRec(area, Color{28, 28, 32, 255});
    GuiToggleGroup(Rectangle{area.x + 4, area.y + 4, (area.width - 8) / 8 - 2, 22}, "Status;Palette;VRAM;Map;OAM;Memory;Regs;3D", &tab_);
    const Rectangle body{area.x + 8, area.y + 34, area.width - 16, area.height - 40};
    switch (tab_) {
    case 0: drawStatus(body, inspector, emulator, romName); break;
    case 1: drawPalette(body, inspector); break;
    case 2: drawVram(body, inspector); break;
    case 3: drawTilemap(body, inspector); break;
    case 4: drawOam(body, inspector); break;
    case 5: drawMemory(body, inspector); break;
    case 6: drawRegisters(body, inspector); break;
    default: drawScene(body, scene, meshes, particles); break;
    }
}

void DebugPanels::drawStatus(Rectangle area, const Inspector& inspector, const EmulatorCore& emulator, const std::string& romName)
{
    const RomHeader& h = emulator.header();
    float y = area.y;
    auto line = [&](const std::string& s, Color c = kText) {
        text(area.x, y, s, c);
        y += kLineHeight;
    };
    line("File: " + romName);
    line("Title: " + (h.valid ? h.title : std::string("(no valid header)")));
    line(TextFormat("Mapping: %s   ROM: %d KB   SRAM: %d KB", h.mapping.c_str(), h.romSizeKb, h.sramSizeKb));
    line(TextFormat("Checksum %04X / complement %04X (%s)", h.checksum, h.complement,
                    static_cast<uint16_t>(h.checksum ^ h.complement) == 0xffff ? "consistent" : "mismatch"));
    line(TextFormat("Frame %llu   %dx%d   %.4f Hz", static_cast<unsigned long long>(emulator.frameCount()),
                    emulator.frame().width, emulator.frame().height, emulator.fps()));
    line(TextFormat("WRAM bytes changed this frame: %d", inspector.changedBytes()));
    y += 8;
    line("Scanline bands (register state changes mid-frame):", kDim);
    const Band* playfield = inspector.playfield();
    constexpr size_t kMaxBandRows = 20;
    size_t shown = 0;
    for (const Band& b : inspector.bands()) {
        if (shown++ >= kMaxBandRows)
            break;
        line(TextFormat("%s %3d-%3d  mode %d  %s", &b == playfield ? "*" : " ", b.first, b.last, b.state.bgMode,
                        enabledLayers(b.state).c_str()),
             &b == playfield ? Color{255, 210, 90, 255} : kText);
    }
    if (inspector.bands().size() > kMaxBandRows)
        line(TextFormat("... %zu more bands", inspector.bands().size() - kMaxBandRows), kDim);
}

void DebugPanels::drawPalette(Rectangle area, const Inspector& inspector)
{
    const float cell = std::floor(area.width / 16);
    const uint16_t* cgram = inspector.ppu().cgram;
    int hover = -1;
    for (int i = 0; i < 256; ++i) {
        const Rectangle r{area.x + (i % 16) * cell, area.y + 16 + (i / 16) * cell, cell - 1, cell - 1};
        const uint32_t c = bgr555ToRgba(cgram[i]);
        DrawRectangleRec(r, Color{static_cast<unsigned char>(c & 255), static_cast<unsigned char>((c >> 8) & 255),
                                  static_cast<unsigned char>((c >> 16) & 255), 255});
        if (CheckCollisionPointRec(GetMousePosition(), r))
            hover = i;
    }
    text(area.x, area.y, "CGRAM: 0-127 backgrounds, 128-255 sprites", kDim);
    const float below = area.y + 24 + 16 * cell;
    if (hover >= 0)
        text(area.x, below, TextFormat("Index %d  BGR555 %04X  RGB(%d,%d,%d)", hover, cgram[hover], (cgram[hover] & 31) << 3,
                                       ((cgram[hover] >> 5) & 31) << 3, ((cgram[hover] >> 10) & 31) << 3));
}

void DebugPanels::drawVram(Rectangle area, const Inspector& inspector)
{
    int bppIndex = vramBpp_ == 2 ? 0 : vramBpp_ == 4 ? 1 : 2;
    GuiToggleGroup(Rectangle{area.x, area.y, 60, 20}, "2bpp;4bpp;8bpp", &bppIndex);
    vramBpp_ = 2 << bppIndex;
    const int maxPalette = vramBpp_ == 2 ? 31 : vramBpp_ == 4 ? 15 : 0;
    vramPalette_ = std::min(vramPalette_, maxPalette);
    stepper(area.x, area.y + 26, "Palette", vramPalette_, 0, maxPalette);
    stepper(area.x + 230, area.y + 26, "Base (8KB)", vramChrBase_, 0, 7);

    constexpr int kCols = 16;
    constexpr int kRows = 20;
    const int totalRows = (static_cast<int>(kVramSize) - vramChrBase_ * 0x2000) / (vramBpp_ * 8) / kCols;
    const int maxRow = std::max(0, totalRows - kRows);
    const Rectangle view{area.x, area.y + 54, kCols * 8 * 3.0f, kRows * 8 * 3.0f};
    if (CheckCollisionPointRec(GetMousePosition(), view))
        vramRow_ -= static_cast<int>(GetMouseWheelMove()) * 2;
    vramRow_ = std::clamp(vramRow_, 0, maxRow);
    float row = static_cast<float>(vramRow_);
    GuiSliderBar(Rectangle{view.x + view.width + 8, view.y, 16, view.height}, nullptr, nullptr, &row, 0, static_cast<float>(std::max(1, maxRow)));
    vramRow_ = static_cast<int>(row);

    const int paletteBase = vramBpp_ == 2 ? vramPalette_ * 4 : vramBpp_ == 4 ? vramPalette_ * 16 : 0;
    texture_.upload(renderVramTiles(inspector.vram(), inspector.ppu().cgram, vramBpp_, paletteBase, vramChrBase_ * 0x2000,
                                    vramRow_ * kCols, kCols, kRows));
    texture_.draw(view);
    const Vector2 mouse = GetMousePosition();
    if (CheckCollisionPointRec(mouse, view)) {
        const int tx = static_cast<int>((mouse.x - view.x) / 24);
        const int ty = static_cast<int>((mouse.y - view.y) / 24);
        const int tile = (vramRow_ + ty) * kCols + tx;
        text(area.x, view.y + view.height + 6,
             TextFormat("Tile %d at VRAM byte %05X", tile, vramChrBase_ * 0x2000 + tile * vramBpp_ * 8));
    }
}

void DebugPanels::drawTilemap(Rectangle area, const Inspector& inspector)
{
    const Band* playfield = inspector.playfield();
    if (line_ < 0)
        line_ = inspector.viewLine();
    line_ = std::clamp(line_, 0, inspector.ppu().screenHeight - 1);
    stepper(area.x, area.y, "Layer BG", mapBg_, 1, 4);
    stepper(area.x + 230, area.y, "Scanline", line_, 0, inspector.ppu().screenHeight - 1, 1);
    const LineState& line = inspector.ppu().lines[line_];
    const Image32 image = renderTilemap(inspector.vram(), inspector.ppu().cgram, line, mapBg_ - 1);
    if (image.width == 0) {
        text(area.x, area.y + 30, TextFormat("BG%d is not used in mode %d", mapBg_, line.bgMode), kDim);
        return;
    }
    texture_.upload(image);
    const float scale = std::min(area.width / image.width, 1.0f * (area.height - 70) / image.height);
    const Rectangle view{area.x, area.y + 28, image.width * scale, image.height * scale};
    texture_.draw(view);

    const BgState& bg = line.bg[mapBg_ - 1];
    BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y), static_cast<int>(view.width), static_cast<int>(view.height));
    const int band = playfield ? playfield->height() : 224;
    for (int ox = -1; ox <= 0; ++ox)
        for (int oy = -1; oy <= 0; ++oy)
            DrawRectangleLinesEx(Rectangle{view.x + (bg.hScroll % image.width + ox * image.width) * scale,
                                           view.y + ((bg.vScroll + (playfield ? playfield->first : 0)) % image.height + oy * image.height) * scale,
                                           256 * scale, band * scale},
                                 1.5f, Color{255, 210, 90, 255});
    EndScissorMode();
    text(area.x, view.y + view.height + 6,
         TextFormat("map %05X  chr %05X  scroll %d,%d  %dx%d cells  %s", bg.mapAddr, bg.chrAddr, bg.hScroll, bg.vScroll,
                    bgMapTilesWide(bg), bgMapTilesHigh(bg), bg.tile16 ? "16x16 tiles" : "8x8 tiles"));
    text(area.x, view.y + view.height + 6 + kLineHeight, "Yellow box: area visible on screen for the selected scanline band", kDim);
}

void DebugPanels::drawOam(Rectangle area, const Inspector& inspector)
{
    const int line = inspector.viewLine();
    const std::vector<Sprite> sprites = decodeOam(inspector.ppu(), inspector.ppu().lines[line]);
    constexpr int kCell = 32;
    constexpr int kColumns = 12;
    Image32 atlas;
    atlas.width = kColumns * kCell;
    atlas.height = 11 * kCell;
    atlas.pixels.assign(static_cast<size_t>(atlas.width) * atlas.height, 0xff202020);
    std::vector<const Sprite*> visible;
    for (const Sprite& s : sprites) {
        if (!spriteOnScreen(s, inspector.ppu().screenHeight) || s.width > kCell)
            continue;
        visible.push_back(&s);
        const std::vector<uint32_t> px = renderSprite(inspector.vram(), inspector.ppu().cgram, inspector.ppu().lines[line], s);
        const int cx = (s.index % kColumns) * kCell;
        const int cy = (s.index / kColumns) * kCell;
        for (int y = 0; y < s.height; ++y)
            for (int x = 0; x < s.width; ++x)
                if (px[y * s.width + x])
                    atlas.pixels[static_cast<size_t>(cy + y) * atlas.width + cx + x] = px[y * s.width + x];
    }
    texture_.upload(atlas);
    const Rectangle view{area.x, area.y + 16, static_cast<float>(atlas.width), static_cast<float>(atlas.height)};
    text(area.x, area.y, TextFormat("%zu sprites on screen (cell = OAM index)", visible.size()), kDim);
    texture_.draw(view);

    float y = view.y + view.height + 6;
    int shown = 0;
    for (const Sprite* s : visible) {
        if (shown++ >= 8)
            break;
        text(area.x, y, TextFormat("#%03d  x%4d y%3d  %2dx%-2d  tile %02X  pal %d  prio %d %s%s", s->index, s->x, s->y,
                                   s->width, s->height, s->tile, s->palette, s->priority, s->hFlip ? "H" : "-", s->vFlip ? "V" : "-"));
        y += kLineHeight;
    }
}

void DebugPanels::drawMemory(Rectangle area, const Inspector& inspector)
{
    constexpr int kRows = 28;
    constexpr int kMaxRow = static_cast<int>(kWramSize) / 16 - kRows;
    if (CheckCollisionPointRec(GetMousePosition(), area))
        memoryRow_ -= static_cast<int>(GetMouseWheelMove()) * 4;
    float row = static_cast<float>(memoryRow_);
    GuiSliderBar(Rectangle{area.x + 40, area.y, area.width - 120, 16}, "WRAM", TextFormat("%05X", memoryRow_ * 16), &row, 0, kMaxRow);
    memoryRow_ = std::clamp(static_cast<int>(row), 0, kMaxRow);
    text(area.x, area.y + 20, "Red = changed recently (fades over ~1 second). Wheel scrolls.", kDim);
    for (int r = 0; r < kRows; ++r) {
        const size_t base = static_cast<size_t>(memoryRow_ + r) * 16;
        const float y = area.y + 40 + r * kLineHeight;
        text(area.x, y, TextFormat("%05X", static_cast<unsigned>(base)), kDim);
        for (int i = 0; i < 16; ++i) {
            const uint8_t age = inspector.changeAge(base + i);
            const float heat = age < 60 ? 1.0f - age / 60.0f : 0.0f;
            const Color c{static_cast<unsigned char>(225), static_cast<unsigned char>(225 - 170 * heat),
                          static_cast<unsigned char>(230 - 180 * heat), 255};
            text(area.x + 52 + i * 23, y, TextFormat("%02X", inspector.wram()[base + i]), c);
        }
    }
}

void DebugPanels::drawRegisters(Rectangle area, const Inspector& inspector)
{
    if (line_ < 0)
        line_ = inspector.viewLine();
    line_ = std::clamp(line_, 0, inspector.ppu().screenHeight - 1);
    stepper(area.x, area.y, "Scanline", line_, 0, inspector.ppu().screenHeight - 1, 1);
    stepper(area.x + 230, area.y, "Jump", line_, 0, inspector.ppu().screenHeight - 1, 10);
    const LineState& s = inspector.ppu().lines[line_];
    float y = area.y + 32;
    auto row = [&](const std::string& t) {
        text(area.x, y, t);
        y += kLineHeight;
    };
    row(TextFormat("BG mode %d   BG3 priority %d", s.bgMode, s.bg3Priority));
    row(TextFormat("Forced blank: %d   Brightness: %d", s.forcedBlank, s.brightness));
    row(TextFormat("Main screen (TM) %02X: %s", s.mainScreen, enabledLayers(s).c_str()));
    row(TextFormat("Sub screen (TS) %02X", s.subScreen));
    int small = 0;
    int large = 0;
    spriteSizes(s.objSize, small, large);
    row(TextFormat("OBJ sizes %d/%d   name base %05X   gap %04X", small, large, s.objBase, s.objGap));
    y += 6;
    for (int i = 0; i < 4; ++i) {
        const BgState& b = s.bg[i];
        row(TextFormat("BG%d %dbpp map %05X chr %05X scroll %4d,%4d size %d %s", i + 1, layerBpp(s.bgMode, i), b.mapAddr, b.chrAddr,
                       b.hScroll, b.vScroll, b.mapSize, b.tile16 ? "16px" : "8px"));
    }
}

void DebugPanels::drawFramebufferOverlay(Rectangle area, const Inspector& inspector, int frameWidth, int frameHeight) const
{
    if (frameWidth == 0 || frameHeight == 0)
        return;
    const float scaleX = area.width / frameWidth;
    const float scaleY = area.height / frameHeight;
    const float lineScale = scaleY * frameHeight / inspector.ppu().screenHeight;
    for (const Band& b : inspector.bands())
        DrawLine(static_cast<int>(area.x), static_cast<int>(area.y + b.first * lineScale), static_cast<int>(area.x + area.width),
                 static_cast<int>(area.y + b.first * lineScale), Color{90, 200, 255, 160});
    const float spriteScaleX = scaleX * frameWidth / 256.0f;
    for (const Sprite& s : decodeOam(inspector.ppu(), inspector.ppu().lines[inspector.viewLine()]))
        if (spriteOnScreen(s, inspector.ppu().screenHeight) && s.y < inspector.ppu().screenHeight)
            DrawRectangleLinesEx(Rectangle{area.x + s.x * spriteScaleX, area.y + s.y * lineScale, s.width * spriteScaleX,
                                           s.height * lineScale},
                                 1.0f, Color{255, 90, 90, 220});
}

void DebugPanels::drawScene(Rectangle area, const WorldScene& scene, int meshes, int particles)
{
    float y = area.y;
    auto line = [&](const std::string& s, Color c = kText) {
        text(area.x, y, s, c);
        y += kLineHeight;
    };
    const SceneStats stats = scene.stats();
    line("Profile: " + scene.profile().name);
    line(TextFormat("Chunks %d   meshes %d   atlas rebuilds/transitions %d", stats.chunks, meshes, stats.rebuilds));
    line(TextFormat("Cells: floor %d  wall %d  object %d  fire %d", stats.cells[static_cast<int>(TileClass::Floor)],
                    stats.cells[static_cast<int>(TileClass::Wall)], stats.cells[static_cast<int>(TileClass::Object)],
                    stats.cells[static_cast<int>(TileClass::Fire)]));
    line(TextFormat("Fire emitters %d   particles %d", static_cast<int>(scene.fires().size()), particles));
    const Entity* player = scene.tracker().player();
    line(player ? TextFormat("Player: entity %d at (%.0f, %.0f)", player->id, player->x, player->y)
                : "Player: none on screen",
         player ? kText : kDim);
    y += 6;
    line("id   world x/y     tile  pal  role     lock", kDim);
    for (const Entity& e : scene.tracker().entities()) {
        if (y + kLineHeight > area.y + area.height)
            break;
        line(TextFormat("%-4d %5.0f %5.0f   %03X   %d    %-8s %.0f%s", e.id, e.x, e.y, e.tile, e.palette,
                        spriteRoleName(e.role), e.lockDistance, player && e.id == player->id ? "  <player>" : ""));
    }
}
