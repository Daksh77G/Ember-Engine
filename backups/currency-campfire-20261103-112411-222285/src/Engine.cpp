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
    if (!room.Load(roomID, isPrisonDoorBroken)) return;

    currentRoom = roomID;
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
    for (const auto& exit : room.exits) {
        doors.push_back({exit.hitbox, exit.targetRoom, exit.spawnX, exit.spawnY});
    }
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

    LoadRoom(0);
    isRunning = true;
}

void Engine::ProcessInput() {
    inputManager.ProcessEvents(player, isRunning, hasHitDoorThisSwing);
}
