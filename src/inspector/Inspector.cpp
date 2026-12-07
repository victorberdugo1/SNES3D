#include "inspector/Inspector.h"

#include <algorithm>

Inspector::Inspector() : previousWram_(kWramSize, 0), age_(kWramSize, 255) {}

void Inspector::update()
{
    ppu_ = probePpu();
    vram_ = probeVram();
    wram_ = probeWram();
    bands_.clear();
    playfield_ = -1;
    int start = 0;
    for (int y = 1; y <= ppu_.screenHeight; ++y) {
        if (y == ppu_.screenHeight || ppu_.lines[y] != ppu_.lines[start]) {
            bands_.push_back(Band{start, y - 1, ppu_.lines[start]});
            const Band& band = bands_.back();
            const bool drawsBackground = band.state.visible() && (band.state.shows(0) || band.state.shows(1));
            if (drawsBackground && (playfield_ < 0 || band.height() > bands_[playfield_].height()))
                playfield_ = static_cast<int>(bands_.size()) - 1;
            start = y;
        }
    }
    changedBytes_ = 0;
    for (size_t i = 0; i < kWramSize; ++i) {
        if (wram_[i] != previousWram_[i]) {
            previousWram_[i] = wram_[i];
            age_[i] = 0;
            ++changedBytes_;
        } else if (age_[i] < 255) {
            ++age_[i];
        }
    }
}
