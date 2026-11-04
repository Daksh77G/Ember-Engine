#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float INTRO_DURATION=4.8f;
void Box(SDL_Renderer* r,int x,int y,int w,int h,SDL_Color c,bool groundClip=false){
    if(groundClip){if(y>=620)return;h=std::min(h,620-y);}
    if(w<=0||h<=0)return;
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
void Ellipse(SDL_Renderer* r,int x,int y,int rx,int ry,SDL_Color c){
    for(int row=-ry;row<=ry;row+=3){
        const float v=1.0f-static_cast<float>(row*row)/(ry*ry);
        const int half=static_cast<int>(rx*std::sqrt(std::max(0.0f,v)));
        Box(r,x-half,y+row,half*2+1,3,c,true);
    }
}
}

bool Engine::IsGraveyardIntroActive() const {
    return currentRoom==5 && graveyardIntroTime>=0.0f && !graveyardSkullAwake && !graveboundDefeated;
}
void Engine::BeginGraveyardIntro(){
    if (graveboundDefeated) return;
    const bool replay = graveboundIntroSeen;
    graveboundIntroSeen = true;
    graveyardIntroTime = replay ? 3.6f : 0.0f;
    graveyardSkullAwake = false;
    if (!replay) SaveGame();
    player.moveLeft=false;player.moveRight=false;
    player.ClearJumpBuffer();player.coyoteTimer=0.0f;
    player.velocityY=0.0f;player.currentState=PlayerState::IDLE;
    player.isAttackActive=false;player.stateTimer=0.0f;
    camera.SetFocus(1320.0f);
}
void Engine::AdvanceGraveyardIntro(double deltaTime){
    if(!IsGraveyardIntroActive())return;
    graveyardIntroTime=std::min(INTRO_DURATION,graveyardIntroTime+
        std::max(0.0f,static_cast<float>(deltaTime)));
    player.moveLeft=false;player.moveRight=false;
    player.ClearJumpBuffer();player.coyoteTimer=0.0f;
    player.velocityY=0.0f;
    camera.SetFocus(1320.0f);
    camera.Follow(player.x,Player::SIZE,1280,room.width);
    const float shake=graveyardIntroTime>.65f&&graveyardIntroTime<3.8f
        ? std::sin(graveyardIntroTime*73.0f)*1.8f : 0.0f;
    camera.SetShake(polish.shakeEnabled?shake:0.0f);
    if(graveyardIntroTime>=INTRO_DURATION){
        graveyardSkullAwake=true;
        camera.SetShake(0.0f);
        playerHurtTimer=std::max(playerHurtTimer,1.0f);
    }
}

