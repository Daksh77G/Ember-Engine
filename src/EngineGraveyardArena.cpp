#include "Engine.h"
#include <cmath>

void Engine::ResetGraveyardArena(){
    graveyardArenaTriggered=false;
    graveyardIntroTime=-1.0f;
    graveyardSkullAwake=false;
    graveboundCombat=GraveboundCombatState();
    graveyardArenaFocusActive=false;
    camera.ClearFocus();
    if (currentRoom == 5 && graveboundDefeated) {
        graveyardArenaTriggered = true;
        graveyardIntroTime = 4.8f;
        graveyardSkullAwake = true;
        graveboundCombat.health = 0;
        graveboundCombat.phase = GraveboundPhase::DEFEATED;
        graveboundCombat.phaseTime = 3.0f;
    }
}

void Engine::UpdateGraveyardArena(){
    if(currentRoom!=5){
        if(graveyardArenaFocusActive)ResetGraveyardArena();
        return;
    }
    if(!graveyardArenaTriggered && player.isGrounded && player.currentState==PlayerState::IDLE &&
       player.x>=1540.0f && player.x<=2220.0f){
        graveyardArenaTriggered=true;
        graveyardArenaFocusActive=true;
        BeginGraveyardIntro();
    }
    if(graveyardArenaFocusActive){
        if(player.x<1420.0f || player.x>2440.0f){
            graveyardArenaFocusActive=false;
            camera.ClearFocus();
        }else{
            // Preview framing only. The cinematic and arena gates come later.
            camera.SetFocus(1320.0f);
        }
    }
}

void Engine::RenderGraveyardArenaMarker(){
    if(currentRoom!=5)return;
    const int center=static_cast<int>(2140.0f-camera.GetX());
    if(center < -150 || center>1430)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer,24,22,32,100);
    for(int i=0;i<5;++i){
        SDL_Rect soil={center-75+i*8,620+i,150-i*16,2};
        SDL_RenderFillRect(renderer,&soil);
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer,35,30,43,255);
    SDL_RenderDrawLine(renderer,center-62,622,center-21,626);
    SDL_RenderDrawLine(renderer,center-21,626,center+5,621);
    SDL_RenderDrawLine(renderer,center+5,621,center+45,625);
    SDL_RenderDrawLine(renderer,center-21,626,center-33,633);
    SDL_RenderDrawLine(renderer,center+5,621,center+19,617);
}



