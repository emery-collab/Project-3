#include <fstream>
#include <iostream>
#include <vector>
#include <cmath>

#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "GravitySystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementSystem.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include "ParticleComponent.h"
#include "ParticleSystem.h"
#include "FlockComponent.h"
#include "FlockSystem.h"
#include "Keyboard.h"
#include "TimerComponent.h"
#include "TimerSystem.h"
#include <random>
std::string gResourcePath = "assets/";
#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent,ECSEngine::ParticleComponent,ECSEngine::FlockComponent, \
        ECSEngine::TimerComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;
using View = ECSEngine::EngineView<COMPONENTS>;
std::shared_ptr<Scene> MakePauseScene(View& engine);
std::shared_ptr<Scene> MakeEndScene(View& engine, int score, float seconds);
std::shared_ptr<Scene> MakeGameScene(View& engine, int level, int startscore, float startTime);
std::shared_ptr<Scene> MakeMenuScene(View& engine);
struct loadedSprites{
    int dictIdent = 0;
    char spriteName = 'z';
    std::string path = "_";
    int locToplx = 1;
    int locToply = 1;
    int locW = 1;
    int locH = 1;
    int bbToplx = 0;
    int bbToply = 0;
    int bbW = 0;
    int bbH = 0;
    ECSEngine::SpriteID spriteID = 0;
};
struct mapOrign{

    int Toplx = 1;
    int Toply = 1;
    int tileW = 1;
    int tileH = 1;
    int gridW = 1;
    int gridH = 1;
};
void LoadMap(View& engine, std::shared_ptr<Scene>& scene, const std::string& path, const std::string& file) {
    std::ifstream inf{ path+file };
    // If we couldn't open the output file stream for reading
    if (!inf)
    {
        // Print an error and exit
        std::cerr << "Uh oh, map could not be opened for reading!\n";
        return;
    }
    std::string strInput{};
    std::string state ="null";
    loadedSprites ls;
    //reading dictionary 2
    inf >> state >> ls.dictIdent;
    //std::cout << "state: "<< state << '\n';
    std::unordered_map<char, loadedSprites> spriteMap;
    while (state == "dictionary"){
        inf >> strInput;
        //std::cout << "current str in dict: "<< strInput << '\n';
        if(strInput.length()==1){
            ls.spriteName = strInput[0];
            inf >> ls.path >> ls.locToplx >>ls.locToply >> ls.locW >> ls.locH;
            if(ls.dictIdent == 2){
                //bounding box
                inf >> ls.bbToplx >>ls.bbToply >> ls.bbW >> ls.bbH;
            }
            ls.spriteID = engine.GetSpriteManager().RegisterTexture(path+ls.path,
                ECSEngine::Rect(ECSEngine::Point2D(ls.locToplx, ls.locToply), ls.locW, ls.locH));
            spriteMap[ls.spriteName] = ls;

        }else{
            //std::cout << "leaving dict: "<< strInput << '\n';
            state = strInput;
        }
    }
    mapOrign mp;
    //map origin 0 0 tile 64 64 size 64 14
    inf >> state >> mp.Toplx >> mp.Toply;
    //std::cout << " new state: " << state << '\n';
    inf >> state >> mp.tileW >> mp.tileH;
    //std::cout << " new state: " << state << '\n';
    inf >> state >> mp.gridW  >> mp.gridH;

    std::vector<std::string> map = {};
    std::getline(inf, strInput);
    for(int i = 0; i < mp.gridH; ++i){
        std::getline(inf, strInput);
        //std::cout << "inside mpGrid: " << strInput << '\n';
        map.push_back(strInput);
    }

    //std::shared_ptr<Scene> myScene = engine.MakeScene();
    auto& em = scene->GetEntityManager();
    //auto& em = engine.GetEntityManager();
    ECSEngine::SpriteID starID;
    starID = engine.GetSpriteManager().RegisterTexture(path+"spritesheet-tiles-default.png",
                ECSEngine::Rect(ECSEngine::Point2D(640, 320), 64, 64));
    for(size_t row = 0; row < map.size(); ++row){
        for(size_t col = 0; col < map[row].size(); ++col){
            char ch = map[row][col];
            auto it = spriteMap.find(ch);
            if (it == spriteMap.end()) continue;
            const loadedSprites& entry = it->second;
            // this explicitly prevents type casting, causing the negative positions to overflow when converted to unsigned int
            // this would place the map coordinates billions of tiles away offscreen accidentally
            float x = static_cast<float>(mp.Toplx) + static_cast<float>(col) * mp.tileW;
            float y = static_cast<float>(mp.Toply) + static_cast<float>(row) * mp.tileH;

            // fix the sun layer offset
            // Move the sun down one tile to align it with the cloud row.
            if (file == "sky.map" && (ch == 'X' || ch == 'Y')) {
                y += static_cast<float>(mp.tileH);
            }
            // Align the opaque cloud overlay with the original cloud row. down 2 tiles
            if (file == "sky.map" && ch == 'C') {
                y += static_cast<float>(mp.tileH) * 2.0f;
            }
            // Move the birds+padding down three tiles to align it with the cloud row.
            if (file == "sky.map" && (ch == 'T' || ch == 'R')) {
                y += static_cast<float>(mp.tileH) * 3.0f;
            }

            // Create entity
            ECSEngine::EntityID id = em.CreateEntity(std::string(1, ch));

            // location component
            ECSEngine::LocationComponent locComp{};
            locComp.loc = ECSEngine::Point2D(x, y);
            em.AddComponent(id, locComp);

            //Sprite component
            ECSEngine::SpriteComponent sprComp{};
            sprComp.textureID = entry.spriteID;
            sprComp.bounds = ECSEngine::Rect(ECSEngine::Point2D(0.0f, 0.0f), entry.locW, entry.locH);
            sprComp.worldSpace = true;

            // Assign background parallax layers.
            if (file == "sky.map") {
                if (ch == 'X') {
                    // empty background, alpha 0 so it can be a placeholder offset next to the sun
                    sprComp.layer = 0;
                    sprComp.parallaxFactor = 0.05f;
                    sprComp.opacity = 0.0f;
                }
                else if (ch == 'Z') {
                    // empty background, alpha 0 so it can be a placeholder overlay
                    sprComp.layer = 0;
                    sprComp.parallaxFactor = 0.2f;
                    sprComp.opacity = 0.0f;
                }
                else if (ch == 'Y') {
                    // Sun: third layer, behind clouds.
                    sprComp.layer = 1;
                    sprComp.parallaxFactor = 0.05f;
                    sprComp.shaderName = "sun_pulse";
                }
                else if (ch == 'T') {
                    // Birds: in front of the sun and behind the foreground.
                    sprComp.layer = 3;
                    sprComp.parallaxFactor = 0.2f;

                    // Use a different animation phase for each bird.
                    constexpr float twoPi = 6.283185f;
                    constexpr float phaseSpacing = 2.399963f;

                    sprComp.shaderName = "birds";
                    sprComp.shaderPhase = std::fmod(static_cast<float>(col) * phaseSpacing, twoPi);
                }
                else if (ch == 'R') {
                    // empty background, alpha 0 so it can be a placeholder offset next to the birds
                    sprComp.layer = 0;
                    sprComp.parallaxFactor = 0.05f;
                    sprComp.opacity = 0.0f;
                }
                else if (ch == 'q') {
                    // Distant clouds: in front of the sun.
                    sprComp.layer = 2;
                    sprComp.parallaxFactor = 0.2f;
                    sprComp.opacity = 0.8f;
                }
                else if (ch == 'C') {
                    // Opaque cloud overlay in front of the sun
                    sprComp.layer = 3;
                    sprComp.parallaxFactor = 0.2f;
                }
                    else if (ch == 'P') {
                    // pink overlay for new zone
                    sprComp.layer = 3;
                    sprComp.parallaxFactor = 0.5f;
                }
                else if (ch == 'r') {
                    // Middle-distance hills.
                    sprComp.layer = 3;
                    sprComp.parallaxFactor = 0.5f;
                }
                else if (ch == 'L') {
                    sprComp.layer = 3;
                    sprComp.parallaxFactor = 0.8f;
                }
                else if (ch == 'f') {
                    // Foreground landscape.
                    sprComp.layer = 3;
                    sprComp.parallaxFactor = 0.8f;
                }
                else if (ch == 'b') {
                    // Background fill.
                    sprComp.layer = 0;
                    sprComp.parallaxFactor = 0.2f;
                }
            }
            else {
                // Main gameplay world.
                sprComp.layer = 5;
                sprComp.parallaxFactor = 1.0f;
            }

            // After the parallax assignments, register shaders
            if (ch == 'x') {
                sprComp.shaderName = "grayscale";
            }
            

            em.AddComponent(id, sprComp);

            //collision component
            if(entry.dictIdent==2){
                ECSEngine::CollisionComponent collComp{};
                collComp.staticEntity = 1;
                collComp.collisionBox = ECSEngine::Rect(ECSEngine::Point2D(entry.bbToplx, entry.bbToply), 
                    entry.bbW, entry.bbH);
                collComp.previousCollisionBox = ECSEngine::Rect(ECSEngine::Point2D(entry.bbToplx, entry.bbToply), 
                    entry.bbW, entry.bbH);
                
                if (ch == 'x') {
                    collComp.doesDamage = 1;
                }

                em.AddComponent(id, collComp);
            
            }
            if (ch == 'S') {
                ECSEngine::SpawnComponent spwComp{};
                spwComp.entityID = id;
                spwComp.spawnType = "star";
                spwComp.spawnTextureID = starID;
                spwComp.timeToNextSpawn = 80;
                spwComp.timeBetweenSpawns = 240;
                spwComp.totalSpawns = 20;

                em.AddComponent(id, spwComp);

            }
        }   
    }
}
class EndSystem : public ECSEngine::System<COMPONENTS>{
    public:
        const std::string& GetName() const override {
            static std::string name("PauseKeySystem");
            return name;
        }

