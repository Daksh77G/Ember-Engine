#ifndef LIGHTING_SYSTEM_H
#define LIGHTING_SYSTEM_H
#include <SDL2/SDL.h>
#include <vector>

struct WorldLight {
    float x, y, radius, strength;
    SDL_Color color;
    bool shadows = false;
    float haloRadius = 0.0f;
    unsigned char haloAlpha = 0;
};

class LightingSystem {
private:
    SDL_Texture* map = nullptr;
    SDL_Texture* soft = nullptr;
    std::vector<unsigned char> pixels;
    std::vector<float> energy;
    std::vector<float> visibilityScratch;
    int width = 320, height = 150, quality = 1;
    bool enabled = true, available = false, dirty = true;
    float lastBuild = -1000.0f, mapOrigin = 0.0f;
    bool CreateMap(SDL_Renderer* renderer);
    void Rebuild(float cameraX, float time, SDL_Color ambient,
                 const std::vector<WorldLight>& lights,
                 const std::vector<SDL_Rect>& occluders);
public:
    LightingSystem() = default;
    ~LightingSystem();
    LightingSystem(const LightingSystem&) = delete;
    LightingSystem& operator=(const LightingSystem&) = delete;
    bool Initialize(SDL_Renderer* renderer);
    void Free();
    void Invalidate() { dirty = true; }
    void Toggle() { enabled = !enabled; dirty = true; }
    bool Enabled() const { return enabled; }
    bool Available() const { return available; }
    int CycleQuality(SDL_Renderer* renderer);
    void Composite(SDL_Renderer* renderer, float cameraX, float time,
                   SDL_Color ambient, const std::vector<WorldLight>& lights,
                   const std::vector<SDL_Rect>& occluders);
    void Emissions(SDL_Renderer* renderer, float cameraX,
                   const std::vector<WorldLight>& lights);
    void ContactShadow(SDL_Renderer* renderer, const SDL_Rect& bounds,
                       unsigned char alpha);
    static bool SegmentBlocked(float ax, float ay, float bx, float by,
                               const SDL_Rect& rect);
};
#endif



