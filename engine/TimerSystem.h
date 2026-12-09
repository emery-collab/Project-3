#pragma once

#include <algorithm>

#include "EntityManager.h"
#include "LocationComponent.h"
#include "TimerComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

template <typename... Components>
class TimerSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ScoreSystem");
        return name;
    }

    tSystemReturn Run([[maybe_unused]] EngineView<Components...>* engine, SceneView<Components...>* scene) override { 
        auto& em = scene->GetEntityManager();

        for (const Entity& entity : em) {
            EntityID id = entity.GetID();

            if (!em.validEntity(id) ||
                entity.GetType() != "timer" ||
                !em.template HasComponent<TimerComponent>(id)) {
                continue;
            }

            auto& timer = em.template GetComponent<TimerComponent>(id);

            // Keep the displayed score within the three available digits.
            timer.seconds += engine->GetDeltaTime();
            int displayed = std::clamp(static_cast<int>(timer.seconds), 0, 999);

            // Update each digit from right to left.
            for (int i = 2; i >= 0; --i) {
                int digit = displayed % 10;
                displayed /= 10;

                EntityID digitID = timer.digitID[i];

                if (!em.validEntity(digitID) || !em.template HasComponent<SpriteComponent>(digitID)) {
                    continue;
                }

                auto& sprite = em.template GetComponent<SpriteComponent>(digitID);
                sprite.textureID = timer.digitTextureID[digit];
            }
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
