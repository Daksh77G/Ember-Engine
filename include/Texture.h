#ifndef TEXTURE_H
#define TEXTURE_H

#include <SDL2/SDL.h>
#include <string>

class Texture {
private:
    SDL_Texture* texture;
    int width;
    int height;

public:
    Texture();
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    bool Load(SDL_Renderer* renderer, const std::string& path);

    void Render(SDL_Renderer* renderer,
                const SDL_Rect& destination,
                const SDL_Rect* source = nullptr, bool flipHorizontal = false) const;

    void Free();

    bool IsLoaded() const;
    int GetWidth() const;
    int GetHeight() const;
};

#endif
