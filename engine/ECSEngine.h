#pragma once

#include <vector>

#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "EntityManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "ScoreComponent.h"
#include "SoundManager.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include "Scene.h"
//#include "ShaderManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

template <typename... Components>
class EngineView {
public:
    virtual SoundManager& GetSoundManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    //virtual EntityManager<Components...>& GetEntityManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;
    // Top scene of the stack. The reference is valid until that scene is popped.
    virtual SceneView<Components...>& GetScene() = 0;
    // New, empty scene sharing the engine's window. The caller owns it until it is given to AddScene.
    virtual std::shared_ptr<SceneView<Components...>>  MakeScene() = 0;
    // Push / pop are queued and applied after the current frame, so a system may call them
    // mid-frame. Only the top scene runs and draws; scenes below it are paused, not destroyed.
    // A popped scene is destroyed once nothing else holds its shared_ptr.
    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;
    virtual void PopScene() = 0;
    //virtual ShaderManager& GetShaderManager() = 0;

    // Returns the time elapsed since the previous frame, in seconds.
    virtual float GetDeltaTime() const = 0;
};

template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    ~ECSEngine();

    void Run();

    SoundManager& GetSoundManager() override { return mSoundManager; }

    //ShaderManager& GetShaderManager() override { return mShaderManager; }

    SpriteManager& GetSpriteManager() override { return mSpriteManager; }

    //EntityManager<Components...>& GetEntityManager() override { return mEntityManager; }

    WindowManager& GetWindowManager() override { return mWindowManager; }

    //SystemManager<Components...>& GetSystemManager() { return mSystemManager; }

    float GetDeltaTime() const override { return mDeltaTime; }

    //return the last scene in the list
    SceneView<Components...>& GetScene() override { return *mScenes.back();}

    std::shared_ptr<SceneView<Components...>> MakeScene() override {  
        auto ptr = new ECSScene<Components...>(mWindowManager);
        return std::shared_ptr<ECSScene<Components...>>(ptr);
    }
    void AddScene(std::shared_ptr<SceneView<Components...>> scene) override { mNewScenes.push_back(scene); }
    
    void PopScene() override {popFlag = true;}



private:
    bool ProcessEvents();
    void DebugDraw();

    //EntityManager<Components...> mEntityManager;
    //SystemManager<Components...> mSystemManager;
    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    WindowManager mWindowManager;
    //ShaderManager mShaderManager;

    // Tracks elapsed time between frames.
    sf::Clock mClock;
    float mDeltaTime = 0.0f;

    // For debugging - pause and step the engine
    bool running, step;
    int debug;

    std::vector<std::shared_ptr<SceneView<Components...>>> mScenes;
    std::vector<std::shared_ptr<SceneView<Components...>>> mNewScenes;
    bool popFlag = false;
    void ApplySceneChanges();
};

template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
                                    const std::string& name)
    : mWindowManager(width, height, name), running(true), step(false), debug(0) {}

template <typename... Components>
ECSEngine<Components...>::~ECSEngine() {}

template <typename... Components>
void ECSEngine<Components...>::Run() {

    auto window = mWindowManager.GetWindow();
    ApplySceneChanges();
    if(mScenes.empty())return;
    while (window->isOpen() && running) {

        // 1. Calculate elapsed time since the previous frame.
        mDeltaTime = mClock.restart().asSeconds();



        // 2. Process window and keyboard events.
        if (!ProcessEvents()) {
            break;
        }

        // 3. Clear the previous frame.
        window->clear();

        // 4. Run all registered systems.
        std::shared_ptr<SceneView<Components...>> topScene= mScenes.back();

        if (topScene->DoOneFrame(this) == kSceneDone) {
            popFlag = true;
        }
        window->display();
        ApplySceneChanges();
        if(mScenes.empty()) return;
    }
}

template <typename... Components>
void ECSEngine<Components...>::ApplySceneChanges() {
        if (popFlag) {
            if (!mScenes.empty()) {
                mScenes.pop_back();
            }
            popFlag = false;
        }
        if(!mNewScenes.empty()){
            for (std::shared_ptr<SceneView<Components...>> sc : mNewScenes) {
                mScenes.push_back(sc);
            }
            mNewScenes.clear();
        }
}

template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents() {
    auto window = mWindowManager.GetWindow();
    auto& topSceneEvents = GetScene();
    auto& em = topSceneEvents.GetEntityManager();
    //auto& em = mEntityManager;

    // Save the previous frame's keyboard state.
    for (const Entity& entity : em) {
        EntityID id = entity.GetID();

        if (!em.validEntity(id)) {
            continue;
        }

        if (!em.template HasComponent<InputComponent>(id)) {
            continue;
        }

        auto& input = em.template GetComponent<InputComponent>(id);

        input.lastKeydown = input.keydown;
    }

    // Process all pending SFML events.
    while (const std::optional event = window->pollEvent()) {

        // Handle window close.
        if (event->is<sf::Event::Closed>()) {
            window->close();
        }
        

        // Handle a key press.
        else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {

            std::size_t key = static_cast<std::size_t>(keyPressed->scancode);

            for (const Entity& entity : em) {
                EntityID id = entity.GetID();

                if (!em.validEntity(id)) {
                    continue;
                }

                if (!em.template HasComponent<InputComponent>(id)) {
                    continue;
                }

                auto& input = em.template GetComponent<InputComponent>(id);

                if (key < input.keydown.size()) {
                    input.keydown.set(key);
                }
            }
        }

        // Handle a key release.
        else if (const auto* keyReleased = event->getIf<sf::Event::KeyReleased>()) {
            
            std::size_t key = static_cast<std::size_t>(keyReleased->scancode);

            for (const Entity& entity : em) {
                EntityID id = entity.GetID();

                if (!em.validEntity(id)) {
                    continue;
                }

                if (!em.template HasComponent<InputComponent>(id)) {
                    continue;
                }

                auto& input = em.template GetComponent<InputComponent>(id);

                if (key < input.keydown.size()) {
                    input.keydown.reset(key);
                }
            }
        }
    }

    return window->isOpen();
}

template <typename... Components>
void ECSEngine<Components...>::DebugDraw() {}

}  // namespace ECSEngine
