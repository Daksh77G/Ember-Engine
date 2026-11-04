#ifndef WEAPON_H
#define WEAPON_H
// First weapon slot. Inventory and weapon-specific combat balance come later.
enum class WeaponId { WORN_IRON_SWORD };
struct WeaponAppearance {
    const char* name;
    float bladeLength,bladeWidth,gripLength,guardHalfWidth;
};
inline WeaponAppearance GetWeaponAppearance(WeaponId){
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
