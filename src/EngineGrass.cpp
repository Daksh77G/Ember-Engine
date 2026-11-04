#include "Engine.h"
#include <algorithm>
#include <cstdint>

namespace {
unsigned Hash(int x,int y){
    std::uint32_t v=static_cast<std::uint32_t>(x)*374761393u+
        static_cast<std::uint32_t>(y)*668265263u;
    v=(v^(v>>13))*1274126177u;return v^(v>>16);
}
void Box(SDL_Renderer* r,int x,int y,int w,int h,SDL_Color c){
    if(w<=0||h<=0)return;
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
}

void Engine::RenderGrassTerrainEdges(){
    if(!room.outdoors||currentRoom==5||room.naturalTerrain)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    auto solidAt=[&](float x,float y){
        for(const SDL_Rect& solid:room.solids){
            if(x>=solid.x&&x<solid.x+solid.w&&y>=solid.y&&y<solid.y+solid.h)return true;
        }
        return false;
    };
    for(const SDL_Rect& surface:room.platforms){
        if(surface.w<=surface.h)continue;
        const int left=static_cast<int>(surface.x-camera.GetX());
        const int right=left+surface.w;
        if(right < -32||left>1312)continue;
        const int first=std::max(0,static_cast<int>((camera.GetX()-surface.x-16)/8));
        for(int offset=first*8;offset<surface.w;offset+=8){
            const int x=left+offset;if(x>1300)break;if(x+8 < -16)continue;
            const int world=surface.x+offset;
            if(solidAt(world+3.0f,surface.y-1.0f))continue;
            const unsigned h=Hash(world/8,surface.y);
            const int w=std::min(8,surface.w-offset);
            // Earth-colored transition into the existing stone body.
            Box(renderer,x,surface.y+7,w,5+static_cast<int>(h%4),{67,54,49,255});
            Box(renderer,x,surface.y-2,w,9+static_cast<int>((h>>3)%3),
                {static_cast<Uint8>(56+h%10),static_cast<Uint8>(82+h%13),46,255});
            Box(renderer,x,surface.y-3,w,3,
                {static_cast<Uint8>(87+h%16),static_cast<Uint8>(112+h%16),66,255});
            if((h&3)==0)Box(renderer,x+1,surface.y+9,std::min(4,w),4+static_cast<int>(h%6),{46,67,42,255});
            if(offset%16==0){
                const int tip=surface.y-6-static_cast<int>(h%6);
                SDL_SetRenderDrawColor(renderer,64,94,51,255);
                SDL_RenderDrawLine(renderer,x+2,surface.y,x,tip);
                SDL_RenderDrawLine(renderer,x+3,surface.y,x+6,tip+2);
                SDL_SetRenderDrawColor(renderer,108,132,76,255);
                SDL_RenderDrawLine(renderer,x+3,surface.y-1,x+3,tip+1);
            }
        }
        for(int side:{-1,1}){
            const int world=side<0?surface.x:surface.x+surface.w;
            const int edge=side<0?left:right;
            if(edge < -30||edge>1310)continue;
            if(solidAt(world+side*2.0f,surface.y+3.0f))continue;
            const unsigned h=Hash(world,surface.y);
            Box(renderer,edge-5,surface.y-1,10,7,{67,94,52,255});
            const int maximum=std::min(46,std::max(18,surface.h));
            for(int strand=0;strand<3;++strand){
                const int length=14+static_cast<int>((h>>(strand*4))%static_cast<unsigned>(maximum-13));
                const int x=edge+side*(strand-1);
                SDL_SetRenderDrawColor(renderer,43,66,43,255);
                SDL_RenderDrawLine(renderer,x,surface.y+4,x+side*2,surface.y+length);
                SDL_SetRenderDrawColor(renderer,68,94,51,255);
                SDL_RenderDrawLine(renderer,x+1,surface.y+5,x+side*2+1,surface.y+length-2);
                for(int y=9;y<length;y+=8){
                    Box(renderer,x-2,surface.y+y,5,3,{57,84,45,255});
                }
            }
        }
    }
}