    ECSEngine::tSystemReturn Run([[maybe_unused]] View* engine, Scene* scene) override {
            auto& em = scene->GetEntityManager();

        for (const ECSEngine::Entity& entity : em) {
            ECSEngine::EntityID id = entity.GetID();

            if (!em.validEntity(id)) {
                continue;
            }

            if (!em.template HasComponent<ECSEngine::InputComponent>(id)) {
                continue;
            }

            auto& input = em.template GetComponent<ECSEngine::InputComponent>(id);
            const bool pause = input.keydown[ECSEngine::Key::Enter];

            const bool enterPressed = pause && !input.lastKeydown[ECSEngine::Key::Enter];

            if(enterPressed){
                input.keydown.reset();
                engine->PopScene();
                engine->AddScene(MakeMenuScene(*engine));
            }
        }
        return ECSEngine::kContinue;
    }
};

class PauseSystem : public ECSEngine::System<COMPONENTS>{
    public:
        const std::string& GetName() const override {
            static std::string name("PauseSystem");
            return name;
        }

    ECSEngine::tSystemReturn Run([[maybe_unused]] View* engine, Scene* scene) override {
            auto& em = scene->GetEntityManager();

        for (const ECSEngine::Entity& entity : em) {
            ECSEngine::EntityID id = entity.GetID();

            if (!em.validEntity(id)) {
                continue;
            }

            if (!em.template HasComponent<ECSEngine::InputComponent>(id)) {
                continue;
            }


            auto& input = em.template GetComponent<ECSEngine::InputComponent>(id);
            
            const bool pause = input.keydown[ECSEngine::Key::Escape];

            const bool escapePressed = pause && !input.lastKeydown[ECSEngine::Key::Escape];

            if(escapePressed){
                input.keydown.reset();
                engine->PopScene();
            }

            
        }
        return ECSEngine::kContinue;
    }
};
class PauseKeySystem : public ECSEngine::System<COMPONENTS>{
    public:
        const std::string& GetName() const override {
            static std::string name("PauseKeySystem");
            return name;
        }

