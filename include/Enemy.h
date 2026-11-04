#ifndef ENEMY_H
#define ENEMY_H
#include "GameObject.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include "Terrain.h"

enum class EnemyAttackPhase { READY, WINDUP, ACTIVE, RECOVERY };

class Enemy : public GameObject {
private:
    float speed = 100.0f;
    float startX, endX;
    int direction;
    float velocityY = 0.0f;
    bool isGrounded = false;
    bool isAggroed = false;
    EnemyAttackPhase attackPhase = EnemyAttackPhase::READY;
    float phaseTimer = 0.0f;
    bool attackHitPlayer = false;
    float hitFlashTimer = 0.0f;

    static constexpr float GRAVITY = 1200.0f;
    static constexpr float MAX_FALL_SPEED = 900.0f;
    static constexpr float WINDUP_TIME = 0.45f;
    static constexpr float ACTIVE_TIME = 0.16f;
    static constexpr float RECOVERY_TIME = 0.70f;

    void ApplyGravity(double deltaTime, const std::vector<SDL_Rect>& platforms) {
        const float previousBottom = y + height;
        velocityY = std::min(MAX_FALL_SPEED,
            velocityY + GRAVITY * static_cast<float>(deltaTime));
        y += velocityY * static_cast<float>(deltaTime);
        isGrounded = false;
        float landingTop = y + height;
        for (const SDL_Rect& platform : platforms) {
            if (velocityY >= 0.0f && x + width > platform.x &&
                x < platform.x + platform.w &&
                previousBottom <= platform.y + 0.1f &&
                y + height >= platform.y && platform.y <= landingTop) {
                landingTop = static_cast<float>(platform.y);
                isGrounded = true;
            }
        }
        if (isGrounded) {
            y = landingTop - height;
            velocityY = 0.0f;
        }
    }

    bool HasGroundAhead(float nextX, const std::vector<SDL_Rect>& platforms,
                        const std::vector<TerrainSegment>& terrain) const {
        const float probeX = direction == 1 ? nextX + width + 4.0f : nextX - 4.0f;
        const float feet = y + height;
        float top=0;
        if (TerrainSurfaceAt(terrain,probeX,top) &&
            TerrainContinuousBetween(terrain,x+width/2.0f,probeX) &&
            std::abs(top-feet)<=std::abs(probeX-(x+width/2.0f))+4.0f) return true;
        for (const SDL_Rect& platform : platforms) {
            if (probeX >= platform.x && probeX <= platform.x + platform.w &&
                platform.y >= feet - 2.0f && platform.y <= feet + 24.0f) return true;
        }
        return false;
    }

public:
    Enemy(float initialX, float initialY, int w, int h,
          SDL_Color col, float travelRange)
        : GameObject(initialX, initialY, w, h, col),
          startX(std::min(initialX, initialX + travelRange)),
          endX(std::max(initialX, initialX + travelRange)),
          direction(travelRange >= 0.0f ? 1 : -1) {
        health = 3;
    }

    void UpdateWithAI(double deltaTime,
                      const std::vector<SDL_Rect>& platforms,
                      float playerX, float playerY, int playerWidth,
                      const std::vector<TerrainSegment>& terrain = {}) {
        const float dt = static_cast<float>(deltaTime);
        hitFlashTimer = std::max(0.0f, hitFlashTimer - dt);
        const float oldX=x,oldY=y;
        const bool oldGrounded=isGrounded;
        ApplyGravity(deltaTime, platforms);
        ResolveTerrainFeet(terrain,x,y,velocityY,isGrounded,width,height,oldX,oldY,oldGrounded);
        const float beforeMoveX=x,beforeMoveY=y;
        const bool beforeMoveGrounded=isGrounded;

        // Facing and movement stay locked during a committed attack.
        if (attackPhase != EnemyAttackPhase::READY) {
            phaseTimer -= dt;
            if (phaseTimer <= 0.0f) {
                if (attackPhase == EnemyAttackPhase::WINDUP) {
                    attackPhase = EnemyAttackPhase::ACTIVE;
                    phaseTimer = ACTIVE_TIME;
                } else if (attackPhase == EnemyAttackPhase::ACTIVE) {
                    attackPhase = EnemyAttackPhase::RECOVERY;
                    phaseTimer = RECOVERY_TIME;
                } else {
                    attackPhase = EnemyAttackPhase::READY;
                    phaseTimer = 0.0f;
                }
            }
            return;
        }

        const float distanceX = playerX + playerWidth / 2.0f -
                                (x + width / 2.0f);
        const float distanceY = std::abs(playerY - y);
        const bool seesPlayer =
            distanceY < 85.0f && std::abs(distanceX) < 350.0f &&
            ((direction == 1 && distanceX >= 0.0f) ||
             (direction == -1 && distanceX <= 0.0f));
        if (seesPlayer) isAggroed = true;
        if (std::abs(distanceX) > 550.0f) isAggroed = false;

        if (isAggroed) {
            direction = distanceX >= 0.0f ? 1 : -1;
            if (std::abs(distanceX) <= 110.0f && distanceY < 65.0f &&
                isGrounded) {
                attackPhase = EnemyAttackPhase::WINDUP;
                phaseTimer = WINDUP_TIME;
                attackHitPlayer = false;
                return;
            }
            const float nextX = x + direction * speed * 1.8f * dt;
            if (!isGrounded || HasGroundAhead(nextX, platforms, terrain)) x = nextX;
        } else {
            const float nextX = x + direction * speed * dt;
            if (!isGrounded || HasGroundAhead(nextX, platforms, terrain)) x = nextX;
            else direction = -direction;
            if (x < startX) { x = startX; direction = 1; }
            if (x > endX) { x = endX; direction = -1; }
        }
        ResolveTerrainFeet(terrain,x,y,velocityY,isGrounded,width,height,
            beforeMoveX,beforeMoveY,beforeMoveGrounded);
    }

    void Update(double) override {}
    bool GetIsAggroed() const { return isAggroed; }
    int GetDirection() const { return direction; }
    int GetCurrentHP() const { return health; }
    EnemyAttackPhase GetAttackPhase() const { return attackPhase; }
    float GetAttackProgress() const {
        float duration = 1.0f;
        if (attackPhase == EnemyAttackPhase::WINDUP) duration = WINDUP_TIME;
        else if (attackPhase == EnemyAttackPhase::ACTIVE) duration = ACTIVE_TIME;
        else if (attackPhase == EnemyAttackPhase::RECOVERY) duration = RECOVERY_TIME;
        else return 0.0f;
        return std::clamp(1.0f - phaseTimer / duration, 0.0f, 1.0f);
    }
    bool GetIsMonsterAttacking() const {
        return attackPhase == EnemyAttackPhase::ACTIVE;
    }
    SDL_Rect GetAttackHitbox() const {
        const int reach = 70;
        const int overlap = 10;
        const int attackX = direction == 1
            ? static_cast<int>(x) + width - overlap
            : static_cast<int>(x) - reach + overlap;
        return {attackX, static_cast<int>(y) + 8, reach,
                std::max(12, height - 12)};
    }
    bool CanHitPlayer() const {
        return attackPhase == EnemyAttackPhase::ACTIVE && !attackHitPlayer;
    }
    void MarkAttackHit() { attackHitPlayer = true; }
    void RegisterHitFeedback() { hitFlashTimer = 0.10f; }
    float GetHitFlashTimer() const { return hitFlashTimer; }
};
#endif









