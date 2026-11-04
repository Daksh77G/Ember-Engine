#ifndef TEXTURE_H
#define TEXTURE_H

#include <SDL2/SDL.h>
#include <string>
#include <vector>

class Texture {
private:
    SDL_Texture* texture;
    int width;
    int height;
    std::vector<unsigned char> alphaMask;

public:
    Texture();
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    bool Load(SDL_Renderer* renderer, const std::string& path,bool nearest=false);

    void Render(SDL_Renderer* renderer,
                const SDL_Rect& destination,
                const SDL_Rect* source = nullptr, bool flipHorizontal = false) const;

    void RenderEffect(SDL_Renderer* renderer, const SDL_Rect& destination,
                      const SDL_Rect* source, bool flipHorizontal,
                      SDL_Color tint, bool additive = false) const;
    void Free();

    bool IsLoaded() const;
    int GetWidth() const;
    int GetHeight() const;
    SDL_Rect GetVisibleBounds(const SDL_Rect& region, unsigned char threshold = 24) const;
};

#endif