    ECSEngine::tSystemReturn Run([[maybe_unused]] View* engine, Scene* scene) override {
            auto& em = scene->GetEntityManager();

        for (const ECSEngine::Entity& entity : em) {
            ECSEngine::EntityID id = entity.GetID();

            if (!em.validEntity(id)) {
                continue;
            }

            if (!em.template HasComponent<ECSEngine::InputComponent>(id)) {
                continue;
            }

            auto& input = em.template GetComponent<ECSEngine::InputComponent>(id);
            const bool pause = input.keydown[ECSEngine::Key::Escape];

            const bool escapePressed = pause && !input.lastKeydown[ECSEngine::Key::Escape];

            if(escapePressed){
                input.keydown.reset();
                //engine->PopScene();
                engine->AddScene(MakePauseScene(*engine));
            }

            
        }
        return ECSEngine::kContinue;
    }
};
std::shared_ptr<Scene> MakePauseScene(View& engine) {
    std::shared_ptr<Scene> myScene = engine.MakeScene();
    auto& em = myScene->GetEntityManager();
    ECSEngine::EntityID id = em.CreateEntity("pause"); 

    //EntityID id = entity.GetID();

    ECSEngine::InputComponent inptComp{id};
    em.AddComponent(id, inptComp);

    // Register shaders
    myScene->GetShaderManager().RegisterShader(gResourcePath + "sun_pulse.frag","sun_pulse");
    myScene->GetShaderManager().RegisterShader(gResourcePath + "birds.vert", gResourcePath + "birds.frag", "birds");
    LoadMap(engine, myScene, gResourcePath, "sky.map");


    //title
    ECSEngine::SpriteID titleSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "title.png", ECSEngine::Rect(ECSEngine::Point2D(0, 0), 661, 75));

    //press enter
    ECSEngine::SpriteID instructionID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "esc.png", ECSEngine::Rect(ECSEngine::Point2D(0, 0), 427, 75));

    ECSEngine::Rect window = engine.GetWindowManager().GetWindowBounds();

    ECSEngine::EntityID idTitle = em.CreateEntity("title"); 
    ECSEngine::SpriteComponent sprCompMenuTitle{};
    sprCompMenuTitle.textureID = titleSpriteID;
    sprCompMenuTitle.bounds = ECSEngine::Rect(ECSEngine::Point2D((window.width- 661.0f)/2, 250.0f), 661, 75);
    sprCompMenuTitle.worldSpace = false;
    sprCompMenuTitle.layer = 5;
    em.AddComponent(idTitle,sprCompMenuTitle );

    ECSEngine::EntityID idPressEnter = em.CreateEntity("pressenter"); 
    ECSEngine::SpriteComponent sprCompMenuPressEnter{};
    sprCompMenuPressEnter.textureID = instructionID;
    sprCompMenuPressEnter.bounds = ECSEngine::Rect(ECSEngine::Point2D((window.width- 427.0f)/2, 600.0f), 427, 75);
    sprCompMenuPressEnter.worldSpace = false;
    sprCompMenuPressEnter.layer = 5;
    em.AddComponent(idPressEnter,sprCompMenuPressEnter);
    
    auto& sm = myScene->GetSystemManager();
    auto& wm = myScene->GetWindowManager();
    wm.SetWorldCenter(ECSEngine::Point2D(0.0f, 384.0f));
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<PauseSystem>());
    return myScene;

}
class GoalSystem : public ECSEngine::System<COMPONENTS>{
    public:
        const std::string& GetName() const override {
            static std::string name("GoalKeySystem");
            return name;
        }

        GoalSystem(int level):mLevel(level){}


