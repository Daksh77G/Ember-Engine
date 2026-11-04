#include "Engine.h"
#include "Collision.h"
#include <algorithm>
#include <cmath>

namespace {
void Orb(SDL_Renderer* renderer,int x,int y,int radius,SDL_Color color){
    SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,color.a);
    for(int row=-radius;row<=radius;row+=2){
        const int half=static_cast<int>(std::sqrt(static_cast<float>(std::max(0,radius*radius-row*row))));
        SDL_Rect band={x-half,y+row,half*2+1,2};SDL_RenderFillRect(renderer,&band);
    }
}
bool Overlap(const SDL_Rect& a,const SDL_Rect& b){
    return Collision::Check(static_cast<float>(a.x),static_cast<float>(a.y),a.w,a.h,
        static_cast<float>(b.x),static_cast<float>(b.y),b.w,b.h);
}
}

float Engine::GetGraveboundVisualLift() const {
    if(!graveyardSkullAwake)return 0.0f;
    const float t=graveboundCombat.phaseTime;
    if(graveboundCombat.phase==GraveboundPhase::WINDUP){
        const float p=std::clamp(t,0.0f,1.0f);return -55*p*p*(3-2*p);
    }
    if(graveboundCombat.phase==GraveboundPhase::IMPACT)
        return 6*(1-std::clamp(t/.18f,0.0f,1.0f));
    if(graveboundCombat.phase==GraveboundPhase::DEFEATED)
        return 240*std::clamp(t/1.4f,0.0f,1.0f);
    return 0;
}
int Engine::GetGraveboundBoneHeight() const {
    if(graveboundCombat.phase!=GraveboundPhase::ERUPTION_ACTIVE)return 0;
    return static_cast<int>(100*std::clamp(graveboundCombat.phaseTime/.10f,0.0f,1.0f));
}

bool Engine::ApplyGraveboundHit(int direction){
    if(playerHurtTimer>0||player.currentState==PlayerState::DODGING)return false;
    --player.health;playerHurtTimer=.7f;NotifyPlayerHit();
    if(player.health<=0){RespawnAtCheckpoint();return true;}
    player.x=std::clamp(player.x+direction*55.0f,0.0f,static_cast<float>(room.width-Player::SIZE));
    player.velocityY=-260;player.isGrounded=false;
    player.currentState=PlayerState::IDLE;player.isAttackActive=false;
    player.stateTimer=0;player.healChannelTimer=0;player.ClearJumpBuffer();
    return false;
}

