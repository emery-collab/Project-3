#pragma once

#include <bitset>
#include <unordered_map>
#include <string>
#include <vector>
#include <cstddef>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

class SpriteComponent {

public:
    // Current sprite to render.
    SpriteID textureID = 0;

    // Sprite position and dimensions relative to its entity.
    Rect bounds;

    // Whether this sprite uses world or screen coordinates.
    bool worldSpace = true;

    // Rendering order.
    int layer = 0;

    // Parallax factor:
    // 1.0 = normal camera movement
    // 0.0 = stationary relative to screen
    float parallaxFactor = 1.0f;

    // Empty means no shader.
    std::string shaderName;

    // Animation information.
    std::vector<SpriteID> animationFrames;
    size_t currentAnimationFrame = 0;

    float animationFrameDuration = 0.15f;
    float animationTimer = 0.0f;

    bool animated = false;
};

}  // namespace ECSEngine
