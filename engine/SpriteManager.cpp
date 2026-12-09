
#include "SpriteManager.h"
#include <iostream>
#include <cassert>


namespace ECSEngine {

SpriteManager::SpriteManager() : mTexture(sf::Vector2u(ATLAS_SIZE, ATLAS_SIZE)) 
{
    mTexture.setSmooth(false);
}

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect)
{
    // Load the original image.
    sf::Image original;
    std::string textKey = texturePath + "|"+std::to_string(sourceRect.topLeft.x)+"|"+std::to_string(sourceRect.topLeft.y)+"|"+std::to_string(sourceRect.width)+"|"+std::to_string(sourceRect.height);
    if (mRegistered.contains(textKey)) return mRegistered[textKey];

    if (!original.loadFromFile(texturePath)) {
        std::cerr << "Failed to load texture: " << texturePath << "\n";
        return static_cast<SpriteID>(-1);
    }


    // Extract the requested rectangle.
    int sourceX = static_cast<int>(sourceRect.topLeft.x);
    int sourceY = static_cast<int>(sourceRect.topLeft.y);

    unsigned int width = static_cast<unsigned int>(sourceRect.width);
    unsigned int height = static_cast<unsigned int>(sourceRect.height);

    // Validate source rectangle.
    sf::Vector2u originalSize = original.getSize();

    if (sourceX < 0 || sourceY < 0 || width == 0 || height == 0 || static_cast<unsigned int>(sourceX) + width > originalSize.x ||
        static_cast<unsigned int>(sourceY) + height > originalSize.y)
    {
        std::cerr << "Invalid source rectangle: " << texturePath << "\n";
        return static_cast<SpriteID>(-1);
    }

    // Move to the next row if necessary.
    if (mNextX + width > ATLAS_SIZE) {
        mNextX = 0;
        mNextY += mRowHeight;
        mRowHeight = 0;
    }

    // Check whether the atlas has enough room.
    if (mNextY + height > ATLAS_SIZE) {
        std::cerr << "Sprite atlas is full!\n";
        return static_cast<SpriteID>(-1);
    }

    // Create an image containing only the requested sprite.
    sf::Image spriteImage(sf::Vector2u(width, height), sf::Color::Transparent);

    //assert to fix warning
    bool copied = spriteImage.copy(original, sf::Vector2u(0, 0), sf::IntRect(sf::Vector2i(sourceX, sourceY), sf::Vector2i(width, height)));
    assert(copied);

    // Copy the extracted sprite into the atlas.
    sf::Vector2u atlasPosition(mNextX, mNextY);

    mTexture.update(spriteImage, atlasPosition);

    // Create a sprite referencing the atlas.
    sf::Sprite sprite(mTexture, sf::IntRect(sf::Vector2i(mNextX, mNextY), sf::Vector2i(width, height)));

    SpriteID id = mSprites.size();

    mSprites.push_back(std::move(sprite));

    // Update shelf-packing position.
    mNextX += width;
    mRowHeight = std::max(mRowHeight, height);
    mRegistered[textKey] = id;
    return id;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    assert(id < mSprites.size());
    return mSprites[id];
}

}
