#pragma once

#include <map>
#include <utility>

#include "raylib.h"
#include "reconstruction/WorldScene.h"
#include "renderer/ParticleSystem.h"

struct RenderOptions {
    bool lighting = true;
    bool fog = true;
    bool particles = true;
    bool debug = false;
};

class Renderer3D {
public:
    Renderer3D();
    ~Renderer3D();
    Renderer3D(const Renderer3D&) = delete;
    Renderer3D& operator=(const Renderer3D&) = delete;

    void sync(const WorldScene& scene);
    void draw(Rectangle area, const WorldScene& scene, const Camera3D& camera, const RenderOptions& options,
              int hiddenEntity, float dt);
    int meshCount() const { return static_cast<int>(chunks_.size()); }
    int particleCount() const { return particles_.count(); }

private:
    struct ChunkMesh {
        Mesh mesh{};
        uint64_t revision = 0;
    };

    struct SpriteTexture {
        Texture2D texture{};
        uint64_t lastUsed = 0;
    };

    void clearScene();
    void syncChunks(const WorldScene& scene);
    const Texture2D& spriteTexture(const SpriteView& view);
    void evictSprites();
    void resizeTarget(int width, int height);
    void drawWorld(const WorldScene& scene) const;
    void drawEntities(const WorldScene& scene, const Camera3D& camera, int hiddenEntity);
    void drawOverlays(const WorldScene& scene, const Camera3D& camera, const RenderOptions& options) const;

    Shader lit_{};
    Shader cutout_{};
    Material material_{};
    Texture2D atlas_{};
    RenderTexture2D target_{};
    std::map<std::pair<int, uint64_t>, ChunkMesh> chunks_;
    std::map<uint64_t, SpriteTexture> sprites_;
    ParticleSystem particles_;
    uint64_t atlasRevision_ = 0;
    uint64_t generation_ = 0;
    uint64_t drawCount_ = 0;
    int lightingLoc_ = -1;
    int fogDensityLoc_ = -1;
    int viewPosLoc_ = -1;
};
