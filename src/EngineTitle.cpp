#include "Engine.h"
#include "Font.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
void Text(SDL_Renderer* renderer, const std::string& text, int x, int y,
          int size, SDL_Color color = {236, 230, 241, 255}) {
    static const unsigned char digits[10][5] = {
        {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
        {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}
    };
    const int scale = std::max(1, size / 3);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c >= 'a' && c <= 'z') c -= 32;
        const unsigned char* glyph = nullptr;
        if (c >= 'A' && c <= 'Z') glyph = FontMatrix[c - 'A'];
        if (c >= '0' && c <= '9') glyph = digits[c - '0'];
        if (!glyph) continue;
        for (int row = 0; row < 5; ++row) {
            for (int col = 0; col < 3; ++col) {
                if ((glyph[row] >> (2 - col)) & 1) {
                    SDL_Rect dot = {x + static_cast<int>(i) * (size + 6) + col * scale,
                        y + static_cast<int>(row * scale * 1.3f),
                        scale, std::max(1, static_cast<int>(scale * 1.3f))};
                    SDL_RenderFillRect(renderer, &dot);
                }
            }
        }
    }
}
void Box(SDL_Renderer* renderer, int x, int y, int w, int h, SDL_Color c) {
    SDL_Rect r = {x,y,w,h};
    SDL_SetRenderDrawColor(renderer,c.r,c.g,c.b,c.a);
    SDL_RenderFillRect(renderer,&r);
}
void Disc(SDL_Renderer* renderer, int cx, int cy, int radius, SDL_Color c) {
    SDL_SetRenderDrawColor(renderer,c.r,c.g,c.b,c.a);
    for (int y = -radius; y <= radius; y += 2) {
        const int half = static_cast<int>(std::sqrt(
            static_cast<float>(std::max(0,radius*radius-y*y))));
        SDL_Rect band = {cx-half,cy+y,half*2+1,2};
        SDL_RenderFillRect(renderer,&band);
    }
}
}

