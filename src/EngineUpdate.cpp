#include "Engine.h"
#include "Enemy.h"
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <cmath>

void Engine::Update(double deltaTime) {
    float previousY = playerY;

    animTimer += deltaTime;
    if (animTimer >= 0.15f) {
        animTimer = 0.0f;
        animFrame = (animFrame + 1) % 4; 
    }

    shrineGlowTimer += deltaTime * 3.0f;

    if (areaTitleCardTimer > 0.0f) {
        areaTitleCardTimer -= (float)deltaTime;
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
        
        if (!isPrisonDoorBroken && currentRoom == 0 && !hasHitDoorThisSwing) {
            if (GameObject::CheckCollision((float)attackHitbox.x, (float)attackHitbox.y, attackHitbox.w, attackHitbox.h,
                                            (float)prisonDoorRect.x, (float)prisonDoorRect.y, prisonDoorRect.w, prisonDoorRect.h)) {
                prisonDoorHP--;
                hasHitDoorThisSwing = true; 
                std::cout << "CLANG! Prison bar HP: " << prisonDoorHP << std::endl;
                
                for(int p=0; p<8; ++p) {
                    particles.push_back(Particle((float)prisonDoorRect.x+10, (float)prisonDoorRect.y+80, (float)(rand()%160-80), (float)(rand()%160-80), 0.2f, {230,126,34,255}));
                }

                if (prisonDoorHP <= 0) {
                    isPrisonDoorBroken = true;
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

    int currentLevelMaxX = (currentRoom == 0) ? 1280 : ((currentRoom == 1) ? 2400 : 1800);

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

    cameraTargetX = playerX - 640.0f + 32.0f;
    if (cameraTargetX < 0) cameraTargetX = 0;
    if (cameraTargetX > currentLevelMaxX - 1280) cameraTargetX = (float)(currentLevelMaxX - 1280);

    cameraX += (cameraTargetX - cameraX) * 5.0f * (float)deltaTime;

    if (currentRoom == 2) {
        if (GameObject::CheckCollision(playerX, playerY, PLAYER_SIZE, PLAYER_SIZE,
                                        (float)shrineHitbox.x, (float)shrineHitbox.y, shrineHitbox.w, shrineHitbox.h)) {
            if (!isShrineActivated) {
                isShrineActivated = true;
                playerHealth = MAX_HEALTH; 
                std::cout << "CHECKPOINT RESTORED: Saved at Ember Altar!" << std::endl;
                
                for (int p = 0; p < 25; ++p) {
                    particles.push_back(Particle((float)shrineHitbox.x + 20, (float)shrineHitbox.y + 50, (float)(rand()%120-60), (float)(-150 - rand()%100), 0.6f, {241, 196, 15, 255}));
                }
            }
        } else {
            if (playerX < shrineHitbox.x - 200) isShrineActivated = false;
        }
    }

    for (size_t dIndex = 0; dIndex < doors.size(); ++dIndex) {
        Door door = doors[dIndex];
        if ((rand() % 100) < 40) {
            float pY = (float)(door.hitbox.y + (rand() % door.hitbox.h));
            float pVX = (door.hitbox.x > 1000) ? -350.0f - (rand() % 150) : 350.0f + (rand() % 150);
            float pLife = 0.4f + (static_cast<float>(rand() % 100) / 200.0f);
            particles.push_back(Particle((float)door.hitbox.x + 10, pY, pVX, (float)(rand() % 20 - 10), pLife, {255, 255, 255, 240}));
        }
    }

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
        
        // INTERLOCK UPGRADE: Run the advanced combat AI loops pass
        if (enemy) {
            enemy->UpdateWithAI(deltaTime, platforms, playerX, playerY, PLAYER_SIZE);
            
            // MONSTER OFFENSIVE: If enemy swings jaws, inflict real mask damage frame updates
            if (enemy->GetIsMonsterAttacking() && (rand() % 100 < 5) && currentState != PlayerState::DODGING) {
                float dist = std::abs(enemy->GetX() - playerX);
                if (dist < 80.0f && std::abs(enemy->GetY() - playerY) < 50.0f) {
                    playerHealth--;
                    std::cout << "SLASHED BY BUG! Remaining Masks: " << playerHealth << std::endl;
                    playerX = (enemy->GetDirection() == 1) ? playerX + 80.0f : playerX - 80.0f;
                    velocityY = -250.0f;
                }
            }
        } else {
            gameObjects[i]->Update(deltaTime);
        }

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
                        if (isShrineActivated) {
                            LoadRoom(2); playerX = 900.0f; playerY = 500.0f;
                        } else {
                            isPrisonDoorBroken = false; prisonDoorHP = 3; LoadRoom(0); playerX = 150.0f; playerY = 400.0f;
                        }
                        playerHealth = 5; soulEnergy = 0.0f;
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
Uint32 lastTicks = SDL_GetTicks();
const Uint32 TARGET_FPS_MS = 16;
while (isRunning) {
Uint32 startTicks = SDL_GetTicks();
double elapsedSeconds = (double)(startTicks - lastTicks) / 1000.0;
lastTicks = startTicks;
ProcessInput();
Update(elapsedSeconds);
Render();
Uint32 frameTicks = SDL_GetTicks() - startTicks;
if (frameTicks < TARGET_FPS_MS) {
SDL_Delay(TARGET_FPS_MS - frameTicks);
}
}
Clean();
}
void Engine::Stop() { isRunning = false; }
