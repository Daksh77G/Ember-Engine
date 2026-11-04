#include "LightingSystem.h"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
constexpr int MAP_WORLD_WIDTH = 1536;
constexpr int MAP_WORLD_HEIGHT = 720;
constexpr float MARGIN = 128.0f;
bool Inside(float x, float y, const SDL_Rect& r) {
    return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}
}

LightingSystem::~LightingSystem() { Free(); }
void LightingSystem::Free() {
    if (map) SDL_DestroyTexture(map);
    if (soft) SDL_DestroyTexture(soft);
    map = nullptr; soft = nullptr; available = false; dirty = true;
    pixels.clear(); energy.clear();
}

bool LightingSystem::CreateMap(SDL_Renderer* renderer) {
    if (map) SDL_DestroyTexture(map);
    map = nullptr; available = false;
    width = quality == 0 ? 256 : (quality == 1 ? 384 : 512);
    height = quality == 0 ? 120 : (quality == 1 ? 180 : 240);
    map = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!map) return false;
    if (SDL_SetTextureBlendMode(map, SDL_BLENDMODE_MOD) < 0) {
        SDL_DestroyTexture(map); map = nullptr; return false;
    }
#if SDL_VERSION_ATLEAST(2,0,12)
    SDL_SetTextureScaleMode(map, SDL_ScaleModeLinear);
#endif
    pixels.assign(static_cast<size_t>(width) * height * 4, 255);
    energy.resize(static_cast<size_t>(width) * height * 3);
    dirty = true; available = true; lastBuild = -1000.0f;
    return true;
}

bool LightingSystem::Initialize(SDL_Renderer* renderer) {
    Free();
    constexpr int size = 128;
    std::vector<unsigned char> glow(size * size * 4);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float dx = (x + 0.5f - size / 2.0f) / (size / 2.0f);
            const float dy = (y + 0.5f - size / 2.0f) / (size / 2.0f);
            const float falloff = std::max(0.0f, 1.0f - std::sqrt(dx*dx + dy*dy));
            const size_t i = static_cast<size_t>(y * size + x) * 4;
            glow[i] = glow[i+1] = glow[i+2] = 255;
            glow[i+3] = static_cast<unsigned char>(255.0f * falloff * falloff);
        }
    }
    soft = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STATIC, size, size);
    if (soft) {
        if (SDL_UpdateTexture(soft, nullptr, glow.data(), size * 4) < 0) {
            SDL_DestroyTexture(soft); soft = nullptr;
        }
#if SDL_VERSION_ATLEAST(2,0,12)
        if (soft) SDL_SetTextureScaleMode(soft, SDL_ScaleModeLinear);
#endif
    }
    const bool ok = CreateMap(renderer);
    std::cout << (ok ? "Lighting initialized: medium lightmap, terrain occlusion."
                      : "Lighting texture unsupported: keeping unlit rendering.") << std::endl;
    return ok;
}

int LightingSystem::CycleQuality(SDL_Renderer* renderer) {
    quality = (quality + 1) % 3;
    CreateMap(renderer);
    return quality;
}

bool LightingSystem::SegmentBlocked(float ax, float ay, float bx, float by,
                                    const SDL_Rect& rect) {
    // Receive light on a solid's visible face instead of blacking out its interior art.
    if (Inside(ax, ay, rect) || Inside(bx, by, rect)) return false;
    const float dx = bx - ax, dy = by - ay;
    float nearT = 0.0f, farT = 1.0f;
    auto slab = [&](float origin, float direction, float minimum, float maximum) {
        if (std::abs(direction) < 0.00001f) return origin >= minimum && origin <= maximum;
        float a = (minimum - origin) / direction;
        float b = (maximum - origin) / direction;
        if (a > b) std::swap(a,b);
        nearT = std::max(nearT,a); farT = std::min(farT,b);
        return nearT <= farT;
    };
    return slab(ax,dx,static_cast<float>(rect.x),static_cast<float>(rect.x+rect.w)) &&
           slab(ay,dy,static_cast<float>(rect.y),static_cast<float>(rect.y+rect.h)) &&
           farT > 0.002f && nearT < 0.998f;
}

