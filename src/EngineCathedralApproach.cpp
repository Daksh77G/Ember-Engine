#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {
void Box(SDL_Renderer*r,int x,int y,int w,int h,SDL_Color c){
    if(w<=0||h<=0||x+w < -20||x>1300)return;
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
void Line(SDL_Renderer*r,int ax,int ay,int bx,int by,SDL_Color c){
    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderDrawLine(r,ax,ay,bx,by);
}
unsigned Hash(int x){std::uint32_t v=static_cast<std::uint32_t>(x)*374761393u;v=(v^(v>>13))*1274126177u;return v^(v>>16);}
void Spire(SDL_Renderer*r,int center,int top,int width,int height,SDL_Color c){
    if(center+width/2 < -20||center-width/2>1300)return;
    for(int row=0;row<height;row+=2){const int half=std::max(1,width*row/(height*2));Box(r,center-half,top+row,half*2,2,c);}
}
}

void Engine::RenderCathedralApproachBackdrop(){
    if(currentRoom!=20)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    for(int y=0;y<720;y+=4){const float t=y/720.0f;
        Box(renderer,0,y,1280,4,{static_cast<Uint8>(64+31*t),static_cast<Uint8>(78+32*t),static_cast<Uint8>(96+28*t),255});}
    // Muted hill layers and distant spires establish an exterior, not an indoor hall.
    for(int layer=0;layer<3;++layer){
        for(int x=0;x<1280;x+=8){
            const float world=x+camera.GetX()*(.05f+layer*.07f);
            const int top=315+layer*90+static_cast<int>(std::sin(world*.005f+layer)*40+std::sin(world*.012f)*13);
            Box(renderer,x,top,8,720-top,{static_cast<Uint8>(66-layer*9),static_cast<Uint8>(82-layer*8),static_cast<Uint8>(92-layer*8),255});
        }
    }
    const int distant=1040-static_cast<int>(camera.GetX()*.09f);
    Box(renderer,distant-65,222,130,180,{53,61,74,255});
    Box(renderer,distant-89,200,30,235,{53,61,74,255});
    Box(renderer,distant+59,220,33,215,{53,61,74,255});
    Spire(renderer,distant-74,134,45,68,{53,61,74,255});
    Spire(renderer,distant+75,157,46,65,{53,61,74,255});
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    for(int i=0;i<3;++i)Box(renderer,0,272+i*24,1280,8,{148,158,166,static_cast<Uint8>(13-i*3)});
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);

    const int x=static_cast<int>(std::round(2810-camera.GetX()));
    if(x+780 < 0||x>1290)return;
    auto masonry=[&](int xx,int yy,int w,int h){
        if(artPolishTexture.IsLoaded()){
            RenderPolishedStone({static_cast<int>(std::round(xx+camera.GetX())),yy,w,h},false,false);
            Box(renderer,xx,yy,w,5,{117,106,126,255});
            Box(renderer,xx+w-7,yy,7,h,{36,34,46,255});return;
        }
        Box(renderer,xx,yy,w,h,{57,51,70,255});
        if(stoneTilesTexture.IsLoaded()&&stoneTilesTexture.GetWidth()>=188&&stoneTilesTexture.GetHeight()>=90){
            for(int row=0;row<h;row+=64)for(int col=0;col<w;col+=64){
                SDL_Rect dst={xx+col,yy+row,std::min(64,w-col),std::min(64,h-row)};
                if(dst.x+dst.w<0||dst.x>1280)continue;
                SDL_Rect src={124,26,dst.w,dst.h};stoneTilesTexture.Render(renderer,dst,&src);
            }
        }
        Box(renderer,xx,yy,w,5,{117,106,126,255});
        Box(renderer,xx+w-7,yy,7,h,{36,34,46,255});
    };
    // The cathedral stands on the summit terrace at y=400.
    masonry(x+45,158,680,242);
    masonry(x+15,105,118,295);masonry(x+635,124,126,276);
    Spire(renderer,x+74,23,150,83,{44,44,58,255});
    Spire(renderer,x+698,41,154,84,{44,44,58,255});
    Spire(renderer,x+383,71,496,88,{50,47,62,255});
    for(int side:{74,698}){
        Box(renderer,x+side-4,6+(side==698?18:0),8,28,{114,108,118,255});
        Box(renderer,x+side-13,15+(side==698?18:0),26,5,{114,108,118,255});
        Box(renderer,x+side-22,173,44,75,{29,35,48,255});
        Box(renderer,x+side-2,175,4,73,{104,96,117,255});
        Box(renderer,x+side-23,248,46,5,{139,124,145,255});
    }
    for(int offset:{160,525}){
        masonry(x+offset,200,25,200);
        Box(renderer,x+offset-8,197,41,7,{122,111,130,255});
    }
    // A stained-glass roundel in a side bay; purely decorative, no new light rays.
    const int rose=x+510;
    for(int row=-25;row<=25;row+=2){
        const int half=static_cast<int>(std::sqrt(static_cast<float>(625-row*row)));
        Box(renderer,rose-half,210+row,half*2+1,2,{102,126,155,255});
    }
    Line(renderer,rose-23,210,rose+23,210,{38,40,54,255});
    Line(renderer,rose,187,rose,233,{38,40,54,255});
    Line(renderer,rose-17,193,rose+17,227,{38,40,54,255});
    Line(renderer,rose-17,227,rose+17,193,{38,40,54,255});
    // Dark entry is aligned to the registry's W/Up interaction centered at x=3134.
    const int entry=static_cast<int>(std::round(3080-camera.GetX()));
    Box(renderer,entry,240,110,160,{21,24,34,255});
    if(architectureTexture.IsLoaded()){
        AreaProp doorway={"arch",{3040,79,190,321}};
        SDL_Rect dst=GetGroundedPropBounds(doorway);dst.x=static_cast<int>(std::round(dst.x-camera.GetX()));
        const SDL_Rect src=GetPropSource("arch");architectureTexture.Render(renderer,dst,&src);
    }else{
        masonry(entry-10,234,12,166);masonry(entry+108,234,12,166);
        Box(renderer,entry-10,230,130,8,{129,114,139,255});
    }
    Box(renderer,entry+51,270,5,130,{61,58,73,255});
    Box(renderer,entry-2,395,115,5,{137,127,139,255});
}

void Engine::RenderCathedralApproachTrail(){
    if(artPolishTexture.IsLoaded())return; // Path stones are now part of the textured terrain pass.
    if(currentRoom!=20)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    const int first=std::max(0,static_cast<int>(std::floor(camera.GetX()/16))*16-16);
    const int last=std::min(room.width,static_cast<int>(camera.GetX())+1296);
    for(int world=first;world<last;world+=16){
        float top=0;if(!TerrainSurfaceAt(room.terrain,world+4.0f,top))continue;
        const int x=static_cast<int>(std::round(world-camera.GetX()));
        const int y=static_cast<int>(std::round(top));const unsigned n=Hash(world/16);
        // Broken stonework embedded in grass follows the exact physical slope.
        if(n%4!=0){
            Box(renderer,x,y,8,4,{114,109,91,255});
            Box(renderer,x,y,8,1,{155,148,118,255});
            Box(renderer,x+1,y+4,7,2,{71,65,53,255});
        }
        if(n%9==0&&world<2800){
            Box(renderer,x+9,y-5,2,5,{94,121,65,255});
            Box(renderer,x+8,y-6,4,2,{164,153,103,255});
        }
    }
}


