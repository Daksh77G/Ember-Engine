#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace {
unsigned TileHash(int x,int y){std::uint32_t v=static_cast<std::uint32_t>(x)*374761393u+static_cast<std::uint32_t>(y)*668265263u;v=(v^(v>>13))*1274126177u;return v^(v>>16);}
int Wrap(int value,int period){return (value%period+period)%period;}
}
void Engine::RenderPolishedStone(const SDL_Rect& bounds,bool background,bool cap){
    if(!artPolishTexture.IsLoaded()||bounds.w<=0||bounds.h<=0)return;
    const int firstX=std::max(bounds.x,static_cast<int>(std::floor(camera.GetX()/64))*64);
    const int right=std::min(bounds.x+bounds.w,static_cast<int>(camera.GetX())+1344);
    // Global UV phase prevents seams when adjoining pieces share a surface.
    for(int worldY=bounds.y;worldY<bounds.y+bounds.h;){
        const int sy=Wrap(worldY,64),h=std::min(64-sy,bounds.y+bounds.h-worldY);
        for(int worldX=firstX;worldX<right;){
            const int sx=Wrap(worldX,64),w=std::min(64-sx,right-worldX);
            const unsigned hash=TileHash(worldX/64,worldY/64);
            const int tile=background?5+hash%2:(cap?hash%3:3+hash%2);
            SDL_Rect src={tile*64+sx,sy,w,h};
            SDL_Rect dst={static_cast<int>(std::round(worldX-camera.GetX())),worldY,w,h};
            artPolishTexture.Render(renderer,dst,&src);worldX+=w;
        }
        worldY+=h;
    }
    if(cap){
        for(int worldX=firstX;worldX<right;){
            const int u=Wrap(worldX,64),w=std::min(64-u,right-worldX),h=std::min(8,bounds.h);
            const int variant=static_cast<int>(TileHash(worldX/64,bounds.y)%2);
            SDL_Rect src={384+variant*64+u,128,w,h};
            SDL_Rect dst={static_cast<int>(std::round(worldX-camera.GetX())),bounds.y,w,h};
            artPolishTexture.Render(renderer,dst,&src);worldX+=w;
        }
    }
}
void Engine::RenderPolishedCathedralBackdrop(){
    if((currentRoom!=21&&currentRoom!=22)||!artPolishTexture.IsLoaded())return;
    RenderPolishedStone({0,90,room.width,530},true,false);
    // The older distant pillars render over this quieter wall layer afterward.
}
bool Engine::RenderPolishedNaturalTerrain(){
    if(!artPolishTexture.IsLoaded()||!room.naturalTerrain||(currentRoom!=6&&currentRoom!=20))return false;
    const float cameraX=camera.GetX();
    const int viewLeft=static_cast<int>(std::floor(cameraX/4))*4-8,viewRight=viewLeft+1296;
    auto column=[&](int worldX,int top,int bottom,int width){
        const int x=static_cast<int>(std::round(worldX-cameraX));
        const int u=Wrap(worldX,128),earthX=static_cast<int>(TileHash(worldX/128,0)%2)*128;
        const int end=std::min(bottom,720);
        for(int y=top+8;y<end;){
            const int depth=Wrap(y-(top+8),128),h=std::min(128-depth,end-y);
            SDL_Rect src={earthX+u,128+depth,width,h},dst={x,y,width,h};
            artPolishTexture.Render(renderer,dst,&src);y+=h;
        }
    };
    auto cap=[&](int worldX,int top,int width){
        const int u=Wrap(worldX,128),x=static_cast<int>(std::round(worldX-cameraX));
        const int row=TileHash(worldX/128,4)%2?160:128;
        SDL_Rect src={256+u,row,width,24},dst={x,top-7,width,24};
        artPolishTexture.Render(renderer,dst,&src);
        if(currentRoom==20){
            const int pu=Wrap(worldX,128);
            SDL_Rect path={384+pu,152,width,8},pdst={x,top-1,width,8};
            artPolishTexture.Render(renderer,pdst,&path);
        }
    };
    // All soil first, all grass afterward: adjacent ramps cannot cover their neighbor's cap.
    for(const auto& segment:room.terrain){
        if(segment.x1<viewLeft||segment.x0>viewRight)continue;
        for(int worldX=std::max(segment.x0,viewLeft);worldX<segment.x1&&worldX<viewRight;worldX+=4){
            const int w=std::min(4,segment.x1-worldX);
            const int top=static_cast<int>(std::round(segment.HeightAt(worldX+w*.5f)));
            column(worldX,top,segment.bottom,w);
        }
    }
    for(const auto& segment:room.terrain){
        if(segment.x1<viewLeft||segment.x0>viewRight)continue;
        for(int worldX=std::max(segment.x0,viewLeft);worldX<segment.x1&&worldX<viewRight;worldX+=4){
            const int w=std::min(4,segment.x1-worldX);
            cap(worldX,static_cast<int>(std::round(segment.HeightAt(worldX+w*.5f))),w);
        }
    }
    for(const SDL_Rect& ledge:room.platforms){
        if(ledge.h>=80||ledge.w<=ledge.h||ledge.x+ledge.w<viewLeft||ledge.x>viewRight)continue;
        const int first=std::max(0,((viewLeft-ledge.x)/4)*4);
        for(int offset=first;offset<ledge.w;offset+=4){
            const int wx=ledge.x+offset;if(wx>viewRight)break;
            const int w=std::min(4,ledge.w-offset);
            const float t=(offset+w*.5f)/ledge.w;
            const int depth=static_cast<int>(15+13*std::sin(t*3.1415926f));
            column(wx,ledge.y,ledge.y+depth,w);cap(wx,ledge.y,w);
        }
    }
    return true;
}