void Engine::RenderGraveboundIntroWorld(){
    if(currentRoom!=5||graveyardIntroTime<.65f)return;
    const float t=graveyardIntroTime;
    if(graveboundCombat.phase==GraveboundPhase::DEFEATED && graveboundCombat.phaseTime>=1.4f)return;
    const float rise=std::clamp((t-1.4f)/2.6f,0.0f,1.0f);
    const float eased=rise*rise*(3.0f-2.0f*rise);
    const int x=static_cast<int>(2140.0f-camera.GetX());
    const int top=static_cast<int>(408.0f+(1.0f-eased)*240.0f+GetGraveboundVisualLift());
    const float eyes=std::clamp((t-3.6f)/.8f,0.0f,1.0f)*(graveboundCombat.health>0?1.0f:std::max(0.0f,1.0f-graveboundCombat.phaseTime/1.4f));

    if(rise>0.0f){
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
        Ellipse(renderer,x,top+80,108,84,{44,35,60,255});
        Ellipse(renderer,x,top+78,100,77,graveboundCombat.hitFlash>0?SDL_Color{225,211,238,255}:SDL_Color{164,155,174,255});
        Box(renderer,x-71,top+135,142,67,{142,133,155,255},true);
        Box(renderer,x-61,top+188,122,22,{126,116,143,255},true);
        Box(renderer,x-77,top+115,25,39,{122,111,145,255},true);
        Box(renderer,x+54,top+115,25,39,{116,107,137,255},true);
        for(int row=0;row<40;row+=3){
            Box(renderer,x-71+row/8,top+74+row,53-row/9,3,{28,22,42,255},true);
            Box(renderer,x+20,top+74+row,53-row/9,3,{28,22,42,255},true);
        }
        for(int row=0;row<28;row+=3){
            const int half=3+row/3;
            Box(renderer,x-half,top+116+row,half*2+1,3,{46,35,59,255},true);
        }
        Box(renderer,x-59,top+158,118,18,{37,28,49,255},true);
        for(int tooth=0;tooth<7;++tooth){
            Box(renderer,x-53+tooth*16,top+153,11,16,{179,169,184,255},true);
            Box(renderer,x-52+tooth*16,top+177,10,12,{156,145,168,255},true);
        }
        SDL_SetRenderDrawColor(renderer,79,63,102,255);
        if(top+58<620){
            SDL_RenderDrawLine(renderer,x-13,top+9,x+4,top+31);
            SDL_RenderDrawLine(renderer,x+4,top+31,x-5,top+57);
            SDL_RenderDrawLine(renderer,x+4,top+31,x+22,top+37);
        }
        if(eyes>0.0f){
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_ADD);
            const Uint8 alpha=static_cast<Uint8>(eyes*230);
            for(int side : {-1,1}){
                const int eyeX=x+side*44;
                Ellipse(renderer,eyeX,top+94,19,13,{153,77,245,static_cast<Uint8>(alpha/2)});
                Ellipse(renderer,eyeX,top+94,9,8,{222,171,255,alpha});
                Box(renderer,eyeX-2,top+90,4,8,{245,226,255,alpha},true);
            }
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
        }
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        for(int i=0;i<16;++i){
            const float angle=frontend.clock*.65f+i*0.9f;
            const int px=x+static_cast<int>(std::cos(angle)*(110+i%3*9));
            const int py=top+112+static_cast<int>(std::sin(angle)*77);
            Box(renderer,px,py,2+i%2,3,{164,98,230,static_cast<Uint8>(55*rise)},true);
        }
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    }
    if(!graveyardSkullAwake){
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        const float fade=1.0f-std::clamp((t-3.9f)/.9f,0.0f,1.0f);
        for(int i=0;i<32;++i){
            const float life=std::fmod(t*55.0f+i*13.0f,95.0f)/95.0f;
            const int px=x-115+(i*43)%230+static_cast<int>((life-.5f)*(i%2?45:-45));
            const int py=612-static_cast<int>(life*65);
            const int size=3+(i%3)*2;
            Box(renderer,px,py,size,size,{123,111,135,
                static_cast<Uint8>(fade*(1-life)*95)});
        }
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    }
}

void DrawPixelString(SDL_Renderer*,const char*,int,int,int);
void Engine::RenderGraveboundIntroUI(){
    if(currentRoom!=5||graveyardIntroTime<4.2f||player.x<1400||player.x>2600)return;
    if(graveboundCombat.health==0 && graveboundCombat.phaseTime>=2.4f)return;
    DrawPixelString(renderer,graveboundCombat.health>0?"THE GRAVEBOUND":"THE GRAVEBOUND RESTS",graveboundCombat.health>0?514:469,617,12);
    SDL_Rect back={190,650,900,15},fill={193,653,894*graveboundCombat.health/GraveboundCombatState::MAX_HEALTH,9};
    SDL_SetRenderDrawColor(renderer,29,22,39,255);SDL_RenderFillRect(renderer,&back);
    SDL_SetRenderDrawColor(renderer,127,77,163,255);SDL_RenderFillRect(renderer,&fill);
    SDL_SetRenderDrawColor(renderer,178,139,190,255);SDL_RenderDrawRect(renderer,&back);
}



