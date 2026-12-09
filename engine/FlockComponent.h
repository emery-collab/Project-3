#pragma once
#include <vector>
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include <unordered_map>

namespace ECSEngine {

struct FlockComponent {
    float speed = 0.0f;
    std::vector<SpriteID> beeFramesRight;
    std::vector<SpriteID> beeFramesLeft;
    float wanderAngle;
};

}  