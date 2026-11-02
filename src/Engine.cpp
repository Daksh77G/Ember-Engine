#include "Engine.h"
#include "Enemy.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <cstdlib>
#include <algorithm>

Engine::Engine() : isRunning(false), window(nullptr), renderer(nullptr),
                   windowWidth(1280), windowHeight(720), windowTitle("Ember Engine - Nail Combat Odyssey"),
                   playerSpeed(400.0f), playerX(100.0f), playerY(400.0f), velocityY(0.0f),
                   isGrounded(false), moveLeft(false), moveRight(false), facingDirection(1),
                   currentState(PlayerState::IDLE), stamina(100.0f), stateTimer(0.0f), rollDirX(0.0f),
                   isAttackActive(false), animFrame(0), animTimer(0.0f), cameraX(0.0f) {
    LoadConfiguration();
    platforms.push_back({ 0, 620, 3200, 100 });    
    platforms.push_back({ 350,  460, 200, 25 });   
    platforms.push_back({ 650,  340, 250, 25 });   
    platforms.push_back({ 1000, 240, 150, 25 });   
    platforms.push_back({ 1300, 380, 300, 25 });   
    platforms.push_back({ 1800, 480, 250, 25 });   
    platforms.push_back({ 2200, 350, 400, 25 });   
    attackHitbox = { 0, 0, 0, 0 };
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

    gameObjects.push_back(new Enemy(500.0f,  560.0f, 60, 60, {220, 50, 50, 255}, 200.0f));
    gameObjects.push_back(new Enemy(1400.0f, 560.0f, 60, 60, {220, 50, 50, 255}, -250.0f));
    gameObjects.push_back(new Enemy(2350.0f, 560.0f, 60, 60, {220, 50, 50, 255}, 300.0f));

    isRunning = true;
}

