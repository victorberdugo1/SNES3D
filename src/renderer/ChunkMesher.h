#pragma once

#include "raylib.h"
#include "reconstruction/WorldMap.h"

Mesh buildChunkMesh(const LayerWorld& layer, int layerIndex, const Chunk& chunk, const GameProfile& profile);
