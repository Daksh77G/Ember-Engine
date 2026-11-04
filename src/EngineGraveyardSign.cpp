#include "Engine.h"
#include <cmath>
#include <string>

namespace {
const unsigned char Upper[26][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
const unsigned char Lower[26][7]={
 {0,0,14,1,15,17,15},{16,16,30,17,17,17,30},{0,0,14,16,16,17,14},
 {1,1,15,17,17,17,15},{0,0,14,17,31,16,14},{6,9,8,28,8,8,8},
 {0,0,15,17,15,1,14},{16,16,30,17,17,17,17},{4,0,12,4,4,4,14},
 {2,0,6,2,2,18,12},{16,16,18,20,24,20,18},{12,4,4,4,4,4,14},
 {0,0,26,21,21,17,17},{0,0,30,17,17,17,17},{0,0,14,17,17,17,14},
 {0,0,30,17,30,16,16},{0,0,15,17,15,1,1},{0,0,22,25,16,16,16},
 {0,0,15,16,14,1,30},{8,8,28,8,8,9,6},{0,0,17,17,17,19,13},
 {0,0,17,17,17,10,4},{0,0,17,17,21,21,10},{0,0,17,10,4,10,17},
 {0,0,17,17,15,1,14},{0,0,31,2,4,8,31}};
void Box(SDL_Renderer* r,int x,int y,int w,int h,SDL_Color color){
    SDL_Rect rect={x,y,w,h};
    SDL_SetRenderDrawColor(r,color.r,color.g,color.b,color.a);
    SDL_RenderFillRect(r,&rect);
}
void Text(SDL_Renderer* renderer,const std::string& text,int x,int y,int scale,SDL_Color color){
    SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,color.a);
    static const unsigned char digits[10][7]={{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}};
    static const unsigned char period[7]={0,0,0,0,0,0,4};
    static const unsigned char question[7]={14,17,1,2,4,0,4};
    static const unsigned char slash[7]={1,2,2,4,8,8,16};
    for(size_t i=0;i<text.size();++i){
        const char c=text[i];const unsigned char* glyph=nullptr;
        if(c>='A'&&c<='Z')glyph=Upper[c-'A'];
        else if(c>='a'&&c<='z')glyph=Lower[c-'a'];
        else if(c>='0'&&c<='9')glyph=digits[c-'0'];
        else if(c=='.')glyph=period;
        else if(c=='?')glyph=question;
        else if(c=='/')glyph=slash;
        if(!glyph)continue;
        for(int row=0;row<7;++row)for(int col=0;col<5;++col){
            if((glyph[row]>>(4-col))&1){
                SDL_Rect pixel={x+static_cast<int>(i)*6*scale+col*scale,
                    y+row*scale,scale,scale};
                SDL_RenderFillRect(renderer,&pixel);
            }
        }
    }
}
void CenterText(SDL_Renderer* r,const std::string& text,int y,int scale,SDL_Color color){
    const int width=static_cast<int>(text.size())*6*scale-scale;
    Text(r,text,(1280-width)/2,y,scale,color);
}
}

void DrawNarrativeText(SDL_Renderer* renderer,const std::string& text,int x,int y,int scale,SDL_Color color) {
    Text(renderer,text,x,y,scale,color);
}

bool Engine::CanReadGraveyardSign() const {
    return currentRoom==5 && !shrineState.menuOpen && player.isGrounded &&
        player.currentState==PlayerState::IDLE &&
        std::abs(player.x+Player::SIZE/2.0f-232.0f)<115.0f &&
        std::abs(player.y+Player::SIZE-620.0f)<16.0f;
}

bool Engine::HandleGraveyardSignEvent(const SDL_Event& event){
    if(graveyardSignOpen){
        if(event.type==SDL_KEYDOWN && !event.key.repeat){
            const SDL_Keycode key=event.key.keysym.sym;
            if(key==SDLK_f||key==SDLK_ESCAPE||key==SDLK_RETURN||key==SDLK_KP_ENTER){
                graveyardSignOpen=false;
                player.moveLeft=false;player.moveRight=false;
                player.ClearJumpBuffer();player.coyoteTimer=0.0f;
            }
        }
        return true;
    }
    if(event.type==SDL_KEYDOWN && !event.key.repeat &&
       event.key.keysym.sym==SDLK_f && CanReadGraveyardSign()){
        graveyardSignOpen=true;
        player.moveLeft=false;player.moveRight=false;
        player.ClearJumpBuffer();player.coyoteTimer=0.0f;
        return true;
    }
    return false;
}

void Engine::RenderGraveyardSignWorld(){
    if(currentRoom!=5)return;
    const int x=static_cast<int>(178.0f-camera.GetX());
    SDL_Rect shadow={x+25,617,58,8};
    lighting.ContactShadow(renderer,shadow,95);
    Box(renderer,x+43,565,12,55,{73,49,39,255});
    Box(renderer,x+43,565,3,55,{111,74,47,255});
    Box(renderer,x,526,98,46,{102,69,46,255});
    for(int dy=-22;dy<=22;++dy){
        const int width=23-std::abs(dy);
        Box(renderer,x+96,549+dy,width,1,{102,69,46,255});
    }
    Box(renderer,x,526,96,3,{147,105,65,255});
    Box(renderer,x,569,96,3,{56,39,35,255});
    Box(renderer,x+7,535,2,2,{38,32,32,255});
    Box(renderer,x+83,558,2,2,{38,32,32,255});
    Box(renderer,x+14,560,48,1,{78,50,38,255});
    Text(renderer,"HOLLOW",x+12,542,2,{220,194,145,255});
}

void Engine::RenderGraveyardSignUI(){
    if(currentRoom!=5 || frontend.mode!=FrontendMode::PLAYING)return;
    if(!graveyardSignOpen){
        if(CanReadGraveyardSign()){
            const int x=static_cast<int>(232.0f-camera.GetX());
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
            Box(renderer,x-76,493,152,25,{10,9,16,200});
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
            Text(renderer,"F READ SIGN",x-65,500,2,{235,217,187,255});
        }
        return;
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    Box(renderer,0,0,1280,720,{5,5,12,180});
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    Box(renderer,200,215,880,290,{39,30,35,255});
    Box(renderer,200,215,880,3,{163,118,73,255});
    Box(renderer,200,502,880,3,{79,58,51,255});
    CenterText(renderer,"THE HOLLOW GRAVEYARD",252,4,{235,211,168,255});
    CenterText(renderer,"Those laid to rest must",330,3,{219,211,209,255});
    CenterText(renderer,"remain undisturbed.",370,3,{219,211,209,255});
    CenterText(renderer,"F / ENTER / ESC TO CLOSE",457,2,{158,143,144,255});
}
