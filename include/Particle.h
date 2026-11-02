#ifndef PARTICLE_H
#define PARTICLE_H

#include <SDL2/SDL.h>

struct Particle {
    float x, y;
    float vx, vy; // Velocity vectors
    float lifetime; // Total lifespan in seconds
    float maxLifetime;
    SDL_Color color;
    bool isDead;

    Particle(float startX, float startY, float velocityX, float velocityY, float life, SDL_Color col)
        : x(startX), y(startY), vx(velocityX), vy(velocityY), lifetime(life), maxLifetime(life), color(col), isDead(false) {}

    void Update(double deltaTime) {
        x += vx * deltaTime;
        y += vy * deltaTime;
        lifetime -= deltaTime;
        if (lifetime <= 0) {
            isDead = true;
        }
    }

    void Render(SDL_Renderer* renderer) {
        if (isDead) return;
        
        // Calculate transparency/alpha based on remaining lifetime percentage
        float lifeRatio = lifetime / maxLifetime;
        Uint8 alpha = static_cast<Uint8>(255 * lifeRatio);

        // Render as a tiny 6x6 pixel block
        SDL_Rect rect = { static_cast<int>(x), static_cast<int>(y), 6, 6 };
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, alpha);
        
        // Ensure alpha blending is active for nice transparency fades
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_RenderFillRect(renderer, &rect);
    }
};

#endif // PARTICLE_H
