#pragma once

#include <cstdint>
#include <vector>

#include "emulator/PpuProbe.h"

struct Band {
    int first = 0;
    int last = 0;
    LineState state;
    int height() const { return last - first + 1; }
};

class Inspector {
public:
    Inspector();
    void update();

    const PpuState& ppu() const { return ppu_; }
    const uint8_t* vram() const { return vram_; }
    const uint8_t* wram() const { return wram_; }
    uint8_t changeAge(size_t address) const { return age_[address]; }
    int changedBytes() const { return changedBytes_; }
    const std::vector<Band>& bands() const { return bands_; }
    const Band* playfield() const { return playfield_ >= 0 ? &bands_[playfield_] : nullptr; }
    int viewLine() const { return playfield() ? (playfield()->first + playfield()->last) / 2 : ppu_.screenHeight / 2; }

private:
    PpuState ppu_;
    const uint8_t* vram_ = nullptr;
    const uint8_t* wram_ = nullptr;
    std::vector<uint8_t> previousWram_;
    std::vector<uint8_t> age_;
    std::vector<Band> bands_;
    int playfield_ = -1;
    int changedBytes_ = 0;
};
