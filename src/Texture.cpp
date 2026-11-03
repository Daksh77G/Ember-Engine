#include "Texture.h"

#include <png.h>
#include <vector>

Texture::Texture()
    : texture(nullptr), width(0), height(0) {}

Texture::~Texture() {
    Free();
}

bool Texture::Load(SDL_Renderer* renderer, const std::string& path) {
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