void Engine::ProcessInput() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) isRunning = false;
        if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_ESCAPE: isRunning = false; break;
                case SDLK_a: case SDLK_LEFT:  moveLeft = true; facingDirection = -1; break;
                case SDLK_d: case SDLK_RIGHT: moveRight = true; facingDirection = 1; break;
                case SDLK_w: case SDLK_UP:
                    if (isGrounded && currentState == PlayerState::IDLE) {
                        velocityY = JUMP_FORCE;
                        isGrounded = false;
                    }
                    break;
                case SDLK_SPACE:
                    if (currentState == PlayerState::IDLE && stamina >= 30.0f) {
                        stamina -= 30.0f;
                        currentState = PlayerState::DODGING;
                        stateTimer = 0.2f;
                        velocityY = 0.0f;
                        rollDirX = (float)(facingDirection);
                    }
                    break;
                case SDLK_j:
                    if (currentState == PlayerState::IDLE && stamina >= 20.0f) {
                        stamina -= 20.0f;
                        currentState = PlayerState::ATTACKING;
                        stateTimer = 0.15f; 
                        isAttackActive = true;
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
    float previousY = playerY;

    animTimer += deltaTime;
    if (animTimer >= 0.15f) {
        animTimer = 0.0f;
        animFrame = (animFrame + 1) % 4; 
    }

    if (currentState == PlayerState::IDLE) {
        if (moveLeft)  playerX -= playerSpeed * deltaTime;
        if (moveRight) playerX += playerSpeed * deltaTime;

        velocityY += GRAVITY * deltaTime;
        playerY += velocityY * deltaTime;
        stamina = std::min(MAX_STAMINA, stamina + STAMINA_REGEN_RATE * (float)deltaTime);
    } 
    else if (currentState == PlayerState::DODGING) {
        playerX += rollDirX * (playerSpeed * 2.5f) * deltaTime;
        stateTimer -= deltaTime;
        if (stateTimer <= 0.0f) currentState = PlayerState::IDLE;
    }
    else if (currentState == PlayerState::ATTACKING) {
        stateTimer -= deltaTime;
        
        if (facingDirection == 1) {
            attackHitbox = { (int)(playerX + PLAYER_SIZE), (int)(playerY + 8), 70, 48 };
        } else {
            attackHitbox = { (int)(playerX - 70), (int)(playerY + 8), 70, 48 };
        }

        particles.push_back(Particle((float)(attackHitbox.x + rand()%70), (float)(attackHitbox.y + rand()%48), (float)(facingDirection * 150), (float)(rand()%40-20), 0.15f, {255,255,255,200}));

        if (stateTimer <= 0.0f) {
            currentState = PlayerState::IDLE;
            isAttackActive = false;
        }
    }

    if (playerX < 0) playerX = 0;
    if (playerX > LEVEL_WIDTH - PLAYER_SIZE) playerX = (float)(LEVEL_WIDTH - PLAYER_SIZE);

    bool steppedOnPlatform = false;
    for (size_t pIndex = 0; pIndex < platforms.size(); ++pIndex) {
        SDL_Rect plat = platforms[pIndex];
        if (velocityY >= 0.0f) {
            if (GameObject::CheckCollision(playerX, playerY, PLAYER_SIZE, PLAYER_SIZE, (float)(plat.x), (float)(plat.y), plat.w, plat.h)) {
                if (previousY + PLAYER_SIZE <= plat.y + 12) {
                    playerY = (float)(plat.y - PLAYER_SIZE);
                    velocityY = 0.0f;
                    steppedOnPlatform = true;
                }
            }
        }
    }
    isGrounded = steppedOnPlatform;

    cameraX = playerX - 640.0f + 32.0f;
    if (cameraX < 0) cameraX = 0;
    if (cameraX > LEVEL_WIDTH - 1280) cameraX = (float)(LEVEL_WIDTH - 1280);

    for (size_t i = 0; i < gameObjects.size(); ) {
        gameObjects[i]->Update(deltaTime);

        if (isAttackActive && GameObject::CheckCollision((float)(attackHitbox.x), (float)(attackHitbox.y), attackHitbox.w, attackHitbox.h,
                                        gameObjects[i]->GetX(), gameObjects[i]->GetY(), gameObjects[i]->GetWidth(), gameObjects[i]->GetHeight())) {
            std::cout << "Enemy Struck!" << std::endl;
            for(int p=0; p<15; ++p) {
                particles.push_back(Particle(gameObjects[i]->GetX()+30, gameObjects[i]->GetY()+30, (float)(rand()%400-200), (float)(rand()%400-200), 0.3f, {220,100,50,255}));
            }
            delete gameObjects[i];
            gameObjects.erase(gameObjects.begin() + i); 
        } 
        else {
            if (currentState != PlayerState::DODGING) {
                if (GameObject::CheckCollision(playerX, playerY, PLAYER_SIZE, PLAYER_SIZE,
                                                gameObjects[i]->GetX(), gameObjects[i]->GetY(), gameObjects[i]->GetWidth(), gameObjects[i]->GetHeight())) {
                    playerX = 100.0f; playerY = 400.0f; velocityY = 0.0f; stamina = MAX_STAMINA;
                }
            }
            ++i;
        }
    }

    for (size_t i = 0; i < particles.size(); ) {
        particles[i].Update(deltaTime);
        if (particles[i].isDead) particles.erase(particles.begin() + i);
        else ++i;
    }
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
    double targetFrameTime = 1.0 / 60.0;
    while (isRunning) {
        ProcessInput();
        auto currentTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = currentTime - lastTime;
        lastTime = currentTime;
        Update(elapsed.count());
        Render();
        auto frameEndTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> frameElapsed = frameEndTime - currentTime;
        if (frameElapsed.count() < targetFrameTime) {
            double sleepSecs = targetFrameTime - frameElapsed.count();
            std::this_thread::sleep_for(std::chrono::duration<double>(sleepSecs));
        }
    }
    Clean();
}

void Engine::Stop() { isRunning = false; }
