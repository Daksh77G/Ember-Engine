#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace {
struct Point {float x,y;};
void Stroke(SDL_Renderer*r,Point a,Point b,SDL_Color c){
    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);
    SDL_RenderDrawLine(r,static_cast<int>(std::round(a.x)),static_cast<int>(std::round(a.y)),
        static_cast<int>(std::round(b.x)),static_cast<int>(std::round(b.y)));
}
void PixelBox(SDL_Renderer*r,int x,int y,int w,int h,SDL_Color c){
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
}

void Engine::RenderPlayerWeapon(const SDL_Rect& sprite,int frame,bool walking){
    const WeaponId shown=player.currentState==PlayerState::ATTACKING?player.attackWeapon:player.equippedWeapon;
    const WeaponAppearance weapon=GetWeaponAppearance(shown);
    const auto combat=GetWeaponCombatStats(shown);
    const bool heavy=shown==WeaponId::VESPER_GREATSWORD;
    const WeaponHandSocket socket=GetWeaponHandSocket(frame,walking);
    const float facing=player.facingDirection==1?1.0f:-1.0f;
    const float scaleX=sprite.w/64.0f,scaleY=sprite.h/80.0f;
    const float localX=facing>0?socket.x:64.0f-socket.x;
    const Point hand={sprite.x+localX*scaleX,sprite.y+socket.y*scaleY};
    const bool attacking=player.currentState==PlayerState::ATTACKING&&player.isAttackActive;
    const float progress=std::clamp(1.0f-player.stateTimer/combat.attackDuration,0.0f,1.0f);
    float angle=heavy?-.85f:-.55f;
    if(attacking){
        const float eased=progress*progress*(3.0f-2.0f*progress);
        angle=heavy?(-1.25f+eased*1.37f):(-1.15f+eased*1.50f);
    }else if(player.currentState==PlayerState::DODGING)angle=-1.12f;
    else if(player.currentState==PlayerState::HEALING)angle=-.20f;
    else if(walking)angle+=(frame%3-1)*.025f;
    auto point=[&](float along,float across){
        const float dx=std::cos(angle),dy=std::sin(angle);
        return Point{hand.x+facing*(dx*along-dy*across)*scaleX,
                     hand.y+(dy*along+dx*across)*scaleY};
    };
    const float guard=weapon.gripLength*.6f;
    const float tip=guard+weapon.bladeLength;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    // A small, translucent directional trail replaces the oversized filled crescent.
    if(attacking){
        for(int trail=1;trail<=4;++trail){
            const float old=angle-.09f*trail;
            Point a={hand.x+facing*std::cos(old)*(tip-15)*scaleX,
                     hand.y+std::sin(old)*(tip-15)*scaleY};
            Point b={hand.x+facing*std::cos(old)*tip*scaleX,
                     hand.y+std::sin(old)*tip*scaleY};
            Stroke(renderer,a,b,{188,204,217,static_cast<Uint8>(67-trail*12)});
        }
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    // Outline, steel faces, and a tapered point. All geometry pivots at the hand.
    for(float d=guard+3;d<tip;d+=1.5f){
        const float taper=std::clamp((tip-d)/8.0f,0.0f,1.0f);
        const float half=(weapon.bladeWidth*.5f+1)*taper;
        Stroke(renderer,point(d,-half),point(d,half),{31,31,42,255});
        Stroke(renderer,point(d,-std::max(0.0f,half-1)),point(d,std::max(0.0f,half-1)),{153,166,178,255});
    }
    Stroke(renderer,point(guard+4,-.8f),point(tip-4,-.3f),{221,227,227,255});
    Stroke(renderer,point(guard+5,1),point(tip-7,1),{103,119,136,255});
    Stroke(renderer,point(guard,-weapon.guardHalfWidth-1),point(guard,weapon.guardHalfWidth+1),{31,28,34,255});
    Stroke(renderer,point(guard+1,-weapon.guardHalfWidth),point(guard+1,weapon.guardHalfWidth),{151,126,78,255});
    for(int side=-1;side<=1;++side){
        Stroke(renderer,point(-weapon.gripLength*.55f,static_cast<float>(side)),point(guard-2,static_cast<float>(side)),{69,47,44,255});
    }
    Stroke(renderer,point(-2,-1),point(-1,1),{123,91,65,255});
    Stroke(renderer,point(2,-1),point(3,1),{123,91,65,255});
    const Point pommel=point(-weapon.gripLength*.6f,0);
    PixelBox(renderer,static_cast<int>(std::round(pommel.x))-2,static_cast<int>(std::round(pommel.y))-2,4,4,{133,117,81,255});
    // Gloved fingers overlap the hilt instead of leaving a visible gap at the socket.
    PixelBox(renderer,static_cast<int>(std::round(hand.x))-2,static_cast<int>(std::round(hand.y))-2,5,5,{63,56,75,255});
}
