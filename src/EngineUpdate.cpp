#include "Engine.h"
#include "Enemy.h"
#include <iostream>
#include <thread>
#include <cstdlib>
#include <algorithm>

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
        
        // INTERLOCK CHRONO RESOLUTION LAYER
        if (!isPrisonDoorBroken && currentRoom == 0 && !hasHitDoorThisSwing) {
            if (GameObject::CheckCollision((float)attackHitbox.x, (float)attackHitbox.y, attackHitbox.w, attackHitbox.h,
                                            (float)prisonDoorRect.x, (float)prisonDoorRect.y, prisonDoorRect.w, prisonDoorRect.h)) {
                prisonDoorHP--;
                hasHitDoorThisSwing = true; // GATE ACTIVE LOCKOUT
                std::cout << "CLANG! Prison bar integrity weakened. HP: " << prisonDoorHP << std::endl;
                
                for(int p=0; p<8; ++p) {
                    particles.push_back(Particle((float)prisonDoorRect.x+10, (float)prisonDoorRect.y+80, (float)(rand()%160-80), (float)(rand()%160-80), 0.2f, {230,126,34,255}));
                }

                if (prisonDoorHP <= 0) {
                    isPrisonDoorBroken = true;
                    std::cout << "CRASH! The prison door breaks apart! Escape path cleared!" << std::endl;
                    currentRoom = -1; 
                    LoadRoom(0);      
                }
            }
        }

        if (stateTimer <= 0.0f) {
            currentState = PlayerState::IDLE;
            isAttackActive = false;
        }
    }
    else if (currentState == PlayerState::HEALING) {
        velocityY += GRAVITY * deltaTime;
        playerY += velocityY * deltaTime;
        
        float radiusX = (float)(rand() % 60 - 30) * 2.0f;
        float radiusY = (float)(rand() % 60 - 30) * 2.0f;
        particles.push_back(Particle(playerX + 32 + radiusX, playerY + 32 + radiusY, -radiusX * 4.0f, -radiusY * 4.0f, 0.25f, {255,255,255,250}));

        healChannelTimer -= deltaTime;
        if (healChannelTimer <= 0.0f) {
            soulEnergy -= 33.0f; 
            playerHealth = std::min(MAX_HEALTH, playerHealth + 1); 
            currentState = PlayerState::IDLE;
            for(int p=0; p<20; ++p) {
                particles.push_back(Particle(playerX + 32, playerY + 32, (float)(rand()%300-150), (float)(rand()%300-150), 0.3f, {255,255,255,255}));
            }
        }
    }

    int currentLevelMaxX = (currentRoom == 0) ? 1280 : ((currentRoom == 1) ? 2400 : 1280);

    if (!isPrisonDoorBroken && currentRoom == 0) {
        if (playerX + PLAYER_SIZE > prisonDoorRect.x && playerX < prisonDoorRect.x + prisonDoorRect.w) {
            playerX = (float)(prisonDoorRect.x - PLAYER_SIZE); 
        }
    }

    if (playerX < 0) playerX = 0;
    if (playerX > currentLevelMaxX - PLAYER_SIZE) playerX = (float)(currentLevelMaxX - PLAYER_SIZE);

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
    if (cameraX > currentLevelMaxX - 1280) cameraX = (float)(currentLevelMaxX - 1280);

    for (size_t dIndex = 0; dIndex < doors.size(); ++dIndex) {
        Door door = doors[dIndex];
        if (GameObject::CheckCollision(playerX, playerY, PLAYER_SIZE, PLAYER_SIZE, (float)(door.hitbox.x), (float)(door.hitbox.y), door.hitbox.w, door.hitbox.h)) {
            LoadRoom(door.targetRoom);
            playerX = door.spawnPlayerX;
            playerY = door.spawnPlayerY;
            velocityY = 0.0f;
            break; 
        }
    }

    for (size_t i = 0; i < gameObjects.size(); ) {
        Enemy* enemy = dynamic_cast<Enemy*>(gameObjects[i]);
        if (enemy) enemy->UpdateWithPhysics(deltaTime, platforms);
        else gameObjects[i]->Update(deltaTime);

        if (isAttackActive && GameObject::CheckCollision((float)(attackHitbox.x), (float)(attackHitbox.y), attackHitbox.w, attackHitbox.h,
                                        gameObjects[i]->GetX(), gameObjects[i]->GetY(), gameObjects[i]->GetWidth(), gameObjects[i]->GetHeight())) {
            soulEnergy = std::min(MAX_SOUL, soulEnergy + 34.0f);
            int remainingEnemyHP = gameObjects[i]->Damage(1); 

            if (remainingEnemyHP <= 0) {
                for(int p=0; p<15; ++p) {
                    particles.push_back(Particle(gameObjects[i]->GetX()+30, gameObjects[i]->GetY()+30, (float)(rand()%400-200), (float)(rand()%400-200), 0.3f, {255,255,255,255})); 
                }
                delete gameObjects[i];
                gameObjects.erase(gameObjects.begin() + i); 
            } else {
                float knockDir = (float)(facingDirection);
                gameObjects[i]->SetX(gameObjects[i]->GetX() + (knockDir * 45.0f)); 
                for(int p=0; p<5; ++p) {
                    particles.push_back(Particle(gameObjects[i]->GetX()+25, gameObjects[i]->GetY()+25, knockDir * 200.0f, (float)(rand()%100-50), 0.15f, {240,240,245,220}));
                }
                ++i;
            }
        } 
        else {
            if (currentState != PlayerState::DODGING) {
                if (GameObject::CheckCollision(playerX, playerY, PLAYER_SIZE, PLAYER_SIZE,
                                                gameObjects[i]->GetX(), gameObjects[i]->GetY(), gameObjects[i]->GetWidth(), gameObjects[i]->GetHeight())) {
                    playerHealth--;
                    for(int p=0; p<10; ++p) {
                        particles.push_back(Particle(playerX+32, playerY+32, (float)(rand()%200-100), (float)(rand()%200-100), 0.25f, {16,16,20,255}));
                    }
                    if (playerHealth <= 0) {
                        isPrisonDoorBroken = false; prisonDoorHP = 3;
                        LoadRoom(0);
                        playerX = 150.0f; playerY = 400.0f; playerHealth = 5; soulEnergy = 0.0f;
                    } else {
                        playerX = (facingDirection == 1) ? playerX - 120.0f : playerX + 120.0f;
                    }
                    velocityY = -300.0f; 
                    stamina = MAX_STAMINA;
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
