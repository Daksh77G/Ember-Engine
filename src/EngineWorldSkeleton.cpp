#include "Engine.h"
#include <cmath>

void DrawNarrativeText(SDL_Renderer*,const std::string&,int,int,int,SDL_Color);
namespace {
void Box(SDL_Renderer*r,int x,int y,int w,int h,SDL_Color c){
    if(w<=0||h<=0||x+w < -10||x>1290)return;
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
void Label(SDL_Renderer*r,const std::string&s,int x,int y,int scale=2){
    DrawNarrativeText(r,s,x,y,scale,{224,208,176,255});
}
}
void Engine::RenderWorldSkeletonMarkers(){
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    if(currentRoom==7){
        const int x=static_cast<int>(3338-camera.GetX());
        Box(renderer,x+22,505,8,115,{91,66,45,255});
        Box(renderer,x,471,204,35,{58,48,42,255});
        Box(renderer,x+2,473,200,3,{153,117,72,255});
        Label(renderer,"CATHEDRAL",x+25,482);
        for(int row=-16;row<=16;++row)Box(renderer,x+202,488+row,17-std::abs(row),1,{99,73,46,255});
    }
    if(currentRoom==22){
        const int x=static_cast<int>(2090-camera.GetX());
        // Exactly matches the solid in cathedral_transept.area.
        Box(renderer,x,380,34,240,{46,40,54,255});
        Box(renderer,x+2,382,5,238,{129,114,136,255});
        Box(renderer,x+27,382,5,238,{76,65,88,255});
        for(int y=392;y<620;y+=28){Box(renderer,x+5,y,24,4,{100,86,110,255});}
        Box(renderer,x+10,481,14,24,{157,124,80,255});
    }
}
void Engine::RenderWorldSkeletonUI(){
    if(currentRoom==22)return; // Boss UI owns this room now.
    if(currentRoom==20)return; // Exterior is now implemented; interior placeholders remain marked.
    if(currentRoom<20||currentRoom>22||frontend.mode!=FrontendMode::PLAYING||
        inventoryOpen||shrineState.menuOpen||townGateTransitionActive)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    Box(renderer,378,20,524,29,{13,12,22,200});
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    Label(renderer,"SUNKEN CATHEDRAL - PLACEHOLDER",394,28);
    if(currentRoom==22&&player.x+32>1930){
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        Box(renderer,290,654,700,34,{13,12,22,215});
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
        Label(renderer,"SEALED - FUTURE REGION NOT CONNECTED",318,664);
    }
}
