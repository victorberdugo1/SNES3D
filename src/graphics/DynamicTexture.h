#pragma once

#include "inspector/TileImages.h"
#include "raylib.h"

class DynamicTexture {
public:
    DynamicTexture() = default;
    ~DynamicTexture();
    DynamicTexture(const DynamicTexture&) = delete;
    DynamicTexture& operator=(const DynamicTexture&) = delete;

    void upload(const Image32& image);
    void draw(Rectangle dst) const;
    bool valid() const { return texture_.id != 0; }
    const Texture2D& texture() const { return texture_; }

private:
    Texture2D texture_{};
};
