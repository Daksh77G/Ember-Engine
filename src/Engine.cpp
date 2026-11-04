#include "Engine.h"
#include "Enemy.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <cstdlib>
#include <algorithm>

Engine::Engine()
    : isRunning(false),
      window(nullptr),
      renderer(nullptr),
      windowWidth(1280),
      windowHeight(720),
      windowTitle("Ashen Hollow"),
      currentRoom(-1),
      prisonDoorHP(3),
      isPrisonDoorBroken(false),
      hasHitDoorThisSwing(false),
      isShrineActivated(false),
      shrineGlowTimer(0.0f),
      areaTitleCardTimer(0.0f),
      currentAreaName("THE ABYSSAL CELL") {
    LoadConfiguration();
    prisonDoorRect = { 700, 420, 24, 200 }; 
    shrineHitbox = { 1050, 520, 40, 100 }; 
}

void Engine::LoadRoom(int roomID) {
    if (currentRoom == roomID) return;
    if (!room.Load(roomID, isPrisonDoorBroken)) return;

    currentRoom = roomID;
    inventoryOpen = false;
    ResetTownResidents();
    ResetCathedralKnight();
    lighting.Invalidate();
    playerWasInWater = false;
    waterSplashCooldown = 0.0f;
    graveyardSignOpen = false;
    gravekeeperDialogueOpen = false;
    gravekeeperLine = 0;
    ResetGraveyardArena();
    ResetPolish();
    discoveredAreas.insert(roomID);
    hitEnemiesThisSwing.clear();
    enemyManager.Clear();
    doors.clear();
    particles.clear();
    areaTitleCardTimer = 2.5f;
    currentAreaName = room.name.c_str();
    shrineHitbox = room.shrine;

    for (const auto& spawn : room.enemySpawns) {
        enemyManager.Spawn(spawn.x, spawn.y, spawn.width, spawn.height,
                           spawn.color, spawn.range);
    }
    RefreshWorldConnections();
    std::cout << "Loaded area " << currentRoom << ": " << room.name
              << " (" << room.width << " wide)" << std::endl;
}

void Engine::LoadConfiguration() {
    std::ifstream configFile("config.txt");
    if (!configFile.is_open()) return;
    std::string line;
    while (std::getline(configFile, line)) {
        std::istringstream sin(line);
        std::string key;
        if (std::getline(sin, key, '=')) {
            std::string value;
            if (std::getline(sin, value)) {
                if (key == "window_width")  windowWidth = std::stoi(value);
                else if (key == "window_height") windowHeight = std::stoi(value);
            }
        }
    }
    configFile.close();
}

void Engine::Initialize() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return;
    window = SDL_CreateWindow(windowTitle.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                              windowWidth, windowHeight, SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(renderer, 1280, 720);
    if (!playerIdleTexture.Load(renderer, "assets/sprites/player/idle.png")) {
        std::cerr << "Failed to load player idle sprite." << std::endl;
    } else {
        std::cout << "Player idle sprite loaded successfully." << std::endl;
    }

    for (int i = 0; i < 6; ++i) {
        std::string path = "assets/sprites/player/walk_" +
                           std::to_string(i) + ".png";
        if (!playerWalkTextures[i].Load(renderer, path)) {
            std::cerr << "Failed to load walk frame: "
                      << path << std::endl;
        }
    }

    if (!stoneTilesTexture.Load(renderer, "assets/tilesets/01_stone_tiles.png")) {
        std::cerr << "Failed to load gothic stone tileset." << std::endl;
    } else {
        std::cout << "Gothic stone tileset loaded successfully." << std::endl;
    }

    if (!platformPiecesTexture.Load(
            renderer, "assets/tilesets/02_platform_pieces.png")) {
        std::cerr << "Failed to load platform pieces." << std::endl;
    } else {
        std::cout << "Platform pieces loaded: "
                  << platformPiecesTexture.GetWidth() << " x "
                  << platformPiecesTexture.GetHeight() << std::endl;
    }

    if (!architectureTexture.Load(renderer, "assets/tilesets/03_architecture_decor.png")) {
        std::cerr << "Architecture art unavailable; gameplay still works." << std::endl;
    }
    if (!artPolishTexture.Load(renderer,"assets/tilesets/04_terrain_masonry_polish.png",true)) {
        std::cerr << "Art polish atlas unavailable; retaining original visuals." << std::endl;
    }
    lighting.Initialize(renderer);
    RefreshContinue();
    frontend.mode = FrontendMode::TITLE;
    isRunning = true;
}

