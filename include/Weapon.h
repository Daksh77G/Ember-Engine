#ifndef WEAPON_H
#define WEAPON_H
// Shared weapon definitions: appearance, damage, timing, reach and stamina.
enum class WeaponId { WORN_IRON_SWORD, VESPER_GREATSWORD };
struct WeaponAppearance {
    const char* name;
    float bladeLength,bladeWidth,gripLength,guardHalfWidth;
};
struct WeaponCombatStats {
    int damage,reach;
    float staminaCost,attackDuration,cooldown;
};
inline WeaponCombatStats GetWeaponCombatStats(WeaponId id){
    if(id==WeaponId::VESPER_GREATSWORD)return {3,100,35.0f,.30f,1.0f};
    return {1,70,20.0f,.15f,.50f};
}
inline WeaponAppearance GetWeaponAppearance(WeaponId id){
    if(id==WeaponId::VESPER_GREATSWORD)return {"VESPER GREATSWORD",76.0f,7.0f,11.0f,9.0f};
    return {"WORN IRON SWORD",44.0f,5.0f,8.0f,7.0f};
}
struct WeaponHandSocket { float x,y; };
inline WeaponHandSocket GetWeaponHandSocket(int frame,bool walking){
    // Authored positions in the same 64x80 canvas used by the player sprites.
    const WeaponHandSocket walk[6]={{44,55},{45,54},{44,55},{42,57},{41,58},{43,56}};
    if(!walking)return {43,55};
    if(frame<0)frame=0;
    return walk[frame%6];
}
#endif


