#ifndef ENEMY_H
#define ENEMY_H

#include "GameObject.h"

class Enemy : public GameObject {
private:
    float speedX;
    const int BOUND_WIDTH = 1280;

public:
    Enemy(float startX, float startY, int w, int h, SDL_Color col, float speed)
        : GameObject(startX, startY, w, h, col), speedX(speed) {}

    void Update(double deltaTime) override {
        // Move horizontally automatically
        x += speedX * deltaTime;

        // Bounce off the 1280 logical widescreen edges
        if (x < 0) {
            x = 0;
            speedX = -speedX; // Reverse direction
        }
        if (x > BOUND_WIDTH - width) {
            x = BOUND_WIDTH - width;
            speedX = -speedX;
        }
    }
};

#endif // ENEMY_H
