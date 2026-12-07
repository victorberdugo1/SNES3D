#include "renderer/Picking.h"

#include <cmath>

#include "raymath.h"

namespace {

constexpr float kReach = 640;
constexpr float kStep = 1;

float surfaceHeight(const Cell& cell, const GameProfile& profile)
{
    if (cell.cls == TileClass::Wall)
        return profile.wallHeight;
    return cell.cls == TileClass::Object ? profile.objectHeight : 0;
}

}

AimTarget pickTarget(const WorldScene& scene, const Camera3D& camera)
{
    const GameProfile& profile = scene.profile();
    const float scale = profile.pixelsPerUnit;
    const Ray ray{camera.position, Vector3Normalize(Vector3Subtract(camera.target, camera.position))};

    AimTarget target;
    float nearest = kReach;
    for (const Entity& e : scene.tracker().entities()) {
        const float half = e.image.width / 2.0f;
        const BoundingBox box{{(e.x - half) / scale, 0, (e.y - half) / scale},
                              {(e.x + half) / scale, e.image.height / scale, (e.y + half) / scale}};
        const RayCollision hit = GetRayCollisionBox(ray, box);
        if (hit.hit && hit.distance * scale < nearest) {
            nearest = hit.distance * scale;
            target.entityId = e.id;
            target.description = TextFormat("Entity %d: sprite tile %03X palette %d role %s", e.id, e.tile, e.palette,
                                            spriteRoleName(e.role));
        }
    }

    for (float distance = 0; distance < nearest; distance += kStep) {
        const Vector3 p = Vector3Add(Vector3Scale(ray.position, scale), Vector3Scale(ray.direction, distance));
        for (int layer = 0; layer < kLayers; ++layer) {
            const Cell* cell = scene.cellAt(layer, p.x, p.z);
            if (!cell || cell->cls == TileClass::Empty || p.y > surfaceHeight(*cell, profile))
                continue;
            target.entityId = 0;
            target.description = TextFormat("BG%d tile %03X palette %d priority %d class %s", layer + 1, cell->tile,
                                            cell->palette, cell->priority, tileClassName(cell->cls));
            return target;
        }
    }
    return target;
}
