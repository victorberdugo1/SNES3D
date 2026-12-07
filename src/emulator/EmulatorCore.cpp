#include "emulator/EmulatorCore.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>

#include "libretro.h"

namespace {

EmulatorCore* g_active = nullptr;
std::string g_lastError;

void logCallback(enum retro_log_level level, const char* fmt, ...)
{
    char text[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    if (level >= RETRO_LOG_WARN) {
        g_lastError = text;
        while (!g_lastError.empty() && (g_lastError.back() == '\n' || g_lastError.back() == '\r'))
            g_lastError.pop_back();
    }
    fputs(text, stderr);
}

bool environmentCallback(unsigned cmd, void* data)
{
    switch (cmd) {
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        return *static_cast<retro_pixel_format*>(data) == RETRO_PIXEL_FORMAT_RGB565;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        static_cast<retro_log_callback*>(data)->log = logCallback;
        return true;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *static_cast<const char**>(data) = ".";
        return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        *static_cast<bool*>(data) = true;
        return true;
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
        return true;
    default:
        return false;
    }
}

void videoCallback(const void* data, unsigned width, unsigned height, size_t pitch)
{
    if (g_active)
        g_active->onVideo(data, width, height, pitch);
}

void audioSampleCallback(int16_t, int16_t) {}

size_t audioBatchCallback(const int16_t*, size_t frames)
{
    return frames;
}

void inputPollCallback() {}

int16_t inputStateCallback(unsigned port, unsigned device, unsigned, unsigned id)
{
    if (!g_active || port != 0 || device != RETRO_DEVICE_JOYPAD || id > RETRO_DEVICE_ID_JOYPAD_R)
        return 0;
    return (g_active->joypad() >> id) & 1;
}

}

EmulatorCore::EmulatorCore()
{
    g_active = this;
    retro_set_environment(environmentCallback);
    retro_set_video_refresh(videoCallback);
    retro_set_audio_sample(audioSampleCallback);
    retro_set_audio_sample_batch(audioBatchCallback);
    retro_set_input_poll(inputPollCallback);
    retro_set_input_state(inputStateCallback);
    retro_init();
}

EmulatorCore::~EmulatorCore()
{
    unload();
    retro_deinit();
    g_active = nullptr;
}

bool EmulatorCore::loadRom(const std::string& path, std::string& error)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        error = "Cannot open " + path;
        return false;
    }
    std::vector<uint8_t> rom((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (rom.empty()) {
        error = "ROM file is empty";
        return false;
    }

    unload();
    g_lastError.clear();
    retro_game_info info{path.c_str(), rom.data(), rom.size(), nullptr};
    if (!retro_load_game(&info)) {
        error = g_lastError.empty() ? "Core rejected the ROM" : g_lastError;
        return false;
    }

    retro_system_av_info av{};
    retro_get_system_av_info(&av);
    if (av.timing.fps > 0)
        fps_ = av.timing.fps;
    if (av.geometry.aspect_ratio > 0)
        aspect_ = av.geometry.aspect_ratio;
    frameCount_ = 0;
    frame_ = VideoFrame{};
    header_ = parseRomHeader(rom);
    loaded_ = true;
    return true;
}

void EmulatorCore::unload()
{
    if (!loaded_)
        return;
    retro_unload_game();
    loaded_ = false;
}

void EmulatorCore::reset()
{
    if (!loaded_)
        return;
    retro_reset();
    frameCount_ = 0;
}

void EmulatorCore::runFrame(uint16_t joypad)
{
    if (!loaded_)
        return;
    joypad_ = joypad;
    retro_run();
    ++frameCount_;
}

uint8_t EmulatorCore::peek(uint32_t address) const
{
    const auto* ram = static_cast<const uint8_t*>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM));
    return ram && address < retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM) ? ram[address] : 0;
}

void EmulatorCore::poke(uint32_t address, uint8_t value)
{
    auto* ram = static_cast<uint8_t*>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM));
    if (ram && address < retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM))
        ram[address] = value;
}

void EmulatorCore::onVideo(const void* data, unsigned width, unsigned height, size_t pitch)
{
    if (!data)
        return;
    frame_.width = static_cast<int>(width);
    frame_.height = static_cast<int>(height);
    frame_.rgb565.resize(static_cast<size_t>(width) * height);
    const auto* src = static_cast<const uint8_t*>(data);
    for (unsigned y = 0; y < height; ++y)
        std::memcpy(&frame_.rgb565[static_cast<size_t>(y) * width], src + y * pitch, width * sizeof(uint16_t));
    ++frame_.serial;
}
