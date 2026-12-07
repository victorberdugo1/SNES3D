#include "renderer/Renderer3D.h"

#include <cmath>
#include <vector>

#include "raymath.h"
#include "renderer/ChunkMesher.h"
#include "renderer/Shaders.h"
#include "rlgl.h"

namespace {

constexpr Color kClear{24, 24, 30, 255};
constexpr float kFogDensity = 0.025f;
constexpr float kAmbient = 0.55f;
constexpr uint64_t kSpriteKeepFrames = 120;

void setUniform(Shader shader, const char* name, const void* value, int type)
{
    SetShaderValue(shader, GetShaderLocation(shader, name), value, type);
}

Texture2D loadPointTexture(const Image32& image)
{
    const Image raw{const_cast<uint32_t*>(image.pixels.data()), image.width, image.height, 1,
                    PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Texture2D texture = LoadTextureFromImage(raw);
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
    return texture;
}

Vector3 groundPosition(float x, float y, const GameProfile& profile)
{
    return {x / profile.pixelsPerUnit, 0, y / profile.pixelsPerUnit};
}

}

Renderer3D::Renderer3D()
{
    lit_ = LoadShaderFromMemory(kLitVertexShader, kLitFragmentShader);
    cutout_ = LoadShaderFromMemory(nullptr, kCutoutFragmentShader);
    material_ = LoadMaterialDefault();
    material_.shader = lit_;
    const Vector3 lightDir = Vector3Normalize({-0.4f, -1.0f, -0.6f});
    const Vector3 fogColor{kClear.r / 255.0f, kClear.g / 255.0f, kClear.b / 255.0f};
    setUniform(lit_, "lightDir", &lightDir, SHADER_UNIFORM_VEC3);
    setUniform(lit_, "fogColor", &fogColor, SHADER_UNIFORM_VEC3);
    setUniform(lit_, "ambient", &kAmbient, SHADER_UNIFORM_FLOAT);
    lightingLoc_ = GetShaderLocation(lit_, "lighting");
    fogDensityLoc_ = GetShaderLocation(lit_, "fogDensity");
    viewPosLoc_ = GetShaderLocation(lit_, "viewPos");
}

Renderer3D::~Renderer3D()
{
    clearScene();
    if (atlas_.id != 0)
        UnloadTexture(atlas_);
    if (target_.id != 0)
        UnloadRenderTexture(target_);
    MemFree(material_.maps);
    UnloadShader(lit_);
    UnloadShader(cutout_);
}

void Renderer3D::clearScene()
{
    for (auto& [key, chunk] : chunks_)
        if (chunk.mesh.vertexCount > 0)
            UnloadMesh(chunk.mesh);
    chunks_.clear();
    for (auto& [hash, sprite] : sprites_)
        UnloadTexture(sprite.texture);
    sprites_.clear();
    particles_.clear();
}

void Renderer3D::sync(const WorldScene& scene)
{
    if (generation_ != scene.generation()) {
        clearScene();
        generation_ = scene.generation();
    }
    if (atlasRevision_ != scene.atlas().revision()) {
        if (atlas_.id == 0)
            atlas_ = loadPointTexture(scene.atlas().image());
        else
            UpdateTexture(atlas_, scene.atlas().image().pixels.data());
        material_.maps[MATERIAL_MAP_DIFFUSE].texture = atlas_;
        atlasRevision_ = scene.atlas().revision();
    }
    syncChunks(scene);
}

void Renderer3D::syncChunks(const WorldScene& scene)
{
    for (int layer = 0; layer < kLayers; ++layer) {
        for (const auto& [key, chunk] : scene.layer(layer).chunks()) {
            ChunkMesh& gpu = chunks_[{layer, key}];
            if (gpu.revision == chunk.revision)
                continue;
            if (gpu.mesh.vertexCount > 0)
                UnloadMesh(gpu.mesh);
            gpu.mesh = buildChunkMesh(scene.layer(layer), layer, chunk, scene.profile());
            gpu.revision = chunk.revision;
        }
    }
}

const Texture2D& Renderer3D::spriteTexture(const SpriteView& view)
{
    SpriteTexture& sprite = sprites_[view.hash];
    if (sprite.texture.id == 0)
        sprite.texture = loadPointTexture(*view.image);
    sprite.lastUsed = drawCount_;
    return sprite.texture;
}

void Renderer3D::evictSprites()
{
    for (auto it = sprites_.begin(); it != sprites_.end();) {
        if (drawCount_ - it->second.lastUsed < kSpriteKeepFrames) {
            ++it;
            continue;
        }
        UnloadTexture(it->second.texture);
        it = sprites_.erase(it);
    }
}

void Renderer3D::resizeTarget(int width, int height)
{
    if (target_.id != 0 && target_.texture.width == width && target_.texture.height == height)
        return;
    if (target_.id != 0)
        UnloadRenderTexture(target_);
    target_ = LoadRenderTexture(width, height);
}

void Renderer3D::draw(Rectangle area, const WorldScene& scene, const Camera3D& camera, const RenderOptions& options,
                      int hiddenEntity, float dt)
{
    if (area.width < 1 || area.height < 1)
        return;
    resizeTarget(static_cast<int>(area.width), static_cast<int>(area.height));

    const GameProfile& profile = scene.profile();
    std::vector<Vector3> emitters;
    if (options.particles)
        for (const WorldPoint& fire : scene.fires())
            emitters.push_back(groundPosition(fire.x, fire.y, profile));
    particles_.update(dt, emitters, 16.0f / profile.pixelsPerUnit);

    const float lighting = options.lighting ? 1.0f : 0.0f;
    const float fogDensity = options.fog ? kFogDensity : 0.0f;
    SetShaderValue(lit_, lightingLoc_, &lighting, SHADER_UNIFORM_FLOAT);
    SetShaderValue(lit_, fogDensityLoc_, &fogDensity, SHADER_UNIFORM_FLOAT);
    SetShaderValue(lit_, viewPosLoc_, &camera.position, SHADER_UNIFORM_VEC3);

    BeginTextureMode(target_);
    ClearBackground(kClear);
    BeginMode3D(camera);
    drawWorld(scene);
    ++drawCount_;
    drawEntities(scene, camera, hiddenEntity);
    evictSprites();
    particles_.draw(camera);
    drawOverlays(scene, camera, options);
    EndMode3D();
    EndTextureMode();

    DrawTextureRec(target_.texture, {0, 0, area.width, -area.height}, {area.x, area.y}, WHITE);
}

void Renderer3D::drawWorld(const WorldScene& scene) const
{
    const float scale = 1.0f / scene.profile().pixelsPerUnit;
    for (const auto& [key, chunk] : chunks_) {
        if (chunk.mesh.vertexCount == 0)
            continue;
        const LayerWorld& layer = scene.layer(key.first);
        DrawMesh(chunk.mesh, material_, MatrixTranslate(layer.offsetX * scale, 0, layer.offsetY * scale));
    }
}

void Renderer3D::drawEntities(const WorldScene& scene, const Camera3D& camera, int hiddenEntity)
{
    const GameProfile& profile = scene.profile();
    BeginShaderMode(cutout_);
    for (const Entity& e : scene.tracker().entities()) {
        if (e.id == hiddenEntity)
            continue;
        const Vector3 ground = groundPosition(e.x, e.y, profile);
        const float viewAngle = std::atan2(camera.position.z - ground.z, camera.position.x - ground.x);
        const Texture2D& texture = spriteTexture(scene.sprites().view(e, viewAngle));
        const Vector2 size{texture.width / profile.pixelsPerUnit, texture.height / profile.pixelsPerUnit};
        DrawBillboardPro(camera, texture, {0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                         ground, {0, 1, 0}, size, {size.x / 2, 0}, 0, WHITE);
    }
    EndShaderMode();
}

void Renderer3D::drawOverlays(const WorldScene& scene, const Camera3D& camera, const RenderOptions& options) const
{
    const GameProfile& profile = scene.profile();
    const float scale = 1.0f / profile.pixelsPerUnit;
    if (!options.debug)
        return;
    for (int layer = 0; layer < kLayers; ++layer) {
        const float side = kChunkCells * kTilePx * scale;
        for (const auto& [key, chunk] : scene.layer(layer).chunks())
            DrawCubeWires({(chunk.x + 0.5f) * side + scene.layer(layer).offsetX * scale, 0,
                           (chunk.y + 0.5f) * side + scene.layer(layer).offsetY * scale},
                          side, 0, side, DARKGRAY);
    }
    const int playerId = scene.tracker().player() ? scene.tracker().player()->id : 0;
    for (const Entity& e : scene.tracker().entities()) {
        const Vector3 base = groundPosition(e.x, e.y, profile);
        const float w = e.image.width * scale;
        const float h = e.image.height * scale;
        DrawCubeWires({base.x, h / 2, base.z}, w, h, w, e.id == playerId ? YELLOW : SKYBLUE);
    }
    for (const WorldPoint& fire : scene.fires())
        DrawSphereWires(groundPosition(fire.x, fire.y, profile), 4 * scale, 6, 6, ORANGE);
}
