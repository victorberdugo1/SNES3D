#include "renderer/ChunkMesher.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace {

constexpr float kLayerLift = 0.02f;
constexpr float kUvInset = 0.02f;
constexpr int kStretchRows = 14;

struct MeshData {
    std::vector<float> vertices;
    std::vector<float> texcoords;
    std::vector<float> normals;
    std::vector<unsigned short> indices;

    void quad(const Vector3 (&p)[4], const Vector2 (&t)[4], Vector3 n)
    {
        const unsigned short base = static_cast<unsigned short>(vertices.size() / 3);
        for (int i = 0; i < 4; ++i) {
            vertices.insert(vertices.end(), {p[i].x, p[i].y, p[i].z});
            texcoords.insert(texcoords.end(), {t[i].x, t[i].y});
            normals.insert(normals.end(), {n.x, n.y, n.z});
        }
        for (int i : {0, 1, 2, 0, 2, 3})
            indices.push_back(static_cast<unsigned short>(base + i));
    }

    void quad(const Vector3 (&p)[4], const Rectangle& uv, Vector3 n)
    {
        const Vector2 t[4] = {{uv.x, uv.y}, {uv.x, uv.y + uv.height}, {uv.x + uv.width, uv.y + uv.height},
                              {uv.x + uv.width, uv.y}};
        quad(p, t, n);
    }
};

template <typename T>
T* copyBuffer(const std::vector<T>& data)
{
    T* out = static_cast<T*>(MemAlloc(static_cast<unsigned>(data.size() * sizeof(T))));
    std::memcpy(out, data.data(), data.size() * sizeof(T));
    return out;
}

Rectangle slotUv(uint16_t slot)
{
    const float texel = 1.0f / kAtlasSize;
    return {((slot % kAtlasColumns) * kTilePx + kUvInset) * texel, ((slot / kAtlasColumns) * kTilePx + kUvInset) * texel,
            (kTilePx - 2 * kUvInset) * texel, (kTilePx - 2 * kUvInset) * texel};
}

float cellHeight(const Cell* cell, const GameProfile& profile)
{
    if (!cell)
        return 0;
    if (cell->cls == TileClass::Wall)
        return profile.wallHeight;
    return cell->cls == TileClass::Object ? profile.objectHeight : 0;
}

bool isWall(const Cell* cell)
{
    return cell && cell->cls == TileClass::Wall;
}

bool isObject(const Cell* cell)
{
    return cell && cell->cls == TileClass::Object;
}

const Cell& elevationCell(const LayerWorld& layer, const Cell& cell, int cx, int cy, int dx, int dy, int segment)
{
    for (int i = 0; i < segment && isWall(layer.find(cx - dx, cy - dy)); ++i) {
        cx -= dx;
        cy -= dy;
    }
    const Cell* stacked = layer.find(cx, cy);
    return stacked ? *stacked : cell;
}

int runTop(const LayerWorld& layer, int cx, int cy)
{
    while (isWall(layer.find(cx, cy - 1)))
        --cy;
    return cy;
}

const Cell& capCell(const LayerWorld& layer, const Cell& cell, int cx, int cy)
{
    const Cell* cap = layer.find(cx, runTop(layer, cx, cy));
    return cap ? *cap : cell;
}

float columnShift(const LayerWorld& layer, int cx, int cy, const GameProfile& profile)
{
    const Cell* north = layer.find(cx, runTop(layer, cx, cy) - 1);
    return north && north->cls == TileClass::Floor ? static_cast<float>(profile.wallShift) / profile.pixelsPerUnit : 0;
}

float wallShift(const LayerWorld& layer, const Cell& cell, int cx, int cy, const GameProfile& profile)
{
    if (cell.cls != TileClass::Wall)
        return 0;
    if (const float shift = columnShift(layer, cx, cy, profile))
        return shift;
    for (const int step : {-1, 1})
        for (int x = cx + step; isWall(layer.find(x, cy)); x += step)
            if (const float shift = columnShift(layer, x, cy, profile))
                return shift;
    return 0;
}

