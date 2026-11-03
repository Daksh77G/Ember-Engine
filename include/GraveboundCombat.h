#ifndef GRAVEBOUND_COMBAT_H
#define GRAVEBOUND_COMBAT_H
enum class GraveboundPhase { IDLE, WINDUP, IMPACT, RECOVERY, DEFEATED };
struct GraveboundCombatState {
    static constexpr int MAX_HEALTH=12;
    int health=MAX_HEALTH;
    GraveboundPhase phase=GraveboundPhase::IDLE;
    float phaseTime=0.0f;
    float cooldown=1.25f;
    float hitFlash=0.0f;
    bool hitByCurrentSwing=false;
    bool attackHitPlayer=false;
};
#endif
