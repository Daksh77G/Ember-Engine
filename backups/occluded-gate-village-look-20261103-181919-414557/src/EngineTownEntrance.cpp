#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

void DrawNarrativeText(SDL_Renderer*,const std::string&,int,int,int,SDL_Color);
namespace {
Uint8 townLayerAlpha=255;
int townYShift=0;
unsigned Grain(int x){
    std::uint32_t v=static_cast<std::uint32_t>(x)*374761393u;
    v=(v^(v>>13))*1274126177u;return v^(v>>16);
}
void Box(SDL_Renderer* r,int x,int y,int w,int h,SDL_Color c){
    if(w<=0||h<=0||x+w < -20||x>1300)return;
    y+=townYShift;c.a=static_cast<Uint8>(static_cast<unsigned>(c.a)*townLayerAlpha/255);
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
void Line(SDL_Renderer* r,int ax,int ay,int bx,int by,SDL_Color c){
    ay+=townYShift;by+=townYShift;c.a=static_cast<Uint8>(static_cast<unsigned>(c.a)*townLayerAlpha/255);
    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderDrawLine(r,ax,ay,bx,by);
}
void Timber(SDL_Renderer* r,int x,int y,int w,int h,int seed){
    Box(r,x,y,w,h,{65,53,47,255});
    Box(r,x+2,y,w-5,h,{87,70,55,255});
    Box(r,x+3,y,3,h,{113,91,67,255});
    Box(r,x+w-5,y,4,h,{40,37,36,255});
    if(w<16||h<36)return;
    for(int i=0;i<3;++i){
        const unsigned n=Grain(seed+i*31);
        const int xx=x+7+static_cast<int>(n%static_cast<unsigned>(std::max(1,w-13)));
        const int yy=y+8+static_cast<int>((n>>9)%static_cast<unsigned>(std::max(1,h-35)));
        Line(r,xx,yy,xx-2,yy+24,{50,43,38,255});
    }
}
void Roof(SDL_Renderer* r,int x,int y,int w,int rise){
    for(int row=0;row<=rise;row+=2){
        const int half=std::max(2,w*row/(rise*2));
        Box(r,x+w/2-half,y+row,half*2,2,{38,40,44,255});
        if(row%12==0)Box(r,x+w/2-half,y+row,half*2,2,{62,61,59,255});
    }
    Box(r,x-5,y+rise,w+10,7,{31,33,36,255});
}
void Fence(SDL_Renderer* r,float camera,int left,int right,int height){
    const int first=std::max(left,left+static_cast<int>(std::floor((camera-left-30)/24))*24);
    for(int world=first;world<right&&world-camera<1310;world+=24){
        const int x=static_cast<int>(std::round(world-camera));
        const unsigned n=Grain(world);
        const int top=620-height-static_cast<int>(n%15);
        Timber(r,x,top+9,21,620-top-9,world);
        for(int row=0;row<9;++row){const int half=2+row;
            Box(r,x+10-half,top+row,half*2,1,{76,62,50,255});}
    }
    const int sx=static_cast<int>(std::round(left-camera));
    Box(r,sx,620-height+45,right-left,8,{46,41,38,255});
    Box(r,sx,588,right-left,10,{48,41,37,255});
}
void House(SDL_Renderer* r,float camera,int world,int width,int wallHeight,int roofRise){
    const int x=static_cast<int>(std::round(world-camera));
    if(x+width<0||x>1280)return;
    const int top=620-wallHeight;
    Box(r,x,top,width,wallHeight,{64,61,59,255});
    for(int row=top+8;row<620;row+=24){
        Box(r,x+5,row,width-10,2,{48,48,48,255});
    }
    for(int offset=8;offset<width;offset+=54)Timber(r,x+offset,top,9,wallHeight,world+offset);
    Timber(r,x+5,top+wallHeight/2,width-10,9,world+17);
    Roof(r,x-12,top-roofRise,width+24,roofRise);
    for(int offset=36;offset<width-20;offset+=100){
        Box(r,x+offset,top+38,31,47,{29,32,35,255});
        Box(r,x+offset+3,top+41,25,40,{47,51,51,255});
        Box(r,x+offset+14,top+41,3,40,{78,67,55,255});
        Box(r,x+offset+3,top+61,25,3,{78,67,55,255});
    }
    Box(r,x+width/2-22,557,44,63,{32,33,34,255});
    Box(r,x+width/2-25,553,50,5,{83,69,54,255});
}
void Lamp(SDL_Renderer* r,int x,int y,float clock){
    const float pulse=.9f+std::sin(clock*2.3f)*.1f;
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    for(int layer=4;layer>=1;--layer){
        const int radius=layer*8;
        Box(r,x-radius,y+16-radius,radius*2,radius*2,
            {220,145,66,static_cast<Uint8>((5-layer)*3*pulse)});
    }
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    Box(r,x-1,y-18,3,18,{41,39,38,255});
    Box(r,x-11,y-2,22,5,{37,36,37,255});
    Box(r,x-9,y+3,18,26,{38,36,35,255});
    Box(r,x-6,y+6,12,20,{181,117,56,255});
    Box(r,x-3,y+10,6,13,{237,187,102,255});
    Box(r,x-10,y+29,20,5,{34,33,35,255});
    Box(r,x-1,y+3,2,28,{67,54,42,255});
}
}

void Engine::UpdateTownEntrance(){
    if(currentRoom!=6||!room.naturalTerrain||room.width<5600){townEntranceRevealed=false;return;}
    if(player.x<3800.0f){
        if(townEntranceRevealed)currentAreaName=room.name.c_str();
        townEntranceRevealed=false;
    }else if(player.x>=4250.0f&&!townEntranceRevealed){
        townEntranceRevealed=true;currentAreaName="THE TIMBER GATE";areaTitleCardTimer=2.5f;
    }
}

void Engine::RenderTownEntranceBackdrop(){
    if(currentRoom==7){RenderTownInteriorBackdrop();return;}
    if(currentRoom!=6||room.width<5600||camera.GetX()+1280<3780)return;
    const float cameraX=camera.GetX();
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    House(renderer,cameraX,4760,232,210,84);
    House(renderer,cameraX,5070,285,246,96);
    House(renderer,cameraX,5400,205,190,75);
    Fence(renderer,cameraX,3876,4320,158);
    Fence(renderer,cameraX,4644,4884,148);
    Fence(renderer,cameraX,4940,5564,66);
    const int gate=static_cast<int>(std::round(4324-cameraX));
    Timber(renderer,gate,327,44,293,4324);
    Timber(renderer,gate+276,327,44,293,4600);
    Timber(renderer,gate-10,330,340,28,4397);
    Roof(renderer,gate-34,273,388,57);
    for(int post:{gate,gate+276}){
        for(int y:{371,492,588}){
            Box(renderer,post-3,y,50,12,{44,43,44,255});
            Box(renderer,post+2,y+2,40,2,{96,91,83,255});
            Box(renderer,post+5,y+6,3,3,{126,116,95,255});
            Box(renderer,post+34,y+6,3,3,{126,116,95,255});
        }
    }
    for(int i=0;i<5;++i){
        const int x=gate+38+i*6;
        Line(renderer,x,385+i*8,x+60,355,{59,50,43,255});
        Line(renderer,gate+282-i*6,385+i*8,gate+222,355,{59,50,43,255});
    }
    Box(renderer,gate+63,361,194,39,{48,41,37,255});
    Box(renderer,gate+66,364,188,3,{121,96,66,255});
    DrawNarrativeText(renderer,"OLD ROAD",gate+113,376,2,{186,164,128,255});
    // Small iron bell: a quiet visual echo of the Gravekeeper's silent bells.
    Box(renderer,gate+158,401,3,16,{58,52,46,255});
    for(int row=0;row<14;++row){int half=4+row/3;
        Box(renderer,gate+159-half,417+row,half*2,1,{101,88,66,255});}
    Box(renderer,gate+148,431,23,4,{58,54,49,255});
    Box(renderer,gate+158,434,3,5,{111,96,69,255});
    Lamp(renderer,gate-17,413,shrineGlowTimer);
    Lamp(renderer,gate+337,413,shrineGlowTimer);
    // Weathered vines remain decoration, never an invisible collision wall.
    for(int i=0;i<8;++i){
        Box(renderer,gate+2+i%3*3,511+i*13,4,15,{48,67,42,255});
        Box(renderer,gate-2+i%4*3,518+i*13,8,3,{66,82,47,255});
    }
}

void Engine::RenderTownEntranceRoad(){
    if(currentRoom==7){RenderTownInteriorRoad();return;}
    if(currentRoom!=6||!room.naturalTerrain||room.width<5600)return;
    const int first=std::max(3860,static_cast<int>(std::floor(camera.GetX()/4))*4-4);
    const int last=std::min(room.width,static_cast<int>(camera.GetX())+1288);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    for(int world=first;world<last;world+=4){
        const int x=static_cast<int>(std::round(world-camera.GetX()));
        const unsigned n=Grain(world/16);
        Box(renderer,x,620,4,15,{87,71,56,255});
        Box(renderer,x,620,4,2,{108,91,68,255});
        if(world%20==0)Box(renderer,x,625+static_cast<int>(n%5),7,2,{55,48,41,255});
        if(world%52==0)Box(renderer,x,623,4,2,{139,121,91,255});
    }
}

void Engine::RenderTownEntranceForeground(){
    if(currentRoom==7){RenderTownInteriorForeground();return;}
    if(currentRoom!=6||room.width<5600)return;
    const int gate=static_cast<int>(std::round(4324-camera.GetX()));
    if(gate+400<0||gate>1280)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    // Low foreground footings let the player pass visibly through the gateway.
    for(int post:{gate,gate+276}){
        Box(renderer,post-5,610,54,10,{54,51,47,255});
        Box(renderer,post-3,609,50,3,{94,87,73,255});
    }
}

// SEPARATE_TOWN_V1: three explicit depth passes, all before HUD/presentation.
void Engine::RenderTownInteriorSky(){
    if(currentRoom!=7)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    for(int y=0;y<720;y+=4){
        const float t=y/720.0f;
        Box(renderer,0,y,1280,4,{static_cast<Uint8>(43+26*t),
            static_cast<Uint8>(53+29*t),static_cast<Uint8>(68+28*t),255});
    }
    // Distant rooftops replace the causeway's foreground forest.
    for(int i=-1;i<15;++i){
        const int x=i*175-static_cast<int>(camera.GetX()*.18f);
        const int top=322+(i+16)%4*24;
        const int width=160;
        Box(renderer,x,top+52,width,720-top-52,{41,47,54,255});
        for(int row=0;row<54;row+=2){
            const int half=width*row/108;
            Box(renderer,x+width/2-half,top+row,half*2,2,{41,47,54,255});
        }
    }
}

void Engine::RenderTownInteriorBackdrop(){
    if(currentRoom!=7)return;
    const float c=camera.GetX();
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    House(renderer,c,360,250,205,80);
    House(renderer,c,790,290,242,93);
    House(renderer,c,1800,318,250,92);
    House(renderer,c,2670,282,215,87);
    House(renderer,c,3130,244,228,81);
    // Low rear street, doorsteps, and side alleys are visual depth, not walls.
    const int first=std::max(0,static_cast<int>(c/48)*48-48);
    for(int world=first;world<room.width&&world<c+1328;world+=48){
        const int x=static_cast<int>(std::round(world-c));
        Box(renderer,x,590,46,17,{69,65,60,255});
        Box(renderer,x,590,46,2,{91,83,71,255});
    }
    for(int world:{640,1160,2140,3020}){
        const int x=static_cast<int>(std::round(world-c));
        Box(renderer,x,579,60,8,{89,79,64,255});
        Box(renderer,x-5,587,70,8,{71,65,57,255});
    }
    // The west gate on the inside marks the return route.
    const int gate=static_cast<int>(std::round(90-c));
    Timber(renderer,gate,355,30,265,90);
    Timber(renderer,gate+120,355,30,265,210);
    Timber(renderer,gate-8,349,166,23,91);
    DrawNarrativeText(renderer,"WILDS",gate+40,384,2,{182,163,133,255});
}

void Engine::RenderTownInteriorRoad(){
    if(currentRoom!=7)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    Box(renderer,0,620,1280,100,{63,58,50,255});
    const int first=std::max(0,static_cast<int>(std::floor(camera.GetX()/48))*48-48);
    for(int row=0;row<5;++row){
        const int y=620+row*22;
        for(int world=first;world<room.width+48&&world<camera.GetX()+1328;world+=48){
            const int offset=row%2?24:0;
            const int x=static_cast<int>(std::round(world-camera.GetX()))-offset;
            const unsigned n=Grain(world/48+row*97);
            const int v=static_cast<int>(n%8);
            Box(renderer,x,y,48,22,{49,47,44,255});
            Box(renderer,x+1,y+1,45,19,{static_cast<Uint8>(82+v),
                static_cast<Uint8>(74+v),static_cast<Uint8>(62+v),255});
            Box(renderer,x+1,y+1,45,2,{109,97,78,255});
        }
    }
    // A continuous worn lane along the real walkable surface (y=620).
    Box(renderer,0,620,1280,3,{126,109,81,255});
}

void Engine::RenderTownInteriorForeground(){
    if(currentRoom!=7)return;
    const float center=player.x+32;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    const int positions[3]={1050,2250,3290};
    const int widths[3]={280,310,255};
    for(int i=0;i<3;++i){
        const int x=positions[i],w=widths[i];
        if(x+w<camera.GetX()-30||x>camera.GetX()+1310)continue;
        const float outside=std::max({static_cast<float>(x)-center,center-(x+w),0.0f});
        const float opacity=70+170*std::clamp(outside/110.0f,0.0f,1.0f);
        townLayerAlpha=static_cast<Uint8>(opacity);townYShift=44;
        House(renderer,camera.GetX(),x,w,205+i%2*28,78);
    }
    townLayerAlpha=255;townYShift=0;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}