    ECSEngine::tSystemReturn Run([[maybe_unused]] View* engine, Scene* scene) override {
            auto& em = scene->GetEntityManager();

            ECSEngine::Point2D playerTopLeft(0.0f,0.0f);
            ECSEngine::Rect playerBounds(ECSEngine::Point2D(0.0f,0.0f), 0.0f,0.0f);
            ECSEngine::Point2D flagTopLeft(0.0f,0.0f);
            ECSEngine::Rect flagBounds(ECSEngine::Point2D(0.0f,0.0f), 0.0f,0.0f);
            bool playerFound = false;
            bool flagFound = false;
            int playerScore = 0;
            float playerTime = 0.0f;

        for (const ECSEngine::Entity& entity : em) {
            ECSEngine::EntityID id = entity.GetID();
            if (entity.GetType() == "player"){
                auto& locationPlayer = em.template GetComponent<ECSEngine::LocationComponent>(id);
                auto& spritePlayer = em.template GetComponent<ECSEngine::SpriteComponent>(id);
                playerTopLeft = ECSEngine::Point2D(locationPlayer.loc.x + spritePlayer.bounds.topLeft.x, locationPlayer.loc.y + spritePlayer.bounds.topLeft.y);
                playerBounds = ECSEngine::Rect(playerTopLeft,spritePlayer.bounds.width,spritePlayer.bounds.height);
                playerFound = true;
            }
            if (entity.GetType() == "flag"){
                auto& locationFlag = em.template GetComponent<ECSEngine::LocationComponent>(id);
                auto& spriteFlag = em.template GetComponent<ECSEngine::SpriteComponent>(id);
                flagTopLeft = ECSEngine::Point2D(locationFlag.loc.x + spriteFlag.bounds.topLeft.x, locationFlag.loc.y + spriteFlag.bounds.topLeft.y);
                flagBounds = ECSEngine::Rect(flagTopLeft,spriteFlag.bounds.width,spriteFlag.bounds.height);
                flagFound=true;
            }
            if (em.validEntity(id) && entity.GetType() == "score" &&
                em.template HasComponent<ECSEngine::ScoreComponent>(id)) {
                auto& score = em.template GetComponent<ECSEngine::ScoreComponent>(id);
                playerScore = score.score;
                
            }
            if (em.validEntity(id) && entity.GetType() == "timer" &&
                em.template HasComponent<ECSEngine::TimerComponent>(id)) {
                auto& time = em.template GetComponent<ECSEngine::TimerComponent>(id);
                playerTime = time.seconds;
                
            }
        if(playerFound && flagFound){
            if(playerBounds.topLeft.x < flagBounds.topLeft.x + flagBounds.width &&
               playerBounds.topLeft.x + playerBounds.width > flagBounds.topLeft.x &&
               playerBounds.topLeft.y < flagBounds.topLeft.y + flagBounds.height &&
               playerBounds.topLeft.y + playerBounds.height > flagBounds.topLeft.y)
               {
                    if(mLevel!= 4){
                        engine->PopScene();
                        engine->AddScene(MakeGameScene(*engine,mLevel,playerScore,playerTime));
                    }
                    else{
                        engine->PopScene();
                        engine->AddScene(MakeEndScene(*engine,playerScore,playerTime));
                    }

               }
        }
        }
        return ECSEngine::kContinue;
    }
    private:
        int mLevel;
};
std::shared_ptr<Scene> MakeEndScene(View& engine, int score, float playerTime) {
    std::shared_ptr<Scene> myScene = engine.MakeScene();
    auto& em = myScene->GetEntityManager();
    ECSEngine::EntityID id = em.CreateEntity("menu"); 

    //EntityID id = entity.GetID();

    ECSEngine::InputComponent inptComp{id};
    em.AddComponent(id, inptComp);

    // Register shaders
    myScene->GetShaderManager().RegisterShader(gResourcePath + "sun_pulse.frag","sun_pulse");
    myScene->GetShaderManager().RegisterShader(gResourcePath + "birds.vert", gResourcePath + "birds.frag", "birds");
    LoadMap(engine, myScene, gResourcePath, "sky.map");

    //title
    ECSEngine::SpriteID titleSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "winscreen.png", ECSEngine::Rect(ECSEngine::Point2D(0, 0), 427, 75));
    ECSEngine::SpriteID instructionID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "pressenterformenu.png", ECSEngine::Rect(ECSEngine::Point2D(0, 0), 427, 75));
    
   

    ECSEngine::Rect window = engine.GetWindowManager().GetWindowBounds();

    ECSEngine::EntityID idTitle = em.CreateEntity("title"); 
    ECSEngine::SpriteComponent sprCompMenuTitle{};
    sprCompMenuTitle.textureID = titleSpriteID;
    sprCompMenuTitle.bounds = ECSEngine::Rect(ECSEngine::Point2D((window.width- 427.0f)/2, 250.0f), 427, 75);
    sprCompMenuTitle.worldSpace = false;
    sprCompMenuTitle.layer = 5;
    em.AddComponent(idTitle,sprCompMenuTitle );


    ECSEngine::EntityID idPressEnter = em.CreateEntity("pressenter"); 
    ECSEngine::SpriteComponent sprCompMenuPressEnter{};
    sprCompMenuPressEnter.textureID = instructionID;
    sprCompMenuPressEnter.bounds = ECSEngine::Rect(ECSEngine::Point2D((window.width- 427.0f)/2, 600.0f), 427, 75);
    sprCompMenuPressEnter.worldSpace = false;
    sprCompMenuPressEnter.layer = 5;
    em.AddComponent(idPressEnter,sprCompMenuPressEnter);


    std::string s = std::format("{:03}", score);

    // Setup score component
    ECSEngine::ScoreComponent scoreComp{};
    for(int i = 0; i < 10; ++i){
        float x = 832;
        float y = (13-i) * 64;
        scoreComp.digitTextureID[i] = engine.GetSpriteManager().RegisterTexture(gResourcePath+"spritesheet-tiles-default.png",
                ECSEngine::Rect (ECSEngine::Point2D(x, y), 64, 64));
    }
    for(int j = 0; j<3; ++j){
        scoreComp.digitID[j] = em.CreateEntity(std::string("digit"+std::to_string(j)));
        //location component
        ECSEngine::LocationComponent locCompScore{};
        locCompScore.loc = ECSEngine::Point2D(16+j*64,16);
        em.AddComponent(scoreComp.digitID[j], locCompScore);
        //Sprite component
        ECSEngine::SpriteComponent sprCompScore{};

        sprCompScore.textureID = scoreComp.digitTextureID[s[j] - '0'];
        sprCompScore.bounds = ECSEngine::Rect(ECSEngine::Point2D(16+j*64,16), 64, 64);
        sprCompScore.worldSpace = false;
        sprCompScore.layer = 5;
        em.AddComponent(scoreComp.digitID[j], sprCompScore);
    }
    ECSEngine::TimerComponent timerComp{};
    for(int i = 0; i < 10; ++i){
        timerComp.digitTextureID[i] = scoreComp.digitTextureID[i];
    }
    timerComp.seconds = playerTime;
    int wholeSeconds = static_cast<int>(playerTime);
    
    std::string timeString = std::format("{:03}", wholeSeconds);
    for(int j = 0; j<3; ++j){
        timerComp.digitID[j] = em.CreateEntity(std::string("digit"+std::to_string(j)));
        //timer component
        ECSEngine::LocationComponent locCompScore{};
        locCompScore.loc = ECSEngine::Point2D(float(window.width - 208 + j*64), 16.0f);
        em.AddComponent(timerComp.digitID[j], locCompScore);
        //Sprite component
        ECSEngine::SpriteComponent sprCompTime{};
        //sprCompScore.score = startscore;
        sprCompTime.textureID = timerComp.digitTextureID[timeString[j] - '0'];       
        sprCompTime.bounds = ECSEngine::Rect(ECSEngine::Point2D(float(window.width - 208 + j*64),16.0f), 64, 64);
        sprCompTime.worldSpace = false;
        sprCompTime.layer = 5;
        em.AddComponent(timerComp.digitID[j], sprCompTime);
    }

    ECSEngine::EntityID timerEntity = em.CreateEntity("timer");
    em.AddComponent(timerEntity, timerComp);
    
    auto& sm = myScene->GetSystemManager();
    auto& wm = myScene->GetWindowManager();
    wm.SetWorldCenter(ECSEngine::Point2D(0.0f, 384.0f));
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<EndSystem>());
    return myScene;

}

