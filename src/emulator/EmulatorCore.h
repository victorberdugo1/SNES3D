#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "inspector/RomHeader.h"

struct VideoFrame {
    int width = 0;
    int height = 0;
    std::vector<uint16_t> rgb565;
    uint64_t serial = 0;
};

class EmulatorCore {
public:
    EmulatorCore();
    ~EmulatorCore();
    EmulatorCore(const EmulatorCore&) = delete;
    EmulatorCore& operator=(const EmulatorCore&) = delete;

    bool loadRom(const std::string& path, std::string& error);
    void unload();
    void reset();
    void runFrame(uint16_t joypad);
    uint8_t peek(uint32_t address) const;
    void poke(uint32_t address, uint8_t value);

    bool loaded() const { return loaded_; }
    double fps() const { return fps_; }
    float aspect() const { return aspect_; }
    uint64_t frameCount() const { return frameCount_; }
    const VideoFrame& frame() const { return frame_; }
    const RomHeader& header() const { return header_; }

    void onVideo(const void* data, unsigned width, unsigned height, size_t pitch);
    uint16_t joypad() const { return joypad_; }

private:
    bool loaded_ = false;
    double fps_ = 60.0988;
    float aspect_ = 4.0f / 3.0f;
    uint64_t frameCount_ = 0;
    uint16_t joypad_ = 0;
    VideoFrame frame_;
    RomHeader header_;
};
