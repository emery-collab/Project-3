#pragma once
#include <vector>
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include <unordered_map>

namespace ECSEngine {

// Marks an entity as part of the flock (bees) or as the chasing fly; read by FlockSystem.
// The frame lists hold SpriteIDs, valid for the SpriteManager's lifetime.
struct FlockComponent {
    float speed = 0.0f;
    std::vector<SpriteID> FramesRight;
    std::vector<SpriteID> FramesLeft;
    float wanderAngle;
    Point2D flyHome;
};

}  