bool isFloor(const Cell* cell)
{
    return cell && cell->cls == TileClass::Floor;
}

float floorBottomShift(const LayerWorld& layer, int cx, int cy, const GameProfile& profile)
{
    for (int k = 0; k < kStretchRows; ++k) {
        const Cell* below = layer.find(cx, cy + 1 + k);
        if (isWall(below)) {
            const float total = wallShift(layer, *below, cx, cy + 1 + k, profile);
            return total * (kStretchRows - k) / kStretchRows;
        }
        if (!isFloor(below))
            break;
    }
    return 0;
}

struct Side {
    int dx;
    int dy;
    Vector3 normal;
    Vector2 from;
    Vector2 to;
};

constexpr Side kSides[] = {
    {0, 1, {0, 0, 1}, {0, 1}, {1, 1}},
    {1, 0, {1, 0, 0}, {1, 1}, {1, 0}},
    {0, -1, {0, 0, -1}, {1, 0}, {0, 0}},
    {-1, 0, {-1, 0, 0}, {0, 0}, {0, 1}},
};

const Cell& boxFaceCell(const LayerWorld& layer, const Cell& cell, int cx, int cy, const Side& side)
{
    int back = cy;
    while (isObject(layer.find(cx, back - 1)))
        --back;
    int front = cy;
    while (isObject(layer.find(cx, front + 1)))
        ++front;
    int left = cx;
    while (isObject(layer.find(left - 1, front)))
        --left;
    int right = cx;
    while (isObject(layer.find(right + 1, front)))
        ++right;
    const int width = right - left + 1;
    const int depth = front - back + 1;
    int column = cx - left;
    if (side.dy < 0)
        column = right - cx;
    else if (side.dx < 0)
        column = (cy - back) * width / depth;
    else if (side.dx > 0)
        column = (front - cy) * width / depth;
    const Cell* face = layer.find(left + column, front);
    return face ? *face : cell;
}

void faceTexcoords(const Rectangle& r, const Side& side, float share, bool elevated, Vector2 (&t)[4])
{
    if (elevated && side.dx != 0) {
        const bool westFace = side.dx < 0;
        const float near = westFace ? r.x : r.x + r.width;
        const float far = near + (westFace ? r.width : -r.width) * share;
        const float from = westFace ? r.y : r.y + r.height;
        const float to = westFace ? r.y + r.height : r.y;
        t[0] = {far, from};
        t[1] = {near, from};
        t[2] = {near, to};
        t[3] = {far, to};
        return;
    }
    if (elevated && side.dy < 0) {
        const float far = r.y + r.height * share;
        t[0] = {r.x + r.width, far};
        t[1] = {r.x + r.width, r.y};
        t[2] = {r.x, r.y};
        t[3] = {r.x, far};
        return;
    }
    t[0] = {r.x, r.y};
    t[1] = {r.x, r.y + r.height * share};
    t[2] = {r.x + r.width, r.y + r.height * share};
    t[3] = {r.x + r.width, r.y};
}

}

