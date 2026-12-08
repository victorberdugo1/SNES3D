#include "reconstruction/PlayerProbe.h"

#include <algorithm>
#include <cstdlib>

#include "emulator/PpuProbe.h"
#include "input/InputMap.h"

namespace {

constexpr size_t kWordCount = kWramSize / 2;
constexpr int kMaxStep = 16;
constexpr int kScoreCap = 4096;
constexpr int kScoreToLock = 64;

uint16_t wordAt(const uint8_t* wram, size_t index)
{
    return static_cast<uint16_t>(wram[index * 2] | (wram[index * 2 + 1] << 8));
}

void vote(int& score, int want, int delta)
{
    if (want == 0)
        return;
    const bool agrees = delta != 0 && (delta > 0) == (want > 0);
    score = std::clamp(score + (agrees ? 1 : -1), -kScoreCap, kScoreCap);
}

size_t strongest(const std::vector<int>& scores)
{
    const auto best = std::max_element(scores.begin(), scores.end());
    return *best >= kScoreToLock ? static_cast<size_t>(best - scores.begin()) : PlayerProbe::kNone;
}

}

PlayerProbe::PlayerProbe()
    : last_(kWordCount, 0), scoreX_(kWordCount, 0), scoreY_(kWordCount, 0), banned_(kWordCount, false), columnX_(kNone),
      columnY_(kNone)
{
}

void PlayerProbe::update(const uint8_t* wram, uint16_t joypad)
{
    const int wantX = dpadX(joypad);
    const int wantY = dpadY(joypad);
    deltaX_ = 0;
    deltaY_ = 0;
    for (size_t i = 0; i < kWordCount; ++i) {
        const uint16_t now = wordAt(wram, i);
        const int delta = static_cast<int16_t>(now - last_[i]);
        last_[i] = now;
        if (banned_[i] || std::abs(delta) > kMaxStep)
            continue;
        if (i == columnX_)
            deltaX_ = delta;
        if (i == columnY_)
            deltaY_ = delta;
        vote(scoreX_[i], wantX, delta);
        vote(scoreY_[i], wantY, delta);
    }
    columnX_ = strongest(scoreX_);
    columnY_ = strongest(scoreY_);
}

void PlayerProbe::rejectX()
{
    if (columnX_ == kNone)
        return;
    banned_[columnX_] = true;
    scoreX_[columnX_] = 0;
    columnX_ = kNone;
}

void PlayerProbe::rejectY()
{
    if (columnY_ == kNone)
        return;
    banned_[columnY_] = true;
    scoreY_[columnY_] = 0;
    columnY_ = kNone;
}