void Engine::RenderTitleScreen() {
    const float time = frontend.clock;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 23, 22, 39, 255);
    SDL_RenderClear(renderer);
    for (int y = 0; y < 720; y += 4) {
        const float f = y / 720.0f;
        Box(renderer,0,y,1280,4,{static_cast<Uint8>(22+32*f),
            static_cast<Uint8>(23+27*f),static_cast<Uint8>(43+32*f),255});
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < 65; ++i) {
        const int x = (i*193+71)%1280;
        const int y = (i*79+23)%330;
        const Uint8 a = static_cast<Uint8>(50+45*(1+std::sin(time*0.7f+i)));
        Box(renderer,x,y,2,2,{193,184,216,a});
    }
    Disc(renderer,944,130,92,{124,112,158,12});
    Disc(renderer,944,130,76,{151,138,181,18});
    Disc(renderer,944,130,59,{190,182,201,255});
    Disc(renderer,962,112,54,{34,33,53,255});
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    // Distant skyline and a watchtower, separated by misty hill layers.
    for (int layer = 0; layer < 3; ++layer) {
        const int base = 390+layer*68;
        for (int x=0;x<1280;x+=8) {
            const float drift = std::sin(time*0.04f)*8.0f*(layer+1);
            const int top=base+static_cast<int>(
                std::sin((x+drift)*0.005f+layer)*35+
                std::sin(x*0.012f+layer*2)*14);
            Box(renderer,x,top,8,720-top,{static_cast<Uint8>(43-layer*6),
                static_cast<Uint8>(42-layer*5),static_cast<Uint8>(64-layer*7),255});
        }
        if (layer==0) {
            Box(renderer,770,258,105,240,{29,29,45,255});
            Box(renderer,760,250,125,14,{35,34,51,255});
            Box(renderer,786,204,73,48,{32,31,48,255});
            for(int row=0;row<65;++row) {
                const int half=row*45/65;
                Box(renderer,822-half,140+row,half*2+1,1,{28,28,43,255});
            }
            Box(renderer,819,124,6,26,{28,28,43,255});
            Box(renderer,811,132,22,5,{28,28,43,255});
            for(int floor=0;floor<3;++floor) {
                Box(renderer,803,279+floor*58,14,28,{94,73,83,255});
                Box(renderer,837,279+floor*58,11,28,{54,49,67,255});
            }
            for(int i=0;i<5;++i) {
                const int cx=520+i*43;
                Box(renderer,cx,340-i%2*45,28,160,{32,31,49,255});
                for(int y=0;y<35;++y) {
                    const int half=y*18/35;
                    Box(renderer,cx+14-half,305-i%2*45+y,half*2+1,1,{32,31,49,255});
                }
            }
        }
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for(int layer=0;layer<4;++layer) {
        const int y=438+layer*36+static_cast<int>(std::sin(time*0.2f+layer)*7);
        Box(renderer,450,y,830,16,{112,104,137,static_cast<Uint8>(9-layer)});
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    // Foreground ledge, using the game's real stone artwork.
    Box(renderer,744,584,536,136,{33,29,45,255});
    if(stoneTilesTexture.IsLoaded()) {
        for(int y=584;y<720;y+=64) {
            for(int x=744;x<1280;x+=64) {
                const int w=std::min(64,1280-x), h=std::min(64,720-y);
                SDL_Rect src={124,26,w,h}, dst={x,y,w,h};
                stoneTilesTexture.Render(renderer,dst,&src);
            }
        }
    }
    if(platformPiecesTexture.IsLoaded()) {
        for(int x=744;x<1280;x+=280) {
            const int width=std::min(280,1280-x);
            SDL_Rect src={15,33,width,74},dst={x,584,width,74};
            platformPiecesTexture.Render(renderer,dst,&src);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for(int layer=0;layer<5;++layer) {
        Disc(renderer,884,562,95-layer*14,{255,141,59,static_cast<Uint8>(4+layer*2)});
    }
    Box(renderer,858,580,52,7,{7,6,15,130});
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    Box(renderer,864,571,36,8,{52,38,42,255});
    const int flameH=25+static_cast<int>(std::sin(time*5)*3);
    Box(renderer,872,571-flameH,18,flameH,{235,128,49,255});
    Box(renderer,877,555,7,16,{255,207,113,255});

    // Use the exact playable character identity, facing toward the ruins.
    SDL_Rect hero={982,344,192,240};
    if(playerIdleTexture.IsLoaded()) {
        const Texture* footTexture = &playerIdleTexture;
        auto cached = playerFootRows.find(footTexture);
        if(cached == playerFootRows.end()) {
            SDL_Rect full={0,0,footTexture->GetWidth(),footTexture->GetHeight()};
            const SDL_Rect visible=footTexture->GetVisibleBounds(full);
            cached=playerFootRows.emplace(footTexture,visible.y+visible.h).first;
        }
        if(footTexture->GetHeight()>0) {
            const float visibleBottom=static_cast<float>(cached->second)*
                hero.h/footTexture->GetHeight();
            hero.y=static_cast<int>(std::round(584.0f-visibleBottom));
        }
        playerIdleTexture.Render(renderer,hero,nullptr,true);
    }
    else {
        Box(renderer,1030,390,80,150,{55,48,76,255});
        Box(renderer,1040,360,60,45,{196,192,204,255});
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for(int i=0;i<45;++i) {
        const float cycle=std::fmod(time*(14+i%7)+i*43.0f,310.0f);
        const int x=840+(i*37)%380+static_cast<int>(std::sin(time*0.6f+i)*18);
        const int y=590-static_cast<int>(cycle);
        Box(renderer,x,y,i%3==0?3:2,2,{242,164,91,static_cast<Uint8>(145-cycle*0.3f)});
    }
    // Left-side vignette keeps menu text readable without a flat panel.
    for(int x=0;x<740;x+=8) {
        const float t=1.0f-x/740.0f;
        Box(renderer,x,0,8,720,{8,7,17,static_cast<Uint8>(t*t*180)});
    }
    Box(renderer,0,0,1280,30,{5,5,11,190});
    Box(renderer,0,680,1280,40,{5,5,11,220});
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    Text(renderer,"ASHEN",100,125,39,{229,219,238,255});
    Text(renderer,"HOLLOW",100,218,39,{229,219,238,255});
    Box(renderer,102,319,296,2,{151,111,87,255});
    Text(renderer,"AN EMBER STILL REMAINS",103,339,9,{171,151,177,255});
    const char* options[]={"CONTINUE","NEW GAME","QUIT"};
    for(int i=0;i<3;++i) {
        const int y=421+i*58;
        const bool enabled=i!=0 || frontend.hasSave;
        const bool selected=frontend.selection==i;
        if(selected) {
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
            Box(renderer,91,y-12,340,46,{104,75,99,75});
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
            Box(renderer,91,y-12,3,46,{231,168,97,255});
        }
        Text(renderer,options[i],112,y,15,enabled
            ? (selected?SDL_Color{255,210,154,255}:SDL_Color{186,174,198,255})
            : SDL_Color{84,78,101,255});
    }
    Text(renderer,"W/S OR ARROWS   ENTER SELECT",103,620,9,{155,144,169,255});
    if(!frontend.message.empty()) Text(renderer,frontend.message,103,657,6,{209,165,138,255});
    Text(renderer,"ASHEN HOLLOW   CHAPTER ONE DEVELOPMENT",38,695,6,{133,121,147,255});

    if(frontend.confirmNew) {
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        Box(renderer,0,0,1280,720,{5,4,10,185});
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
        Box(renderer,290,224,700,255,{32,27,44,255});
        Box(renderer,290,224,700,3,{203,145,94,255});
        Text(renderer,"START A NEW JOURNEY",330,258,18);
        Text(renderer,"THIS REPLACES YOUR CURRENT SAVE",330,320,12,{198,178,194,255});
        for(int i=0;i<2;++i) {
            const int x=330+i*330;
            if(frontend.confirmation==i) Box(renderer,x-10,383,285,42,{66,48,76,255});
            Text(renderer,i==0?"NEW GAME":"CANCEL",x,395,12,
                frontend.confirmation==i?SDL_Color{255,204,146,255}:SDL_Color{179,165,190,255});
        }
    }
}

void Engine::RenderFrontendOverlay() {
    if(frontend.mode==FrontendMode::PAUSED) {
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        Box(renderer,0,0,1280,720,{6,5,13,180});
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
        Box(renderer,330,170,620,370,{30,26,42,255});
        Box(renderer,330,170,620,3,{203,145,94,255});
        Text(renderer,"PAUSED",375,205,24);
        const char* options[]={"RESUME","SAVE AND RETURN TO TITLE","SAVE AND QUIT"};
        for(int i=0;i<3;++i) {
            const int y=300+i*64;
            if(frontend.selection==i) Box(renderer,355,y-12,570,46,{65,49,76,255});
            Text(renderer,options[i],375,y,12,frontend.selection==i
                ? SDL_Color{255,210,154,255}:SDL_Color{190,177,203,255});
        }
        Text(renderer,"ESC RESUME   ENTER SELECT",375,493,9,{158,145,174,255});
    }
    if(frontend.saveNoticeTimer>0.0f && frontend.mode!=FrontendMode::FADE_WORLD) {
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        Box(renderer,370,656,540,38,{10,8,18,195});
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
        Text(renderer,frontend.saveNotice,390,665,9,{220,190,146,255});
    }
    float opacity=0.0f;
    if(frontend.mode==FrontendMode::FADE_TITLE ||
       frontend.mode==FrontendMode::FADE_RETURN ||
       frontend.mode==FrontendMode::FADE_QUIT) {
        opacity=std::clamp(frontend.elapsed/0.45f,0.0f,1.0f);
    } else if(frontend.mode==FrontendMode::FADE_WORLD) {
        const float t=std::clamp(frontend.elapsed/FrontendState::REVEAL_SECONDS,0.0f,1.0f);
        const float smooth=t*t*(3.0f-2.0f*t);
        opacity=1.0f-smooth;
    } else if(frontend.mode==FrontendMode::TITLE) opacity=1.0f-frontend.titleReveal;
    if(opacity>0.0f) {
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        Box(renderer,0,0,1280,720,{0,0,0,static_cast<Uint8>(255*opacity)});
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    }
}
