#include "Engine.h"
#include <algorithm>
#include <cmath>

void DrawNarrativeText(SDL_Renderer*,const std::string&,int,int,int,SDL_Color);
namespace {
const char* NAMES[]={"THE GATE WARDEN","THE ROAD MENDER","THE WEARY TRAVELER"};
const char* TOPICS[3][3]={
    {"About this gate.","What lies beyond?","Goodbye."},
    {"What are you repairing?","Why stay here?","Goodbye."},
    {"Where have you come from?","Any advice for the road?","Goodbye."}
};
const char* ANSWERS[3][2][2]={
    {{"The road is open. Keep your blade low beyond the timber.",
      "We mend the gate by day and listen to the woods by night."},
     {"A few roofs, a few stubborn souls. Enough to call a town.",
      "Rest your feet. The Wilds will still be waiting."}},
    {{"The road. Rain takes a little of it every night.",
      "If the path disappears, so do the people who need it."},
     {"Someone must keep a way back to the gate.",
      "Not every useful thing down here needs a blade."}},
    {{"West. Past stones that have forgotten their own names.",
      "I followed the lanterns. I tried not to hear the voices."},
     {"Take the high stones when the hollow fills with water.",
      "And speak to the living while you still have the chance."}}
};
void Box(SDL_Renderer* r,int x,int y,int w,int h,SDL_Color c){
    if(w<=0||h<=0)return;
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
float Feet(const Room& room,const TownResident& n){
    float y=620;TerrainSurfaceAt(room.terrain,n.x+22,y);return y;
}
}

void Engine::ResetTownResidents(){
    townDialogueOpen=false;townSpeaker=-1;townChoosing=true;townTopic=0;townLine=0;
    townResidents.clear();
    if(!room.naturalTerrain)return;
    if(currentRoom==6&&room.width>=5600){
        townResidents={{4240,4190,4300,34,.6f,0,0,1,0,false}};
    }else if(currentRoom==7){
        townResidents={
            {800,600,1120,28,1.4f,1,1,-1,0,false},
            {2380,2100,2800,38,.1f,2,2,1,0,false}
        };
    }
}

void Engine::UpdateTownResidents(double deltaTime){
    if((currentRoom!=6&&currentRoom!=7)||frontend.mode!=FrontendMode::PLAYING||townDialogueOpen||shrineState.menuOpen)return;
    const float dt=std::clamp(static_cast<float>(deltaTime),0.0f,.05f);
    for(TownResident& n:townResidents){
        n.moving=false;
        if(n.idle>0){n.idle=std::max(0.0f,n.idle-dt);continue;}
        const float next=n.x+n.direction*n.speed*dt;
        n.x=std::clamp(next,n.left,n.right);n.moving=true;n.walkClock+=dt;
        if(next<=n.left||next>=n.right){
            n.direction=-n.direction;n.moving=false;++n.turns;
            n.idle=.75f+((n.kind*7+n.turns)%5)*.25f;
        }
    }
}

int Engine::NearestTownResident() const {
    if((currentRoom!=6&&currentRoom!=7)||frontend.mode!=FrontendMode::PLAYING||shrineState.menuOpen||
        !player.isGrounded||player.currentState!=PlayerState::IDLE)return -1;
    int nearest=-1;float distance=105;
    for(size_t i=0;i<townResidents.size();++i){
        const TownResident& n=townResidents[i];
        if(std::abs(player.y+Player::SIZE-Feet(room,n))>20)continue;
        const float d=std::abs(player.x+32-(n.x+22));
        if(d<distance){distance=d;nearest=static_cast<int>(i);}
    }
    return nearest;
}

void Engine::CloseTownDialogue(){
    if(townSpeaker>=0&&townSpeaker<static_cast<int>(townResidents.size())){
        townResidents[townSpeaker].idle=.9f;townResidents[townSpeaker].moving=false;
    }
    townDialogueOpen=false;townSpeaker=-1;townChoosing=true;townLine=0;
    player.moveLeft=false;player.moveRight=false;player.ClearJumpBuffer();player.coyoteTimer=0;
}

bool Engine::HandleTownResidentEvent(const SDL_Event& event){
    if(townDialogueOpen){
        if(townSpeaker<0||townSpeaker>=static_cast<int>(townResidents.size())){
            CloseTownDialogue();return true;
        }
        if(event.type==SDL_KEYDOWN&&!event.key.repeat){
            const SDL_Keycode key=event.key.keysym.sym;
            if(key==SDLK_ESCAPE){CloseTownDialogue();return true;}
            if(townChoosing){
                if(key==SDLK_w||key==SDLK_UP)townTopic=(townTopic+2)%3;
                else if(key==SDLK_s||key==SDLK_DOWN)townTopic=(townTopic+1)%3;
                else if(key==SDLK_f||key==SDLK_RETURN||key==SDLK_KP_ENTER){
                    if(townTopic==2)CloseTownDialogue();
                    else {townChoosing=false;townLine=0;}
                }
            }else if(key==SDLK_f||key==SDLK_RETURN||key==SDLK_KP_ENTER){
                if(townLine==0)townLine=1;
                else {townChoosing=true;townLine=0;}
            }
        }
        return true;
    }
    if(event.type!=SDL_KEYDOWN||event.key.repeat||event.key.keysym.sym!=SDLK_f)return false;
    const int nearest=NearestTownResident();if(nearest<0)return false;
    townSpeaker=nearest;townDialogueOpen=true;townChoosing=true;townTopic=0;townLine=0;
    TownResident& n=townResidents[nearest];n.moving=false;
    n.direction=player.x+32>=n.x+22?1:-1;
    player.facingDirection=n.x+22>=player.x+32?1:-1;
    player.moveLeft=false;player.moveRight=false;player.ClearJumpBuffer();player.coyoteTimer=0;
    return true;
}

void Engine::RenderTownResidentsWorld(){
    if((currentRoom!=6&&currentRoom!=7))return;
    const SDL_Color coats[3]={{69,80,68,255},{111,83,58,255},{78,67,91,255}};
    for(const TownResident& n:townResidents){
        const int x=static_cast<int>(std::round(n.x-camera.GetX()));
        if(x < -90||x>1370)continue;
        const int foot=static_cast<int>(std::round(Feet(room,n)));
        const float gait=n.moving?std::sin(n.walkClock*9):0;
        const int bob=n.moving?static_cast<int>(std::abs(gait)*2):0;
        const int liftL=static_cast<int>(std::max(0.0f,gait)*4);
        const int liftR=static_cast<int>(std::max(0.0f,-gait)*4);
        lighting.ContactShadow(renderer,{x+4,foot-2,38,8},80);
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
        Box(renderer,x+9,foot-20-liftL,10,20,{38,35,36,255});
        Box(renderer,x+26,foot-20-liftR,10,20,{38,35,36,255});
        Box(renderer,x+6,foot-6-liftL,15,6,{48,41,37,255});
        Box(renderer,x+25,foot-6-liftR,15,6,{48,41,37,255});
        for(int row=0;row<39;row+=2){
            const int half=13+row/6;
            Box(renderer,x+22-half,foot-58+row-bob,half*2,2,coats[n.kind]);
        }
        Box(renderer,x+11,foot-31-bob,22,4,{48,41,37,255});
        Box(renderer,x+19,foot-31-bob,5,4,{149,123,79,255});
        Box(renderer,x+6,foot-54-bob,6,25,{55,50,46,255});
        Box(renderer,x+33,foot-54-bob,6,25,{55,50,46,255});
        Box(renderer,x+8,foot-81-bob,28,28,coats[n.kind]);
        const int face=x+13+n.direction*3;
        Box(renderer,face,foot-75-bob,18,17,{157,138,115,255});
        Box(renderer,face,foot-75-bob,18,4,{82,70,59,255});
        Box(renderer,face+(n.direction>0?12:3),foot-67-bob,3,3,{31,30,32,255});
        if(n.kind==0){
            Box(renderer,x+8,foot-82-bob,28,8,{99,100,96,255});
            Box(renderer,x+5,foot-75-bob,34,3,{56,59,59,255});
            const int staff=x+(n.direction>0?45:0);
            Box(renderer,staff,foot-92,3,92,{106,78,51,255});
            Box(renderer,staff-3,foot-98,9,12,{116,118,114,255});
            Box(renderer,staff,foot-104,3,7,{150,151,140,255});
        }else if(n.kind==1){
            Box(renderer,x+13,foot-51-bob,19,31,{138,112,77,255});
            Box(renderer,x+5,foot-83-bob,34,7,{94,75,55,255});
            Box(renderer,x+13,foot-88-bob,18,6,{110,88,62,255});
            Box(renderer,x+39,foot-40,3,19,{111,80,49,255});
            Box(renderer,x+34,foot-43,14,7,{124,121,110,255});
        }else{
            const int pack=x+(n.direction>0?-3:34);
            Box(renderer,pack,foot-61-bob,14,28,{100,77,56,255});
            Box(renderer,pack-2,foot-66-bob,18,9,{123,106,79,255});
            Box(renderer,pack+5,foot-63-bob,3,29,{55,48,41,255});
            Box(renderer,x+10,foot-58-bob,25,6,{110,101,112,255});
        }
    }
}

void Engine::RenderTownResidentsUI(){
    if((currentRoom!=6&&currentRoom!=7)||frontend.mode!=FrontendMode::PLAYING)return;
    if(!townDialogueOpen){
        const int near=NearestTownResident();if(near<0)return;
        const TownResident& n=townResidents[near];
        const int x=static_cast<int>(n.x+22-camera.GetX());
        const int y=static_cast<int>(Feet(room,n))-120;
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        Box(renderer,x-87,y,174,25,{15,14,22,205});
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
        DrawNarrativeText(renderer,"F TALK",x-36,y+6,2,{233,216,183,255});
        DrawNarrativeText(renderer,NAMES[n.kind],x-75,y-17,1,{205,194,177,255});
        return;
    }
    if(townSpeaker<0||townSpeaker>=static_cast<int>(townResidents.size()))return;
    const int kind=townResidents[townSpeaker].kind;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    Box(renderer,0,0,1280,720,{7,7,14,110});
    Box(renderer,150,375,980,303,{30,27,37,240});
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    Box(renderer,150,375,980,3,{161,126,81,255});
    DrawNarrativeText(renderer,NAMES[kind],188,401,3,{229,206,166,255});
    if(townChoosing){
        for(int i=0;i<3;++i){
            const int y=465+i*46;
            if(i==townTopic){
                SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
                Box(renderer,174,y-7,932,32,{115,95,116,110});
                SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
                Box(renderer,174,y-7,3,32,{222,173,105,255});
            }
            DrawNarrativeText(renderer,TOPICS[kind][i],193,y,2,
                i==townTopic?SDL_Color{242,215,178,255}:SDL_Color{202,192,197,255});
        }
        DrawNarrativeText(renderer,"W/S SELECT   F / ENTER CONFIRM   ESC CLOSE",188,636,2,{166,152,154,255});
    }else{
        DrawNarrativeText(renderer,ANSWERS[kind][std::clamp(townTopic,0,1)][std::clamp(townLine,0,1)],
            188,482,2,{225,215,210,255});
        DrawNarrativeText(renderer,townLine==0?"F / ENTER NEXT   ESC CLOSE":"F / ENTER BACK   ESC CLOSE",
            188,636,2,{166,152,154,255});
    }
}
