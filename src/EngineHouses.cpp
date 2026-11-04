#include "Engine.h"
#include <algorithm>
#include <cmath>

void DrawNarrativeText(SDL_Renderer*,const std::string&,int,int,int,SDL_Color);
namespace {
void Box(SDL_Renderer*r,int x,int y,int w,int h,SDL_Color c){
    if(w<=0||h<=0)return;
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
void Text(SDL_Renderer*r,const std::string&s,int x,int y,int scale=2){
    DrawNarrativeText(r,s,x,y,scale,{228,212,181,255});
}
constexpr float CHEST_X=862;
}

bool Engine::CanInteractWithHouse() const {
    return frontend.mode==FrontendMode::PLAYING&&player.currentState==PlayerState::IDLE&&player.isGrounded&&
        !inventoryOpen&&!townDialogueOpen&&!gravekeeperDialogueOpen&&!graveyardSignOpen&&
        !shrineState.menuOpen&&!shrineState.resting&&!townGateTransitionActive&&!IsGraveyardIntroActive();
}

const WorldConnection* Engine::NearestUpConnection() const {
    const float center=player.x+Player::SIZE/2.0f;
    const float feet=player.y+Player::SIZE;
    const WorldConnection* nearest=nullptr;float best=1.0e9f;
    for(const auto& connection:room.exits){
        if(connection.activation!=WorldActivation::INTERACT_UP)continue;
        const SDL_Rect& rect=connection.hitbox;
        if(center<=rect.x||center>=rect.x+rect.w||feet<rect.y||feet>rect.y+rect.h)continue;
        const float distance=std::abs(center-(rect.x+rect.w*.5f));
        if(distance<best){best=distance;nearest=&connection;}
    }
    return nearest;
}

void Engine::ActivateUpConnection(const WorldConnection& connection){
    // Copy destination data before LoadRoom replaces room.exits.
    Door destination={connection.hitbox,connection.targetRoom,connection.spawnX,connection.spawnY};
    destination.connectionId=connection.id;
    destination.drawMarker=connection.drawMarker;
    destination.fade=connection.transition==WorldTransition::FADE;
    if(destination.fade){BeginTownGateTransition(destination);return;}
    LoadRoom(destination.targetRoom);
    if(currentRoom!=destination.targetRoom){ShowActionFeedback("PATH UNAVAILABLE");return;}
    player.x=destination.spawnPlayerX;player.y=destination.spawnPlayerY;player.velocityY=0;
    player.currentState=PlayerState::IDLE;player.stateTimer=0;player.healChannelTimer=0;
    player.isAttackActive=false;player.isGrounded=false;player.ClearJumpBuffer();player.coyoteTimer=0;
    camera.SnapTo(player.x,Player::SIZE,1280,room.width);
}

bool Engine::HandleHouseEvent(const SDL_Event& event){
    if(event.type!=SDL_KEYDOWN||event.key.repeat||!CanInteractWithHouse())return false;
    const SDL_Keycode key=event.key.keysym.sym;
    const float center=player.x+Player::SIZE/2.0f;
    if(key==SDLK_w||key==SDLK_UP){
        if(const auto* connection=NearestUpConnection()){
            if(!WorldGateAllows(connection->requirement,isPrisonDoorBroken,graveboundDefeated)){
                ShowActionFeedback(connection->requirement==WorldGate::GRAVEBOUND_DEFEATED?
                    "DEFEAT THE GRAVEBOUND FIRST":"THE PATH IS LOCKED");
            }else ActivateUpConnection(*connection);
            return true;
        }
    }
    if(key==SDLK_f&&FindTownHouse(currentRoom)&&std::abs(center-CHEST_X)<100){
        TryLootHouseChest();return true;
    }
    return false;
}

void Engine::TryLootHouseChest(){
    const HouseDefinition* house=FindTownHouse(currentRoom);if(!house)return;
    if(openedChests.count(house->chestId)){ShowActionFeedback("CHEST IS EMPTY");return;}
    Inventory candidate=inventory;
    if(!candidate.AddItem(house->itemId,house->quantity)){
        ShowActionFeedback("LOOT DOES NOT FIT");return;
    }
    const Inventory previousInventory=inventory;
    const Progression previousProgression=progression;
    const int credited=std::min(house->ash,999999-progression.ash);
    inventory=candidate;progression.Earn(house->ash);openedChests.insert(house->chestId);
    // One atomic save replacement contains Ash, the item, and the chest flag together.
    if(!SaveGame()){
        inventory=previousInventory;progression=previousProgression;openedChests.erase(house->chestId);
        ShowActionFeedback("SAVE FAILED - CHEST UNTOUCHED");return;
    }
    const auto* item=FindItemDefinition(house->itemId);
    ShowActionFeedback(std::string(item?item->name:"LOOT")+" X"+std::to_string(house->quantity)+" +"+std::to_string(credited)+" ASH");
}

void Engine::RenderHouseBackdrop(){
    const auto* house=FindTownHouse(currentRoom);if(!house)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    Box(renderer,0,0,1280,720,{47,40,40,255});
    Box(renderer,28,88,1224,532,{119,100,73,255});
    for(int y=90;y<620;y+=29){
        Box(renderer,29,y,1222,2,{78,65,51,255});
        for(int x=31+(y/29%2)*60;x<1240;x+=120)Box(renderer,x,y,2,29,{91,76,57,255});
    }
    for(int x:{30,347,684,1225}){
        Box(renderer,x,80,18,540,{69,53,42,255});Box(renderer,x+2,80,3,540,{142,113,76,255});
    }
    Box(renderer,25,84,1230,22,{68,51,40,255});
    Box(renderer,87,449,90,171,{66,50,40,255});
    Box(renderer,98,461,68,159,{39,37,38,255});
    Box(renderer,104,468,56,152,{90,69,47,255});
    Box(renderer,149,538,5,5,{173,139,82,255});
    Box(renderer,94,615,76,5,{164,142,105,255});
    // Recessed window, no extra shadow-casting light source.
    Box(renderer,440,216,126,151,{65,51,41,255});
    Box(renderer,450,226,106,131,{83,125,134,255});
    Box(renderer,499,226,7,131,{149,117,76,255});Box(renderer,450,287,106,7,{149,117,76,255});
    Box(renderer,431,361,144,9,{84,62,42,255});
    Box(renderer,1038,266,155,12,{65,47,35,255});Box(renderer,1038,358,155,12,{65,47,35,255});
    for(int i=0;i<4;++i){
        Box(renderer,1054+i*32,238,18,28,{static_cast<Uint8>(109+i*11),100,76,255});
        Box(renderer,1057+i*32,229,12,11,{65,58,49,255});
    }
    if(house->room==8){
        Box(renderer,225,562,172,42,{83,60,43,255});Box(renderer,233,550,159,25,{143,123,91,255});
        Box(renderer,242,545,40,17,{181,166,128,255});
        Box(renderer,225,598,12,22,{68,49,39,255});Box(renderer,383,598,12,22,{68,49,39,255});
    }else if(house->room==9){
        for(int row=0;row<2;++row)for(int col=0;col<3;++col){
            int x=225+col*53,y=620-(row+1)*48;
            Box(renderer,x,y,49,46,{116,86,52,255});Box(renderer,x+3,y+3,43,3,{169,131,75,255});
            Box(renderer,x+4,y+37,40,5,{65,51,38,255});
        }
    }else{
        Box(renderer,230,577,175,30,{76,56,43,255});Box(renderer,231,561,174,21,{120,110,121,255});
        Box(renderer,230,603,12,17,{64,47,38,255});Box(renderer,393,603,12,17,{64,47,38,255});
        Box(renderer,247,551,37,19,{180,167,136,255});
    }
}

void Engine::RenderHouseFloor(){
    if(!FindTownHouse(currentRoom))return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    Box(renderer,0,620,1280,100,{66,49,39,255});
    for(int y=620;y<720;y+=25)for(int x=0;x<1280;x+=128){
        Box(renderer,x+1,y+1,125,22,{106,77,49,255});Box(renderer,x+3,y+2,120,2,{144,106,66,255});
    }
    Box(renderer,0,0,20,720,{64,48,39,255});Box(renderer,1260,0,20,720,{64,48,39,255});
    Box(renderer,20,618,1240,3,{156,116,74,255});
}

void Engine::RenderHouseWorld(){
    const auto* house=FindTownHouse(currentRoom);if(!house)return;
    const int x=830,y=584;const bool open=openedChests.count(house->chestId)>0;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    Box(renderer,x-3,y+1,70,35,{36,31,30,255});Box(renderer,x,y+4,64,31,{113,74,42,255});
    Box(renderer,x+2,y+6,60,3,{161,113,61,255});
    if(open){Box(renderer,x+1,y-19,62,12,{86,55,36,255});Box(renderer,x+1,y-20,62,3,{161,113,61,255});Box(renderer,x+5,y+2,54,8,{30,28,28,255});}
    else{Box(renderer,x,y-9,64,16,{139,92,48,255});Box(renderer,x+2,y-8,60,3,{185,134,74,255});}
    for(int offset:{10,48})Box(renderer,x+offset,y-8,6,43,{63,62,58,255});
    Box(renderer,x+27,y+5,11,12,{179,143,76,255});Box(renderer,x+31,y+8,3,6,{57,45,35,255});
}

void Engine::RenderHouseUI(){
    if(!CanInteractWithHouse())return;
    const float center=player.x+32;
    if(const auto* connection=NearestUpConnection()){
        const int x=static_cast<int>(connection->hitbox.x+connection->hitbox.w*.5f-camera.GetX());
        const int y=FindTownHouse(currentRoom)?422:516;
        const bool allowed=WorldGateAllows(connection->requirement,isPrisonDoorBroken,graveboundDefeated);
        const char* label=!allowed?"W LOCKED":(FindTownHouse(connection->targetRoom)?"W ENTER":
            (FindTownHouse(currentRoom)?"W EXIT":"W TRAVEL"));
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        Box(renderer,x-58,y,116,27,{13,12,18,205});
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
        Text(renderer,label,x-42,y+7);
    }
    if(const auto* house=FindTownHouse(currentRoom)){
        if(std::abs(center-CHEST_X)<100){
            const bool open=openedChests.count(house->chestId)>0;
            Text(renderer,open?"EMPTY":"F OPEN CHEST",open?833:791,539);
        }
    }
}
