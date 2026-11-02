#include "Engine.h"
#include "Enemy.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>

Engine::Engine() : isRunning(false), window(nullptr), renderer(nullptr),
                   windowWidth(1280), windowHeight(720), windowTitle("Ember Engine Default"),
                   playerSpeed(500.0f), playerX(608.0f), playerY(328.0f),
                   moveUp(false), moveDown(false), moveLeft(false), moveRight(false) {
    LoadConfiguration();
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
                else if (key == "player_speed")  playerSpeed = std::stof(value);
                else if (key == "window_title")  windowTitle = value;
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

    // Spawning automated engine objects dynamically into our registry
    gameObjects.push_back(new Enemy(100.0f, 150.0f, 50, 50, {255, 65, 54, 255}, 350.0f));  // Crimson Enemy
    gameObjects.push_back(new Enemy(800.0f, 500.0f, 40, 40, {255, 133, 27, 255}, -200.0f)); // Orange Enemy

    isRunning = true;
}

void Engine::ProcessInput() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) isRunning = false;
        if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_ESCAPE: isRunning = false; break;
                case SDLK_w: case SDLK_UP:    moveUp = true; break;
                case SDLK_s: case SDLK_DOWN:  moveDown = true; break;
                case SDLK_a: case SDLK_LEFT:  moveLeft = true; break;
                case SDLK_d: case SDLK_RIGHT: moveRight = true; break;
            }
        }
        if (event.type == SDL_KEYUP) {
            switch (event.key.keysym.sym) {
                case SDLK_w: case SDLK_UP:    moveUp = false; break;
                case SDLK_s: case SDLK_DOWN:  moveDown = false; break;
                case SDLK_a: case SDLK_LEFT:  moveLeft = false; break;
                case SDLK_d: case SDLK_RIGHT: moveRight = false; break;
            }
        }
    }
}

void Engine::Update(double deltaTime) {
    if (moveUp)    playerY -= playerSpeed * deltaTime;
    if (moveDown)  playerY += playerSpeed * deltaTime;
    if (moveLeft)  playerX -= playerSpeed * deltaTime;
    if (moveRight) playerX += playerSpeed * deltaTime;

    if (playerX < 0) playerX = 0;
    if (playerY < 0) playerY = 0;
    if (playerX > 1280 - PLAYER_SIZE) playerX = 1280 - PLAYER_SIZE;
    if (playerY > 720 - PLAYER_SIZE) playerY = 720 - PLAYER_SIZE;

    // Process tracking ticks across ALL active container elements cleanly
    for (auto obj : gameObjects) {
        obj->Update(deltaTime);
    }
}

void Engine::Render() {
    SDL_SetRenderDrawColor(renderer, 33, 43, 53, 255);
    SDL_RenderClear(renderer);

    // Draw all sub-elements in the object registry
    for (auto obj : gameObjects) {
        obj->Render(renderer);
    }

    // Draw player
    SDL_Rect playerRect = { static_cast<int>(playerX), static_cast<int>(playerY), PLAYER_SIZE, PLAYER_SIZE };
    SDL_SetRenderDrawColor(renderer, 57, 255, 20, 255); 
    SDL_RenderFillRect(renderer, &playerRect);

    SDL_RenderPresent(renderer);
}

void Engine::Clean() {
    std::cout << "Ember Engine cleaning up..." << std::endl;
    
    // Avoid memory leaks: clear out dynamically allocated objects
    for (auto obj : gameObjects) {
        delete obj;
    }
    gameObjects.clear();

    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
}

void Engine::Run() {
    Initialize();
    auto lastTime = std::chrono::high_resolution_clock::now();
    while (isRunning) {
        ProcessInput();
        auto currentTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = currentTime - lastTime;
        lastTime = currentTime;
        Update(elapsed.count());
        Render();
        auto frameEndTime = std::chrono::high_resolution_clock::now();
        auto frameDuration = std::chrono::duration_cast<std::chrono::milliseconds>(frameEndTime - currentTime);
        if (frameDuration < FRAME_DELAY) {
            std::this_thread::sleep_for(FRAME_DELAY - frameDuration);
        }
    }
    Clean();
}

void Engine::Stop() { isRunning = false; }