bool Engine::UpdateGraveboundCombat(double deltaTime){
    if(currentRoom!=5||!graveyardSkullAwake)return false;
    const float dt=std::max(0.0f,static_cast<float>(deltaTime));
    auto& boss=graveboundCombat;
    boss.hitFlash=std::max(0.0f,boss.hitFlash-dt);
    if(boss.phase==GraveboundPhase::DEFEATED){boss.phaseTime+=dt;boss.bolts.clear();return false;}
    if(player.x<1400||player.x>2600){
        boss.phase=GraveboundPhase::IDLE;boss.phaseTime=0;boss.cooldown=1.25f;
        boss.bolts.clear();boss.boneTargets.clear();return false;
    }
    const SDL_Rect hurt={2042,static_cast<int>(500+GetGraveboundVisualLift()),196,120};
    if(player.isAttackActive&&!boss.hitByCurrentSwing&&Overlap(player.attackHitbox,hurt)){
        boss.hitByCurrentSwing=true;boss.hitFlash=.10f;boss.health-=player.GetAttackDamage();
        player.soulEnergy=std::min(Player::MAX_SOUL,player.soulEnergy+20);
        for(int i=0;i<8;++i)particles.push_back(Particle(
            static_cast<float>(std::clamp(player.attackHitbox.x+player.attackHitbox.w/2,2042,2238)),
            static_cast<float>(player.attackHitbox.y+20),
            static_cast<float>(player.facingDirection*(80+rand()%130)),
            static_cast<float>(rand()%190-120),.25f,{210,165,242,255}));
        if(boss.health<=0){
            boss.health=0;boss.phase=GraveboundPhase::DEFEATED;boss.phaseTime=0;
            boss.bolts.clear();boss.boneTargets.clear();
            CompleteGraveboundVictory();
            return false;
        }
    }

    boss.phaseTime+=dt;
    if(boss.phase==GraveboundPhase::IDLE){
        boss.cooldown=std::max(0.0f,boss.cooldown-dt);
        if(boss.cooldown<=0){
            int attack=boss.nextAttack;boss.nextAttack=(boss.nextAttack+1)%3;
            if(std::abs(player.x+32-2140)>330)attack=1;
            boss.phaseTime=0;boss.attackHitPlayer=false;boss.boneTargets.clear();
            if(attack==0)boss.phase=GraveboundPhase::WINDUP;
            else if(attack==1)boss.phase=GraveboundPhase::BOLT_WINDUP;
            else{
                boss.phase=GraveboundPhase::ERUPTION_WINDUP;
                const float target=std::clamp(player.x+32.0f,1640.0f,2320.0f);
                boss.boneTargets={target-140,target,target+140};
            }
        }
    }else if(boss.phase==GraveboundPhase::WINDUP&&boss.phaseTime>=1){
        boss.phase=GraveboundPhase::IMPACT;boss.phaseTime=0;
    }else if(boss.phase==GraveboundPhase::IMPACT&&boss.phaseTime>=.18f){
        boss.phase=GraveboundPhase::RECOVERY;boss.phaseTime=0;
    }else if(boss.phase==GraveboundPhase::BOLT_WINDUP&&boss.phaseTime>=.85f){
        const float dx=player.x+32-2140,dy=player.y+32-570;
        const float length=std::max(1.0f,std::sqrt(dx*dx+dy*dy));
        boss.bolts.push_back({2140,570,dx/length*220,dy/length*220,4.0f});
        boss.phase=GraveboundPhase::BOLT_RECOVERY;boss.phaseTime=0;
    }else if(boss.phase==GraveboundPhase::BOLT_RECOVERY&&boss.phaseTime>=.95f){
        boss.phase=GraveboundPhase::IDLE;boss.phaseTime=0;boss.cooldown=.45f;
    }else if(boss.phase==GraveboundPhase::ERUPTION_WINDUP&&boss.phaseTime>=1.15f){
        boss.phase=GraveboundPhase::ERUPTION_ACTIVE;boss.phaseTime=0;
    }else if(boss.phase==GraveboundPhase::ERUPTION_ACTIVE&&boss.phaseTime>=.42f){
        boss.phase=GraveboundPhase::RECOVERY;boss.phaseTime=0;boss.boneTargets.clear();
    }else if(boss.phase==GraveboundPhase::RECOVERY&&boss.phaseTime>=1.25f){
        boss.phase=GraveboundPhase::IDLE;boss.phaseTime=0;boss.cooldown=.45f;
    }

    const SDL_Rect playerBox={static_cast<int>(player.x),static_cast<int>(player.y),64,64};
    const bool vulnerable=playerHurtTimer<=0&&player.currentState!=PlayerState::DODGING;
    if(!boss.attackHitPlayer&&vulnerable){
        bool hit=boss.phase==GraveboundPhase::IMPACT&&Overlap(playerBox,{1992,526,296,94});
        if(boss.phase==GraveboundPhase::ERUPTION_ACTIVE){
            const int h=GetGraveboundBoneHeight();
            if(h>0)for(float x:boss.boneTargets){
                if(Overlap(playerBox,{static_cast<int>(x)-12,620-h,24,h}))hit=true;
            }
        }
        if(hit){
            boss.attackHitPlayer=true;
            if(ApplyGraveboundHit(player.x+32<2140?-1:1))return true;
        }
    }
    for(size_t i=0;i<boss.bolts.size();){
        auto& bolt=boss.bolts[i];bolt.x+=bolt.vx*dt;bolt.y+=bolt.vy*dt;bolt.life-=dt;
        const SDL_Rect box={static_cast<int>(bolt.x)-9,static_cast<int>(bolt.y)-9,18,18};
        bool remove=bolt.life<=0||bolt.x<1320||bolt.x>2720||bolt.y<0||bolt.y>720;
        for(const SDL_Rect& solid:room.solids)if(Overlap(box,solid))remove=true;
        if(!remove&&Overlap(box,playerBox)){
            remove=true;
            if(vulnerable&&playerHurtTimer<=0){
                if(ApplyGraveboundHit(bolt.vx<0?-1:1))return true;
            }
        }
        if(remove)boss.bolts.erase(boss.bolts.begin()+i);else ++i;
    }
    return false;
}

