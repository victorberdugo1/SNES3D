#include "reconstruction/WorldScene.h"

#include <algorithm>
#include <cmath>

#include "reconstruction/Hash.h"

namespace {

constexpr float kScrollPeriod = 1024;
constexpr float kMaxScrollStep = 64;
constexpr float kAnchorTrust = 6;
constexpr int kMinCellsForReset = 64;
constexpr int kActivityGain = 48;
constexpr int kActivityMax = 192;
constexpr int kActivityFire = 64;
constexpr size_t kMaxFires = 48;
constexpr float kFireSpacing = 20;

float wrapDelta(float delta, float period)
{
    delta = std::fmod(delta, period);
    if (delta > period / 2)
        delta -= period;
    if (delta < -period / 2)
        delta += period;
    return delta;
}

bool layerShown(const LineState& state, int index)
{
    return layerBpp(state.bgMode, index) != 0 && state.shows(index);
}

}

void WorldScene::setProfile(const GameProfile& profile)
{
    profile_ = profile;
    sprites_.clear();
    clear();
}

void WorldScene::clear()
{
    for (LayerWorld& layer : layers_)
        layer.clear();
    scroll_ = {};
    atlas_.clear();
    tracker_.reset();
    anchor_ = {};
    fires_.clear();
    active_ = false;
    ++generation_;
}

void WorldScene::update(const Inspector& inspector, uint16_t joypad)
{
    const Band* band = inspector.playfield();
    if (!band || band->state.bgMode == 7)
        return;

    ++frame_;
    if (!trackScroll(band->state)) {
        clear();
        ++rebuilds_;
        trackScroll(band->state);
    }
    const Scroll& reference = scroll_[profile_.referenceLayer];
    viewCenter_ = {reference.x + 128, reference.y + (band->first + band->last) / 2.0f};

    const int cellX = static_cast<int>(std::floor(reference.x / kTilePx));
    const int cellY = static_cast<int>(std::floor(reference.y / kTilePx));
    if (!active_ || cellX != scannedCellX_ || cellY != scannedCellY_ || frame_ % profile_.tileInterval == 0) {
        scannedCellX_ = cellX;
        scannedCellY_ = cellY;
        scan(inspector, *band);
        updateFires();
        active_ = true;
    }
    probe_.update(inspector.wram(), joypad);
    tracker_.update(inspector, profile_, reference.x, reference.y, viewCenter_.x, viewCenter_.y, probe_);
    for (const Entity& e : tracker_.entities())
        sprites_.learn(e);
    anchor_.update(probe_, tracker_.player());
    if (anchor_.valid())
        tracker_.follow(anchor_.x(), anchor_.y());
    else
        tracker_.release();
}

bool WorldScene::trackScroll(const LineState& state)
{
    bool continuous = true;
    for (int i = 0; i < kLayers; ++i) {
        Scroll& s = scroll_[i];
        const BgState& bg = state.bg[i];
        if (!s.tracked) {
            s = {static_cast<float>(bg.hScroll), static_cast<float>(bg.vScroll + 1), bg.hScroll, bg.vScroll, true};
            continue;
        }
        const float dx = wrapDelta(static_cast<float>(bg.hScroll - s.rawX), kScrollPeriod);
        const float dy = wrapDelta(static_cast<float>(bg.vScroll - s.rawY), kScrollPeriod);
        if (i == profile_.referenceLayer && std::max(std::abs(dx), std::abs(dy)) > kMaxScrollStep)
            continuous = false;
        s.x += dx;
        s.y += dy;
        s.rawX = bg.hScroll;
        s.rawY = bg.vScroll;
    }
    const Scroll& reference = scroll_[profile_.referenceLayer];
    for (int i = 0; i < kLayers; ++i) {
        layers_[i].offsetX = reference.x - scroll_[i].x;
        layers_[i].offsetY = reference.y - scroll_[i].y;
    }
    return continuous;
}

void WorldScene::scan(const Inspector& inspector, const Band& band)
{
    if (atlas_.full()) {
        clear();
        ++rebuilds_;
        trackScroll(band.state);
    }
    for (int i = 0; i < kLayers; ++i) {
        const int index = (profile_.referenceLayer + i) % kLayers;
        if (!layerShown(band.state, index))
            continue;
        const int changedPercent = scanLayer(inspector, band, index);
        if (index == profile_.referenceLayer && changedPercent > profile_.resetRatio * 100) {
            clear();
            ++rebuilds_;
            trackScroll(band.state);
            scan(inspector, band);
            return;
        }
    }
}