std::shared_ptr<Scene> MakeGameScene(View& engine,int level, int startscore, float startTime) {
    std::shared_ptr<Scene> myScene = engine.MakeScene();

    // Register gameplay shaders.
    auto& shaderManager = myScene->GetShaderManager();

    shaderManager.RegisterShader(gResourcePath + "grayscale.frag", "grayscale");
    shaderManager.RegisterShader(gResourcePath + "gold_tint.frag", "gold_tint");
    shaderManager.RegisterShader(gResourcePath + "white.frag", "white");
    shaderManager.RegisterShader(gResourcePath + "sun_pulse.frag", "sun_pulse");
    shaderManager.RegisterShader(gResourcePath + "birds.vert", gResourcePath + "birds.frag", "birds");
    //shaderManager.RegisterShader(gResourcePath + "birds.vert", gResourcePath + "birds_test.frag", "birds");

     shaderManager.RegisterShader(gResourcePath + "red_pulse.frag", "red_pulse");
    auto& em = myScene->GetEntityManager();

    //load world map
    // Load the background and the map for the current level.
    LoadMap(engine, myScene, gResourcePath, "sky.map");

    // Level 0-3 use world.map/1/2/3
    const std::string worldMap = (level == 0) ? "world.map" : "world" + std::to_string(level) + ".map";

    LoadMap(engine, myScene, gResourcePath, worldMap);

    // Place playertimeeString
    //auto& topSceneEvents = myScene->GetScene();

    //auto& em = engine.GetEntityManager();

    //purple guy
    // Register the purple player's animation frames.
    // Each sprite occupies a 128x128 cell, with a 116x116 crop.

    // Idle sprite: second row.
    ECSEngine::SpriteID playerIdleSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-characters-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(140, 140), 116, 116));

    // Jumping sprite: purple character, bottom row.
    ECSEngine::SpriteID playerJumpSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-characters-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(140, 396), 116, 116));

    // Falling sprite: last row.
    ECSEngine::SpriteID playerFallSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-characters-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(140, 908), 116, 116));

    // Walking animation frames.
    std::vector<ECSEngine::SpriteID> playerWalkFrames;

    for (int i = 1; i < 6; ++i) {
        ECSEngine::SpriteID frameID = engine.GetSpriteManager().RegisterTexture(
            gResourcePath + "spritesheet-characters-default.png",
            ECSEngine::Rect(ECSEngine::Point2D(140, 140 + i * 128), 116, 116));

        playerWalkFrames.push_back(frameID);
    }
    // First frame is the initial player sprite.
    ECSEngine::SpriteID playerSpriteID = playerIdleSpriteID;


    ECSEngine::EntityID id = em.CreateEntity("player");
    ECSEngine::Point2D spawn(13 * 64.0f, 6 * 64.0f);
    //location component
    ECSEngine::LocationComponent locComp{};
    locComp.loc = ECSEngine::Point2D(spawn);
    em.AddComponent(id, locComp);
    //Sprite component
    ECSEngine::SpriteComponent sprComp{};
    sprComp.textureID = playerSpriteID;
    float s = 1.2f;
    sprComp.bounds = ECSEngine::Rect(ECSEngine::Point2D(0.0f, 0.0f), 64*s, 64*s);
    sprComp.worldSpace = true;
    sprComp.layer = 4;
    //animation settings
    //Jump/Fall/Idle settings
    sprComp.idleTextureID = playerIdleSpriteID;
    sprComp.jumpTextureID = playerJumpSpriteID;
    sprComp.fallTextureID = playerFallSpriteID;
    //Walking animation.
    sprComp.animationFrames = playerWalkFrames;
    sprComp.currentAnimationFrame = 0;
    sprComp.animationFrameDuration = 0.12f;
    sprComp.animationTimer = 0.0f;
    sprComp.animated = false;
    sprComp.idleTextureID = playerIdleSpriteID;
    sprComp.animateOnMovement = true;
    em.AddComponent(id, sprComp);
    //collision
    ECSEngine::CollisionComponent collComp{};
    collComp.collisionBox = ECSEngine::Rect(ECSEngine::Point2D(7*s,8*s), 45*s,55*s);
    collComp.previousCollisionBox = ECSEngine::Rect(ECSEngine::Point2D(7*s,8*s), 45*s,55*s);
    em.AddComponent(id, collComp);
    //playermovement
    ECSEngine::MovementComponent movComp{};
    movComp.velocity = ECSEngine::Point2D(0,0);
    em.AddComponent(id, movComp);
    //gravity in pixels
    float gravity = 1500;
    ECSEngine::GravityComponent grvComp{ECSEngine::Point2D(0.0f,gravity)};
    em.AddComponent(id, grvComp);
    //inputComponent
    ECSEngine::InputComponent inptComp{id};
    em.AddComponent(id, inptComp);
    //respawn 
    ECSEngine::RespawnComponent respwComp{};
    respwComp.loc = spawn;
    em.AddComponent(id, respwComp);

    ECSEngine::Rect window = engine.GetWindowManager().GetWindowBounds();
    // Setup score component
    ECSEngine::ScoreComponent scoreComp{};
    for(int i = 0; i < 10; ++i){
        float x = 832;
        float y = (13-i) * 64;
        scoreComp.digitTextureID[i] = engine.GetSpriteManager().RegisterTexture(gResourcePath+"spritesheet-tiles-default.png",
                ECSEngine::Rect (ECSEngine::Point2D(x, y), 64, 64));
    }
    std::string scoreString = std::format("{:03}", startscore);
    for(int j = 0; j<3; ++j){
        scoreComp.digitID[j] = em.CreateEntity(std::string("digit"+std::to_string(j)));
        scoreComp.score = startscore;
        //location component
        ECSEngine::LocationComponent locCompScore{};
        locCompScore.loc = ECSEngine::Point2D(16+j*64,16);
        em.AddComponent(scoreComp.digitID[j], locCompScore);
        //Sprite component
        ECSEngine::SpriteComponent sprCompScore{};
        //sprCompScore.score = startscore;
        sprCompScore.textureID = scoreComp.digitTextureID[scoreString[j]-'0'];
        sprCompScore.bounds = ECSEngine::Rect(ECSEngine::Point2D(16+j*64,16), 64, 64);
        sprCompScore.worldSpace = false;
        sprCompScore.layer = 5;
        em.AddComponent(scoreComp.digitID[j], sprCompScore);
    }
    ECSEngine::EntityID scoreEntity = em.CreateEntity("score");
    em.AddComponent(scoreEntity, scoreComp);
    // TIMER

    ECSEngine::TimerComponent timerComp{};
    for(int i = 0; i < 10; ++i){
        timerComp.digitTextureID[i] = scoreComp.digitTextureID[i];
    }
    timerComp.seconds = startTime;
    int wholeSeconds = static_cast<int>(startTime);
    
    std::string timeString = std::format("{:03}", wholeSeconds);
    for(int j = 0; j<3; ++j){
        timerComp.digitID[j] = em.CreateEntity(std::string("digit"+std::to_string(j)));
        //timer component
        ECSEngine::LocationComponent locCompScore{};
        locCompScore.loc = ECSEngine::Point2D(float(window.width - 208 + j*64), 16.0f);
        em.AddComponent(timerComp.digitID[j], locCompScore);
        //Sprite component
        ECSEngine::SpriteComponent sprCompTime{};
        //sprCompScore.score = startscore;
        sprCompTime.textureID = scoreComp.digitTextureID[timerComp.digitTextureID[timeString[j] - '0']];
        sprCompTime.bounds = ECSEngine::Rect(ECSEngine::Point2D(float(window.width - 208 + j*64), 16.0f), 64, 64);
        sprCompTime.worldSpace = false;
        sprCompTime.layer = 5;
        em.AddComponent(timerComp.digitID[j], sprCompTime);
    }

    ECSEngine::EntityID timerEntity = em.CreateEntity("timer");
    em.AddComponent(timerEntity, timerComp);


    // Setup Camera
    ECSEngine::EntityID camID = em.CreateEntity("camera");
    ECSEngine::CameraComponent camComp{};
    //fixedy is middle of screen. 
    float fixedY = 896.0f / 2;
    
    camComp.position = ECSEngine::Point2D(spawn.x +1000,fixedY);
    //14 rows
    camComp.worldUnitsPerPixel = (14.0f*64.0f)/768.0f;
