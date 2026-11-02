#include "Engine.h"
#include "Enemy.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <cstdlib>
#include <algorithm>

Engine::Engine() : isRunning(false), window(nullptr), renderer(nullptr),
                   windowWidth(1280), windowHeight(720), windowTitle("Ember Engine - Platformer Blueprint"),
                   playerSpeed(400.0f), playerX(100.0f), playerY(100.0f), velocityY(0.0f),
                   isGrounded(false), moveLeft(false), moveRight(false),
                   currentState(PlayerState::IDLE), stamina(100.0f), stateTimer(0.0f), rollDirX(0.0f) {
    LoadConfiguration();
    // Define a solid ground platform spanning across the bottom of the 1280x720 screen
    groundPlatform = { 0, 620, 1280, 100 };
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

    // Spawning patrolling enemies directly on top of the ground platform level
    gameObjects.push_back(new Enemy(400.0f, 560.0f, 60, 60, {220, 50, 50, 255}, 250.0f));
    gameObjects.push_back(new Enemy(900.0f, 560.0f, 60, 60, {220, 50, 50, 255}, -200.0f));

    isRunning = true;
}

void Engine::ProcessInput() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) isRunning = false;
        
        if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_ESCAPE: isRunning = false; break;
                case SDLK_a: case SDLK_LEFT:  moveLeft = true; break;
                case SDLK_d: case SDLK_RIGHT: moveRight = true; break;
                
                // JUMP MECHANIC: Upward vertical impulse vector (Only allowed if touching ground!)
                case SDLK_w: case SDLK_UP:
                    if (isGrounded && currentState == PlayerState::IDLE) {
                        velocityY = JUMP_FORCE;
                        isGrounded = false;
                        // Spawn a tiny smoke puff burst right at the feet upon launch
                        for(int i=0; i<8; ++i) {
                            particles.push_back(Particle(playerX + 32, playerY + 60, rand()%60-30, rand()%20-10, 0.2f, {200,200,200,180}));
                        }
                    }
                    break;
                
                // HOLLOW KNIGHT DASH: Sharp committed lateral burst costing stamina
                case SDLK_SPACE:
                    if (currentState == PlayerState::IDLE && stamina >= 35.0f) {
                        stamina -= 35.0f;
                        currentState = PlayerState::DODGING;
                        stateTimer = 0.2f; // Dash burst duration window
                        velocityY = 0.0f;  // Freeze gravity downward vectors entirely during dash duration
                        rollDirX = (moveRight ? 1.0f : 0.0f) - (moveLeft ? 1.0f : 0.0f);
                        if (rollDirX == 0.0f) rollDirX = (playerX > 640) ? -1.0f : 1.0f; 
                    }
                    break;
            }
        }
        if (event.type == SDL_KEYUP) {
            switch (event.key.keysym.sym) {
                case SDLK_a: case SDLK_LEFT:  moveLeft = false; break;
                case SDLK_d: case SDLK_RIGHT: moveRight = false; break;
            }
        }
    }
}

void Engine::Update(double deltaTime) {
    // 1. Process Core Movement and Platformer Physics
    if (currentState == PlayerState::IDLE) {
        if (moveLeft)  playerX -= playerSpeed * deltaTime;
        if (moveRight) playerX += playerSpeed * deltaTime;

        // Apply constant acceleration from Gravity over time
        velocityY += GRAVITY * deltaTime;
        playerY += velocityY * deltaTime;

        stamina = std::min(MAX_STAMINA, stamina + STAMINA_REGEN_RATE * (float)deltaTime);
        
        if ((moveLeft || moveRight) && isGrounded) {
            particles.push_back(Particle(playerX + 32, playerY + 60, rand() % 40 - 20, rand() % -20, 0.15f, {150, 150, 150, 130}));
        }
    } 
    else if (currentState == PlayerState::DODGING) {
        // High-speed air dash mechanic execution (Triple horizontal speed!)
        playerX += rollDirX * (playerSpeed * 3.0f) * deltaTime;
        
        particles.push_back(Particle(playerX + 32, playerY + 32, rand() % 40 - 20, rand() % 40 - 20, 0.3f, {0, 190, 255, 255}));

        stateTimer -= deltaTime;
        if (stateTimer <= 0.0f) {
            currentState = PlayerState::IDLE;
        }
    }

    // 2. SOLID GROUND LAYER COLLISION INTERLOCK
    // Check intersection between player bounding box and static ground platform level
    if (GameObject::CheckCollision(playerX, playerY, PLAYER_SIZE, PLAYER_SIZE,
                                    groundPlatform.x, groundPlatform.y, groundPlatform.w, groundPlatform.h)) {
        playerY = groundPlatform.y - PLAYER_SIZE; // Snap cleanly on top of the ground
        velocityY = 0.0f;                         // Cancel out downward falling velocity speed vectors
        isGrounded = true;                        // Toggle grounded check flag to unlock jumping mechanics
    } else {
        isGrounded = false; // Player is mid-air falling through space
    }

    // Screen walls layout boundaries
    if (playerX < 0) playerX = 0;
    if (playerX > 1280 - PLAYER_SIZE) playerX = 1280 - PLAYER_SIZE;

    // Process Environmental Enemies
    for (auto obj : gameObjects) {
        obj->Update(deltaTime);

        if (currentState != PlayerState::DODGING) {
            if (GameObject::CheckCollision(playerX, playerY, PLAYER_SIZE, PLAYER_SIZE,
                                            obj->GetX(), obj->GetY(), obj->GetWidth(), obj->GetHeight())) {
                std::cout << "Maneuver Failed! Respawning back at the bench." << std::endl;
                playerX = 100.0f;
                playerY = 100.0f;
                velocityY = 0.0f;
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
    SDL_SetRenderDrawColor(renderer, 20, 20, 24, 255); // Deep ambient backdrop canvas
    SDL_RenderClear(renderer);

    // DRAW THE PHYSICAL ENVIRONMENT GROUND
    SDL_SetRenderDrawColor(renderer, 45, 55, 66, 255); // Solid slate grey floor platform
    SDL_RenderFillRect(renderer, &groundPlatform);

    for (auto obj : gameObjects) obj->Render(renderer);
    for (auto& p : particles) p.Render(renderer);

    // Render Side-scroller player entity
    SDL_Rect playerRect = { static_cast<int>(playerX), static_cast<int>(playerY), PLAYER_SIZE, PLAYER_SIZE };
    if (currentState == PlayerState::DODGING) {
        SDL_SetRenderDrawColor(renderer, 0, 190, 255, 255); // Bright blue shadow-dash hue
    } else {
        SDL_SetRenderDrawColor(renderer, 230, 230, 235, 255); // Pure pale Knight mask
    }
    SDL_RenderFillRect(renderer, &playerRect);

    // DRAW HUD SOUL/STAMINA BAR UI
    SDL_Rect staminaBg = { 20, 20, 200, 12 };
    SDL_Rect staminaFg = { 20, 20, static_cast<int>(200 * (stamina / MAX_STAMINA)), 12 };
    SDL_SetRenderDrawColor(renderer, 40, 40, 45, 255);
    SDL_RenderFillRect(renderer, &staminaBg);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); // Clean white vessel meter fill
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
