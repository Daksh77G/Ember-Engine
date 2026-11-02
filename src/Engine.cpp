#include "Engine.h"
#include <iostream>
#include <thread>

Engine::Engine() : isRunning(false), window(nullptr), renderer(nullptr),
                   playerX(375.0f), playerY(275.0f), playerSpeed(300.0f),
                   moveUp(false), moveDown(false), moveLeft(false), moveRight(false) {}

void Engine::Initialize() {
    std::cout << "Ember Engine initializing..." << std::endl;
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }

    window = SDL_CreateWindow("Ember Engine - 2D Game Loop", 
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                              WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        std::cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }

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
    // 1. Calculate intentional movement
    if (moveUp)    playerY -= playerSpeed * deltaTime;
    if (moveDown)  playerY += playerSpeed * deltaTime;
    if (moveLeft)  playerX -= playerSpeed * deltaTime;
    if (moveRight) playerX += playerSpeed * deltaTime;

    // 2. Core Boundary Collision Detection
    if (playerX < 0) playerX = 0; // Left wall
    if (playerY < 0) playerY = 0; // Top wall
    
    if (playerX > WINDOW_WIDTH - PLAYER_SIZE) {
        playerX = WINDOW_WIDTH - PLAYER_SIZE; // Right wall
    }
    if (playerY > WINDOW_HEIGHT - PLAYER_SIZE) {
        playerY = WINDOW_HEIGHT - PLAYER_SIZE; // Bottom wall
    }
}

void Engine::Render() {
    SDL_SetRenderDrawColor(renderer, 33, 43, 53, 255);
    SDL_RenderClear(renderer);

    // Render player square using structural constants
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
