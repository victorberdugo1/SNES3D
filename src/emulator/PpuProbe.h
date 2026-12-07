#pragma once

#include <cstddef>
#include <cstdint>

struct BgState {
    uint32_t mapAddr = 0;
    uint32_t chrAddr = 0;
    uint16_t hScroll = 0;
    uint16_t vScroll = 0;
    uint8_t mapSize = 0;
    bool tile16 = false;

    bool operator==(const BgState& o) const
    {
        return mapAddr == o.mapAddr && chrAddr == o.chrAddr && hScroll == o.hScroll && vScroll == o.vScroll &&
               mapSize == o.mapSize && tile16 == o.tile16;
    }
};

struct LineState {
    uint8_t brightness = 0;
    bool forcedBlank = false;
    uint8_t bgMode = 0;
    uint8_t bg3Priority = 0;
    uint8_t mainScreen = 0;
    uint8_t subScreen = 0;
    uint8_t objSize = 0;
    uint32_t objBase = 0;
    uint32_t objGap = 0;
    BgState bg[4];

    bool visible() const { return !forcedBlank && brightness > 0; }
    bool shows(int layer) const { return ((mainScreen | subScreen) >> layer) & 1; }

    bool operator==(const LineState& o) const
    {
        return brightness == o.brightness && forcedBlank == o.forcedBlank && bgMode == o.bgMode && bg3Priority == o.bg3Priority && mainScreen == o.mainScreen &&
               subScreen == o.subScreen && objSize == o.objSize && objBase == o.objBase && objGap == o.objGap &&
               bg[0] == o.bg[0] && bg[1] == o.bg[1] && bg[2] == o.bg[2] && bg[3] == o.bg[3];
    }
    bool operator!=(const LineState& o) const { return !(*this == o); }
};

constexpr int kMaxLines = 256;

struct PpuState {
    int screenHeight = 224;
    LineState regs;
    LineState lines[kMaxLines];
    uint16_t cgram[256] = {};
    uint8_t oam[544] = {};
};

constexpr size_t kWramSize = 0x20000;
constexpr size_t kVramSize = 0x10000;

PpuState probePpu();
const uint8_t* probeWram();
const uint8_t* probeVram();
