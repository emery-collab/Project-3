#pragma once

#include <algorithm>

#include "LocationComponent.h"
#include "EntityManager.h"
#include "SystemManager.h"
#include "ParticleComponent.h"
#include <random>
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
            if (!em.template HasComponent<ParticleComponent>(id) || !em.template HasComponent<ParticleComponent>(id)) {
                continue;
            }

            //auto& location = em.template GetComponent<LocationComponent>(id);

            // if (em.template HasComponent<MovementComponent>(id)) {
            //     auto& movement = em.template GetComponent<MovementComponent>(id);
            //     location.loc = location.loc + movement.velocity * dt;
            // }
           
            auto& lifetime = em.template GetComponent<ParticleComponent>(id);
            auto& sprite = em.template GetComponent<SpriteComponent>(id);

            // Update position using velocity and elapsed time.

            

            lifetime.lifeLeftToLive -= 5*dt;

            sprite.bounds.width = lifetime.startWidth*(lifetime.lifeLeftToLive/ lifetime.lifeStart);
            sprite.bounds.height = lifetime.startHeight*(lifetime.lifeLeftToLive/ lifetime.lifeStart);

            if(lifetime.lifeLeftToLive< 0.0f){
                em.RemoveEntity(id);
            }
        }

        return kContinue;
    }
    
};

template <typename... Components>
void ParticleBurst(EntityManager<Components...>& em, Point2D spot, SpriteID spr, const std::string& shaderType) {
    struct ParticleData {Point2D location; SpriteID textureID;};
    static std::mt19937 generator(std::random_device{}());
    static std::uniform_real_distribution<float> burstAmount(3.0f, 6.0f);   
    float amount = burstAmount(generator);  

    std::vector<ParticleData> pendingParticle;
    for(int i= 0;i < amount;i++){
        pendingParticle.push_back({spot, spr});
    }
    for (const ParticleData& data : pendingParticle) {
        EntityID parID = em.CreateEntity("particle");

        
        //static std::uniform_real_distribution<float> angleDistribution(0.0f, 1.0f * 3.14159265f);
        static std::uniform_real_distribution<float> angleDistribution(-1.0f * 3.14159265f, 0);

        static std::uniform_real_distribution<float> burstDistributionSize(16.0f, 48.0f);   
        float sizeForPartcle = burstDistributionSize(generator); 
        
        static std::uniform_real_distribution<float> burstDistributionSpeed(100.0f, 200.0f);   
        float speedForPartcle = burstDistributionSpeed(generator);  

        static std::uniform_real_distribution<float> burstDistributionLifetime(1.5f, 2.5f);   
        float lifeForPartcle = burstDistributionLifetime(generator);  

        // Location component.
        LocationComponent location{};
        location.loc = data.location;
        em.AddComponent(parID, location);

        // Sprite component.
        SpriteComponent sprite{};
        sprite.textureID = data.textureID;
        sprite.bounds = Rect(Point2D(0.0f, 0.0f), sizeForPartcle, sizeForPartcle);
        sprite.worldSpace = true;
        sprite.layer = 4; // Render particles above background and world.
        if(shaderType == "land") sprite.shaderName = "white";
        if(shaderType == "star") sprite.shaderName = "gold_tint";
        if(shaderType == "hurt") sprite.shaderName = "red_pulse";

        em.AddComponent(parID, sprite);

        ParticleComponent life{};
        life.lifeLeftToLive = lifeForPartcle;
        life.lifeStart = lifeForPartcle; 
        life.startHeight = sizeForPartcle;
        life.startWidth = sizeForPartcle;
        em.AddComponent(parID, life);

        // Movement component with a random direction.
        float angle = angleDistribution(generator);
        float speed = speedForPartcle;
        

        MovementComponent movement{};
        movement.velocity = Point2D(std::cos(angle) * speed, std::sin(angle) * speed);
        GravityComponent gravity{Point2D(0.0f,200.0f)};
        em.AddComponent(parID, movement);
        em.AddComponent(parID, gravity);
    }
        
    

}

}  // namespace ECSEngine