camComp.hardExclusion = ECSEngine::Rect(ECSEngine::Point2D(0.2 * window.width, 0), 0.3 * window.width, window.height);
camComp.softExclusion = ECSEngine::Rect(ECSEngine::Point2D(0.3 * window.width, 0), 0.1 * window.width, window.height);
    //speed of camera movement
    camComp.speed = 1.0f;
    em.AddComponent(camID, camComp);
    //camera follow component
    ECSEngine::CameraFollower camFollComp{};
    camFollComp.entityID = id;
    em.AddComponent(camID, camFollComp);
    //camera shake component
    ECSEngine::CameraShake camShkeComp{};
    camShkeComp.frameLimit = 0;
    camShkeComp.offset = ECSEngine::Point2D(0,19);
    em.AddComponent(camID, camShkeComp);

    //bee Sprite component
    // Open eye wing up sprite
    ECSEngine::SpriteID beeOneSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(192, 320), 64, 64));
    // closed eye sprite
    ECSEngine::SpriteID beeTwoSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(448, 64), 64, 64));

    // open eye wing down
    ECSEngine::SpriteID beeThreeSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(448, 128), 64, 64));

    ECSEngine::SpriteID beeRightOneSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-flipped.png",
        ECSEngine::Rect(ECSEngine::Point2D(256, 320), 64, 64));
    // closed eye sprite
    ECSEngine::SpriteID beeRightTwoSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-flipped.png",
        ECSEngine::Rect(ECSEngine::Point2D(0, 64), 64, 64));

    // open eye wing down
    ECSEngine::SpriteID beeRightThreeSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-flipped.png",
        ECSEngine::Rect(ECSEngine::Point2D(0, 128), 64, 64));

    std::vector<ECSEngine::SpriteID> beeFramesLeft;
    beeFramesLeft.push_back(beeOneSpriteID);
    beeFramesLeft.push_back(beeTwoSpriteID);
    beeFramesLeft.push_back(beeThreeSpriteID);
    beeFramesLeft.push_back(beeTwoSpriteID);

    std::vector<ECSEngine::SpriteID> beeFramesRight;
    beeFramesRight.push_back(beeRightOneSpriteID);
    beeFramesRight.push_back(beeRightTwoSpriteID);
    beeFramesRight.push_back(beeRightThreeSpriteID);
    beeFramesRight.push_back(beeRightTwoSpriteID);
    int numberOfBees = 16;
    static std::mt19937 generator(std::random_device{}());
    //ECSEngine::Rect windowInWorld = engine.GetWindowManager().WindowToWorld(window);
    float viewWidth  = window.width  * camComp.worldUnitsPerPixel;    
    float viewHeight  = window.height  * camComp.worldUnitsPerPixel;     
        
    static std::uniform_real_distribution<float> beelocationX(0.1* viewWidth + spawn.x, spawn.x +  0.9 * viewWidth);
    static std::uniform_real_distribution<float> beelocationY(0.1*viewHeight, spawn.y+ 0.5 * viewHeight);
    static std::uniform_real_distribution<float> velocity(-40, 40);
    static std::uniform_real_distribution<float> beeAngle(0, 6.28);
    static std::uniform_int_distribution<int> beeLayer(0, 2);
    for(int i = 0; i < numberOfBees; i++){
        ECSEngine::EntityID beeID = em.CreateEntity("bee");
        ECSEngine::SpriteComponent beeSprComp{};

        float beeSize = 0.5f;
        beeSprComp.bounds = ECSEngine::Rect(ECSEngine::Point2D(0.0f, 0.0f), 64*beeSize, 64*beeSize);
        beeSprComp.worldSpace = true;
        int layerNumber = beeLayer(generator);
        //infront
        if(layerNumber == 0 ||layerNumber == 1 )beeSprComp.layer = 4;
        //behind
        if(layerNumber == 2)beeSprComp.layer = 2;
        
        //animation settings

        //flying
        beeSprComp.animationFrames = beeFramesLeft;
        beeSprComp.currentAnimationFrame = 0;
        beeSprComp.animationFrameDuration = 0.3f;
        beeSprComp.animationTimer = 0.0f;
        beeSprComp.animated = true;
        em.AddComponent(beeID, beeSprComp);


        
        ECSEngine::LocationComponent beeLocComp{};
        float beeX = beelocationX(generator);
        float beeY = beelocationY(generator);   

        beeLocComp.loc = ECSEngine::Point2D(beeX,beeY);
        em.AddComponent(beeID, beeLocComp);

        ECSEngine::MovementComponent beeMoveComp{};
        float beeV = velocity(generator); 
        beeMoveComp.velocity = ECSEngine::Point2D(beeV,beeV/2);
        em.AddComponent(beeID, beeMoveComp);

        ECSEngine::FlockComponent beeFlockComp{};
        float beeA = beeAngle(generator); 
        beeFlockComp.wanderAngle = beeA;
        beeFlockComp.speed = 60.0f;
        beeFlockComp.FramesRight = beeFramesRight;
        beeFlockComp.FramesLeft = beeFramesLeft;
        em.AddComponent(beeID, beeFlockComp);
    }

    // Fly
    ECSEngine::SpriteID flyOneSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(320, 128), 64, 64));
    // closed eye sprite
    ECSEngine::SpriteID flyTwoSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(320, 192), 64, 64));

    // open eye wing down
    ECSEngine::SpriteID flyThreeSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(320, 256), 64, 64));

    ECSEngine::SpriteID flyRightOneSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-flipped.png",
        ECSEngine::Rect(ECSEngine::Point2D(128, 128), 64, 64));
    // closed eye sprite
    ECSEngine::SpriteID flyRightTwoSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-flipped.png",
        ECSEngine::Rect(ECSEngine::Point2D(128, 192), 64, 64));

    // open eye wing down
    ECSEngine::SpriteID flyRightThreeSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-enemies-flipped.png",
        ECSEngine::Rect(ECSEngine::Point2D(128, 256), 64, 64));

    std::vector<ECSEngine::SpriteID> flyFramesLeft;
    flyFramesLeft.push_back(flyOneSpriteID);
    flyFramesLeft.push_back(flyTwoSpriteID);
    flyFramesLeft.push_back(flyThreeSpriteID);
    flyFramesLeft.push_back(flyTwoSpriteID);

    std::vector<ECSEngine::SpriteID> flyFramesRight;
    flyFramesRight.push_back(flyRightOneSpriteID);
    flyFramesRight.push_back(flyRightTwoSpriteID);
    flyFramesRight.push_back(flyRightThreeSpriteID);
    flyFramesRight.push_back(flyRightTwoSpriteID);

    ECSEngine::EntityID flyID = em.CreateEntity("fly");
    ECSEngine::SpriteComponent flySprComp{};

    float flySize = 2.0f;
    flySprComp.bounds = ECSEngine::Rect(ECSEngine::Point2D(0.0f, 0.0f), 64*flySize, 64*flySize);
    flySprComp.worldSpace = true;
    //infront
    flySprComp.layer = 5;
    //animation settings
    //flying
    flySprComp.animationFrames = flyFramesLeft;
    flySprComp.currentAnimationFrame = 0;
    flySprComp.animationFrameDuration = 0.3f;
    flySprComp.animationTimer = 0.0f;
    flySprComp.animated = true;
    //flySprComp.shaderName = "red_pulse";
    em.AddComponent(flyID, flySprComp);
    
    ECSEngine::LocationComponent flyLocComp{};

    flyLocComp.loc = ECSEngine::Point2D(float(0.4* viewWidth) ,float(0.1* viewWidth) );
    em.AddComponent(flyID, flyLocComp);

    ECSEngine::MovementComponent flyMoveComp{};
    flyMoveComp.velocity = ECSEngine::Point2D(12,12);
    em.AddComponent(flyID, flyMoveComp);

    ECSEngine::FlockComponent flyFlockComp{};
    flyFlockComp.wanderAngle = 0;
    flyFlockComp.speed = 60.0f;
    flyFlockComp.FramesRight = flyFramesRight;
    flyFlockComp.FramesLeft = flyFramesLeft;
    flyFlockComp.flyHome = ECSEngine::Point2D(float(0.1* viewWidth) ,float(0.2* viewWidth) );
    em.AddComponent(flyID, flyFlockComp);

    ECSEngine::CollisionComponent flyCollComp{};
    flyCollComp.collisionBox = ECSEngine::Rect(ECSEngine::Point2D(4,4), 120,120);
    flyCollComp.previousCollisionBox = ECSEngine::Rect(ECSEngine::Point2D(4,4), 120,120);
    flyCollComp.doesDamage = true;
    flyCollComp.staticEntity = true;
    em.AddComponent(flyID, flyCollComp);


    // FLAG
    ECSEngine::SpriteID flagOneSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(896, 832), 64, 64));
    // closed eye sprite
    ECSEngine::SpriteID flagTwoSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png",
        ECSEngine::Rect(ECSEngine::Point2D(896, 896), 64, 64));

    std::vector<ECSEngine::SpriteID> flagFrames;
    flagFrames.push_back(flagOneSpriteID);
    flagFrames.push_back(flagTwoSpriteID);

    ECSEngine::EntityID flagID = em.CreateEntity("flag");

    ECSEngine::SpriteComponent flagSprComp{};
    float flagSize = 2.0f;
    flagSprComp.bounds = ECSEngine::Rect(ECSEngine::Point2D(0.0f, 0.0f), 64*flagSize, 64*flagSize);
    flagSprComp.worldSpace = true;
    flagSprComp.animationFrames = flagFrames;
    flagSprComp.layer = 6;
    flagSprComp.currentAnimationFrame = 0;
    flagSprComp.animationFrameDuration = 0.3f;
    flagSprComp.animationTimer = 0.0f;
    if(level < 3)flagSprComp.shaderName = "grayscale";
    else flagSprComp.shaderName = "gold_tint";
    flagSprComp.animated = true;
    em.AddComponent(flagID, flagSprComp);

    // Place the level-ending flag near the player spawn.
    ECSEngine::Point2D flagSpawn;

    if (level == 0) {
        // world.map
        flagSpawn = ECSEngine::Point2D(5760.0f, 500.0f);
    }
    else {
        // world1.map, world2.map, world3.map
        flagSpawn = ECSEngine::Point2D(9536.0f, 500.0f);
    }
    ECSEngine::LocationComponent flagLocComp{};
    flagLocComp.loc = flagSpawn;
    em.AddComponent(flagID, flagLocComp);

    auto& sm = myScene->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::TimerSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::FlockSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<PauseKeySystem>());
    sm.AddSystem(std::make_unique<GoalSystem>(level+1));
    sm.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>());
    return myScene;
}


