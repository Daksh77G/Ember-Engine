#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float LEFT=1240.0f,RIGHT=2040.0f,SURFACE=590.0f;
void Box(SDL_Renderer* r,int x,int y,int w,int h,SDL_Color c){
    if(w<=0||h<=0)return;
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
bool PoolBottom(const Room& room,float x,float& bottom){
    return x>=LEFT&&x<=RIGHT&&TerrainSurfaceAt(room.terrain,x,bottom)&&bottom>SURFACE+1.0f;
}
}

bool Engine::IsPlayerInCausewayWater() const {
    if(currentRoom!=6||!room.naturalTerrain)return false;
    float bottom=0;
    const float center=player.x+Player::SIZE/2.0f;
    const float feet=player.y+Player::SIZE;
    return PoolBottom(room,center,bottom)&&feet>SURFACE+2.0f&&feet<bottom+14.0f;
}

void Engine::UpdateCausewayWater(double deltaTime){
    waterSplashCooldown=std::max(0.0f,waterSplashCooldown-static_cast<float>(deltaTime));
    const bool wet=IsPlayerInCausewayWater();
    if(currentRoom==6&&wet!=playerWasInWater&&waterSplashCooldown<=0){
        const float x=player.x+Player::SIZE/2.0f;
        float bottom=0;
        if(PoolBottom(room,x,bottom)){
            for(int i=0;i<9;++i){
                particles.push_back(Particle(x,SURFACE-1.0f,
                    static_cast<float>(rand()%150-75),static_cast<float>(-45-rand()%80),
                    .28f,{119,176,193,190}));
            }
            waterSplashCooldown=.18f;
        }
    }
    playerWasInWater=wet;
}

void Engine::RenderCausewayWaterBack(){
    if(currentRoom!=6||!room.naturalTerrain)return;
    const int first=std::max(static_cast<int>(LEFT),
        static_cast<int>(std::floor(camera.GetX()/4))*4-4);
    const int last=std::min(static_cast<int>(RIGHT),static_cast<int>(camera.GetX())+1288);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    for(int x=first;x<last;x+=4){
        float bottom=0;if(!PoolBottom(room,x+2.0f,bottom))continue;
        const int sx=static_cast<int>(std::round(x-camera.GetX()));
        const float depth=bottom-SURFACE;
        const float shore=std::clamp(depth/14.0f,0.0f,1.0f);
        Box(renderer,sx,static_cast<int>(SURFACE),4,
            static_cast<int>(std::ceil(depth))+7,
            {36,83,105,static_cast<Uint8>(140*shore)});
        if(depth>18)Box(renderer,sx,static_cast<int>(SURFACE)+18,4,
            static_cast<int>(depth)-12,{27,64,86,static_cast<Uint8>(45*shore)});
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}

void Engine::RenderCausewayWaterFront(){
    if(currentRoom!=6||!room.naturalTerrain)return;
    const int first=std::max(static_cast<int>(LEFT),
        static_cast<int>(std::floor(camera.GetX()/4))*4-4);
    const int last=std::min(static_cast<int>(RIGHT),static_cast<int>(camera.GetX())+1288);
    const float time=shrineGlowTimer;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    for(int x=first;x<last;x+=4){
        float bottom=0;if(!PoolBottom(room,x+2.0f,bottom))continue;
        const int sx=static_cast<int>(std::round(x-camera.GetX()));
        const float depth=bottom-SURFACE;
        const float shore=std::clamp(depth/14.0f,0.0f,1.0f);
        Box(renderer,sx,static_cast<int>(SURFACE),4,static_cast<int>(std::ceil(depth))+6,
            {70,127,149,static_cast<Uint8>(48*shore)});
        const int wave=static_cast<int>(std::round(std::sin(x*.035f+time*.8f)*1.2f));
        Box(renderer,sx,static_cast<int>(SURFACE)+wave,4,2,
            {138,183,193,static_cast<Uint8>(145*shore)});
        if((x/4)%11==0&&depth>12){
            const int drift=static_cast<int>(std::sin(time*.5f+x)*4);
            Box(renderer,sx+drift,static_cast<int>(SURFACE)+8+(x/44)%3*7,8,1,
                {151,192,201,static_cast<Uint8>(52*shore)});
        }
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}
