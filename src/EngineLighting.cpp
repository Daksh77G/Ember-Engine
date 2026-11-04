#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <limits>

void Engine::RenderShrineWorld() {
    if (!room.hasShrine) return;
    const int x = static_cast<int>(shrineHitbox.x - camera.GetX());
    const int y = shrineHitbox.y;
    SDL_Rect base={x-10,y+40,60,60}, trim={x-14,y+40,68,6};
    SDL_SetRenderDrawColor(renderer,62,51,77,255); SDL_RenderFillRect(renderer,&base);
    SDL_SetRenderDrawColor(renderer,111,87,130,255); SDL_RenderFillRect(renderer,&trim);
    const int motion=static_cast<int>(std::sin(shrineGlowTimer*2.1f)*2.0f);
    SDL_Rect flame={x+7,y+9+motion,26,31-motion};
    SDL_SetRenderDrawColor(renderer,247,147,61,255); SDL_RenderFillRect(renderer,&flame);
    SDL_Rect core={x+15,y+23,9,17};
    SDL_SetRenderDrawColor(renderer,255,214,128,255); SDL_RenderFillRect(renderer,&core);
}

void Engine::RenderWorldContactShadows() {
    if (!lighting.Enabled()) return;
    // Shade only solid, filled terrain: never paint rectangles behind transparent debris.
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    for (const SDL_Rect& solid : room.solids) {
        if (room.naturalTerrain) continue;
        if (solid.w <= solid.h || solid.y >= 720) continue;
        const int x=static_cast<int>(solid.x-camera.GetX());
        if (x+solid.w<0 || x>1280) continue;
        const int depth=std::min(solid.h,720-solid.y);
        for (int y=20;y<depth;y+=4) {
            const Uint8 alpha=static_cast<Uint8>(
                26.0f*(y-20)/std::max(1,depth-20));
            SDL_Rect band={x,solid.y+y,solid.w,std::min(4,depth-y)};
            SDL_SetRenderDrawColor(renderer,13,9,23,alpha);
            SDL_RenderFillRect(renderer,&band);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);

    auto shadowAt=[&](float center,float feet,float halfWidth,unsigned char strength) {
        if (center-camera.GetX() < -160 || center-camera.GetX() > 1440) return;
        float top=std::numeric_limits<float>::max();
        for (const SDL_Rect& surface : room.platforms) {
            if (center>=surface.x && center<=surface.x+surface.w &&
                surface.y>=feet-3.0f && surface.y<top) top=static_cast<float>(surface.y);
        }
        float terrainTop=0;
        if (TerrainSurfaceAt(room.terrain,center,terrainTop) &&
            terrainTop>=feet-3.0f && terrainTop<top) top=terrainTop;
        if (top==std::numeric_limits<float>::max()) return;
        const float gap=std::max(0.0f,top-feet);
        if (gap>180.0f) return;
        const float size=halfWidth*(1.0f-gap/280.0f);
        const unsigned char alpha=static_cast<unsigned char>(strength*(1.0f-gap/200.0f));
        SDL_Rect bounds={static_cast<int>(center-camera.GetX()-size),
            static_cast<int>(top)-3,static_cast<int>(size*2),10};
        lighting.ContactShadow(renderer,bounds,alpha);
    };
    shadowAt(player.x+Player::SIZE/2.0f,player.y+Player::SIZE,30,112);
    for (const auto& enemy : enemyManager.GetEnemies()) {
        shadowAt(enemy->GetX()+enemy->GetWidth()/2.0f,
                 enemy->GetY()+enemy->GetHeight(),enemy->GetWidth()*0.48f,105);
    }
    for (const AreaProp& prop : room.props) {
        if (prop.kind!="rubble" && prop.kind!="statue" &&
            prop.kind!="pillar" && prop.kind!="arch") continue;
        const SDL_Rect bounds=GetGroundedPropBounds(prop);
        const SDL_Rect source=GetPropSource(prop.kind);
        const auto cached=propVisibleCache.find(prop.kind);
        const SDL_Rect visible=cached!=propVisibleCache.end()?cached->second:source;
        const float foot=bounds.y+bounds.h*
            static_cast<float>(visible.y+visible.h-source.y)/std::max(1,source.h);
        if(prop.kind=="arch") {
            shadowAt(bounds.x+25.0f,foot,34,95);
            shadowAt(bounds.x+bounds.w-25.0f,foot,34,95);
        } else shadowAt(bounds.x+bounds.w/2.0f,foot,
                       std::min(100.0f,bounds.w*0.4f),110);
    }
    if(room.hasShrine) shadowAt(shrineHitbox.x+20.0f,
        shrineHitbox.y+shrineHitbox.h,40,100);
}

void Engine::RenderWorldLighting() {
    std::vector<WorldLight> lights;
    lights.reserve(20);
    const float time=shrineGlowTimer;
    if(!room.outdoors) {
        for(int i=0;i<15;++i) {
            const float screen=i*240.0f-camera.GetX()*0.3f+58.0f;
            if(screen < -300 || screen > 1580) continue;
            const float flicker=0.95f+0.035f*std::sin(time*2.1f+i*1.73f)+
                                0.015f*std::sin(time*5.7f+i);
            // These are distant wall fixtures, not foreground occluder lights.
            lights.push_back({screen+camera.GetX(),193.0f+(i%2)*60.0f,
                230.0f,0.25f*flicker,{255,170,99,255},false,64.0f,24});
        }
    }
    for(const AreaProp& prop:room.props) {
        const SDL_Rect bounds=GetGroundedPropBounds(prop);
        const float x=bounds.x+bounds.w/2.0f;
        if(x-camera.GetX() < -420 || x-camera.GetX()>1700) continue;
        if(prop.kind=="lantern") {
            const float y=bounds.y+bounds.h*0.82f;
            const float flicker=0.96f+0.04f*std::sin(time*3.2f+x);
            lights.push_back({x,y,300.0f,0.32f*flicker,
                {255,174,96,255},true,76.0f,30});
        } else if(prop.kind=="window") {
            lights.push_back({x,bounds.y+bounds.h*0.55f,300.0f,0.20f,
                {151,145,255,255},true,115.0f,12});
        }
    }
    if(room.hasShrine) {
        const float flicker=0.96f+0.03f*std::sin(time*3.1f)+0.01f*std::sin(time*6.7f);
        lights.push_back({shrineHitbox.x+20.0f,shrineHitbox.y+26.0f,
            340.0f,0.43f*flicker,{255,167,83,255},true,112.0f,38});
    }
    if(currentRoom==5 && graveyardIntroTime>=3.6f) {
        const float r=std::clamp((graveyardIntroTime-1.4f)/2.6f,0.0f,1.0f);
        const float top=408.0f+(1.0f-r*r*(3.0f-2.0f*r))*240.0f+GetGraveboundVisualLift();
        const float power=std::clamp((graveyardIntroTime-3.6f)/0.8f,0.0f,1.0f)*(graveboundCombat.health>0?1.0f:std::max(0.0f,1.0f-graveboundCombat.phaseTime/1.4f));
        lights.push_back({2140.0f,top+94.0f,260.0f,0.42f*power,{167,100,255,255},false,75.0f,static_cast<unsigned char>(28*power)});
    }
    if(currentRoom==5) {
        for(WorldLight& light:lights) {
            light.strength*=0.65f;
            light.haloAlpha=static_cast<unsigned char>(light.haloAlpha*0.7f);
        }
    }
    const SDL_Color ambient=currentRoom==5?SDL_Color{225,226,242,255}:
        room.outdoors?SDL_Color{236,241,248,255}:
        (currentRoom==2?SDL_Color{202,194,220,255}:SDL_Color{193,191,216,255});
    std::vector<SDL_Rect> occluders=room.platforms;
    occluders.insert(occluders.end(),room.terrainOccluders.begin(),room.terrainOccluders.end());
    lighting.Composite(renderer,camera.GetX(),frontend.clock,ambient,lights,occluders);
    lighting.Emissions(renderer,camera.GetX(),lights);

    if(lighting.Enabled()) {
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        for(const AreaProp& prop:room.props) {
            if(prop.kind!="window") continue;
            const float center=prop.bounds.x+prop.bounds.w/2.0f-camera.GetX();
            if(center < -200 || center>1480) continue;
            for(int i=0;i<18;++i) {
                const int x=static_cast<int>(center-70+(i*47)%140+
                    std::sin(time*0.3f+i)*13.0f);
                const int y=prop.bounds.y+30+static_cast<int>(
                    std::fmod(time*5.0f+i*37.0f,static_cast<float>(std::max(80,prop.bounds.h))));
                SDL_Rect dust={x,y,i%4==0?2:1,2};
                SDL_SetRenderDrawColor(renderer,186,172,220,48);
                SDL_RenderFillRect(renderer,&dust);
            }
        }
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    }
}



