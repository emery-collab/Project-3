#pragma once

#include <unordered_map>
#include <vector>
#include <string>
#include "MathUtil.h"
#include <SFML/Graphics.hpp>

namespace ECSEngine {

using SpriteID = size_t;

// Owns textures (unordered_map, stable addresses) and sprites (vector; SpriteID = index).
class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;

    // Makes a sprite from the sourceRect part of the texture. The ID stays valid for the manager's lifetime.
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);

    // id isn't checked. Reference is only valid until the next RegisterTexture (vector may move).
    sf::Sprite& GetSprite(SpriteID id);

    sf::Texture& GetTexture() {
        return mTexture;
    }

    /*
    struct SpriteData{
        sf::Texture* texData;
        Rect rectangle;
        sf::Sprite sprite;
        SpriteData(sf::Texture& t,const Rect& r)
        : texData(&t),rectangle(r),sprite(*texData){
            sprite.setTextureRect(sf::IntRect({(int)r.topLeft.x, (int)r.topLeft.y}, {(int)r.width, (int)r.height}));
        }
    };
    */

private:
    // Replaced the old variables and implemenation to use a shelf-stacking approach
    static constexpr unsigned int ATLAS_SIZE = 2048;

    sf::Texture mTexture;
    std::vector<sf::Sprite> mSprites;

    // Shelf-packing position.
    unsigned int mNextX = 0;
    unsigned int mNextY = 0;
    unsigned int mRowHeight = 0;
};

}  // namespace ECSEngine
