#pragma once

// #include "ECSEngine.h"
#include "ShaderManager.h"

namespace ECSEngine {
    enum tSceneReturn {
        kSceneContinue, kSceneDone
    };

    template <typename... Components>
    // A scene owns its EntityManager, SystemManager and ShaderManager; they live exactly as long as
    // the scene. The scene itself lives while it is on the engine's stack or held by a shared_ptr.
    // The Get...Manager() references are valid for the scene's lifetime.
    class SceneView {
    public:
        virtual EntityManager<Components...> &GetEntityManager() = 0;
        virtual WindowManager &GetWindowManager() = 0;
        virtual SystemManager<Components...> &GetSystemManager() = 0;
        virtual ShaderManager& GetShaderManager() = 0;
        virtual tSceneReturn DoOneFrame(EngineView<Components...> *engine) = 0;
    };

    template <typename... Components>
    class ECSScene : public SceneView<Components...>
    {
    public:
        EntityManager<Components...> &GetEntityManager() override
        {
            return mEntityManager;
        }
        WindowManager &GetWindowManager() override
        {
            return mWindowManager;
        }
        SystemManager<Components...> &GetSystemManager() override
        {
            return mSystemManager;
        }
        ShaderManager& GetShaderManager() override 
        {
            return mShaderManager;
        }
        [[nodiscard]] tSceneReturn DoOneFrame(EngineView<Components...> *engine) override
        {
            if (mSystemManager.Run(engine, this) == kExit)
                return kSceneDone;
            return kSceneContinue;
        }
    private:
        template <typename... T>
        friend class ECSEngine;
        ECSScene(WindowManager &windowManager)
        :mWindowManager(windowManager.GetWindow())
        {}
        EntityManager<Components...> mEntityManager;
        SystemManager<Components...> mSystemManager;
        ShaderManager mShaderManager;
        WindowManager mWindowManager;
    };
}
