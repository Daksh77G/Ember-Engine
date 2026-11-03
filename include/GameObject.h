#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include <SDL2/SDL.h>

class GameObject {
protected:
    float x, y;
    int width, height;
    SDL_Color color;
    int health; // Added base object health pool limits

public:
    GameObject(float startX, float startY, int w, int h, SDL_Color col)
        : x(startX), y(startY), width(w), height(h), color(col), health(3) {} // Default 3 HP

    virtual ~GameObject() = default;

    virtual void Update(double deltaTime) = 0;
    
    virtual void Render(SDL_Renderer* renderer) {
        SDL_Rect rect = { (int)x, (int)y, width, height };
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(renderer, &rect);
    }

    // Damage handler that returns remaining health
    int Damage(int amount) {
        health -= amount;
        return health;
    }

    float GetX() const { return x; }
    void SetX(float newX) { x = newX; }
    float GetY() const { return y; }
    int GetWidth() const { return width; }
    int GetHeight() const { return height; }
};

#endif // GAMEOBJECT_H