Mesh buildChunkMesh(const LayerWorld& layer, int layerIndex, const Chunk& chunk, const GameProfile& profile)
{
    MeshData data;
    const float unit = 1.0f / profile.pixelsPerUnit;
    const float size = kTilePx * unit;
    for (int i = 0; i < kChunkCells * kChunkCells; ++i) {
        const Cell& cell = chunk.cells[i];
        if (cell.cls == TileClass::Empty)
            continue;
        const int cx = chunk.x * kChunkCells + i % kChunkCells;
        const int cy = chunk.y * kChunkCells + i / kChunkCells;
        const float x = cx * size;
        const float shift = wallShift(layer, cell, cx, cy, profile);
        const Cell* south = layer.find(cx, cy + 1);
        const bool floor = cell.cls == TileClass::Floor;
        const float bottomShift = floor ? floorBottomShift(layer, cx, cy, profile) : 0;
        const float topShift = floor && isFloor(layer.find(cx, cy - 1)) ? floorBottomShift(layer, cx, cy - 1, profile) : 0;
        const float gap = cell.cls == TileClass::Wall && south ? wallShift(layer, *south, cx, cy + 1, profile) - shift : 0;
        const float depth = floor ? size + bottomShift - topShift : size + std::max(gap, 0.0f);
        const bool stretchedTexture = floor && depth > size;
        const float z = cy * size + shift + topShift;
        const float height = cellHeight(&cell, profile);
        const float top = height > 0 ? height * unit : (kLayerLift * (kLayers - layerIndex)) * unit;
        const bool elevated = profile.elevation && cell.cls == TileClass::Wall;
        const bool boxed = profile.elevation && cell.cls == TileClass::Object;
        Rectangle uv = slotUv(elevated ? capCell(layer, cell, cx, cy).slot : cell.slot);
        if (elevated)
            uv.height = 0;
        const float topDepth = stretchedTexture ? depth : size;
        data.quad({{x, top, z}, {x, top, z + topDepth}, {x + size, top, z + topDepth}, {x + size, top, z}}, uv, {0, 1, 0});
        if (depth > size && !stretchedTexture) {
            Rectangle edge = uv;
            edge.y += edge.height;
            edge.height = 0;
            data.quad({{x, top, z + size}, {x, top, z + depth}, {x + size, top, z + depth}, {x + size, top, z + size}},
                      edge, {0, 1, 0});
        }
        if (height <= 0)
            continue;
        for (const Side& side : kSides) {
            const Cell* neighbor = layer.find(cx + side.dx, cy + side.dy);
            const bool offset = neighbor && wallShift(layer, *neighbor, cx + side.dx, cy + side.dy, profile) != shift;
            const float covered = offset ? 0 : cellHeight(neighbor, profile);
            for (float base = covered; base < height; base += kTilePx) {
                const float next = std::min(base + kTilePx, height);
                const Cell& art = elevated ? elevationCell(layer, cell, cx, cy, side.dx, side.dy,
                                                           static_cast<int>(base / kTilePx))
                                  : boxed  ? boxFaceCell(layer, cell, cx, cy, side)
                                           : cell;
                Vector2 t[4];
                faceTexcoords(slotUv(art.slot), side, (next - base) / kTilePx, elevated, t);
                const float reach = side.dx != 0 ? size : depth;
                const Vector2 a{x + side.from.x * size, z + side.from.y * reach};
                const Vector2 b{x + side.to.x * size, z + side.to.y * reach};
                data.quad({{a.x, next * unit, a.y}, {a.x, base * unit, a.y}, {b.x, base * unit, b.y}, {b.x, next * unit, b.y}},
                          t, side.normal);
                if (side.dx == 0 || depth <= size)
                    continue;
                const bool towardEnd = side.dx < 0;
                const float start = towardEnd ? z + size : z + depth;
                const float end = towardEnd ? z + depth : z + size;
                const Vector2 edge[2] = {towardEnd ? t[3] : t[0], towardEnd ? t[2] : t[1]};
                const Vector2 extension[4] = {edge[0], edge[1], edge[1], edge[0]};
                data.quad({{a.x, next * unit, start}, {a.x, base * unit, start}, {b.x, base * unit, end}, {b.x, next * unit, end}},
                          extension, side.normal);
            }
        }
    }

    Mesh mesh{};
    if (data.indices.empty())
        return mesh;
    mesh.vertexCount = static_cast<int>(data.vertices.size() / 3);
    mesh.triangleCount = static_cast<int>(data.indices.size() / 3);
    mesh.vertices = copyBuffer(data.vertices);
    mesh.texcoords = copyBuffer(data.texcoords);
    mesh.normals = copyBuffer(data.normals);
    mesh.indices = copyBuffer(data.indices);
    UploadMesh(&mesh, false);
    return mesh;
}