void LightingSystem::Rebuild(float cameraX, float time, SDL_Color ambient,
                            const std::vector<WorldLight>& lights,
                            const std::vector<SDL_Rect>& occluders) {
    mapOrigin = cameraX - MARGIN;
    const float stepX = static_cast<float>(MAP_WORLD_WIDTH) / width;
    const float stepY = static_cast<float>(MAP_WORLD_HEIGHT) / height;
    for (int y = 0; y < height; ++y) {
        const float shade = 1.0f - 0.035f * y / height;
        for (int x = 0; x < width; ++x) {
            const size_t i = static_cast<size_t>(y * width + x) * 3;
            energy[i] = ambient.r * shade;
            energy[i+1] = ambient.g * shade;
            energy[i+2] = ambient.b * shade;
        }
    }
    const int samples = quality == 0 ? 1 : (quality == 1 ? 3 : 5);
    const float offsets[5][2] = {{0,0},{-7,3},{7,-3},{-11,-4},{11,4}};
    for (const WorldLight& light : lights) {
        if (light.radius <= 0.0f || light.strength <= 0.0f) continue;
        const int x0 = std::clamp(static_cast<int>((light.x-light.radius-mapOrigin)/stepX),0,width);
        const int x1 = std::clamp(static_cast<int>((light.x+light.radius-mapOrigin)/stepX)+1,0,width);
        const int y0 = std::clamp(static_cast<int>((light.y-light.radius)/stepY),0,height);
        const int y1 = std::clamp(static_cast<int>((light.y+light.radius)/stepY)+1,0,height);
        std::vector<SDL_Rect> blockers;
        if (light.shadows) {
            for (const SDL_Rect& rect : occluders) {
                if (rect.x < light.x+light.radius && rect.x+rect.w > light.x-light.radius &&
                    rect.y < light.y+light.radius && rect.y+rect.h > light.y-light.radius &&
                    !Inside(light.x,light.y,rect)) blockers.push_back(rect);
            }
        }
        const float inverseRadiusSquared = 1.0f / (light.radius*light.radius);
        for (int y = y0; y < y1; ++y) {
            const float worldY = (y+0.5f)*stepY;
            for (int x = x0; x < x1; ++x) {
                const float worldX = mapOrigin+(x+0.5f)*stepX;
                const float dx=worldX-light.x, dy=worldY-light.y;
                const float radial = 1.0f-(dx*dx+dy*dy)*inverseRadiusSquared;
                if (radial <= 0.0f) continue;
                float visibility = 1.0f;
                if (!blockers.empty()) {
                    int visible = 0;
                    for (int sample=0;sample<samples;++sample) {
                        bool blocked=false;
                        for (const SDL_Rect& rect : blockers) {
                            if (SegmentBlocked(light.x+offsets[sample][0],
                                light.y+offsets[sample][1],worldX,worldY,rect)) {
                                blocked=true; break;
                            }
                        }
                        if (!blocked) ++visible;
                    }
                    visibility=static_cast<float>(visible)/samples;
                }
                const float amount=radial*radial*light.strength*visibility;
                const size_t i=static_cast<size_t>(y*width+x)*3;
                energy[i]+=light.color.r*amount;
                energy[i+1]+=light.color.g*amount;
                energy[i+2]+=light.color.b*amount;
            }
        }
    }
    for (size_t p=0;p<static_cast<size_t>(width)*height;++p) {
        pixels[p*4]=static_cast<unsigned char>(std::clamp(energy[p*3],0.0f,255.0f));
        pixels[p*4+1]=static_cast<unsigned char>(std::clamp(energy[p*3+1],0.0f,255.0f));
        pixels[p*4+2]=static_cast<unsigned char>(std::clamp(energy[p*3+2],0.0f,255.0f));
        pixels[p*4+3]=255;
    }
    if (SDL_UpdateTexture(map,nullptr,pixels.data(),width*4)<0) {
        available=false;
        std::cerr << "Lightmap upload failed; lighting disabled for this session." << std::endl;
    }
    lastBuild=time; dirty=false;
}

void LightingSystem::Composite(SDL_Renderer* renderer,float cameraX,float time,
                              SDL_Color ambient,const std::vector<WorldLight>& lights,
                              const std::vector<SDL_Rect>& occluders) {
    if (!enabled || !available || !map) return;
    const float interval=1.0f/(quality==0?15.0f:(quality==1?24.0f:30.0f));
    if (dirty || time<lastBuild || time-lastBuild>=interval ||
        std::abs((mapOrigin+MARGIN)-cameraX)>90.0f) Rebuild(cameraX,time,ambient,lights,occluders);
    if (!available) return;
    SDL_Rect destination={static_cast<int>(std::round(mapOrigin-cameraX)),0,
                          MAP_WORLD_WIDTH,MAP_WORLD_HEIGHT};
    SDL_RenderCopy(renderer,map,nullptr,&destination);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}

void LightingSystem::Emissions(SDL_Renderer* renderer,float cameraX,
                              const std::vector<WorldLight>& lights) {
    if (!enabled || !soft) return;
    SDL_SetTextureBlendMode(soft,SDL_BLENDMODE_ADD);
    for (const WorldLight& light : lights) {
        if (light.haloRadius<=0.0f || light.haloAlpha==0) continue;
        SDL_SetTextureColorMod(soft,light.color.r,light.color.g,light.color.b);
        SDL_SetTextureAlphaMod(soft,light.haloAlpha);
        SDL_Rect dest={static_cast<int>(light.x-cameraX-light.haloRadius),
            static_cast<int>(light.y-light.haloRadius),
            static_cast<int>(light.haloRadius*2),static_cast<int>(light.haloRadius*2)};
        SDL_RenderCopy(renderer,soft,nullptr,&dest);
    }
    SDL_SetTextureColorMod(soft,255,255,255);
    SDL_SetTextureAlphaMod(soft,255);
}

void LightingSystem::ContactShadow(SDL_Renderer* renderer,const SDL_Rect& bounds,
                                  unsigned char alpha) {
    if (!enabled) return;
    if (soft) {
        SDL_SetTextureBlendMode(soft,SDL_BLENDMODE_BLEND);
        SDL_SetTextureColorMod(soft,0,0,0);
        SDL_SetTextureAlphaMod(soft,alpha);
        SDL_RenderCopy(renderer,soft,nullptr,&bounds);
        SDL_SetTextureColorMod(soft,255,255,255);
        SDL_SetTextureAlphaMod(soft,255);
    }
}