int WorldScene::scanLayer(const Inspector& inspector, const Band& band, int index)
{
    const BgState& bg = band.state.bg[index];
    const Scroll& s = scroll_[index];
    LayerWorld& layer = layers_[index];
    const int size = bg.tile16 ? 16 : 8;
    const int mapWidth = bgMapTilesWide(bg) * size;
    const int mapHeight = bgMapTilesHigh(bg) * size;
    const int originX = static_cast<int>(s.x);
    const int originY = static_cast<int>(s.y);
    const int firstX = floorDiv(originX, kTilePx);
    const int lastX = floorDiv(originX + 255, kTilePx);
    const int firstY = floorDiv(originY + band.first, kTilePx);
    const int lastY = floorDiv(originY + band.last, kTilePx);
    int known = 0;
    int changed = 0;

    for (int cy = firstY; cy <= lastY; ++cy) {
        for (int cx = firstX; cx <= lastX; ++cx) {
            const int screenX = cx * kTilePx - originX;
            const int screenY = cy * kTilePx - originY;
            const int mapX = (bg.hScroll + screenX) & (mapWidth - 1);
            const int mapY = (bg.vScroll + 1 + screenY) & (mapHeight - 1);
            const TileEntry entry = readTilemapEntry(inspector.vram(), bg, mapX / size, mapY / size);
            int tile = entry.tile;
            if (bg.tile16) {
                tile += ((mapX & 8) != 0) != entry.hFlip ? 1 : 0;
                tile += ((mapY & 8) != 0) != entry.vFlip ? 16 : 0;
            }
            const int bpp = layerBpp(band.state.bgMode, index);
            uint64_t signature = 0;
            const AtlasTile art = atlasTile(inspector, band.state.bgMode, index, entry,
                                            bg.chrAddr + (tile & 0x3ff) * bpp * 8, signature);
            TileClass cls = profile_.classify(index, entry.tile, entry.palette, entry.priority);
            if (art.opacity < profile_.minOpacity)
                cls = TileClass::Empty;

            const Cell* previous = layer.find(cx, cy);
            const bool existed = previous && previous->signature != 0;
            known += existed;
            if (!existed && cls == TileClass::Empty)
                continue;
            Cell& cell = layer.at(cx, cy);
            const bool differs = cell.signature != signature || cell.cls != cls;
            if (existed && differs) {
                ++changed;
                cell.activity = static_cast<uint8_t>(std::min<int>(cell.activity + kActivityGain, kActivityMax));
            } else if (cell.activity > 0) {
                --cell.activity;
            }
            if (!differs)
                continue;
            cell.signature = signature;
            cell.slot = cls == TileClass::Wall ? art.solidSlot : art.slot;
            cell.tile = entry.tile;
            cell.palette = entry.palette;
            cell.priority = entry.priority;
            cell.cls = cls;
            cell.warm = art.warmth >= profile_.fireWarmRatio;
            layer.touch(cx, cy);
        }
    }
    return known >= kMinCellsForReset ? changed * 100 / known : 0;
}

AtlasTile WorldScene::atlasTile(const Inspector& inspector, int bgMode, int index, const TileEntry& entry,
                                uint32_t chrAddress, uint64_t& signature)
{
    const int bpp = layerBpp(bgMode, index);
    const int paletteBase = layerPaletteBase(bgMode, index, entry.palette);
    uint8_t indices[kTilePx * kTilePx];
    decodeTile(inspector.vram(), chrAddress, bpp, indices);
    uint32_t pixels[kTilePx * kTilePx];
    for (int y = 0; y < kTilePx; ++y) {
        for (int x = 0; x < kTilePx; ++x) {
            const uint8_t v = indices[(entry.vFlip ? 7 - y : y) * kTilePx + (entry.hFlip ? 7 - x : x)];
            pixels[y * kTilePx + x] = v ? bgr555ToRgba(inspector.ppu().cgram[(paletteBase + v) & 255]) : 0;
        }
    }
    signature = hashBytes(pixels, sizeof(pixels));
    if (const AtlasTile* known = atlas_.find(signature))
        return *known;
    return atlas_.full() ? AtlasTile{} : atlas_.add(signature, pixels, bgr555ToRgba(inspector.ppu().cgram[0]));
}

void WorldScene::updateFires()
{
    fires_.clear();
    for (const LayerWorld& layer : layers_) {
        for (const auto& [key, chunk] : layer.chunks()) {
            for (int i = 0; i < kChunkCells * kChunkCells && fires_.size() < kMaxFires; ++i) {
                const Cell& cell = chunk.cells[i];
                const bool burning = cell.cls == TileClass::Fire || (cell.warm && cell.activity >= kActivityFire);
                if (!burning)
                    continue;
                const WorldPoint p{(chunk.x * kChunkCells + i % kChunkCells + 0.5f) * kTilePx + layer.offsetX,
                                   (chunk.y * kChunkCells + i / kChunkCells + 0.5f) * kTilePx + layer.offsetY};
                const bool crowded = std::any_of(fires_.begin(), fires_.end(), [&](const WorldPoint& f) {
                    return std::hypot(f.x - p.x, f.y - p.y) < kFireSpacing;
                });
                if (!crowded)
                    fires_.push_back(p);
            }
        }
    }
}

WorldPoint WorldScene::playerFeet() const
{
    const Entity* player = tracker_.player();
    if (anchor_.valid() &&
        (!player || !anchor_.clean() || std::hypot(anchor_.x() - player->x, anchor_.y() - player->y) <= kAnchorTrust))
        return {anchor_.x(), anchor_.y()};
    return player ? WorldPoint{player->x, player->y} : viewCenter_;
}

const Cell* WorldScene::cellAt(int index, float x, float y) const
{
    const LayerWorld& layer = layers_[index];
    return layer.find(static_cast<int>(std::floor((x - layer.offsetX) / kTilePx)),
                      static_cast<int>(std::floor((y - layer.offsetY) / kTilePx)));
}

SceneStats WorldScene::stats() const
{
    SceneStats stats;
    stats.rebuilds = rebuilds_;
    for (const LayerWorld& layer : layers_) {
        stats.chunks += static_cast<int>(layer.chunks().size());
        for (const auto& [key, chunk] : layer.chunks())
            for (const Cell& cell : chunk.cells)
                ++stats.cells[static_cast<int>(cell.cls)];
    }
    return stats;
}
