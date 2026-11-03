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
      windowTitle("Ember Engine - Mythic Chronicles"),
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

    std::cout << "Transitioning to Area Segment ID: " << roomID << std::endl;
    currentRoom = roomID;

    enemyManager.Clear();
    room.platforms.clear();
    doors.clear();
    particles.clear();

    areaTitleCardTimer = 2.5f;

    room.Load(currentRoom, isPrisonDoorBroken);
    currentAreaName = room.name.c_str();

    if (currentRoom == 0) {
        if (isPrisonDoorBroken) {
            doors.push_back({ { 1200, 520, 40, 100 }, 1, 100.0f, 450.0f });
        }
    }
    else if (currentRoom == 1) {
        enemyManager.Spawn(
            600.0f, 560.0f, 60, 60,
            SDL_Color{220, 50, 50, 255}, 160.0f
        );

        enemyManager.Spawn(
            1400.0f, 420.0f, 60, 60,
            SDL_Color{220, 50, 50, 255}, -200.0f
        );

        doors.push_back({ { 10, 520, 40, 100 }, 0, 1100.0f, 450.0f });
        doors.push_back({ { 2350, 520, 40, 100 }, 2, 100.0f, 450.0f });
    }
    else if (currentRoom == 2) {
        enemyManager.Spawn(
            650.0f, 300.0f, 50, 50,
            SDL_Color{150, 40, 200, 255}, 140.0f
        );

        doors.push_back({ { 10, 520, 40, 100 }, 1, 2200.0f, 450.0f });
    }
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

    LoadRoom(0);
    isRunning = true;
}

void Engine::ProcessInput() {
    inputManager.ProcessEvents(player, isRunning, hasHitDoorThisSwing);
}
