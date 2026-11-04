#include "Engine.h"
#include "Collision.h"
#include "Enemy.h"
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <cmath>

void Engine::Update(double deltaTime) {
    const bool frontendBlocked = UpdateFrontend(deltaTime);
    if (!frontendBlocked && townGateTransitionActive) {
        UpdateTownGateTransition(deltaTime);
        return;
    }
    UpdatePolish(deltaTime, !frontendBlocked && !shrineState.menuOpen && !graveyardSignOpen && !gravekeeperDialogueOpen && !townDialogueOpen && !inventoryOpen && !IsGraveyardIntroActive());
    if (frontendBlocked || graveyardSignOpen || gravekeeperDialogueOpen || townDialogueOpen || inventoryOpen) return;
    if (IsGraveyardIntroActive()) { AdvanceGraveyardIntro(deltaTime); return; }
    // Avoid a large simulation leap after a stalled frame; frontend fades use real time.
    deltaTime = std::clamp(deltaTime, 0.0, 0.05);
    if (progression.rewardNoticeTimer > 0.0f) {
        progression.rewardNoticeTimer -= static_cast<float>(deltaTime);
    }
    if (UpdateShrineRest(deltaTime)) {
        shrineGlowTimer += static_cast<float>(deltaTime) * 3.0f;
        return;
    }

    playerHurtTimer = std::max(0.0f,
        playerHurtTimer - static_cast<float>(deltaTime));
    const float previousX = player.x;
    float previousY = player.y;

    player.UpdateAnimation(deltaTime);

    shrineGlowTimer += deltaTime * 3.0f;

    if (areaTitleCardTimer > 0.0f) {
        areaTitleCardTimer -= (float)deltaTime;
    }

    const float normalMovementSpeed = player.speed;
    if (IsPlayerInCausewayWater()) player.speed *= 0.45f;
    player.UpdateMovement(deltaTime);
    player.speed = normalMovementSpeed;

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
                    SaveGame();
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

    // Solid terrain and one-way ledges are resolved separately.
    if (ResolvePlayerPlatforms(previousX, previousY)) return;
    player.TryBufferedJump();
    UpdateTownResidents(deltaTime);
    UpdateTownEntrance();
    UpdateCausewayWater(deltaTime);
    UpdateGraveyardArena();

    camera.Follow(player.x, Player::SIZE, 1280, room.width);

    // Shrine interaction is handled by UpdateShrineRest().

    for (size_t dIndex = 0; dIndex < doors.size(); ++dIndex) {
        Door door = doors[dIndex];
        if ((currentRoom==6 && door.targetRoom==7) || (currentRoom==7 && door.targetRoom==6)) continue;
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
            if ((currentRoom==6 && door.targetRoom==7) || (currentRoom==7 && door.targetRoom==6)) {
                BeginTownGateTransition(door);
                return;
            }
            LoadRoom(door.targetRoom);
            if (currentRoom != door.targetRoom) return;
            player.x = door.spawnPlayerX;
            player.y = door.spawnPlayerY;
            player.velocityY = 0.0f;
            player.currentState = PlayerState::IDLE;
            player.stateTimer = 0.0f;
            player.isAttackActive = false;
            player.isGrounded = false;
            camera.SnapTo(player.x, Player::SIZE, 1280, room.width);
            return;
            break; 
        }
    }

    enemyManager.UpdateAI(
    deltaTime, room.platforms, player.x, player.y, Player::SIZE, room.terrain
);

if (UpdateGraveboundCombat(deltaTime)) return;

auto& enemies = enemyManager.GetEnemies();

for (size_t i = 0; i < enemies.size(); ) {
    Enemy* enemy = enemies[i].get();

    // A player swing can hit each enemy once. Killing it cancels its strike.
    if (player.isAttackActive && hitEnemiesThisSwing.count(enemy) == 0 &&
        Collision::Check(
            static_cast<float>(player.attackHitbox.x),
            static_cast<float>(player.attackHitbox.y),
            player.attackHitbox.w, player.attackHitbox.h,
            enemy->GetX(), enemy->GetY(), enemy->GetWidth(), enemy->GetHeight())) {
        hitEnemiesThisSwing.insert(enemy);
        player.soulEnergy = std::min(
            Player::MAX_SOUL, player.soulEnergy + 34.0f);
        const int remainingHP = enemy->Damage(1);
        enemy->RegisterHitFeedback();
        for (int p = 0; p < (remainingHP <= 0 ? 15 : 5); ++p) {
            particles.push_back(Particle(
                enemy->GetX() + enemy->GetWidth() / 2.0f,
                enemy->GetY() + enemy->GetHeight() / 2.0f,
                static_cast<float>(player.facingDirection * (80 + rand() % 180)),
                static_cast<float>(rand() % 220 - 130),
                0.25f, {255, 230, 190, 255}));
        }
        if (remainingHP <= 0) {
            AwardAsh(Progression::KILL_REWARD);
            hitEnemiesThisSwing.erase(enemy);
            enemies.erase(enemies.begin() + i);
            continue;
        }
        // Do not slide an already-committed attack into the player.
        if (enemy->GetAttackPhase() == EnemyAttackPhase::READY) {
            enemy->SetX(enemy->GetX() + player.facingDirection * 35.0f);
        }
    }

    // Body overlap is harmless. Only the active attack rectangle deals damage.
    if (enemy->CanHitPlayer() && playerHurtTimer <= 0.0f &&
        player.currentState != PlayerState::DODGING) {
        const SDL_Rect attack = enemy->GetAttackHitbox();
        if (Collision::Check(
                player.x, player.y, Player::SIZE, Player::SIZE,
                static_cast<float>(attack.x), static_cast<float>(attack.y),
                attack.w, attack.h)) {
            enemy->MarkAttackHit();
            --player.health;
            playerHurtTimer = 0.7f;
            NotifyPlayerHit();
            if (player.health <= 0) {
                RespawnAtCheckpoint();
                return;
            }
            player.x = std::clamp(
                player.x + enemy->GetDirection() * 65.0f,
                0.0f, static_cast<float>(room.width - Player::SIZE));
            player.velocityY = -260.0f;
            player.isGrounded = false;
            player.currentState = PlayerState::IDLE;
            player.stateTimer = 0.0f;
            player.healChannelTimer = 0.0f;
            player.isAttackActive = false;
            for (int p = 0; p < 8; ++p) {
                particles.push_back(Particle(
                    player.x + 32.0f, player.y + 32.0f,
                    static_cast<float>(rand() % 220 - 110),
                    static_cast<float>(rand() % 180 - 90),
                    0.2f, {215, 130, 120, 255}));
            }
        }
    }
    ++i;
}

for (size_t i = 0; i < particles.size(); ) {
particles[i].Update(deltaTime);
if (particles[i].isDead) particles.erase(particles.begin() + i);
else ++i;
}
}
void Engine::Clean() {
    lighting.Free();
    architectureTexture.Free();
    platformPiecesTexture.Free();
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














