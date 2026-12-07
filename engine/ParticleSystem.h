#pragma once

#include <algorithm>

#include "LocationComponent.h"
#include "EntityManager.h"
#include "SystemManager.h"
#include "ParticleComponent.h"

namespace ECSEngine {

template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ParticleSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override { 
        auto& em = scene->GetEntityManager();

        // Time elapsed since the previous frame.
        const float dt = std::clamp(engine->GetDeltaTime(), 0.0f, 0.05f);

        for (const Entity& entity : em) {
            EntityID id = entity.GetID();

            // Skip entities that have been removed.
            if (!em.validEntity(id)) {
                continue;
            }

            // Particle requires both components.
            if (!em.template HasComponent<ParticleComponent>(id)) {
                continue;
            }

            //auto& location = em.template GetComponent<LocationComponent>(id);

            // if (em.template HasComponent<MovementComponent>(id)) {
            //     auto& movement = em.template GetComponent<MovementComponent>(id);
            //     location.loc = location.loc + movement.velocity * dt;
            // }
           
            auto& lifetime = em.template GetComponent<ParticleComponent>(id);


            // Update position using velocity and elapsed time.

            

            lifetime.lifeLeftToLive -= dt;

            if(lifetime.lifeLeftToLive< 0.0f){
                em.RemoveEntity(id);
            }
        }

        return kContinue;
    }
    
};

}  // namespace ECSEngine
