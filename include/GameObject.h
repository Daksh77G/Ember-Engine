#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include <SDL2/SDL.h>

class GameObject {
protected:
    float x, y;
    int width, height;
    SDL_Color color;

public:
    GameObject(float startX, float startY, int w, int h, SDL_Color col)
        : x(startX), y(startY), width(w), height(h), color(col) {}

    virtual ~GameObject() = default;

    virtual void Update(double deltaTime) = 0; // Pure virtual: kids must implement movement
    
    virtual void Render(SDL_Renderer* renderer) {
        SDL_Rect rect = { static_cast<int>(x), static_cast<int>(y), width, height };
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(renderer, &rect);
    }

    // Getters for future collision detection handling
    float GetX() const { return x; }
    float GetY() const { return y; }
    int GetWidth() const { return width; }
    int GetHeight() const { return height; }
};

#endif // GAMEOBJECT_H
