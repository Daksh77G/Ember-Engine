#include "Texture.h"

#include <png.h>
#include <vector>
#include <algorithm>

Texture::Texture()
    : texture(nullptr), width(0), height(0) {}

Texture::~Texture() {
    Free();
}

bool Texture::Load(SDL_Renderer* renderer, const std::string& path,bool nearest) {
    Free();

    if (!renderer) {
        return false;
    }

    png_image image{};
    image.version = PNG_IMAGE_VERSION;

    if (!png_image_begin_read_from_file(&image, path.c_str())) {
        return false;
    }

    image.format = PNG_FORMAT_RGBA;

    std::vector<png_byte> pixels(PNG_IMAGE_SIZE(image));

    if (!png_image_finish_read(
            &image,
            nullptr,
            pixels.data(),
            0,
            nullptr)) {

        png_image_free(&image);
        return false;
    }

    int imageWidth = static_cast<int>(image.width);
    int imageHeight = static_cast<int>(image.height);

    png_image_free(&image);

    SDL_Texture* loadedTexture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STATIC,
        imageWidth,
        imageHeight
    );

    if (!loadedTexture) {
        return false;
    }

    if (SDL_UpdateTexture(
            loadedTexture,
            nullptr,
            pixels.data(),
            imageWidth * 4) != 0) {

        SDL_DestroyTexture(loadedTexture);
        return false;
    }

    SDL_SetTextureBlendMode(loadedTexture, SDL_BLENDMODE_BLEND);
#if SDL_VERSION_ATLEAST(2,0,12)
    if(nearest)SDL_SetTextureScaleMode(loadedTexture,SDL_ScaleModeNearest);
#endif

    alphaMask.resize(static_cast<size_t>(imageWidth) * imageHeight);
    for (size_t i = 0; i < alphaMask.size(); ++i) alphaMask[i] = pixels[i * 4 + 3];
    texture = loadedTexture;
    width = imageWidth;
    height = imageHeight;

    return true;
}

void Texture::Render(
    SDL_Renderer* renderer,
    const SDL_Rect& destination,
    const SDL_Rect* source, bool flipHorizontal) const {

    if (!texture || !renderer) {
        return;
    }

    SDL_RenderCopyEx(
        renderer, texture, source, &destination, 0.0, nullptr,
        flipHorizontal ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE
    );
}

void Texture::Free() {
    if (texture) {
        SDL_DestroyTexture(texture);
        texture = nullptr;
    }

    width = 0;
    height = 0;
    alphaMask.clear();
}

bool Texture::IsLoaded() const {
    return texture != nullptr;
}

int Texture::GetWidth() const {
    return width;
}

int Texture::GetHeight() const {
    return height;
}




SDL_Rect Texture::GetVisibleBounds(const SDL_Rect& region, unsigned char threshold) const {
    if (alphaMask.empty()) return region;
    const int left = std::max(0, region.x), top = std::max(0, region.y);
    const int right = std::min(width, region.x + region.w);
    const int bottom = std::min(height, region.y + region.h);
    int x0 = right, y0 = bottom, x1 = left - 1, y1 = top - 1;
    for (int y = top; y < bottom; ++y) {
        for (int x = left; x < right; ++x) {
            if (alphaMask[static_cast<size_t>(y) * width + x] >= threshold) {
                x0 = std::min(x0, x); y0 = std::min(y0, y);
                x1 = std::max(x1, x); y1 = std::max(y1, y);
            }
        }
    }
    if (x1 < x0 || y1 < y0) return region;
    return {x0, y0, x1 - x0 + 1, y1 - y0 + 1};
}




void Texture::RenderEffect(SDL_Renderer* renderer,const SDL_Rect& destination,
                          const SDL_Rect* source,bool flipHorizontal,
                          SDL_Color tint,bool additive) const {
    if(!texture || !renderer) return;
    SDL_SetTextureColorMod(texture,tint.r,tint.g,tint.b);
    SDL_SetTextureAlphaMod(texture,tint.a);
    SDL_SetTextureBlendMode(texture,additive?SDL_BLENDMODE_ADD:SDL_BLENDMODE_BLEND);
    Render(renderer,destination,source,flipHorizontal);
    SDL_SetTextureColorMod(texture,255,255,255);
    SDL_SetTextureAlphaMod(texture,255);
    SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);
}