void Engine::ProcessInput() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            if (!frontend.sessionStarted || SaveGame()) isRunning = false;
            continue;
        }
        if (event.type == SDL_WINDOWEVENT &&
            event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            player.moveLeft = false;
            player.moveRight = false;
        }
        if (event.type == SDL_KEYDOWN && !event.key.repeat) {
            if (event.key.keysym.sym == SDLK_F8) {
                polish.shakeEnabled = !polish.shakeEnabled;
                camera.SetShake(0.0f);
                frontend.saveNotice = polish.shakeEnabled ? "SCREEN SHAKE ON" : "SCREEN SHAKE OFF";
                frontend.saveNoticeTimer = 2.0f;
                continue;
            }
            if (event.key.keysym.sym == SDLK_F7) {
                lighting.Toggle();
                frontend.saveNotice = lighting.Enabled() ? "LIGHTING ON" : "LIGHTING OFF";
                frontend.saveNoticeTimer = 2.0f;
                continue;
            }
            if (event.key.keysym.sym == SDLK_F6) {
                const int quality = lighting.CycleQuality(renderer);
                frontend.saveNotice = quality == 0 ? "LIGHTING LOW" :
                    (quality == 1 ? "LIGHTING MEDIUM" : "LIGHTING HIGH");
                frontend.saveNoticeTimer = 2.0f;
                continue;
            }
        }
        if (HandleFrontendEvent(event)) continue;
        if (HandleTownGateTransitionEvent(event)) continue;
        if (HandleInventoryEvent(event)) continue;
        if (HandleVesperSwordPickupEvent(event)) continue;
        if (HandleHouseEvent(event)) continue;
        if (HandleTownResidentEvent(event)) continue;
        if (HandleGravekeeperEvent(event)) continue;
        if (HandleGraveyardSignEvent(event)) continue;
        if (IsGraveyardIntroActive()) {
            if (event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_ESCAPE) OpenPauseMenu();
            continue;
        }
        if (shrineState.menuOpen) {
            if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                HandleShrineMenuKey(event.key.keysym.sym);
            }
            continue;
        }
        if (event.type == SDL_KEYDOWN) {
            const SDL_Keycode key = event.key.keysym.sym;
            if (event.key.repeat && key != SDLK_a && key != SDLK_d &&
                key != SDLK_LEFT && key != SDLK_RIGHT) continue;
            switch (key) {
                case SDLK_ESCAPE: OpenPauseMenu(); break;
                case SDLK_a: case SDLK_LEFT:
                    player.moveLeft = true; player.facingDirection = -1; break;
                case SDLK_d: case SDLK_RIGHT:
                    player.moveRight = true; player.facingDirection = 1; break;
                case SDLK_w: case SDLK_UP: player.Jump(); break;
                case SDLK_LSHIFT:
                    if (player.currentState == PlayerState::IDLE && player.stamina < 30.0f)
                        ShowActionFeedback("NOT ENOUGH STAMINA", true);
                    else player.StartDodge();
                    break;
                case SDLK_e:
                    if (player.StartAttack()) {
                        hasHitDoorThisSwing = false;
                        hitEnemiesThisSwing.clear();
                        graveboundCombat.hitByCurrentSwing=false;
                        cathedralKnight.hitByCurrentSwing=false;
                    } else if (player.currentState == PlayerState::IDLE && player.attackCooldownRemaining <= .0001f && player.stamina < GetWeaponCombatStats(player.equippedWeapon).staminaCost) {
                        ShowActionFeedback("NOT ENOUGH STAMINA", true);
                    }
                    break;
                case SDLK_q:
                    if (player.currentState == PlayerState::IDLE) {
                        if (player.health >= player.maxHealth) ShowActionFeedback("HEALTH IS FULL");
                        else if (player.soulEnergy < 33.0f) ShowActionFeedback("NOT ENOUGH SOUL", false, true);
                        else if (!player.isGrounded) ShowActionFeedback("LAND BEFORE HEALING");
                        else player.StartHealing();
                    }
                    break;
                case SDLK_r: TryOpenShrineMenu(); break;
                default: break;
            }
        } else if (event.type == SDL_KEYUP) {
            switch (event.key.keysym.sym) {
                case SDLK_a: case SDLK_LEFT: player.moveLeft = false; break;
                case SDLK_d: case SDLK_RIGHT: player.moveRight = false; break;
                case SDLK_q: player.CancelHealing(); break;
                default: break;
            }
        }
    }
}















