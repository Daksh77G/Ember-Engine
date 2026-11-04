#include "Engine.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cmath>

void DrawNarrativeText(SDL_Renderer*,const std::string&,int,int,int,SDL_Color);
namespace {
void Box(SDL_Renderer*r,int x,int y,int w,int h,SDL_Color c){
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
void Border(SDL_Renderer*r,int x,int y,int w,int h,SDL_Color c){
    Box(r,x,y,w,2,c);Box(r,x,y+h-2,w,2,c);Box(r,x,y,2,h,c);Box(r,x+w-2,y,2,h,c);
}
void Text(SDL_Renderer*r,const std::string& s,int x,int y,int scale=2,SDL_Color c={219,212,204,255}){
    DrawNarrativeText(r,s,x,y,scale,c);
}
void Wrapped(SDL_Renderer*r,const std::string& s,int x,int y){
    std::istringstream input(s);std::string word,line;
    while(input>>word){
        if(!line.empty()&&line.size()+1+word.size()>30){Text(r,line,x,y);y+=24;line.clear();}
        if(!line.empty())line+=' ';line+=word;
    }
    if(!line.empty())Text(r,line,x,y);
}
void SwordIcon(SDL_Renderer*r,int x,int y){
    Box(r,x+15,y+6,7,35,{34,33,43,255});
    Box(r,x+17,y+7,3,31,{188,201,210,255});
    Box(r,x+17,y+3,3,6,{221,225,223,255});
    Box(r,x+7,y+39,23,5,{157,130,80,255});
    Box(r,x+16,y+44,6,12,{92,62,50,255});
    Box(r,x+14,y+55,10,4,{141,117,74,255});
}
}

void Engine::SyncInventoryWeapon(){
    const ItemDefinition* definition=FindItemDefinition(inventory.equippedWeapon);
    if(definition&&definition->category==ItemCategory::WEAPON)player.equippedWeapon=definition->weapon;
}

void Engine::CloseInventory(){
    inventoryOpen=false;player.moveLeft=false;player.moveRight=false;
    player.ClearJumpBuffer();player.coyoteTimer=0;
}

bool Engine::HandleInventoryEvent(const SDL_Event& event){
    if(!inventoryOpen){
        if(event.type!=SDL_KEYDOWN||event.key.repeat||event.key.keysym.sym!=SDLK_i)return false;
        if(frontend.mode!=FrontendMode::PLAYING||shrineState.menuOpen||shrineState.resting||
            graveyardSignOpen||gravekeeperDialogueOpen||townDialogueOpen||
            townGateTransitionActive||IsGraveyardIntroActive())return false;
        if(player.currentState!=PlayerState::IDLE||!player.isGrounded){
            ShowActionFeedback("LAND AND FINISH YOUR ACTION FIRST");return true;
        }
        inventoryOpen=true;inventorySelection=0;inventoryFilter=0;inventoryNotice.clear();
        player.moveLeft=false;player.moveRight=false;player.ClearJumpBuffer();player.coyoteTimer=0;
        return true;
    }
    if(event.type!=SDL_KEYDOWN||event.key.repeat)return true;
    const SDL_Keycode key=event.key.keysym.sym;
    if(key==SDLK_ESCAPE||key==SDLK_i){CloseInventory();return true;}
    if(key==SDLK_TAB){inventoryFilter=(inventoryFilter+1)%5;inventorySelection=0;return true;}
    if(key==SDLK_a||key==SDLK_LEFT)inventorySelection=std::max(0,inventorySelection-1);
    else if(key==SDLK_d||key==SDLK_RIGHT)inventorySelection=std::min(Inventory::CAPACITY-1,inventorySelection+1);
    else if(key==SDLK_w||key==SDLK_UP)inventorySelection=std::max(0,inventorySelection-6);
    else if(key==SDLK_s||key==SDLK_DOWN)inventorySelection=std::min(Inventory::CAPACITY-1,inventorySelection+6);
    else if(key==SDLK_RETURN||key==SDLK_KP_ENTER||key==SDLK_e){
        const auto visible=inventory.Filtered(inventoryFilter);
        if(inventorySelection>=static_cast<int>(visible.size()))inventoryNotice="EMPTY SLOT";
        else{
            const auto& item=*visible[inventorySelection];
            const auto* definition=FindItemDefinition(item.id);
            if(!definition||definition->category!=ItemCategory::WEAPON)inventoryNotice="NO ACTION AVAILABLE YET";
            else if(item.id==inventory.equippedWeapon)inventoryNotice="ALREADY EQUIPPED";
            else if(inventory.EquipWeapon(item.id)){
                SyncInventoryWeapon();inventoryNotice=SaveGame()?"WEAPON EQUIPPED":"EQUIPPED - SAVE FAILED";
            }
        }
        inventoryNoticeUntil=frontend.clock+2.5f;
    }
    return true;
}

void Engine::RenderInventory(){
    if(!inventoryOpen||frontend.mode!=FrontendMode::PLAYING)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    Box(renderer,0,0,1280,720,{6,6,13,180});
    Box(renderer,60,60,1160,610,{29,26,37,246});
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    Border(renderer,60,60,1160,610,{122,101,76,255});
    Text(renderer,"INVENTORY",94,85,3,{234,213,174,255});
    Text(renderer,"ASH "+std::to_string(progression.ash),970,91);
    const char* filters[]={"ALL","WEAPONS","SUPPLIES","MATERIALS","KEY ITEMS"};
    const int filterX[]={96,198,344,510,680};
    for(int i=0;i<5;++i){
        Text(renderer,filters[i],filterX[i],144,2,i==inventoryFilter?
            SDL_Color{238,190,115,255}:SDL_Color{151,143,151,255});
    }
    const auto visible=inventory.Filtered(inventoryFilter);
    for(int i=0;i<Inventory::CAPACITY;++i){
        const int x=96+(i%6)*96,y=194+(i/6)*96;
        const bool selected=i==inventorySelection;
        Box(renderer,x,y,84,84,selected?SDL_Color{72,60,73,255}:SDL_Color{38,35,46,255});
        Border(renderer,x,y,84,84,selected?SDL_Color{220,174,107,255}:SDL_Color{74,65,70,255});
        if(i>=static_cast<int>(visible.size()))continue;
        const auto& item=*visible[i];const auto* definition=FindItemDefinition(item.id);
        if(definition&&definition->category==ItemCategory::WEAPON)SwordIcon(renderer,x+22,y+8);
        else if(definition&&definition->category==ItemCategory::MATERIAL){
            if(item.id=="iron_scrap"){
                Box(renderer,x+24,y+29,28,8,{150,164,171,255});Box(renderer,x+36,y+39,25,8,{100,117,129,255});
                Box(renderer,x+27,y+30,24,2,{207,213,210,255});
            }else{
                Box(renderer,x+24,y+26,36,26,{148,121,91,255});Box(renderer,x+26,y+27,31,4,{192,166,121,255});
                Box(renderer,x+28,y+39,30,3,{98,79,66,255});
            }
        }else if(definition&&definition->category==ItemCategory::KEY_ITEM){
            Box(renderer,x+29,y+23,26,29,{161,126,67,255});Border(renderer,x+29,y+23,26,29,{222,185,112,255});
            Box(renderer,x+38,y+31,8,12,{91,75,47,255});
        }else{Box(renderer,x+27,y+22,29,29,{114,105,112,255});Text(renderer,"?",x+36,y+28);}
        if(item.id==inventory.equippedWeapon)Text(renderer,"E",x+7,y+7,1,{234,190,117,255});
        if(item.quantity>1)Text(renderer,std::to_string(item.quantity),x+52,y+64,1);
    }
    Box(renderer,704,190,2,390,{81,68,64,255});
    if(inventorySelection<static_cast<int>(visible.size())){
        const auto& item=*visible[inventorySelection];const auto* definition=FindItemDefinition(item.id);
        Text(renderer,definition?definition->name:"UNKNOWN ITEM",740,205,2,{234,213,174,255});
        Text(renderer,"QUANTITY "+std::to_string(item.quantity),740,246);
        Wrapped(renderer,definition?definition->description:
            "Unrecognized item. Preserved in your save for compatibility.",740,292);
        if(item.id==inventory.equippedWeapon)Text(renderer,"EQUIPPED",740,430,2,{160,191,132,255});
        else if(definition&&definition->category==ItemCategory::WEAPON)Text(renderer,"ENTER / E TO EQUIP",740,430);
        else Text(renderer,"NO ACTION AVAILABLE YET",740,430,1);
        if(definition&&definition->category==ItemCategory::WEAPON){
            const auto stats=GetWeaponCombatStats(definition->weapon);std::ostringstream cooldown;
            cooldown<<std::fixed<<std::setprecision(1)<<stats.cooldown;
            Text(renderer,"DAMAGE "+std::to_string(stats.damage)+"  COOLDOWN "+cooldown.str()+" SEC",740,474,1);
            Text(renderer,"STAMINA "+std::to_string(static_cast<int>(stats.staminaCost))+"  REACH "+std::to_string(stats.reach),740,493,1);
        }
    }else{
        Text(renderer,"EMPTY SLOT",740,205,2,{192,177,163,255});
        Wrapped(renderer,"Space for equipment, supplies, materials and key items found on the road.",740,264);
    }
    Text(renderer,std::to_string(inventory.items.size())+" / 24 SLOTS",96,594,1,{170,156,147,255});
    if(!inventoryNotice.empty()&&frontend.clock<inventoryNoticeUntil)Text(renderer,inventoryNotice,740,519,1,{235,186,118,255});
    Text(renderer,"ARROWS / WASD MOVE   TAB FILTER   ENTER EQUIP   I / ESC CLOSE",94,631,1,{184,170,161,255});
}

// VESPER_DROP_V1: uses the existing persistent loot-claim ID collection.
bool Engine::ClaimVesperGreatsword(bool feedback){
    const char* claim="vesper_greatsword_drop";
    if(!cathedralKnightDefeated)return false;
    if(openedChests.count(claim))return true;
    const Inventory before=inventory;
    if(inventory.Quantity("vesper_greatsword")==0&&!inventory.AddItem("vesper_greatsword",1)){
        if(feedback)ShowActionFeedback("SWORD DOES NOT FIT");return false;
    }
    openedChests.insert(claim);
    if(!SaveGame()){
        inventory=before;openedChests.erase(claim);
        if(feedback)ShowActionFeedback("SAVE FAILED - SWORD UNCLAIMED");return false;
    }
    if(feedback)ShowActionFeedback("VESPER GREATSWORD ADDED");return true;
}

bool Engine::HandleVesperSwordPickupEvent(const SDL_Event& event){
    if(event.type!=SDL_KEYDOWN||event.key.repeat||event.key.keysym.sym!=SDLK_f||currentRoom!=22||
        !cathedralKnightDefeated||openedChests.count("vesper_greatsword_drop")||!CanInteractWithHouse())return false;
    if(std::abs(player.x+32-1566)>105||std::abs(player.y+64-620)>12)return false;
    ClaimVesperGreatsword(true);return true;
}
