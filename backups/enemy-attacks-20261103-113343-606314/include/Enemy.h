#ifndef ENEMY_H
#define ENEMY_H

#include "GameObject.h"
#include <vector>
#include <cmath>

class Enemy : public GameObject {
private:
    float speed;
    float startX, endX;
    int direction;

    // Physics
    float velocityY;
    bool isGrounded;
    static constexpr float GRAVITY = 1200.0f;
    static constexpr float MAX_FALL_SPEED = 900.0f;

    // Combat AI
    bool isAggroed;
    float attackCooldownTimer;
    bool isMonsterAttacking;
    float monsterAttackAnimTimer;

    void ApplyGravity(double deltaTime,
                      const std::vector<SDL_Rect>& platforms) {
        float previousY = y;

        if (!isGrounded) {
            velocityY += GRAVITY * (float)deltaTime;
            if (velocityY > MAX_FALL_SPEED) {
                velocityY = MAX_FALL_SPEED;
            }

            y += velocityY * (float)deltaTime;
        }

        isGrounded = false;

        if (velocityY >= 0.0f) {
            for (const SDL_Rect& platform : platforms) {
                bool horizontalOverlap =
                    x + width > platform.x &&
                    x < platform.x + platform.w;

                bool crossedPlatformTop =
                    previousY + height <= platform.y &&
                    y + height >= platform.y;

                if (horizontalOverlap && crossedPlatformTop) {
                    y = (float)(platform.y - height);
                    velocityY = 0.0f;
                    isGrounded = true;
                    break;
                }
            }
        }
    }

public:
    Enemy(float startX, float startY, int w, int h,
          SDL_Color col, float travelRange)
        : GameObject(startX, startY, w, h, col),
          speed(100.0f),
          startX(startX),
          endX(startX + travelRange),
          direction(travelRange > 0 ? 1 : -1),
          velocityY(0.0f),
          isGrounded(false),
          isAggroed(false),
          attackCooldownTimer(0.0f),
          isMonsterAttacking(false),
          monsterAttackAnimTimer(0.0f) {

        if (this->startX > this->endX) {
            float temp = this->startX;
            this->startX = this->endX;
            this->endX = temp;
        }

        health = 3;
    }

    void UpdateWithAI(double deltaTime,
                      const std::vector<SDL_Rect>& platforms,
                      float playerX, float playerY,
                      int playerWidth) {

        float dt = (float)deltaTime;

        // Always apply physics, even during attacks.
        ApplyGravity(deltaTime, platforms);

        if (attackCooldownTimer > 0.0f) {
            attackCooldownTimer -= dt;
        }

        float distanceX = playerX - x;
        float distanceY = std::abs(playerY - y);

        bool playerInSight =
            (direction == 1 && distanceX > 0 && distanceX < 350.0f) ||
            (direction == -1 && distanceX < 0 && distanceX > -350.0f);

        if (playerInSight && distanceY < 80.0f) {
            isAggroed = true;
        }

        if (isMonsterAttacking) {
            monsterAttackAnimTimer -= dt;

            if (monsterAttackAnimTimer <= 0.0f) {
                isMonsterAttacking = false;
            }

            return;
        }

        if (isAggroed) {
            direction = (distanceX > 0) ? 1 : -1;
            x += direction * (speed * 1.8f) * dt;

            if (std::abs(distanceX) < 75.0f &&
                distanceY < 50.0f &&
                attackCooldownTimer <= 0.0f) {

                isMonsterAttacking = true;
                monsterAttackAnimTimer = 0.2f;
                attackCooldownTimer = 1.5f;
            }

            if (std::abs(distanceX) > 550.0f) {
                isAggroed = false;
            }
        }
        else {
            x += direction * speed * dt;

            if (x < startX) {
                x = startX;
                direction = 1;
            }

            if (x > endX) {
                x = endX;
                direction = -1;
            }
        }
    }

    virtual void Update(double deltaTime) override {}

    bool GetIsAggroed() const { return isAggroed; }
    int GetDirection() const { return direction; }
    bool GetIsMonsterAttacking() const { return isMonsterAttacking; }
    int GetCurrentHP() const { return health; }
};

#endif
