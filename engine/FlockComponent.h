#pragma once
#include <vector>
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include <unordered_map>

namespace ECSEngine {

struct FlockComponent {
    float speed = 0.0f;
    std::vector<SpriteID> FramesRight;
    std::vector<SpriteID> FramesLeft;
    float wanderAngle;
    Point2D flyHome;
};

}  