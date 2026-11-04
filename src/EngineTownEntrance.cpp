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
    // Near palisade is deliberately in FRONT of the actor, hiding the gate crossing.
    Box(renderer,static_cast<int>(4644-camera.GetX()),468,240,152,{48,42,36,255});
    Fence(renderer,camera.GetX(),4644,4884,148);
    // Low foreground footings let the player pass visibly through the gateway.
    for(int post:{gate,gate+276}){
        Box(renderer,post-5,610,54,10,{54,51,47,255});
        Box(renderer,post-3,609,50,3,{94,87,73,255});
    }
}


// REFERENCE_VILLAGE_V2: plaster, stone, timber, mixed roofs, planted road edges.
namespace {
void Meadow(SDL_Renderer* r,int x,int y,int w,int seed){
    Box(r,x,y,w,13,{86,113,66,255});
    for(int offset=0;offset<w;offset+=12){
        const unsigned n=Grain(seed+offset);
        Box(r,x+offset,y-2-static_cast<int>(n%4),12,7,{114,141,78,255});
        if(n%5==0)Box(r,x+offset+4,y-5,3,3,{177,170,102,255});
    }
}
void VillageRoof(SDL_Renderer* r,int x,int y,int w,int rise,int style){
    const SDL_Color base=style==0?SDL_Color{128,92,62,255}:SDL_Color{66,87,99,255};
    for(int row=0;row<=rise;row+=3){
        const int half=std::max(2,w*row/(rise*2));
        Box(r,x+w/2-half,y+row,half*2,3,base);
        if(row%12==0){
            Box(r,x+w/2-half,y+row,half*2,2,
                style==0?SDL_Color{183,139,92,255}:SDL_Color{113,139,148,255});
        }
    }
    for(int row=16;row<rise;row+=16){
        const int half=w*row/(rise*2);
        for(int offset=-half+12;offset<half;offset+=29){
            Line(r,x+w/2+offset,y+row-9,x+w/2+offset-3,y+row,
                style==0?SDL_Color{98,74,54,255}:SDL_Color{46,66,80,255});
        }
    }
    Box(r,x-7,y+rise,w+14,6,{79,66,52,255});
    Box(r,x-6,y+rise,w+12,2,{166,132,89,255});
}
void VillageHouse(SDL_Renderer* r,float camera,int world,int width,int height,int style){
    const int x=static_cast<int>(std::round(world-camera));
    if(x+width < -30||x>1310)return;
    const int top=620-height;
    Box(r,x,top,width,height,{183,175,143,255});
    Box(r,x+5,top+8,width-10,height-8,{204,195,159,255});
    for(int row=top+14;row<620;row+=25){
        const int stagger=((row-top)/25)%2?20:0;
        for(int col=5;col<width-10;col+=43){
            const int xx=x+col+stagger;
            if(xx+36>x+width-5)continue;
            Box(r,xx,row,36,18,{static_cast<Uint8>(186+(col%3)*4),
                static_cast<Uint8>(184+(col%3)*3),155,255});
            Box(r,xx+2,row,32,2,{219,210,176,255});
        }
    }
    for(int offset=4;offset<width;offset+=width/2){
        Box(r,x+offset,top,9,height,{106,87,62,255});
        Box(r,x+offset+1,top,2,height,{164,137,91,255});
    }
    Box(r,x,top+height/2,width,9,{106,86,60,255});
    Box(r,x,top+height/2, width,2,{163,135,91,255});
    // Broad diagonal timber braces distinguish these from plain rectangular huts.
    for(int k=0;k<5;++k){
        Line(r,x+12+k,top+10,x+width/2-7+k,top+height/2-3,{115,92,62,255});
        Line(r,x+width-12-k,top+10,x+width/2+7-k,top+height/2-3,{115,92,62,255});
    }
    VillageRoof(r,x-12,top-82,width+24,82,style%2);
    // Chimney and a dark recessed window.
    Box(r,x+width-48,top-66,20,42,{159,155,128,255});
    Box(r,x+width-52,top-68,28,6,{195,184,149,255});
    Box(r,x+width-80,top+32,46,55,{100,87,64,255});
    Box(r,x+width-75,top+37,36,45,{50,67,67,255});
    Box(r,x+width-59,top+37,4,45,{159,134,87,255});
    Box(r,x+width-75,top+57,36,4,{159,134,87,255});
    Box(r,x+width-86,top+86,58,5,{140,114,76,255});
    const int door=x+30;
    Box(r,door-5,550,56,70,{126,105,73,255});
    Box(r,door,555,46,65,{139,111,72,255});
    for(int i=7;i<46;i+=10)Box(r,door+i,558,2,60,{106,87,61,255});
    Box(r,door+2,570,40,5,{75,77,64,255});
    Box(r,door+2,605,40,5,{75,77,64,255});
    Box(r,door+34,589,4,4,{58,67,62,255});
    Box(r,door-4,617,54,4,{168,158,126,255});
    Meadow(r,x-15,615,42,world);Meadow(r,x+width-28,615,50,world+19);
}
}

