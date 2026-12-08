#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

class PlayerProbe {
public:
    static constexpr size_t kNone = std::numeric_limits<size_t>::max();

    PlayerProbe();
    void update(const uint8_t* wram, uint16_t joypad);
    int moveX() const { return sign(deltaX_); }
    int moveY() const { return sign(deltaY_); }
    bool locked() const { return columnX_ != kNone && columnY_ != kNone; }
    void rejectX();
    void rejectY();
    int x() const { return last_[columnX_]; }
    int y() const { return last_[columnY_]; }

private:
    static int sign(int v) { return (v > 0) - (v < 0); }

    std::vector<uint16_t> last_;
    std::vector<int> scoreX_;
    std::vector<int> scoreY_;
    std::vector<bool> banned_;
    size_t columnX_;
    size_t columnY_;
    int deltaX_ = 0;
    int deltaY_ = 0;
};
