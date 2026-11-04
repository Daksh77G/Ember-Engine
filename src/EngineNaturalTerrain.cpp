#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {
unsigned Noise(int x,int y){
    std::uint32_t n=static_cast<std::uint32_t>(x)*374761393u+
        static_cast<std::uint32_t>(y)*668265263u;
    n=(n^(n>>13))*1274126177u;return n^(n>>16);
}
void Box(SDL_Renderer* r,int x,int y,int w,int h,SDL_Color c){
    if(w<=0||h<=0)return;
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
void EarthColumn(SDL_Renderer* r,int screenX,int worldX,int top,int bottom,int width){
    const unsigned n=Noise(worldX/20,7);
    bottom=std::min(bottom,720);
    Box(r,screenX,top+8,width,bottom-top-8,{87,67,50,255});
    Box(r,screenX,top+8,width,std::min(16,bottom-top-8),{65,49,38,255});
    if(bottom-top>90)Box(r,screenX,top+90,width,bottom-top-90,{72,57,47,255});
    // Shared world-space strata and stones avoid visible joins between ramp pieces.
    const int first=(top+25)/24;
    for(int row=first;row*24<bottom-4;++row){
        const unsigned rock=Noise(worldX/16,row);
        if(worldX%16==0 && rock%4==0){
            const int y=std::max(top+24,row*24+static_cast<int>(rock%7));
            if(y+5<bottom) {
                Box(r,screenX,y,std::min(10,width+6),5,{112,91,69,255});
                Box(r,screenX+2,y+4,std::min(7,width+3),2,{52,43,37,255});
            }
        }
    }
    if((n%9)==0&&bottom-top>45){
        SDL_SetRenderDrawColor(r,52,43,37,255);
        SDL_RenderDrawLine(r,screenX,top+21,screenX+3,top+40);
    }
}
void GrassColumn(SDL_Renderer* r,int x,int worldX,int y,int width){
    const unsigned n=Noise(worldX/16,19);
    // A full, overlapping ribbon, not isolated tufts on a bare edge.
    Box(r,x,y-2,width,10,{61,100,48,255});
    Box(r,x,y+7,width,5+static_cast<int>(n%5),{43,75,36,255});
    Box(r,x,y-3,width,3,{static_cast<Uint8>(102+n%15),static_cast<Uint8>(143+n%13),65,255});
    if(worldX%12==0){
        const int h=4+static_cast<int>(n%5);
        SDL_SetRenderDrawColor(r,91,129,55,255);
        SDL_RenderDrawLine(r,x+1,y,x-1,y-h);
        SDL_RenderDrawLine(r,x+2,y,x+4,y-h+1);
    }
}
}

void Engine::RenderNaturalTerrain(){
    if(!room.naturalTerrain)return;
    if(RenderPolishedNaturalTerrain())return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    const int viewLeft=static_cast<int>(std::floor(camera.GetX()))-8;
    const int viewRight=viewLeft+1296;
    for(const TerrainSegment& segment:room.terrain){
        if(segment.x1<viewLeft||segment.x0>viewRight)continue;
        const int first=std::max(segment.x0,(viewLeft/4)*4);
        for(int worldX=first;worldX<segment.x1&&worldX<viewRight;worldX+=4){
            const int width=std::min(4,segment.x1-worldX);
            const int top=static_cast<int>(std::round(segment.HeightAt(worldX+width*.5f)));
            const int x=static_cast<int>(std::round(worldX-camera.GetX()));
            EarthColumn(renderer,x,worldX,top,segment.bottom,width);
        }
    }
    // Continuous grass is drawn last so soil at a neighboring slope cannot cover it.
    for(const TerrainSegment& segment:room.terrain){
        if(segment.x1<viewLeft||segment.x0>viewRight)continue;
        const int first=std::max(segment.x0,(viewLeft/4)*4);
        for(int worldX=first;worldX<segment.x1&&worldX<viewRight;worldX+=4){
            const int width=std::min(4,segment.x1-worldX);
            const int top=static_cast<int>(std::round(segment.HeightAt(worldX+width*.5f)));
            const bool road = currentRoom==7 || (currentRoom==6 && room.width>=5600 && worldX>=3860 &&
                (worldX>=4100 || ((worldX/4)%16)<(worldX-3860)/15));
            if(!road) GrassColumn(renderer,static_cast<int>(std::round(worldX-camera.GetX())),worldX,top,width);
        }
    }
    // One-way ledges retain flat collision tops, with a shallow rounded earth underside.
    for(const SDL_Rect& platform:room.platforms){
        if(platform.h>=80||platform.w<=platform.h)continue;
        if(platform.x+platform.w<viewLeft||platform.x>viewRight)continue;
        const int first=std::max(0,((viewLeft-platform.x)/4)*4);
        for(int offset=first;offset<platform.w;offset+=4){
            const int worldX=platform.x+offset;if(worldX>viewRight)break;
            const int width=std::min(4,platform.w-offset);
            const float t=(offset+width*.5f)/platform.w;
            const int depth=static_cast<int>(15+13*std::sin(t*3.1415926f));
            const int x=static_cast<int>(std::round(worldX-camera.GetX()));
            EarthColumn(renderer,x,worldX,platform.y,platform.y+depth,width);
            GrassColumn(renderer,x,worldX,platform.y,width);
        }
    }
}


