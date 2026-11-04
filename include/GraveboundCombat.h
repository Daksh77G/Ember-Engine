#ifndef GRAVEBOUND_COMBAT_H
#define GRAVEBOUND_COMBAT_H
#include <vector>
enum class GraveboundPhase { IDLE, WINDUP, IMPACT, BOLT_WINDUP, BOLT_RECOVERY,
    ERUPTION_WINDUP, ERUPTION_ACTIVE, RECOVERY, DEFEATED };
struct GraveboundBolt { float x,y,vx,vy,life; };
struct GraveboundCombatState {
    static constexpr int MAX_HEALTH=24;
    static constexpr int VICTORY_REWARD=100;
    int health=MAX_HEALTH;
    GraveboundPhase phase=GraveboundPhase::IDLE;
    float phaseTime=0.0f;
    float cooldown=1.25f;
    float hitFlash=0.0f;
    bool hitByCurrentSwing=false;
    bool attackHitPlayer=false;
    int nextAttack=0;
    std::vector<GraveboundBolt> bolts;
    std::vector<float> boneTargets;
};
#endif



