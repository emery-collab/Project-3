#pragma once

#include <bitset>
#include <unordered_map>
#include <string>
#include <vector>
#include <cstddef>
#include <cmath>

#include "MathUtil.h"
#include "SpriteManager.h"
#include "LocationComponent.h"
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
    // Sprite opacity: 1.0 = fully opaque, 0.0 = invisible.
    float opacity = 1.0f;

    // Empty means no shader.
    std::string shaderName;

    // Per-sprite phase offset for shader-based animation.
    float shaderPhase = 0.0f;

    // Animation information.
    std::vector<SpriteID> animationFrames;
    size_t currentAnimationFrame = 0;

    float animationFrameDuration = 0.15f;
    float animationTimer = 0.0f;

    bool animated = false;
    // Movement-based animation.
    // Idle sprite, displayed when the entity is not moving.
    SpriteID idleTextureID = 0;

    // jump/fall sprite
    SpriteID jumpTextureID = 0;
    SpriteID fallTextureID = 0;

    // Automatically animate when the entity moves horizontally.
    bool animateOnMovement = false;

};

}  // namespace ECSEngine
