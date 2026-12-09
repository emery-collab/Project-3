#pragma once

#include <algorithm>

#include "LocationComponent.h"
#include "EntityManager.h"
#include "SystemManager.h"
#include "FlockComponent.h"
#include <vector>
#include <random>
#include <cmath>
namespace ECSEngine {
struct BeeStats {
    Point2D position ;
    Point2D velocity;
};
Point2D Normalized(Point2D velocity){
    float length = sqrt(velocity.x*velocity.x + velocity.y*velocity.y);

    if(length < 0.01) return Point2D(0.0f,0.0f);

    return Point2D(velocity.x/length,velocity.y/length);

}
template <typename... Components>
class FlockSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ParticleSystem");
        return name;
    }

    tSystemReturn Run([[maybe_unused]]EngineView<Components...>* engine, SceneView<Components...>* scene) override { 
        auto& em = scene->GetEntityManager();

        // Time elapsed since the previous frame.
        //const float dt = std::clamp(engine->GetDeltaTime(), 0.0f, 0.05f);
        Rect window = scene->GetWindowManager().GetWindowBounds();
        Rect windowInWorld = scene->GetWindowManager().WindowToWorld(window);
        std::vector<BeeStats> beeInfo;
        
        for (const Entity& entity : em) {
            EntityID id = entity.GetID();

            // Skip entities that have been removed.
            if (!em.validEntity(id)) {
                continue;
            }

            // Particle requires both components.
            if (!em.template HasComponent<FlockComponent>(id)) {
                continue;
            }

            auto& location = em.template GetComponent<LocationComponent>(id);
            auto& move = em.template GetComponent<MovementComponent>(id);

            beeInfo.push_back({location.loc,move.velocity});
            
        }

        for (const Entity& entity : em) {
            EntityID id = entity.GetID();

            // Skip entities that have been removed.
            if (!em.validEntity(id)) {
                continue;
            }

            // Particle requires both components.
            if (!em.template HasComponent<FlockComponent>(id)) {
                continue;
            }
            auto& location = em.template GetComponent<LocationComponent>(id);
            auto& flock = em.template GetComponent<FlockComponent>(id);
            auto& move = em.template GetComponent<MovementComponent>(id);
            auto& sprite = em.template GetComponent<SpriteComponent>(id);

            Point2D total(0,0);
            Point2D difference (0,0);
            Point2D towards (0,0);

            for(size_t j = 0; j < beeInfo.size(); ++j){
                if((location.loc.x != beeInfo[j].position.x &&location.loc.y != beeInfo[j].position.y )){
                    difference = location.loc - beeInfo[j].position;
                    if(sqrt(difference.x*difference.x + difference.y * difference.y) < 200){
                        towards = towards + (beeInfo[j].position- location.loc);
                        total = total + beeInfo[j].velocity;
                    }
                }
            }
            Point2D match = Normalized(total);
            static std::mt19937 generator(std::random_device{}());
            static std::uniform_real_distribution<float> angleChange(-.1f, .1f);   
            flock.wanderAngle+= angleChange(generator);

            Point2D wander(float(cos(flock.wanderAngle)), float(sin(flock.wanderAngle)));
            Point2D seek(Normalized(towards));
            Point2D sum = match *0.3f + wander *0.5f + seek*0.2f;
            move.velocity = Normalized(sum) * flock.speed;

            static std::uniform_real_distribution<float> beelocationX(windowInWorld.topLeft.x + 0.1 * windowInWorld.width ,windowInWorld.topLeft.x + 0.9 * windowInWorld.width);
            static std::uniform_real_distribution<float> beelocationY(windowInWorld.topLeft.y + 0.1 * windowInWorld.height ,windowInWorld.topLeft.y + 0.9 * windowInWorld.height);
            if(location.loc.x + sprite.bounds.width < windowInWorld.topLeft.x - 150){
                float beeX = beelocationX(generator);
                float beeY = beelocationY(generator);   
            
                location.loc = Point2D(beeX,beeY);          
            }
            else if(location.loc.x  > windowInWorld.topLeft.x + windowInWorld.width +150){
                float beeX = beelocationX(generator);
                float beeY = beelocationY(generator);   
            
                location.loc = Point2D(beeX,beeY);  
            }
            if(location.loc.x + sprite.bounds.width < windowInWorld.topLeft.x - 20){
                location.loc.x  = windowInWorld.topLeft.x + windowInWorld.width + 10 ;            
            }
            else if(location.loc.x  > windowInWorld.topLeft.x + windowInWorld.width +20){
                location.loc.x = windowInWorld.topLeft.x - 10;
            }
            if(location.loc.y > windowInWorld.topLeft.y + windowInWorld.height + 20){
                location.loc.y  = windowInWorld.topLeft.y - 10;            
            }
            else if(location.loc.y + sprite.bounds.height  < windowInWorld.topLeft.y - 20){
                location.loc.y = windowInWorld.topLeft.y + windowInWorld.height+ 10;
            }
            if(move.velocity.x < -4){
                sprite.animationFrames = flock.beeFramesLeft;
            }
            else if (move.velocity.x > 4){
                sprite.animationFrames = flock.beeFramesRight;
            }
        }

        return kContinue;
    }

    
};


}  // namespace ECSEngine
