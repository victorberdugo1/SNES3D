#include "graphics/DynamicTexture.h"

DynamicTexture::~DynamicTexture()
{
    if (texture_.id != 0)
        UnloadTexture(texture_);
}

void DynamicTexture::upload(const Image32& image)
{
    if (image.width == 0 || image.height == 0)
        return;
    if (texture_.id != 0 && texture_.width == image.width && texture_.height == image.height) {
        UpdateTexture(texture_, image.pixels.data());
        return;
    }
    if (texture_.id != 0)
        UnloadTexture(texture_);
    Image raw{const_cast<uint32_t*>(image.pixels.data()), image.width, image.height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    texture_ = LoadTextureFromImage(raw);
    SetTextureFilter(texture_, TEXTURE_FILTER_POINT);
}

void DynamicTexture::draw(Rectangle dst) const
{
    if (texture_.id == 0)
        return;
    DrawTexturePro(texture_, Rectangle{0, 0, static_cast<float>(texture_.width), static_cast<float>(texture_.height)}, dst,
                   Vector2{0, 0}, 0.0f, WHITE);
}
