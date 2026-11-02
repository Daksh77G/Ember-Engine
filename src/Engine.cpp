#include "Engine.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>

Engine::Engine() : isRunning(false), window(nullptr), renderer(nullptr),
                   windowWidth(1280), windowHeight(720), windowTitle("Ember Engine Default"),
                   playerSpeed(500.0f), playerX(608.0f), playerY(328.0f), // Centered on the 1280x720 grid
                   moveUp(false), moveDown(false), moveLeft(false), moveRight(false) {
    LoadConfiguration();
}

void Engine::LoadConfiguration() {
    std::ifstream configFile("config.txt");
    if (!configFile.is_open()) {
        std::cout << "Warning: config.txt not found. Using default internal engine fallback configuration." << std::endl;
        return;
    }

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
    std::cout << "Successfully parsed external configuration!" << std::endl;
}

void Engine::Initialize() {
    std::cout << "Ember Engine initializing..." << std::endl;
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }

    window = SDL_CreateWindow(windowTitle.c_str(), 
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                              windowWidth, windowHeight, SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) return;

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) return;

    // FIX: Set virtual engine size to match widescreen dimensions (1280x720)
    SDL_RenderSetLogicalSize(renderer, 1280, 720);

    isRunning = true;
}

void Engine::ProcessInput() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            isRunning = false;
        }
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

    // FIX: Collide accurately against widescreen bounds (1280x720)
    if (playerX < 0) playerX = 0;
    if (playerY < 0) playerY = 0;
    if (playerX > 1280 - PLAYER_SIZE) playerX = 1280 - PLAYER_SIZE;
    if (playerY > 720 - PLAYER_SIZE) playerY = 720 - PLAYER_SIZE;
}

void Engine::Render() {
    SDL_SetRenderDrawColor(renderer, 33, 43, 53, 255);
    SDL_RenderClear(renderer);

    // Draw using widescreen virtual units
    SDL_Rect playerRect = { static_cast<int>(playerX), static_cast<int>(playerY), PLAYER_SIZE, PLAYER_SIZE };

    SDL_SetRenderDrawColor(renderer, 57, 255, 20, 255); 
    SDL_RenderFillRect(renderer, &playerRect);

    SDL_RenderPresent(renderer);
}

void Engine::Clean() {
    std::cout << "Ember Engine cleaning up..." << std::endl;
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
        double deltaTime = elapsed.count();
        Update(deltaTime);
        Render();
        auto frameEndTime = std::chrono::high_resolution_clock::now();
        auto frameDuration = std::chrono::duration_cast<std::chrono::milliseconds>(frameEndTime - currentTime);
        if (frameDuration < FRAME_DELAY) {
            std::this_thread::sleep_for(FRAME_DELAY - frameDuration);
        }
    }
    Clean();
}

void Engine::Stop() {
    isRunning = false;
}
