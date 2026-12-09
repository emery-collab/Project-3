#pragma once

#include <unordered_map>

#include "MathUtil.h"

namespace ECSEngine {

// The sprite rectangle is relative to the entity location in the world
// This is only defined if an entity also has a LocationComponent.
class TimerComponent {
public:
    float seconds;
    SpriteID digitTextureID[10];
    EntityID digitID[3];

private:
};

}  // namespace ECSEngine
