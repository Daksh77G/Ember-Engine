#include "Engine.h"
#include <iostream>
#include <thread>

Engine::Engine() : isRunning(false), window(nullptr), renderer(nullptr),
                   playerX(100.0f), playerY(100.0f), playerSpeed(400.0f),
                   moveUp(false), moveDown(false), moveLeft(false), moveRight(false),
                   playerTexture(nullptr) {}

void Engine::Initialize() {
    std::cout << "Ember Engine initializing..." << std::endl;
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return;
    }

#if USE_SDL_IMAGE
    int imgFlags = IMG_INIT_PNG;
    if (!(IMG_Init(imgFlags) & imgFlags)) {
        std::cerr << "SDL_image could not initialize! IMG_Error: " << IMG_GetError() << std::endl;
        return;
    }
#endif

    window = SDL_CreateWindow("Ember Engine - 2D Game Loop", 
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                              WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) return;

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) return;

#if USE_SDL_IMAGE
    playerTexture = IMG_LoadTexture(renderer, "assets/textures/player.png");
#endif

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
    int actualWidth = 0;
    int actualHeight = 0;
    SDL_GetRendererOutputSize(renderer, &actualWidth, &actualHeight);

    int scale = actualWidth / WINDOW_WIDTH;
    int scaledPlayerSize = PLAYER_SIZE * scale;

    if (moveUp)    playerY -= playerSpeed * scale * deltaTime;
    if (moveDown)  playerY += playerSpeed * scale * deltaTime;
    if (moveLeft)  playerX -= playerSpeed * scale * deltaTime;
    if (moveRight) playerX += playerSpeed * scale * deltaTime;

    if (playerX < 0) playerX = 0;
    if (playerY < 0) playerY = 0;
    if (playerX > actualWidth - scaledPlayerSize) playerX = actualWidth - scaledPlayerSize;
    if (playerY > actualHeight - scaledPlayerSize) playerY = actualHeight - scaledPlayerSize;
}

void Engine::Render() {
    SDL_SetRenderDrawColor(renderer, 33, 43, 53, 255);
    SDL_RenderClear(renderer);

    int actualWidth = 0;
    int actualHeight = 0;
    SDL_GetRendererOutputSize(renderer, &actualWidth, &actualHeight);
    int scale = actualWidth / WINDOW_WIDTH;
    int scaledPlayerSize = PLAYER_SIZE * scale;

    SDL_Rect playerRect = { static_cast<int>(playerX), static_cast<int>(playerY), scaledPlayerSize, scaledPlayerSize };

#if USE_SDL_IMAGE
    if (playerTexture) {
        SDL_RenderCopy(renderer, playerTexture, nullptr, &playerRect);
    } else {
        SDL_SetRenderDrawColor(renderer, 57, 255, 20, 255); 
        SDL_RenderFillRect(renderer, &playerRect);
    }
#else
    SDL_SetRenderDrawColor(renderer, 57, 255, 20, 255); 
    SDL_RenderFillRect(renderer, &playerRect);
#endif

    SDL_RenderPresent(renderer);
}

void Engine::Clean() {
    std::cout << "Ember Engine cleaning up..." << std::endl;
#if USE_SDL_IMAGE
    if (playerTexture) SDL_DestroyTexture(playerTexture);
    IMG_Quit();
#endif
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
