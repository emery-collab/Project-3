#pragma once

#include <string>
#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

class SpriteComponent {
public:
    SpriteID textureID = 0;
    Rect bounds;
    bool worldSpace = true;

    // Rendering layer.
    int layer = 0;

    // Empty means no shader.
    std::string shaderName;

    // Animation information.
    std::vector<SpriteID> animationFrames;
    float animationFrameDuration = 0.15f;
    float animationTimer = 0.0f;
    size_t currentAnimationFrame = 0;
    bool animated = false;
};

}
