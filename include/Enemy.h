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
    
    // NEW COMBAT AI STATE MACHINE
    bool isAggroed;
    float attackCooldownTimer;
    bool isMonsterAttacking;
    float monsterAttackAnimTimer;

public:
    Enemy(float startX, float startY, int w, int h, SDL_Color col, float travelRange)
        : GameObject(startX, startY, w, h, col), speed(100.0f), startX(startX), 
          endX(startX + travelRange), direction(travelRange > 0 ? 1 : -1),
          isAggroed(false), attackCooldownTimer(0.0f), isMonsterAttacking(false), monsterAttackAnimTimer(0.0f) {
        if (this->startX > this->endX) {
            float temp = this->startX;
            this->startX = this->endX;
            this->endX = temp;
        }
        health = 3; // Enforce 3 HP max pool
    }

    // AI logic and custom chase parameters
    void UpdateWithAI(double deltaTime, const std::vector<SDL_Rect>& platforms, float playerX, float playerY, int playerWidth) {
        if (attackCooldownTimer > 0.0f) attackCooldownTimer -= (float)deltaTime;
        
        // 1. DYNAMIC FOV SENSING: Compute horizontal gap between enemy mask and player torso
        float distanceX = playerX - x;
        float distanceY = std::abs(playerY - y);
        
        // Senses players standing up to 350px away facing their active pacing line
        bool playerInSight = (direction == 1 && distanceX > 0 && distanceX < 350.0f) ||
                             (direction == -1 && distanceX < 0 && distanceX > -350.0f);
        
        if (playerInSight && distanceY < 80.0f) {
            isAggroed = true;
        }

        // 2. STATE MACHINE ROUTER PASS
        if (isMonsterAttacking) {
            monsterAttackAnimTimer -= (float)deltaTime;
            if (monsterAttackAnimTimer <= 0.0f) {
                isMonsterAttacking = false;
            }
            return; // Halt translation movement while swinging mandibles
        }

        if (isAggroed) {
            // Chase Player Mode: Accelerate speed parameters toward targets
            direction = (distanceX > 0) ? 1 : -1;
            x += direction * (speed * 1.8f) * (float)deltaTime;

            // Trigger close-range weapon slash bounds
            if (std::abs(distanceX) < 75.0f && distanceY < 50.0f && attackCooldownTimer <= 0.0f) {
                isMonsterAttacking = true;
                monsterAttackAnimTimer = 0.2f; // Mandible swing window duration
                attackCooldownTimer = 1.5f;     // Recovery padding cooldown loop
            }

            // De-aggro if the player flees exceptionally far away
            if (std::abs(distanceX) > 550.0f) isAggroed = false;
        } 
        else {
            // Passive Patrol Route Mode
            x += direction * speed * (float)deltaTime;
            if (x < startX) { x = startX; direction = 1; }
            if (x > endX) { x = endX; direction = -1; }
        }
    }

    // Abstract base updates fallback forwarder pass
    virtual void Update(double deltaTime) override {}

    // Public encapsulation access indicators for the layout rendering pipeline
    bool GetIsAggroed() const { return isAggroed; }
    int GetDirection() const { return direction; }
    bool GetIsMonsterAttacking() const { return isMonsterAttacking; }
    int GetCurrentHP() const { return health; }
};

#endif // ENEMY_H
