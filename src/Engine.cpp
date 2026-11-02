#include "Engine.h"
#include "Enemy.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <cstdlib>
#include <algorithm>

Engine::Engine() : isRunning(false), window(nullptr), renderer(nullptr),
                   windowWidth(1280), windowHeight(720), windowTitle("Ember Engine - Souls Blueprint"),
                   playerSpeed(350.0f), playerX(608.0f), playerY(328.0f),
                   moveUp(false), moveDown(false), moveLeft(false), moveRight(false),
                   currentState(PlayerState::IDLE), stamina(100.0f), stateTimer(0.0f),
                   rollDirX(0.0f), rollDirY(0.0f) {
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

    gameObjects.push_back(new Enemy(100.0f, 150.0f, 60, 60, {220, 50, 50, 255}, 400.0f));
    gameObjects.push_back(new Enemy(900.0f, 450.0f, 60, 60, {220, 50, 50, 255}, -250.0f));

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
                
                // SOULS DODGE MECHANIC (Requires 30 Stamina)
                case SDLK_SPACE:
                    if (currentState == PlayerState::IDLE && stamina >= 30.0f) {
                        stamina -= 30.0f;
                        currentState = PlayerState::DODGING;
                        stateTimer = 0.25f; // Dodge roll lasts 1/4 of a second
                        
                        // Set dodge direction based on current inputs, default to moving left if stationary
                        rollDirX = (moveRight ? 1.0f : 0.0f) - (moveLeft ? 1.0f : 0.0f);
                        rollDirY = (moveDown ? 1.0f : 0.0f) - (moveUp ? 1.0f : 0.0f);
                        if (rollDirX == 0.0f && rollDirY == 0.0f) rollDirX = -1.0f; 
                    }
                    break;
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
    // 1. Handle State Updates and Movement
    if (currentState == PlayerState::IDLE) {
        if (moveUp)    playerY -= playerSpeed * deltaTime;
        if (moveDown)  playerY += playerSpeed * deltaTime;
        if (moveLeft)  playerX -= playerSpeed * deltaTime;
        if (moveRight) playerX += playerSpeed * deltaTime;

        // Regenerate Stamina when not acting
        stamina = std::min(MAX_STAMINA, stamina + STAMINA_REGEN_RATE * (float)deltaTime);
        
        // Spawn normal running smoke trails
        if (moveUp || moveDown || moveLeft || moveRight) {
            particles.push_back(Particle(playerX + 32, playerY + 32, rand() % 40 - 20, rand() % 40 - 20, 0.2f, {180, 180, 180, 150}));
        }
    } 
    else if (currentState == PlayerState::DODGING) {
        // High-speed committed roll movement (Double normal speed!)
        playerX += rollDirX * (playerSpeed * 2.0f) * deltaTime;
        playerY += rollDirY * (playerSpeed * 2.0f) * deltaTime;
        
        // Spawn distinct glowing Blue Invincibility-Frame particles
        particles.push_back(Particle(playerX + 32, playerY + 32, rand() % 60 - 30, rand() % 60 - 30, 0.4f, {0, 150, 255, 255}));

        stateTimer -= deltaTime;
        if (stateTimer <= 0.0f) {
            currentState = PlayerState::IDLE;
        }
    }

    // Window boundaries
    if (playerX < 0) playerX = 0;
    if (playerY < 0) playerY = 0;
    if (playerX > 1280 - PLAYER_SIZE) playerX = 1280 - PLAYER_SIZE;
    if (playerY > 720 - PLAYER_SIZE) playerY = 720 - PLAYER_SIZE;

    // 2. Process Enemies & Check Iframes
    for (auto obj : gameObjects) {
        obj->Update(deltaTime);

        // CRITICAL SOULS RULE: If player is currently DODGING, they are completely invincible!
        if (currentState != PlayerState::DODGING) {
            if (GameObject::CheckCollision(playerX, playerY, PLAYER_SIZE, PLAYER_SIZE,
                                            obj->GetX(), obj->GetY(), obj->GetWidth(), obj->GetHeight())) {
                std::cout << "YOU DIED. Snapping back to bonfire location." << std::endl;
                playerX = 608.0f;
                playerY = 328.0f;
                stamina = MAX_STAMINA;
            }
        }
    }

    // Process particles
    for (size_t i = 0; i < particles.size(); ) {
        particles[i].Update(deltaTime);
        if (particles[i].isDead) particles.erase(particles.begin() + i);
        else ++i;
    }
}

void Engine::Render() {
    SDL_SetRenderDrawColor(renderer, 24, 24, 28, 255); // Darker atmospheric Souls background
    SDL_RenderClear(renderer);

    for (auto obj : gameObjects) obj->Render(renderer);
    for (auto& p : particles) p.Render(renderer);

    // Render Player based on Action State
    SDL_Rect playerRect = { static_cast<int>(playerX), static_cast<int>(playerY), PLAYER_SIZE, PLAYER_SIZE };
    if (currentState == PlayerState::DODGING) {
        SDL_SetRenderDrawColor(renderer, 0, 120, 255, 255); // Glowing blue phase during i-frames
    } else {
        SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255); // Ash gray knight color
    }
    SDL_RenderFillRect(renderer, &playerRect);

    // DRAW STAMINA BAR (Top-Left HUD layout context)
    SDL_Rect staminaBg = { 20, 20, 200, 15 };
    SDL_Rect staminaFg = { 20, 20, static_cast<int>(200 * (stamina / MAX_STAMINA)), 15 };
    SDL_SetRenderDrawColor(renderer, 60, 30, 30, 255); // Dark Red background
    SDL_RenderFillRect(renderer, &staminaBg);
    SDL_SetRenderDrawColor(renderer, 46, 204, 113, 255); // Vibrant green stamina
    SDL_RenderFillRect(renderer, &staminaFg);

    SDL_RenderPresent(renderer);
}

void Engine::Clean() {
    std::cout << "Ember Engine cleaning up..." << std::endl;
    for (auto obj : gameObjects) delete obj;
    gameObjects.clear();
    particles.clear();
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
