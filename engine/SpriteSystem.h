#pragma once

#include <bitset>
#include <unordered_map>
#include <algorithm>
#include <string>
#include <vector>
#include <cstdint>
#include <cmath>

#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "EntityManager.h"
#include "MathUtil.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/Glsl.hpp>

namespace ECSEngine {

template <typename... Components>
class SpriteSystem : public System<Components...> {
    private:
        struct SpriteBatch {
            int layer;
            std::string shaderName;
            sf::VertexArray vertices;
            SpriteBatch(int layer, const std::string& shaderName) : layer(layer), shaderName(shaderName), vertices(sf::PrimitiveType::Triangles) {}
        };

        Point2D mInitialCameraCenter;
        bool mHasInitialCameraCenter = false;
        // time for sun shader
        float mElapsedTime = 0.0f;

public:
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }
    static Rect GetWorldBox(const LocationComponent& location, const CollisionComponent& collision) {
        return Rect(Point2D(location.loc.x + collision.collisionBox.topLeft.x, location.loc.y + collision.collisionBox.topLeft.y),
            collision.collisionBox.width,
            collision.collisionBox.height);
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override { 
        auto& em = scene->GetEntityManager();
        auto& spriteManager = engine->GetSpriteManager();
        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        // Remember the initial camera position for parallax.
        Point2D cameraCenter = windowManager.GetWorldCenter();

        if (!mHasInitialCameraCenter) {
            mInitialCameraCenter = cameraCenter;
            mHasInitialCameraCenter = true;
        }

        float dt = engine->GetDeltaTime();
        //update time for sun shader
        mElapsedTime += dt;

        // Collect sprites in rendering order.
        struct RenderItem {
            EntityID id;
            int layer;
        };

        std::vector<RenderItem> renderItems;

        for (const Entity& entity : em) {
            EntityID id = entity.GetID();

            if (!em.validEntity(id))
                continue;

            if (!em.template HasComponent<SpriteComponent>(id))
                continue;

            renderItems.push_back({id, em.template GetComponent<SpriteComponent>(id).layer});
        }

        // Stable sorting preserves entity order within each layer.
        std::stable_sort(renderItems.begin(), renderItems.end(), [](const RenderItem& a, const RenderItem& b) {
                return a.layer < b.layer;
            }
        );

        std::vector<SpriteBatch> batches;

        for (const RenderItem& item : renderItems) {

            auto& spr = em.template GetComponent<SpriteComponent>(item.id);

            // Update movement-based animation.
            if (spr.animateOnMovement && !spr.animationFrames.empty() &&
                em.template HasComponent<MovementComponent>(item.id) &&
                em.template HasComponent<CollisionComponent>(item.id)) {

                auto& movement = em.template GetComponent<MovementComponent>(item.id);
                auto& collision = em.template GetComponent<CollisionComponent>(item.id);

                // Determine the player's animation state.
                if (!collision.onGround) {

                    // Player is airborne.
                    spr.animated = false;
                    spr.animationTimer = 0.0f;

                    if (movement.velocity.y < 0.0f) {
                        // Moving upward.
                        spr.textureID = spr.jumpTextureID;
                    }
                    else {
                        // Moving downward.
                        spr.textureID = spr.fallTextureID;
                    }
                }
                else if (std::abs(movement.velocity.x) > 20.0f) {
                    
                    // Player is grounded and moving horizontally.
                    if (!spr.animated) {
                        spr.animated = true;
                        spr.currentAnimationFrame = 0;
                        spr.animationTimer = 0.0f;
                    }

                    spr.animationTimer += dt;

                    while (spr.animationTimer >= spr.animationFrameDuration) {
                        spr.animationTimer -= spr.animationFrameDuration;
                        spr.currentAnimationFrame = (spr.currentAnimationFrame + 1) % spr.animationFrames.size();
                    }

                    spr.textureID =
                        spr.animationFrames[spr.currentAnimationFrame];
                }
                else {

                    // Player is standing still.
                    spr.animated = false;
                    spr.currentAnimationFrame = 0;
                    spr.animationTimer = 0.0f;
                    spr.textureID = spr.idleTextureID;
                }
            }
            // Preserve ordinary looping animations for other entities.
            else if (spr.animated && !spr.animationFrames.empty()) {
                spr.animationTimer += dt;

                while (spr.animationTimer >= spr.animationFrameDuration) {
                    spr.animationTimer -= spr.animationFrameDuration;
                    spr.currentAnimationFrame = (spr.currentAnimationFrame + 1) % spr.animationFrames.size();
                }

                spr.textureID = spr.animationFrames[spr.currentAnimationFrame];
            }

            // Calculate sprite position.
            Point2D position = spr.bounds.topLeft;

            float width = spr.bounds.width;
            float height = spr.bounds.height;

            if (spr.worldSpace) {
                if (!em.template HasComponent<LocationComponent>(item.id))
                    continue;

                auto& loc = em.template GetComponent<LocationComponent>(item.id);

                Point2D worldPosition = loc.loc + spr.bounds.topLeft;

                // Apply parallax relative to initial camera position.
                Point2D cameraMovement = cameraCenter - mInitialCameraCenter;
                Point2D parallaxOffset = cameraMovement * (1.0f - spr.parallaxFactor);

                // Snap horizontal parallax movement to the pixel grid.
                float pixelSize = windowManager.GetWorldScale();

                if (pixelSize > 0.0f) {
                    parallaxOffset.x = std::round(parallaxOffset.x / pixelSize) * pixelSize;
                }

                // This game only uses horizontal camera movement.
                // Do not apply vertical parallax movement during screen shake.
                parallaxOffset.y = 0.0f;

                worldPosition = worldPosition + parallaxOffset;
                position = windowManager.WorldToWindow(worldPosition);
                width = windowManager.WorldToWindow(width);
                height = windowManager.WorldToWindow(height);
            }

            // Get atlas texture coordinates.
            sf::Sprite& sourceSprite = spriteManager.GetSprite(spr.textureID);

            sf::IntRect textureRect = sourceSprite.getTextureRect();

            float texLeft = static_cast<float>(textureRect.position.x);
            float texTop = static_cast<float>(textureRect.position.y);
            float texRight = texLeft + textureRect.size.x;
            float texBottom = texTop + textureRect.size.y;

            float left = position.x;
            float top = position.y;
            float right = left + width;
            float bottom = top + height;

            // Find or create a batch for this layer and shader.
            if (batches.empty() || batches.back().layer != spr.layer || batches.back().shaderName != spr.shaderName) {
                batches.emplace_back(spr.layer, spr.shaderName);
            }

            sf::VertexArray& vertices = batches.back().vertices;

            // This code specifically is for alpha, for our complex parallax + shader background.
            // I need the sun to be visible behind the cloud layer, so I have added opacity to layers.
            std::uint8_t alpha = static_cast<std::uint8_t>(std::clamp(spr.opacity, 0.0f, 1.0f) * 255.0f);

            // The red channel carries the bird's phase.
            // The bird vertex shader reads it before replacing the colour with white.
            if (spr.shaderName == "birds") {
                constexpr int subdivisions = 16;
                constexpr float twoPi = 6.283185f;

                float phase = std::fmod(spr.shaderPhase, twoPi);
                if (phase < 0.0f) {
                    phase += twoPi;
                }
                std::uint8_t phaseChannel = static_cast<std::uint8_t>((phase / twoPi) * 255.0f);

                // Each cell is two triangles.
                for (int y = 0; y < subdivisions; ++y) {
                    for (int x = 0; x < subdivisions; ++x) {
                        float u0 = static_cast<float>(x) / subdivisions;
                        float u1 = static_cast<float>(x + 1) / subdivisions;
                        float v0 = static_cast<float>(y) / subdivisions;
                        float v1 = static_cast<float>(y + 1) / subdivisions;

                        float x0 = left + u0 * width;
                        float x1 = left + u1 * width;
                        float y0 = top + v0 * height;
                        float y1 = top + v1 * height;

                        float tx0 = texLeft + u0 * (texRight - texLeft);
                        float tx1 = texLeft + u1 * (texRight - texLeft);
                        float ty0 = texTop + v0 * (texBottom - texTop);
                        float ty1 = texTop + v1 * (texBottom - texTop);

                        auto makeColor = [&](float u, float v) {
                            return sf::Color(phaseChannel, static_cast<std::uint8_t>(u * 255.0f), static_cast<std::uint8_t>(v * 255.0f), alpha );
                        };

                        sf::Color c00 = makeColor(u0, v0);
                        sf::Color c10 = makeColor(u1, v0);
                        sf::Color c11 = makeColor(u1, v1);
                        sf::Color c01 = makeColor(u0, v1);

                        // First triangle.
                        vertices.append(sf::Vertex({x0, y0}, c00, {tx0, ty0}));
                        vertices.append(sf::Vertex({x1, y0}, c10, {tx1, ty0}));
                        vertices.append(sf::Vertex({x1, y1}, c11, {tx1, ty1}));

                        // Second triangle.
                        vertices.append(sf::Vertex({x0, y0}, c00, {tx0, ty0}));
                        vertices.append(sf::Vertex({x1, y1}, c11, {tx1, ty1}));
                        vertices.append(sf::Vertex({x0, y1}, c01, {tx0, ty1}));
                    }
                }
            }
            else {
                // Preserve the existing rendering for all other sprites.
                sf::Color vertexColor(255, 255, 255, alpha);

                // First triangle.
                vertices.append(sf::Vertex({left, top}, vertexColor, {texLeft, texTop}));
                vertices.append(sf::Vertex({right, top}, vertexColor, {texRight, texTop}));
                vertices.append(sf::Vertex({right, bottom}, vertexColor, {texRight, texBottom}));

                // Second triangle.
                vertices.append(sf::Vertex({left, top}, vertexColor, {texLeft, texTop}));
                vertices.append(sf::Vertex({right, bottom}, vertexColor, {texRight, texBottom}));
                vertices.append(sf::Vertex({left, bottom}, vertexColor, {texLeft, texBottom}));
            }
        }

        // Draw each compatible batch.
        for (auto& batch : batches) {

            sf::RenderStates states;
            states.texture = &spriteManager.GetTexture();

            if (!batch.shaderName.empty()) {
                sf::Shader* shader = scene->GetShaderManager().GetShader(batch.shaderName);

                // sun shader
                if (shader != nullptr) {
                    if (batch.shaderName == "sun_pulse") {
                        shader->setUniform("time", mElapsedTime);
                    }
                    else if (batch.shaderName == "birds") {
                    shader->setUniform("time", mElapsedTime);
                    // Bobbing settings, in screen pixels.
                    shader->setUniform("bobAmplitude", 2.5f);
                    shader->setUniform("bobSpeed", 2.5f);

                    // Approximate centre of the sun in world coordinates.
                    // Calculate the sun's position in world space.
                    // The Y tile in sky.map is at column 11, row 2,
                    // with an additional one-tile vertical offset.
                    Point2D sunWorldCenter(1920.0f, 128.0f);
                    // Apply the sun's parallax movement.
                    Point2D cameraMovement = cameraCenter - mInitialCameraCenter;
                    Point2D sunParallaxOffset = cameraMovement * (1.0f - 0.05f);
                    sunParallaxOffset.y = 0.0f;
                    // Convert the sun's world position to screen coordinates.
                    Point2D sunScreen = windowManager.WorldToWindow(sunWorldCenter + sunParallaxOffset);
                    // Convert Y to OpenGL screen coordinates.
                    float windowHeight = static_cast<float>(window->getSize().y);
                    shader->setUniform("sunPosition", sf::Glsl::Vec2(sunScreen.x, windowHeight - sunScreen.y));
                    // Sun's approximate visible radius.
                    float sunRadius = windowManager.WorldToWindow(78.0f);
                    shader->setUniform("sunRadius", sunRadius);
                    shader->setUniform("darkening", 0.75f);
                }

                    states.shader = shader;
                }
            }

            window->draw(batch.vertices, states);
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
