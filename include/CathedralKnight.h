#ifndef CATHEDRAL_KNIGHT_H
#define CATHEDRAL_KNIGHT_H
#include <algorithm>
#include <cmath>
enum class KnightPhase { CHASE, SWEEP_WINDUP, SWEEP, THRUST_WINDUP, THRUST, RECOVERY, DEFEATED };
struct CathedralKnightState {
    static constexpr int MAX_HEALTH=18;
    static constexpr int REWARD=120;
    float x=1500,y=520,phaseTime=0,cooldown=.9f,hitFlash=0,walkClock=0,retry=0;
    int health=MAX_HEALTH,facing=-1,nextAttack=0;
    bool active=false,hitByCurrentSwing=false,attackHitPlayer=false,rewardPending=false;
    KnightPhase phase=KnightPhase::CHASE;
};
struct KnightPoint {float x,y;};
inline float KnightSwordAngle(const CathedralKnightState& b){
    if(b.phase==KnightPhase::SWEEP_WINDUP)return -1.35f;
    if(b.phase==KnightPhase::SWEEP)return -1.35f+1.60f*std::clamp(b.phaseTime/.22f,0.0f,1.0f);
    if(b.phase==KnightPhase::THRUST_WINDUP)return -.12f;
    if(b.phase==KnightPhase::THRUST)return .06f;
    if(b.phase==KnightPhase::RECOVERY)return .18f;
    return -.55f;
}
inline KnightPoint KnightSwordPoint(const CathedralKnightState& b,float distance,float across=0){
    const float angle=KnightSwordAngle(b),dx=std::cos(angle),dy=std::sin(angle);
    const float handX=b.x+(b.facing>0?53.0f:11.0f),handY=b.y+58;
    return {handX+b.facing*(dx*distance-dy*across),handY+dy*distance+dx*across};
}
#endif
