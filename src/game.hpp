#pragma once
#include "menu.hpp"
#include "physics.hpp"
#include "tracks.hpp"
#include "ai.hpp"
#include "damage.hpp"
#include <vector>

class Game {
public:
    Game();
    void Run();
private:
    Screen screen=Screen::MainMenu;
    std::vector<Track> tracks;
    int trackIndex=0;
    CarPhysics player;
    DamageModel damageModel;
    std::vector<AIDriver> opponents;
    Camera3D camera{};
    float volume=0.7f;
    bool showFps=true;
    int quality=2;
    bool fullscreen=false;
    float cameraDistance=13.0f;
    bool damageEnabled=true;
    float previousSpeed=0.0f;
    Texture2D asphaltTexture{};
    Texture2D grassTexture{};
    bool texturesReady=false;
    int laps=0;
    float raceTime=0;
    float raceProgress=0.0f;
    float lastRaceProgress=0.0f;
    float impactCooldown=0.0f;
    void ResetRace();
    void Update(float dt);
    void DrawWorld();
    void DrawCar(Vector3 p,float heading,Color body,bool playerCar);
    void DrawDetachedParts();
    void DrawTrack();
    void DrawHUD();
    void ApplyImpactDamage(float impactSpeed);
    void CreateProceduralTextures();
};
