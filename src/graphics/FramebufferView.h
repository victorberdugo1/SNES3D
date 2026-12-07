#pragma once

#include "emulator/EmulatorCore.h"
#include "raylib.h"

class FramebufferView {
public:
    FramebufferView() = default;
    ~FramebufferView();
    FramebufferView(const FramebufferView&) = delete;
    FramebufferView& operator=(const FramebufferView&) = delete;

    void upload(const VideoFrame& frame);
    void draw(Rectangle area, float aspect) const;
    static Rectangle fittedRect(Rectangle area, float aspect);

private:
    void release();

    Texture2D texture_{};
    uint64_t serial_ = 0;
};
