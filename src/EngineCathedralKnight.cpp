#include "Engine.h"
#include "Collision.h"
#include <algorithm>
#include <cmath>

void DrawNarrativeText(SDL_Renderer*,const std::string&,int,int,int,SDL_Color);
namespace {
void Box(SDL_Renderer*r,int x,int y,int w,int h,SDL_Color c){
    if(w<=0||h<=0)return;SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
void Stroke(SDL_Renderer*r,KnightPoint a,KnightPoint b,float camera,SDL_Color c){
    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);
    SDL_RenderDrawLine(r,static_cast<int>(std::round(a.x-camera)),static_cast<int>(std::round(a.y)),
        static_cast<int>(std::round(b.x-camera)),static_cast<int>(std::round(b.y)));
}
bool Overlap(const SDL_Rect&a,const SDL_Rect&b){return Collision::Check(a.x,a.y,a.w,a.h,b.x,b.y,b.w,b.h);}
}
void Engine::ResetCathedralKnight(){
    cathedralKnight=CathedralKnightState();
    if(cathedralKnightDefeated){cathedralKnight.health=0;cathedralKnight.phase=KnightPhase::DEFEATED;}
}
bool Engine::CommitCathedralKnightVictory(){
    if(cathedralKnightDefeated)return true;
    const Progression before=progression;
    const Inventory beforeInventory=inventory;
    const bool hadClaim=openedChests.count("vesper_greatsword_drop")>0;
    bool granted=hadClaim;
    if(!hadClaim&&(inventory.Quantity("vesper_greatsword")>0||inventory.AddItem("vesper_greatsword",1))){
        openedChests.insert("vesper_greatsword_drop");granted=true;
    }
    cathedralKnightDefeated=true;progression.Earn(CathedralKnightState::REWARD);
    if(!SaveGame()){
        cathedralKnightDefeated=false;progression=before;inventory=beforeInventory;
        if(!hadClaim)openedChests.erase("vesper_greatsword_drop");
        cathedralKnight.rewardPending=true;cathedralKnight.retry=2;
        ShowActionFeedback("VICTORY UNSAVED - RETRYING");return false;
    }
    cathedralKnight.rewardPending=false;
    ShowActionFeedback(granted?"VICTORY - GREATSWORD AND ASH":"VICTORY - SWORD WAITS IN ARENA");
    polish.messageTimer=3.5f;return true;
}
bool Engine::ApplyCathedralKnightHit(int direction){
    if(playerHurtTimer>0||player.currentState==PlayerState::DODGING)return false;
    --player.health;playerHurtTimer=.75f;NotifyPlayerHit();
    if(player.health<=0){RespawnAtCheckpoint();return true;}
    player.x=std::clamp(player.x+direction*48.0f,0.0f,static_cast<float>(room.width-Player::SIZE));
    player.velocityY=-240;player.isGrounded=false;player.currentState=PlayerState::IDLE;
    player.isAttackActive=false;player.stateTimer=0;player.healChannelTimer=0;
    player.ClearJumpBuffer();player.coyoteTimer=0;return false;
}
bool Engine::UpdateCathedralKnight(double deltaTime){
    if(currentRoom!=22)return false;
    auto& b=cathedralKnight;const float dt=std::clamp(static_cast<float>(deltaTime),0.0f,.05f);
    b.hitFlash=std::max(0.0f,b.hitFlash-dt);
    if(b.phase==KnightPhase::DEFEATED){
        b.phaseTime+=dt;
        if(b.rewardPending){b.retry-=dt;if(b.retry<=0)CommitCathedralKnightVictory();}
        return false;
    }
    if(cathedralKnightDefeated)return false;
    if(!b.active){if(player.x<540||!player.isGrounded)return false;b.active=true;}
    if(player.x<280||player.x>2100){b.phase=KnightPhase::CHASE;b.phaseTime=0;b.cooldown=.8f;return false;}
    const SDL_Rect body={static_cast<int>(b.x)+5,static_cast<int>(b.y)+3,54,97};
    if(player.isAttackActive&&!b.hitByCurrentSwing&&Overlap(player.attackHitbox,body)){
        b.hitByCurrentSwing=true;b.hitFlash=.12f;b.health-=player.GetAttackDamage();
        player.soulEnergy=std::min(Player::MAX_SOUL,player.soulEnergy+20);
        if(b.health<=0){
            b.health=0;b.phase=KnightPhase::DEFEATED;b.phaseTime=0;
            CommitCathedralKnightVictory();return false;
        }
    }
    const float distance=player.x+32-(b.x+32);
    b.phaseTime+=dt;
    if(b.phase==KnightPhase::CHASE){
        b.facing=distance>=0?1:-1;b.cooldown=std::max(0.0f,b.cooldown-dt);
        if(b.cooldown<=0&&std::abs(distance)<(b.nextAttack==1?225.0f:145.0f)){
            b.phase=b.nextAttack==0?KnightPhase::SWEEP_WINDUP:KnightPhase::THRUST_WINDUP;
            b.nextAttack=1-b.nextAttack;b.phaseTime=0;b.attackHitPlayer=false;
        }else if(std::abs(distance)>108){
            b.x=std::clamp(b.x+b.facing*135.0f*dt,360.0f,1900.0f);b.walkClock+=dt;
        }
    }else if(b.phase==KnightPhase::SWEEP_WINDUP&&b.phaseTime>=.60f){b.phase=KnightPhase::SWEEP;b.phaseTime=0;}
    else if(b.phase==KnightPhase::THRUST_WINDUP&&b.phaseTime>=.72f){b.phase=KnightPhase::THRUST;b.phaseTime=0;}
    else if(b.phase==KnightPhase::SWEEP&&b.phaseTime>=.22f){b.phase=KnightPhase::RECOVERY;b.phaseTime=0;}
    else if(b.phase==KnightPhase::THRUST){
        b.x=std::clamp(b.x+b.facing*340.0f*dt,360.0f,1900.0f);
        if(b.phaseTime>=.26f){b.phase=KnightPhase::RECOVERY;b.phaseTime=0;}
    }else if(b.phase==KnightPhase::RECOVERY&&b.phaseTime>=.95f){b.phase=KnightPhase::CHASE;b.phaseTime=0;b.cooldown=.35f;}
    const bool active=b.phase==KnightPhase::SWEEP||b.phase==KnightPhase::THRUST;
    if(active&&!b.attackHitPlayer&&playerHurtTimer<=0&&player.currentState!=PlayerState::DODGING){
        const SDL_Rect hero={static_cast<int>(player.x),static_cast<int>(player.y),64,64};
        // Collision samples the same blade used for rendering, not a distant rectangular attack zone.
        for(float d=10;d<=94;d+=7){
            const auto point=KnightSwordPoint(b,d);
            if(Overlap(hero,{static_cast<int>(point.x)-7,static_cast<int>(point.y)-7,14,14})){
                b.attackHitPlayer=true;return ApplyCathedralKnightHit(b.facing);
            }
        }
    }
    return false;
}
void Engine::RenderCathedralKnightWorld(){
    if(currentRoom!=22)return;
    auto& b=cathedralKnight;
    if(cathedralKnightDefeated||(b.phase==KnightPhase::DEFEATED&&b.phaseTime>1.2f)){
        if(cathedralKnightDefeated&&openedChests.count("vesper_greatsword_drop"))return;
        const int x=static_cast<int>(1530-camera.GetX());
        Box(renderer,x,613,72,4,{119,130,142,255});Box(renderer,x+12,606,4,18,{137,110,68,255});return;
    }
    const int x=static_cast<int>(std::round(b.x-camera.GetX())),y=static_cast<int>(b.y);
    if(x < -140||x>1420)return;
    lighting.ContactShadow(renderer,{x-8,616,82,10},110);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    const bool walking=b.phase==KnightPhase::CHASE&&b.active&&std::abs(player.x-b.x)>108;
    const float step=walking?std::sin(b.walkClock*8)*4:0;
    const int left=static_cast<int>(std::max(0.0f,step)),right=static_cast<int>(std::max(0.0f,-step));
    Box(renderer,x+9,y+79-left,18,21,{46,43,51,255});Box(renderer,x+38,y+79-right,18,21,{46,43,51,255});
    Box(renderer,x+5,y+94-left,23,6,{87,87,96,255});Box(renderer,x+37,y+94-right,23,6,{87,87,96,255});
    for(int row=0;row<59;row+=2){int half=23+row/10;
        Box(renderer,x+32-half,y+30+row,half*2,2,{65,47,65,255});}
    const SDL_Color armor=b.hitFlash>0?SDL_Color{227,221,226,255}:SDL_Color{116,122,135,255};
    Box(renderer,x+13,y+26,39,45,armor);Box(renderer,x+17,y+29,7,39,{166,166,173,255});
    Box(renderer,x+4,y+28,20,15,armor);Box(renderer,x+43,y+28,19,15,armor);
    Box(renderer,x+13,y+69,39,7,{63,55,57,255});Box(renderer,x+28,y+69,9,7,{153,127,81,255});
    Box(renderer,x+17,y+1,32,31,armor);Box(renderer,x+20,y-5,26,8,{94,97,112,255});
    Box(renderer,x+13,y+15,40,6,{55,56,69,255});
    Box(renderer,x+(b.facing>0?34:20),y+15,11,3,{203,168,111,255});
    const bool winding=b.phase==KnightPhase::SWEEP_WINDUP||b.phase==KnightPhase::THRUST_WINDUP;
    if(winding){
        Box(renderer,x+28,y-20,8,10,{218,160,85,255});Box(renderer,x+28,y-7,8,3,{218,160,85,255});
    }
    // Visible gauntlet-to-greatsword attachment follows the collision pose.
    for(float d=9;d<94;d+=2){
        const float half=std::min(4.0f,(94-d)*.35f);
        Stroke(renderer,KnightSwordPoint(b,d,-half),KnightSwordPoint(b,d,half),camera.GetX(),{35,34,46,255});
        Stroke(renderer,KnightSwordPoint(b,d,-std::max(0.0f,half-1)),KnightSwordPoint(b,d,std::max(0.0f,half-1)),camera.GetX(),
            winding?SDL_Color{189,166,123,255}:SDL_Color{156,172,188,255});
    }
    Stroke(renderer,KnightSwordPoint(b,12,-1),KnightSwordPoint(b,90,-.3f),camera.GetX(),{224,227,225,255});
    Stroke(renderer,KnightSwordPoint(b,6,-11),KnightSwordPoint(b,6,11),camera.GetX(),{169,134,79,255});
    for(int i=-2;i<=2;++i)Stroke(renderer,KnightSwordPoint(b,-12,i),KnightSwordPoint(b,5,i),camera.GetX(),{80,54,45,255});
    auto hand=KnightSwordPoint(b,0);Box(renderer,static_cast<int>(hand.x-camera.GetX())-4,static_cast<int>(hand.y)-4,9,9,armor);
}
void Engine::RenderCathedralKnightUI(){
    if(currentRoom!=22||frontend.mode!=FrontendMode::PLAYING||inventoryOpen||shrineState.menuOpen||townGateTransitionActive)return;
    const auto& b=cathedralKnight;
    if(cathedralKnightDefeated){
        if(!openedChests.count("vesper_greatsword_drop")&&std::abs(player.x+32-1566)<105)
            DrawNarrativeText(renderer,"F TAKE GREATSWORD",static_cast<int>(1460-camera.GetX()),570,2,{228,211,183,255});
        if(player.x>1900)DrawNarrativeText(renderer,"CATHEDRAL CLEARED - ONWARD REGION NOT BUILT",290,665,2,{214,193,156,255});
        return;
    }
    if(!b.active||(b.phase==KnightPhase::DEFEATED&&b.phaseTime>3))return;
    const std::string title=b.phase==KnightPhase::DEFEATED?"THE VESPER KNIGHT FALLS":"THE VESPER KNIGHT";
    DrawNarrativeText(renderer,title,(1280-static_cast<int>(title.size())*12)/2,625,2,{228,211,183,255});
    Box(renderer,240,650,800,15,{31,26,39,255});
    Box(renderer,243,653,794*b.health/CathedralKnightState::MAX_HEALTH,9,{150,85,105,255});
    Box(renderer,240,650,800,2,{173,141,130,255});
}
