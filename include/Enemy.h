#ifndef ENEMY_H
#define ENEMY_H

#include "GameObject.h"
#include <vector>

class Enemy : public GameObject {
private:
    float speedX;
    float velocityY;
    bool isGrounded;
    const float GRAVITY = 1800.0f;

public:
    Enemy(float startX, float startY, int w, int h, SDL_Color col, float speed)
        : GameObject(startX, startY, w, h, col), speedX(speed), velocityY(0.0f), isGrounded(false) {}

    // Upgraded update routine that accepts the platform geometry array
    void UpdateWithPhysics(double deltaTime, const std::vector<SDL_Rect>& platforms) {
        float previousY = y;

        // 1. Horizontal Patrolling Movement
        x += speedX * deltaTime;

        // 2. Vertical Gravity Force Calculation
        velocityY += GRAVITY * deltaTime;
        y += velocityY * deltaTime;

        // 3. Platform Collision Resolution Loop
        bool steppedOnPlatform = false;
        for (size_t i = 0; i < platforms.size(); ++i) {
            SDL_Rect plat = platforms[i];
            if (velocityY >= 0.0f) {
                if (GameObject::CheckCollision(x, y, width, height, (float)plat.x, (float)plat.y, plat.w, plat.h)) {
                    // Turn on landing interlocks if falling onto the top of a ledge
                    if (previousY + height <= plat.y + 12) {
                        y = (float)(plat.y - height);
                        velocityY = 0.0f;
                        steppedOnPlatform = true;

                        // OPTIONAL METROIDVANIA PATROL INTELLIGENCE:
                        // If the enemy reaches the physical edge of a platform, make them turn around!
                        if (x < plat.x) { x = (float)plat.x; speedX = -speedX; }
                        if (x > plat.x + plat.w - width) { x = (float)(plat.x + plat.w - width); speedX = -speedX; }
                    }
                }
            }
        }
        isGrounded = steppedOnPlatform;
    }

    // Keep the base class override intact
    void Update(double deltaTime) override {
        // Base fallback (Handled dynamically by UpdateWithPhysics loop instead)
    }
};

#endif // ENEMY_H