void Engine::RenderGraveboundCombatFX(){
    if(currentRoom!=5||!graveyardSkullAwake||graveboundCombat.health<=0)return;
    const auto& boss=graveboundCombat;
    const int center=static_cast<int>(2140-camera.GetX());
    if(boss.phase==GraveboundPhase::BOLT_WINDUP){
        const float progress=std::clamp(boss.phaseTime/.85f,0.0f,1.0f);
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_ADD);
        Orb(renderer,center,570,8+static_cast<int>(progress*15),{150,78,234,100});
        Orb(renderer,center,570,3+static_cast<int>(progress*7),{230,187,255,210});
        for(int i=0;i<6;++i){
            const float angle=boss.phaseTime*7+i*1.047f;
            const int radius=static_cast<int>(40-progress*17);
            Orb(renderer,center+static_cast<int>(std::cos(angle)*radius),
                570+static_cast<int>(std::sin(angle)*radius),2,{178,111,255,160});
        }
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_ADD);
    for(const auto& bolt:boss.bolts){
        for(int trail=2;trail>=0;--trail){
            Orb(renderer,static_cast<int>(bolt.x-camera.GetX()-bolt.vx*.025f*trail),
                static_cast<int>(bolt.y-bolt.vy*.025f*trail),9-trail*2,
                {166,99,247,static_cast<Uint8>(170-trail*45)});
        }
        Orb(renderer,static_cast<int>(bolt.x-camera.GetX()),static_cast<int>(bolt.y),4,{241,214,255,240});
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    if(boss.phase==GraveboundPhase::ERUPTION_WINDUP||boss.phase==GraveboundPhase::ERUPTION_ACTIVE){
        for(float target:boss.boneTargets){
            const int x=static_cast<int>(target-camera.GetX());
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(renderer,178,105,239,180);
            SDL_RenderDrawLine(renderer,x-23,620,x-5,616);
            SDL_RenderDrawLine(renderer,x-5,616,x+4,622);
            SDL_RenderDrawLine(renderer,x+4,622,x+24,618);
            SDL_RenderDrawLine(renderer,x-5,616,x-12,611);
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
            const int height=GetGraveboundBoneHeight();
            if(height>0){
                SDL_SetRenderDrawColor(renderer,160,147,177,255);
                for(int row=0;row<height;++row){
                    const int half=row<14?std::max(1,row*6/14):6;
                    SDL_RenderDrawLine(renderer,x-half,620-height+row,x+half,620-height+row);
                }
                SDL_SetRenderDrawColor(renderer,211,196,220,255);
                SDL_RenderDrawLine(renderer,x-2,620-height+4,x-2,618);
                if(height>40){
                    SDL_RenderDrawLine(renderer,x-6,620-height/2,x-14,620-height/2-12);
                    SDL_RenderDrawLine(renderer,x+6,620-height/3,x+13,620-height/3-9);
                }
            }
        }
    }
    const bool impact=boss.phase==GraveboundPhase::IMPACT;
    const bool recovering=boss.phase==GraveboundPhase::RECOVERY&&boss.phaseTime<.25f;
    if(impact||recovering){
        const float age=impact?boss.phaseTime:.18f+boss.phaseTime;
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        for(int i=0;i<24;++i){
            const int direction=i%2?1:-1;
            const int distance=static_cast<int>(20+age*(170+(i%6)*35));
            const int y=612-static_cast<int>(std::sin(std::min(1.0f,age/.43f)*3.14159f)*(7+i%5*4));
            SDL_Rect dust={center+direction*distance,y,3+i%3,3+i%3};
            SDL_SetRenderDrawColor(renderer,159,139,171,static_cast<Uint8>(std::max(0.0f,120*(1-age/.43f))));
            SDL_RenderFillRect(renderer,&dust);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}



