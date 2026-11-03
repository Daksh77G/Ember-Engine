#include "Engine.h"
#include "Collision.h"
#include "Enemy.h"
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <cmath>

void Engine::Update(double deltaTime) {
    float previousY = player.y;

    player.UpdateAnimation(deltaTime);

    shrineGlowTimer += deltaTime * 3.0f;

    if (areaTitleCardTimer > 0.0f) {
        areaTitleCardTimer -= (float)deltaTime;
    }

    player.UpdateMovement(deltaTime);

    if (player.currentState == PlayerState::ATTACKING) {
        player.UpdateAttack(deltaTime);

        particles.push_back(Particle(
            (float)(player.attackHitbox.x + rand()%70),
            (float)(player.attackHitbox.y + rand()%48),
            (float)(player.facingDirection * 150),
            (float)(rand()%40-20),
            0.15f,
            {255,255,255,200}
        ));

        if (!isPrisonDoorBroken && currentRoom == 0 && !hasHitDoorThisSwing) {
            if (Collision::Check(
                (float)player.attackHitbox.x,
                (float)player.attackHitbox.y,
                player.attackHitbox.w,
                player.attackHitbox.h,
                (float)prisonDoorRect.x,
                (float)prisonDoorRect.y,
                prisonDoorRect.w,
                prisonDoorRect.h
            )) {
                prisonDoorHP--;
                hasHitDoorThisSwing = true;

                std::cout << "CLANG! Prison bar HP: " << prisonDoorHP << std::endl;

                for (int p = 0; p < 8; ++p) {
                    particles.push_back(Particle(
                        (float)prisonDoorRect.x + 10,
                        (float)prisonDoorRect.y + 80,
                        (float)(rand()%160-80),
                        (float)(rand()%160-80),
                        0.2f,
                        {230,126,34,255}
                    ));
                }

                if (prisonDoorHP <= 0) {
                    isPrisonDoorBroken = true;
                    currentRoom = -1;
                    LoadRoom(0);
                }
            }
        }

        player.FinishAttack();
    }
    else if (player.currentState == PlayerState::HEALING) {
        float radiusX = (float)(rand() % 60 - 30) * 2.0f;
        float radiusY = (float)(rand() % 60 - 30) * 2.0f;

        particles.push_back(Particle(
            player.x + 32 + radiusX,
            player.y + 32 + radiusY,
            -radiusX * 4.0f,
            -radiusY * 4.0f,
            0.25f,
            {255,255,255,250}
        ));

        if (player.UpdateHealing(deltaTime)) {
            for (int p = 0; p < 20; ++p) {
                particles.push_back(Particle(
                    player.x + 32,
                    player.y + 32,
                    (float)(rand()%300-150),
                    (float)(rand()%300-150),
                    0.3f,
                    {255,255,255,255}
                ));
            }
        }
    }

    int currentLevelMaxX = (currentRoom == 0) ? 1280 : ((currentRoom == 1) ? 2400 : 1800);

    if (!isPrisonDoorBroken && currentRoom == 0) {
        if (player.x + Player::SIZE > prisonDoorRect.x && player.x < prisonDoorRect.x + prisonDoorRect.w) {
            player.x = (float)(prisonDoorRect.x - Player::SIZE); 
        }
    }

    if (player.x < 0) player.x = 0;
    if (player.x > currentLevelMaxX - Player::SIZE) player.x = (float)(currentLevelMaxX - Player::SIZE);

    bool steppedOnPlatform = false;
    for (size_t pIndex = 0; pIndex < room.platforms.size(); ++pIndex) {
        SDL_Rect plat = room.platforms[pIndex];
        if (player.velocityY >= 0.0f) {
            if (Collision::Check(player.x, player.y, Player::SIZE, Player::SIZE, (float)(plat.x), (float)(plat.y), plat.w, plat.h)) {
                if (previousY + Player::SIZE <= plat.y + 12) {
                    player.y = (float)(plat.y - Player::SIZE);
                    player.velocityY = 0.0f;
                    steppedOnPlatform = true;
                }
            }
        }
    }
    player.isGrounded = steppedOnPlatform;

    camera.Follow(player.x, Player::SIZE, windowWidth);

    if (currentRoom == 2) {
        if (Collision::Check(player.x, player.y, Player::SIZE, Player::SIZE,
                                        (float)shrineHitbox.x, (float)shrineHitbox.y, shrineHitbox.w, shrineHitbox.h)) {
            if (!isShrineActivated) {
                isShrineActivated = true;
                player.health = Player::MAX_HEALTH; 
                std::cout << "CHECKPOINT RESTORED: Saved at Ember Altar!" << std::endl;
                
                for (int p = 0; p < 25; ++p) {
                    particles.push_back(Particle((float)shrineHitbox.x + 20, (float)shrineHitbox.y + 50, (float)(rand()%120-60), (float)(-150 - rand()%100), 0.6f, {241, 196, 15, 255}));
                }
            }
        } else {
            if (player.x < shrineHitbox.x - 200) isShrineActivated = false;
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
        if (Collision::Check(player.x, player.y, Player::SIZE, Player::SIZE, (float)(door.hitbox.x), (float)(door.hitbox.y), door.hitbox.w, door.hitbox.h)) {
            LoadRoom(door.targetRoom);
            player.x = door.spawnPlayerX;
            player.y = door.spawnPlayerY;
            player.velocityY = 0.0f;
            break; 
        }
    }

    enemyManager.UpdateAI(
    deltaTime, room.platforms, player.x, player.y, Player::SIZE
);

auto& enemies = enemyManager.GetEnemies();

for (size_t i = 0; i < enemies.size(); ) {
    Enemy* enemy = enemies[i].get();

    if (enemy->GetIsMonsterAttacking() &&
        (rand() % 100 < 5) &&
        player.currentState != PlayerState::DODGING) {

        float dist = std::abs(enemy->GetX() - player.x);

        if (dist < 80.0f && std::abs(enemy->GetY() - player.y) < 50.0f) {
            player.health--;
            std::cout << "SLASHED BY BUG! Remaining Masks: "
                      << player.health << std::endl;

            player.x = (enemy->GetDirection() == 1)
                ? player.x + 80.0f
                : player.x - 80.0f;

            player.velocityY = -250.0f;
        }
    }

    if (player.isAttackActive &&
        Collision::Check(
            (float)player.attackHitbox.x,
            (float)player.attackHitbox.y,
            player.attackHitbox.w,
            player.attackHitbox.h,
            enemy->GetX(),
            enemy->GetY(),
            enemy->GetWidth(),
            enemy->GetHeight())) {

        player.soulEnergy = std::min(
            Player::MAX_SOUL, player.soulEnergy + 34.0f
        );

        int remainingEnemyHP = enemy->Damage(1);

        if (remainingEnemyHP <= 0) {
            for (int p = 0; p < 15; ++p) {
                particles.push_back(Particle(
                    enemy->GetX() + 30,
                    enemy->GetY() + 30,
                    (float)(rand() % 400 - 200),
                    (float)(rand() % 400 - 200),
                    0.3f,
                    {255, 255, 255, 255}
                ));
            }

            enemies.erase(enemies.begin() + i);
        }
        else {
            float knockDir = (float)player.facingDirection;
            enemy->SetX(enemy->GetX() + knockDir * 45.0f);

            for (int p = 0; p < 5; ++p) {
                particles.push_back(Particle(
                    enemy->GetX() + 25,
                    enemy->GetY() + 25,
                    knockDir * 200.0f,
                    (float)(rand() % 100 - 50),
                    0.15f,
                    {240, 240, 245, 220}
                ));
            }

            ++i;
        }
    }
    else {
        if (player.currentState != PlayerState::DODGING) {
            if (Collision::Check(
                player.x, player.y,
                Player::SIZE, Player::SIZE,
                enemy->GetX(), enemy->GetY(),
                enemy->GetWidth(), enemy->GetHeight())) {

                player.health--;

                for (int p = 0; p < 10; ++p) {
                    particles.push_back(Particle(
                        player.x + 32,
                        player.y + 32,
                        (float)(rand() % 200 - 100),
                        (float)(rand() % 200 - 100),
                        0.25f,
                        {16, 16, 20, 255}
                    ));
                }

                if (player.health <= 0) {
                    if (isShrineActivated) {
                        LoadRoom(2);
                        player.x = 900.0f;
                        player.y = 500.0f;
                    }
                    else {
                        isPrisonDoorBroken = false;
                        prisonDoorHP = 3;
                        LoadRoom(0);
                        player.x = 150.0f;
                        player.y = 400.0f;
                    }

                    player.health = 5;
                    player.soulEnergy = 0.0f;
                }
                else {
                    player.x = (player.facingDirection == 1)
                        ? player.x - 120.0f
                        : player.x + 120.0f;
                }

                player.velocityY = -300.0f;
                player.stamina = Player::MAX_STAMINA;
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
    stoneTilesTexture.Free();
    playerIdleTexture.Free();
    for (auto& texture : playerWalkTextures) texture.Free();
std::cout << "Ember Engine cleaning up..." << std::endl;
enemyManager.Clear();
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
