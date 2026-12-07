#include "graphics/FramebufferView.h"

#include <algorithm>

FramebufferView::~FramebufferView()
{
    release();
}

void FramebufferView::release()
{
    if (texture_.id != 0)
        UnloadTexture(texture_);
    texture_ = Texture2D{};
}

void FramebufferView::upload(const VideoFrame& frame)
{
    if (frame.serial == 0 || frame.serial == serial_)
        return;
    if (texture_.id == 0 || texture_.width != frame.width || texture_.height != frame.height) {
        release();
        Image image{const_cast<uint16_t*>(frame.rgb565.data()), frame.width, frame.height, 1,
                    PIXELFORMAT_UNCOMPRESSED_R5G6B5};
        texture_ = LoadTextureFromImage(image);
        SetTextureFilter(texture_, TEXTURE_FILTER_POINT);
    } else {
        UpdateTexture(texture_, frame.rgb565.data());
    }
    serial_ = frame.serial;
}

Rectangle FramebufferView::fittedRect(Rectangle area, float aspect)
{
    const float h = std::min(area.height, area.width / aspect);
    const float w = h * aspect;
    return Rectangle{area.x + (area.width - w) / 2, area.y + (area.height - h) / 2, w, h};
}

void FramebufferView::draw(Rectangle area, float aspect) const
{
    if (texture_.id == 0)
        return;
    const Rectangle dst = fittedRect(area, aspect);
    Rectangle src{0, 0, static_cast<float>(texture_.width), static_cast<float>(texture_.height)};
    DrawTexturePro(texture_, src, dst, Vector2{0, 0}, 0.0f, WHITE);
}