class MenuSystem : public ECSEngine::System<COMPONENTS>{
    public:
        const std::string& GetName() const override {
            static std::string name("MenuSystem");
            return name;
        }

    ECSEngine::tSystemReturn Run([[maybe_unused]] View* engine, Scene* scene) override {
            auto& em = scene->GetEntityManager();

        for (const ECSEngine::Entity& entity : em) {
            ECSEngine::EntityID id = entity.GetID();

            if (!em.validEntity(id)) {
                continue;
            }

            if (!em.template HasComponent<ECSEngine::InputComponent>(id)) {
                continue;
            }

            auto& input = em.template GetComponent<ECSEngine::InputComponent>(id);
            const bool pause = input.keydown[ECSEngine::Key::Enter];

            const bool enterPressed = pause && !input.lastKeydown[ECSEngine::Key::Enter];

            if(enterPressed){
                engine->PopScene();
                engine->AddScene(MakeGameScene(*engine,0,0,0.0f));
            }

            
        }
        return ECSEngine::kContinue;
    }
};

std::shared_ptr<Scene> MakeMenuScene(View& engine) {
    std::shared_ptr<Scene> myScene = engine.MakeScene();
    auto& em = myScene->GetEntityManager();
    ECSEngine::EntityID id = em.CreateEntity("menu"); 

    //EntityID id = entity.GetID();

    ECSEngine::InputComponent inptComp{id};
    em.AddComponent(id, inptComp);

    // Register shaders
    myScene->GetShaderManager().RegisterShader(gResourcePath + "sun_pulse.frag","sun_pulse");
    myScene->GetShaderManager().RegisterShader(gResourcePath + "birds.vert", gResourcePath + "birds.frag", "birds");
    LoadMap(engine, myScene, gResourcePath, "sky.map");


    //title
    ECSEngine::SpriteID titleSpriteID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "title.png", ECSEngine::Rect(ECSEngine::Point2D(0, 0), 661, 75));
    ECSEngine::SpriteID instructionID = engine.GetSpriteManager().RegisterTexture(
        gResourcePath + "pressenter.png", ECSEngine::Rect(ECSEngine::Point2D(0, 0), 427, 75));

    ECSEngine::Rect window = engine.GetWindowManager().GetWindowBounds();

    ECSEngine::EntityID idTitle = em.CreateEntity("title"); 
    ECSEngine::SpriteComponent sprCompMenuTitle{};
    sprCompMenuTitle.textureID = titleSpriteID;
    sprCompMenuTitle.bounds = ECSEngine::Rect(ECSEngine::Point2D((window.width- 661.0f)/2, 250.0f), 661, 75);
    sprCompMenuTitle.worldSpace = false;
    sprCompMenuTitle.layer = 5;
    em.AddComponent(idTitle,sprCompMenuTitle );


    ECSEngine::EntityID idPressEnter = em.CreateEntity("pressenter"); 
    ECSEngine::SpriteComponent sprCompMenuPressEnter{};
    sprCompMenuPressEnter.textureID = instructionID;
    sprCompMenuPressEnter.bounds = ECSEngine::Rect(ECSEngine::Point2D((window.width- 427.0f)/2, 600.0f), 427, 75);
    sprCompMenuPressEnter.worldSpace = false;
    sprCompMenuPressEnter.layer = 5;
    em.AddComponent(idPressEnter,sprCompMenuPressEnter);
    
    auto& sm = myScene->GetSystemManager();
    auto& wm = myScene->GetWindowManager();
    wm.SetWorldCenter(ECSEngine::Point2D(0.0f, 384.0f));
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<MenuSystem>());
    return myScene;

}

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    // Engine test code
    Engine engine(1024, 768, "Test Engine");

    // Load sounds

    engine.GetSoundManager().RegisterSound(gResourcePath + "error_008.ogg", "error");
    engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_grass_003.ogg", "grassFootsteps");
    engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_snow_001.ogg", "snowFootsteps");
    engine.GetSoundManager().RegisterSound(gResourcePath + "laserLarge_000.ogg", "laser");
    engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_gem.ogg", "gem");
    engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_jump-high.ogg", "highJump");
    engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_jump.ogg", "jump");
    engine.AddScene(MakeMenuScene(engine));
    engine.Run();
    return 0;

}
