#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <string>

void DrawPixelString(SDL_Renderer*,const char*,int,int,int);
void DrawNarrativeText(SDL_Renderer*,const std::string&,int,int,int,SDL_Color);
namespace {
void Box(SDL_Renderer* r,int x,int y,int w,int h,SDL_Color c){
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
const char* Choices[]={
    "Who are you?",
    "What was that thing?",
    "What lies beyond the graveyard?",
    "I should have left it buried.",
    "Goodbye."
};
const char* Responses[4][2]={
    {"I kept these graves before the bells fell silent.",
     "Now I watch what refuses to stay buried."},
    {"A guardian once. A prisoner for much longer.",
     "You broke its chains. Whether that was mercy..."},
    {"The Mourning Wilds. The old road still runs east.",
     "Follow the lanterns. Do not follow the voices."},
    {"Perhaps. But regret is a poor weapon down here.",
     "Spend your Ash. Live long enough to choose again."}
};
}

float Engine::GetGravekeeperX() const {
    const float p=std::clamp((graveboundCombat.phaseTime-1.4f)/1.2f,0.0f,1.0f);
    return 2500.0f-150.0f*p*p*(3.0f-2.0f*p);
}
bool Engine::CanTalkToGravekeeper() const {
    return currentRoom==5 && graveboundDefeated && graveboundCombat.phaseTime>=2.6f &&
        !shrineState.menuOpen && !graveyardSignOpen && !IsGraveyardIntroActive() &&
        player.currentState==PlayerState::IDLE && player.isGrounded &&
        std::abs(player.x+32.0f-(GetGravekeeperX()+30.0f))<115.0f &&
        std::abs(player.y+64.0f-620.0f)<16.0f;
}
bool Engine::HandleGravekeeperEvent(const SDL_Event& event){
    if(gravekeeperDialogueOpen){
        if(event.type==SDL_KEYDOWN&&!event.key.repeat){
            const SDL_Keycode key=event.key.keysym.sym;
            if(key==SDLK_ESCAPE){
                gravekeeperDialogueOpen=false;
            }else if(gravekeeperChoosing){
                if(key==SDLK_w||key==SDLK_UP)gravekeeperChoice=(gravekeeperChoice+4)%5;
                else if(key==SDLK_s||key==SDLK_DOWN)gravekeeperChoice=(gravekeeperChoice+1)%5;
                else if(key==SDLK_f||key==SDLK_RETURN||key==SDLK_KP_ENTER){
                    if(gravekeeperChoice==4)gravekeeperDialogueOpen=false;
                    else {gravekeeperChoosing=false;gravekeeperLine=0;}
                }
            }else if(key==SDLK_f||key==SDLK_RETURN||key==SDLK_KP_ENTER){
                if(gravekeeperLine==0)gravekeeperLine=1;
                else {gravekeeperChoosing=true;gravekeeperLine=0;}
            }
            player.moveLeft=false;player.moveRight=false;
            player.ClearJumpBuffer();player.coyoteTimer=0.0f;
        }
        return true;
    }
    if(event.type==SDL_KEYDOWN&&!event.key.repeat&&event.key.keysym.sym==SDLK_f&&CanTalkToGravekeeper()){
        gravekeeperDialogueOpen=true;gravekeeperChoosing=true;
        gravekeeperChoice=0;gravekeeperLine=0;
        player.moveLeft=false;player.moveRight=false;
        player.ClearJumpBuffer();player.coyoteTimer=0;
        return true;
    }
    return false;
}

void Engine::RenderGravekeeperWorld(){
    if(currentRoom!=5||!graveboundDefeated||graveboundCombat.phaseTime<1.4f)return;
    const int x=static_cast<int>(GetGravekeeperX()-camera.GetX());
    if(x < -90 || x>1370)return;
    SDL_Rect shadow={x+2,617,58,9};lighting.ContactShadow(renderer,shadow,105);
    const int step=graveboundCombat.phaseTime<2.6f?static_cast<int>(std::sin(frontend.clock*12)*3):0;
    Box(renderer,x+18,602,10,18-step,{38,34,45,255});
    Box(renderer,x+35,602,9,18+step,{38,34,45,255});
    for(int row=0;row<46;row+=2){
        const int half=15+row/6;
        Box(renderer,x+30-half,563+row,half*2,2,{82,70,82,255});
    }
    Box(renderer,x+18,540,27,30,{65,54,72,255});
    Box(renderer,x+13,548,34,22,{65,54,72,255});
    Box(renderer,x+18,550,21,18,{27,24,35,255});
    Box(renderer,x+20,556,3,3,{195,180,159,255});
    Box(renderer,x+31,556,3,3,{195,180,159,255});
    Box(renderer,x+29,573,4,32,{114,91,86,255});
    Box(renderer,x+53,548,4,72,{102,75,54,255});
    Box(renderer,x+47,548,15,4,{102,75,54,255});
    Box(renderer,x+54,555,2,10,{118,98,77,255});
    Box(renderer,x+49,565,12,16,{45,36,42,255});
    Box(renderer,x+52,569,6,8,{239,172,88,255});
}

void Engine::RenderGravekeeperUI(){
    if(currentRoom!=5||!graveboundDefeated||frontend.mode!=FrontendMode::PLAYING)return;
    if(!gravekeeperDialogueOpen){
        if(CanTalkToGravekeeper()){
            const int x=static_cast<int>(GetGravekeeperX()+30-camera.GetX());
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
            Box(renderer,x-65,508,145,26,{10,8,17,205});
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
            DrawPixelString(renderer,"F TALK",x-48,516,9);
        }
        return;
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    Box(renderer,0,0,1280,720,{5,4,11,125});
    Box(renderer,140,335,1000,350,{30,26,40,205});
    Box(renderer,140,335,1000,3,{154,121,92,255});
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    DrawPixelString(renderer,"THE GRAVEKEEPER",180,362,12);
    if(gravekeeperChoosing){
        for(int i=0;i<5;++i){
            const int y=411+i*42;
            if(i==gravekeeperChoice){
                SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
                Box(renderer,166,y-6,948,33,{124,94,132,100});
                SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
                Box(renderer,166,y-6,3,33,{226,173,111,255});
            }
            DrawNarrativeText(renderer,Choices[i],185,y,3,
                i==gravekeeperChoice?SDL_Color{249,217,177,255}:SDL_Color{207,195,209,255});
        }
        DrawNarrativeText(renderer,"W/S SELECT   F / ENTER CONFIRM   ESC CLOSE",180,650,2,{163,148,160,255});
    }else{
        const int choice=std::clamp(gravekeeperChoice,0,3);
        const int line=std::clamp(gravekeeperLine,0,1);
        DrawNarrativeText(renderer,Responses[choice][line],180,450,3,{226,214,210,255});
        DrawNarrativeText(renderer,line==0?"F / ENTER NEXT   ESC CLOSE":"F / ENTER BACK   ESC CLOSE",
            180,650,2,{163,148,160,255});
    }
}

void Engine::RenderShrineControls(){
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    Box(renderer,0,0,1280,720,{8,6,15,175});
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    Box(renderer,260,105,760,510,{30,26,42,255});
    Box(renderer,260,105,760,4,{224,159,85,255});
    DrawPixelString(renderer,"CONTROLS",305,140,18);
    const char* controls[]={"A / D  MOVE","W  JUMP","E  ATTACK","SHIFT  DODGE",
        "HOLD Q  HEAL","R  SHRINE","F  READ OR TALK","ESC  PAUSE"};
    for(int i=0;i<8;++i)DrawPixelString(renderer,controls[i],305,210+i*39,12);
    DrawPixelString(renderer,"ENTER OR ESC TO RETURN",305,562,9);
}
