#include "Engine.h"
#include "Collision.h"
#include <algorithm>
#include <cmath>

float Engine::GetGraveboundVisualLift() const {
    if(!graveyardSkullAwake)return 0.0f;
    const float t=graveboundCombat.phaseTime;
    if(graveboundCombat.phase==GraveboundPhase::WINDUP){
        const float p=std::clamp(t,0.0f,1.0f);
        return -55.0f*p*p*(3.0f-2.0f*p);
    }
    if(graveboundCombat.phase==GraveboundPhase::IMPACT)
        return 6.0f*(1.0f-std::clamp(t/.18f,0.0f,1.0f));
    if(graveboundCombat.phase==GraveboundPhase::DEFEATED)
        return 240.0f*std::clamp(t/1.4f,0.0f,1.0f);
    return 0.0f;
}

bool Engine::UpdateGraveboundCombat(double deltaTime){
    if(currentRoom!=5||!graveyardSkullAwake)return false;
    const float dt=std::max(0.0f,static_cast<float>(deltaTime));
    graveboundCombat.hitFlash=std::max(0.0f,graveboundCombat.hitFlash-dt);
    if(graveboundCombat.phase==GraveboundPhase::DEFEATED){
        graveboundCombat.phaseTime+=dt;return false;
    }
    if(player.x<1400.0f||player.x>2600.0f){
        graveboundCombat.phase=GraveboundPhase::IDLE;
        graveboundCombat.phaseTime=0.0f;
        graveboundCombat.cooldown=1.25f;
        return false;
    }

    const float lift=GetGraveboundVisualLift();
    const SDL_Rect hurt={2042,static_cast<int>(500+lift),196,120};
    if(player.isAttackActive&&!graveboundCombat.hitByCurrentSwing&&
       Collision::Check(static_cast<float>(player.attackHitbox.x),
           static_cast<float>(player.attackHitbox.y),player.attackHitbox.w,player.attackHitbox.h,
           static_cast<float>(hurt.x),static_cast<float>(hurt.y),hurt.w,hurt.h)){
        graveboundCombat.hitByCurrentSwing=true;
        graveboundCombat.hitFlash=.10f;
        --graveboundCombat.health;
        player.soulEnergy=std::min(Player::MAX_SOUL,player.soulEnergy+20.0f);
        for(int i=0;i<8;++i)particles.push_back(Particle(
            static_cast<float>(std::clamp(player.attackHitbox.x+player.attackHitbox.w/2,2042,2238)),
            static_cast<float>(player.attackHitbox.y+20),
            static_cast<float>(player.facingDirection*(80+rand()%130)),
            static_cast<float>(rand()%190-120),.25f,{210,165,242,255}));
        if(graveboundCombat.health<=0){
            graveboundCombat.health=0;
            graveboundCombat.phase=GraveboundPhase::DEFEATED;
            graveboundCombat.phaseTime=0.0f;
            return false;
        }
    }

    graveboundCombat.phaseTime+=dt;
    if(graveboundCombat.phase==GraveboundPhase::IDLE){
        graveboundCombat.cooldown=std::max(0.0f,graveboundCombat.cooldown-dt);
        if(graveboundCombat.cooldown<=0.0f&&
           std::abs(player.x+Player::SIZE/2.0f-2140.0f)<330.0f){
            graveboundCombat.phase=GraveboundPhase::WINDUP;
            graveboundCombat.phaseTime=0.0f;
            graveboundCombat.attackHitPlayer=false;
        }
    }else if(graveboundCombat.phase==GraveboundPhase::WINDUP&&graveboundCombat.phaseTime>=1.0f){
        graveboundCombat.phase=GraveboundPhase::IMPACT;
        graveboundCombat.phaseTime=0.0f;
    }else if(graveboundCombat.phase==GraveboundPhase::IMPACT&&graveboundCombat.phaseTime>=.18f){
        graveboundCombat.phase=GraveboundPhase::RECOVERY;
        graveboundCombat.phaseTime=0.0f;
    }else if(graveboundCombat.phase==GraveboundPhase::RECOVERY&&graveboundCombat.phaseTime>=1.25f){
        graveboundCombat.phase=GraveboundPhase::IDLE;
        graveboundCombat.phaseTime=0.0f;
        graveboundCombat.cooldown=.45f;
    }

    // Contact with the skull is harmless. Only the short slam window deals damage.
    if(graveboundCombat.phase==GraveboundPhase::IMPACT&&
       !graveboundCombat.attackHitPlayer&&playerHurtTimer<=0.0f&&
       player.currentState!=PlayerState::DODGING&&
       Collision::Check(player.x,player.y,Player::SIZE,Player::SIZE,1992,526,296,94)){
        graveboundCombat.attackHitPlayer=true;
        --player.health;playerHurtTimer=.7f;NotifyPlayerHit();
        if(player.health<=0){RespawnAtCheckpoint();return true;}
        const int direction=player.x+Player::SIZE/2.0f<2140?-1:1;
        player.x=std::clamp(player.x+direction*55.0f,0.0f,
            static_cast<float>(room.width-Player::SIZE));
        player.velocityY=-260;player.isGrounded=false;
        player.currentState=PlayerState::IDLE;player.isAttackActive=false;
        player.stateTimer=0;player.healChannelTimer=0;
    }
    return false;
}

void Engine::RenderGraveboundCombatFX(){
    if(currentRoom!=5||!graveyardSkullAwake)return;
    const bool impact=graveboundCombat.phase==GraveboundPhase::IMPACT;
    const bool recovery=graveboundCombat.phase==GraveboundPhase::RECOVERY&&graveboundCombat.phaseTime<.25f;
    if(!impact&&!recovery)return;
    const float age=impact?graveboundCombat.phaseTime:.18f+graveboundCombat.phaseTime;
    const int center=static_cast<int>(2140-camera.GetX());
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    for(int i=0;i<24;++i){
        const int direction=i%2?1:-1;
        const int distance=static_cast<int>(20+age*(170+(i%6)*35));
        const int x=center+direction*distance;
        const int y=612-static_cast<int>(std::sin(std::min(1.0f,age/.43f)*3.14159f)*(7+i%5*4));
        const int size=3+i%3;
        SDL_Rect dust={x,y,size,size};
        SDL_SetRenderDrawColor(renderer,159,139,171,
            static_cast<Uint8>(std::max(0.0f,120*(1-age/.43f))));
        SDL_RenderFillRect(renderer,&dust);
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}