void Engine::RenderTownInteriorSky(){
    if(currentRoom!=7)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    for(int y=0;y<720;y+=4){float t=y/720.0f;
        Box(renderer,0,y,1280,4,{static_cast<Uint8>(88+49*t),
            static_cast<Uint8>(153+29*t),static_cast<Uint8>(176+12*t),255});}
    for(int layer=0;layer<3;++layer){
        const float speed=.06f+layer*.055f;
        for(int x=0;x<1280;x+=8){
            const float world=x+camera.GetX()*speed;
            const int top=200+layer*95+static_cast<int>(std::sin(world*.006f+layer)*61+
                std::sin(world*.013f)*22);
            Box(renderer,x,top,8,720-top,{static_cast<Uint8>(99-layer*12),
                static_cast<Uint8>(151-layer*12),static_cast<Uint8>(155-layer*18),255});
        }
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    for(int i=0;i<6;++i){
        const int x=i*290-70-static_cast<int>(camera.GetX()*.035f);
        Box(renderer,x,142+i%3*27,150,10,{222,230,208,80});
        Box(renderer,x+25,134+i%3*27,90,12,{231,236,215,70});
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}

void Engine::RenderTownInteriorBackdrop(){
    if(currentRoom!=7)return;
    const float c=camera.GetX();
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    // Rear lane and planted verges link the varied building silhouettes.
    Box(renderer,0,553,1280,67,{98,125,69,255});
    Box(renderer,0,582,1280,19,{163,143,98,255});
    VillageHouse(renderer,c,360,240,203,0);
    VillageHouse(renderer,c,770,270,260,1);
    VillageHouse(renderer,c,1810,300,241,0);
    VillageHouse(renderer,c,2680,280,213,1);
    VillageHouse(renderer,c,3140,235,224,0);
    for(int world=120;world<3600;world+=146){
        const int x=static_cast<int>(world-c);
        if(x < -80||x>1320)continue;
        Meadow(renderer,x,607,76,world);
    }
    const int gate=static_cast<int>(90-c);
    Timber(renderer,gate,360,30,260,90);Timber(renderer,gate+120,360,30,260,210);
    Timber(renderer,gate-8,351,166,25,91);
    DrawNarrativeText(renderer,"WILDS",gate+40,389,2,{207,188,145,255});
}

void Engine::RenderTownInteriorRoad(){
    if(currentRoom!=7)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    Box(renderer,0,620,1280,100,{94,87,66,255});
    Box(renderer,0,620,1280,14,{171,147,103,255});
    Box(renderer,0,634,1280,7,{111,128,69,255});
    const int first=std::max(0,static_cast<int>(camera.GetX()/36)*36-36);
    for(int world=first;world<room.width+36&&world<camera.GetX()+1320;world+=36){
        const int x=static_cast<int>(world-camera.GetX());const unsigned n=Grain(world);
        Box(renderer,x,625+static_cast<int>(n%4),5,2,{129,114,81,255});
        Box(renderer,x+12,633,15,4,{126,147,77,255});
        for(int row=0;row<3;++row){
            const int y=646+row*25;const int offset=row%2?15:0;
            Box(renderer,x-offset,y,32,22,{71,77,62,255});
            Box(renderer,x-offset+2,y+2,27,16,{109,112,85,255});
            Box(renderer,x-offset+3,y+2,24,3,{144,139,104,255});
        }
    }
}

void Engine::RenderTownInteriorForeground(){
    if(currentRoom!=7)return;
    const int positions[3]={1070,2250,3300};const int widths[3]={270,300,250};
    const float center=player.x+32;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    for(int i=0;i<3;++i){
        const int x=positions[i],w=widths[i];
        if(x+w<camera.GetX()-30||x>camera.GetX()+1310)continue;
        const float outside=std::max({static_cast<float>(x)-center,center-(x+w),0.0f});
        townLayerAlpha=static_cast<Uint8>(65+180*std::clamp(outside/110.0f,0.0f,1.0f));
        townYShift=43;VillageHouse(renderer,camera.GetX(),x,w,208+i%2*28,1);
    }
    townLayerAlpha=255;townYShift=0;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    // Near inner gate wall hides the reverse crossing as well.
    const int wall=static_cast<int>(-camera.GetX());
    Box(renderer,wall,456,140,164,{110,109,88,255});
    for(int y=458;y<620;y+=22){
        Box(renderer,wall,y,140,2,{150,145,113,255});
        for(int x=wall+(y/22%2)*24;x<wall+140;x+=48)Box(renderer,x,y,2,21,{80,85,72,255});
    }
}

// OCCLUDED_GATE_V2: the map swap happens only after a fully black frame.
void Engine::BeginTownGateTransition(const Door& door){
    if(townGateTransitionActive)return;
    townGatePendingDoor=door;townGateTransitionActive=true;townGateStage=0;townGateTime=0;
    player.moveLeft=false;player.moveRight=false;player.ClearJumpBuffer();player.coyoteTimer=0;
    player.currentState=PlayerState::IDLE;player.stateTimer=0;player.isAttackActive=false;
}

bool Engine::HandleTownGateTransitionEvent(const SDL_Event& event){
    if(!townGateTransitionActive)return false;
    if(event.type==SDL_KEYDOWN&&!event.key.repeat&&event.key.keysym.sym==SDLK_ESCAPE)OpenPauseMenu();
    return true;
}

void Engine::UpdateTownGateTransition(double deltaTime){
    if(!townGateTransitionActive)return;
    const float dt=std::clamp(static_cast<float>(deltaTime),0.0f,.05f);
    if(townGateStage==0){
        townGateTime=std::min(.20f,townGateTime+dt);
        if(townGateTime>=.20f){townGateStage=1;townGateTime=0;}
        return;
    }
    if(townGateStage==1){
        const Door destination=townGatePendingDoor;
        LoadRoom(destination.targetRoom);
        if(currentRoom!=destination.targetRoom){
            townGateTransitionActive=false;ShowActionFeedback("TOWN PATH UNAVAILABLE");return;
        }
        player.x=destination.spawnPlayerX;player.y=destination.spawnPlayerY;
        player.velocityY=0;player.currentState=PlayerState::IDLE;player.stateTimer=0;
        player.isAttackActive=false;player.isGrounded=false;player.ClearJumpBuffer();
        player.moveLeft=false;player.moveRight=false;
        camera.SnapTo(player.x,Player::SIZE,1280,room.width);
        townGateStage=2;townGateTime=0;
        return;
    }
    townGateTime=std::min(.24f,townGateTime+dt);
    if(townGateTime>=.24f){
        townGateTransitionActive=false;
        const Uint8* keys=SDL_GetKeyboardState(nullptr);
        player.moveLeft=keys&&(keys[SDL_SCANCODE_A]||keys[SDL_SCANCODE_LEFT]);
        player.moveRight=keys&&(keys[SDL_SCANCODE_D]||keys[SDL_SCANCODE_RIGHT]);
        if(player.moveRight&&!player.moveLeft)player.facingDirection=1;
        if(player.moveLeft&&!player.moveRight)player.facingDirection=-1;
    }
}

void Engine::RenderTownGateTransitionOverlay(){
    if(!townGateTransitionActive)return;
    const float opacity=townGateStage==1?1.0f:
        (townGateStage==0?townGateTime/.20f:1.0f-townGateTime/.24f);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    Box(renderer,0,0,1280,720,{4,6,9,static_cast<Uint8>(255*std::clamp(opacity,0.0f,1.0f))});
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}
